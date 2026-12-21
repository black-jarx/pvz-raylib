#include "tool.hpp"
#include "json_mini.hpp"
#include "mods.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <sstream>

namespace fs = std::filesystem;

namespace tool {

static bool hasValidExtension(const fs::path& p) {
    std::string ext = p.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return ext == ".png" || ext == ".jpg" || ext == ".bmp" || ext == ".gif";
}

static bool imageHasTransparency(const Image& img) {
    if (img.data == nullptr || img.width <= 0 || img.height <= 0) return false;
    Color* pixels = LoadImageColors(img);
    if (!pixels) return false;
    bool foundAlpha = false;
    int total = img.width * img.height;
    for (int i = 0; i < total; ++i) {
        if (pixels[i].a < 255) {
            foundAlpha = true;
            break;
        }
    }
    UnloadImageColors(pixels);
    return foundAlpha;
}

static void applyColorKey(Image& img, Color key) {
    if (img.data == nullptr) return;
    ImageColorReplace(&img, key, Color{ 0, 0, 0, 0 });
}

ResourceManager& ResourceManager::instance() {
    static ResourceManager inst;
    return inst;
}

void ResourceManager::init() {
    if (initialized_) return;
    initialized_ = true;
    loadAllGfx("resources/graphics", c::WHITE_COL);
    loadZombieImageRect("source/data/entity/zombie.json");
    loadPlantImageRect("source/data/entity/plant.json");
}

void ResourceManager::shutdown() {
    for (auto& kv : textureCache_) {
        if (kv.second.id != 0) UnloadTexture(kv.second);
    }
    textureCache_.clear();

    for (auto& kv : singleGfx_) {
        if (kv.second.image.data != nullptr) UnloadImage(kv.second.image);
    }
    singleGfx_.clear();

    for (auto& kv : frameGfx_) {
        for (auto& r : kv.second) {
            if (r.image.data != nullptr) UnloadImage(r.image);
        }
    }
    frameGfx_.clear();
    initialized_ = false;
}

RawImage ResourceManager::loadOneImage(const std::string& path, Color colorkey) {
    RawImage raw;
    Image img = LoadImage(path.c_str());
    if (img.data == nullptr) {
        std::cerr << "[ResourceManager] Failed to load image: " << path << "\n";
        return raw;
    }
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    raw.hasAlpha = imageHasTransparency(img);
    if (!raw.hasAlpha) {
        applyColorKey(img, colorkey);
    }
    raw.width = img.width;
    raw.height = img.height;
    raw.image = img;
    return raw;
}

std::vector<RawImage> ResourceManager::loadImageFrames(const std::string& directory, const std::string& imageName, Color colorkey) {
    std::map<int, RawImage> tmp;
    size_t indexStart = imageName.size() + 1;
    int frameNum = 0;

    for (const auto& entry : fs::directory_iterator(directory)) {
        if (!entry.is_regular_file()) continue;
        fs::path p = entry.path();
        if (!hasValidExtension(p)) continue;

        std::string stem = p.stem().string();
        int idx = 0;
        if (stem.size() > indexStart) {
            try {
                idx = std::stoi(stem.substr(indexStart));
            } catch (...) {
                idx = frameNum;
            }
        }
        tmp[idx] = loadOneImage(p.string(), colorkey);
        ++frameNum;
    }

    std::vector<RawImage> out;
    out.reserve(tmp.size());
    for (int i = 0; i < frameNum; ++i) {
        auto it = tmp.find(i);
        if (it != tmp.end()) {
            out.push_back(it->second);
        }
    }
    return out;
}

void ResourceManager::loadAllGfx(const std::string& directory, Color colorkey) {
    if (!fs::exists(directory)) {
        std::cerr << "[ResourceManager] Graphics directory not found: " << directory << "\n";
        return;
    }
    for (const auto& e1 : fs::directory_iterator(directory)) {
        if (!e1.is_directory()) continue;
        for (const auto& e2 : fs::directory_iterator(e1.path())) {
            if (e2.is_directory()) {
                bool treatedAsFrames = false;
                for (const auto& e3 : fs::directory_iterator(e2.path())) {
                    if (e3.is_directory()) {
                        std::string imageName = e3.path().stem().string();
                        frameGfx_[imageName] = loadImageFrames(e3.path().string(), imageName, colorkey);
                    } else if (!treatedAsFrames) {
                        std::string imageName = e2.path().stem().string();
                        frameGfx_[imageName] = loadImageFrames(e2.path().string(), imageName, colorkey);
                        treatedAsFrames = true;
                        break;
                    }
                }
            } else if (e2.is_regular_file() && hasValidExtension(e2.path())) {
                std::string name = e2.path().stem().string();
                singleGfx_[name] = loadOneImage(e2.path().string(), colorkey);
            }
        }
    }
}

void ResourceManager::loadZombieImageRect(const std::string& path) {
    auto root = mini_json::parseFile(path);
    const auto& obj = root.at(c::ZOMBIE_IMAGE_RECT);
    for (const auto& kv : obj.objVal) {
        ZombieRectInfo info;
        info.x = kv.second.contains("x") ? kv.second.at("x").asInt() : 0;
        info.width = kv.second.contains("width") ? kv.second.at("width").asInt() : 0;
        zombieRects_[kv.first] = info;
    }
}

void ResourceManager::loadPlantImageRect(const std::string& path) {
    auto root = mini_json::parseFile(path);
    const auto& obj = root.at(c::PLANT_IMAGE_RECT);
    for (const auto& kv : obj.objVal) {
        PlantRectInfo info;
        info.x = kv.second.at("x").asInt();
        info.y = kv.second.at("y").asInt();
        info.width = kv.second.at("width").asInt();
        info.height = kv.second.at("height").asInt();
        plantRects_[kv.first] = info;
    }
}

bool ResourceManager::hasSingle(const std::string& name) const {
    return singleGfx_.find(name) != singleGfx_.end();
}

bool ResourceManager::hasFrames(const std::string& name) const {
    return frameGfx_.find(name) != frameGfx_.end();
}

int ResourceManager::frameCount(const std::string& name) const {
    auto it = frameGfx_.find(name);
    if (it == frameGfx_.end()) return 0;
    return static_cast<int>(it->second.size());
}

const RawImage& ResourceManager::getRawSingle(const std::string& name) const {
    return singleGfx_.at(name);
}

const RawImage& ResourceManager::getRawFrame(const std::string& name, int idx) const {
    const auto& vec = frameGfx_.at(name);
    return vec.at(static_cast<size_t>(idx));
}

Sprite ResourceManager::getSprite(const std::string& name, int frameIdx, int x, int y, int width, int height,
                                  Color colorkey, double scale, bool isSingle) {
    const RawImage* raw = nullptr;
    if (isSingle) {
        auto it = singleGfx_.find(name);
        if (it == singleGfx_.end()) return Sprite{};
        raw = &it->second;
    } else {
        auto it = frameGfx_.find(name);
        if (it == frameGfx_.end() || frameIdx < 0 || frameIdx >= static_cast<int>(it->second.size())) return Sprite{};
        raw = &it->second[static_cast<size_t>(frameIdx)];
    }

    if (raw->image.data == nullptr) return Sprite{};

    if (width <= 0) width = raw->width - x;
    if (height <= 0) height = raw->height - y;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x + width > raw->width) width = raw->width - x;
    if (y + height > raw->height) height = raw->height - y;
    if (width <= 0 || height <= 0) return Sprite{};

    int outW = static_cast<int>(width * scale);
    int outH = static_cast<int>(height * scale);
    if (outW <= 0) outW = 1;
    if (outH <= 0) outH = 1;

    std::ostringstream key;
    key << name << '|' << (isSingle ? -1 : frameIdx) << '|' << x << ',' << y << ',' << width << ',' << height
        << '|' << static_cast<int>(colorkey.r) << ',' << static_cast<int>(colorkey.g) << ',' << static_cast<int>(colorkey.b)
        << '|' << outW << 'x' << outH;
    std::string k = key.str();

    auto cached = textureCache_.find(k);
    if (cached != textureCache_.end()) {
        return Sprite{ cached->second, outW, outH };
    }

    Rectangle cropRect{ static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height) };
    Image cropped = ImageFromImage(raw->image, cropRect);
    if (!raw->hasAlpha) {
        // Also ensure colorkey requested at call-site is cleared if different from load-time key
        applyColorKey(cropped, colorkey);
    }
    Texture2D tex = LoadTextureFromImage(cropped);
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    UnloadImage(cropped);

    textureCache_[k] = tex;
    return Sprite{ tex, outW, outH };
}

Sprite ResourceManager::getFullSingle(const std::string& name, Color colorkey, double scale) {
    auto it = singleGfx_.find(name);
    if (it == singleGfx_.end()) return Sprite{};
    return getSprite(name, 0, 0, 0, it->second.width, it->second.height, colorkey, scale, true);
}

Sprite ResourceManager::getFullFrame(const std::string& name, int frameIdx, Color colorkey, double scale) {
    auto it = frameGfx_.find(name);
    if (it == frameGfx_.end() || frameIdx < 0 || frameIdx >= static_cast<int>(it->second.size())) return Sprite{};
    const auto& raw = it->second[static_cast<size_t>(frameIdx)];
    return getSprite(name, frameIdx, 0, 0, raw.width, raw.height, colorkey, scale, false);
}

std::vector<Sprite> ResourceManager::getAllFramesCropped(const std::string& name, int x, int y, int width, int height,
                                                         Color colorkey, double scale) {
    std::vector<Sprite> out;
    int count = frameCount(name);
    out.reserve(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) {
        out.push_back(getSprite(name, i, x, y, width, height, colorkey, scale, false));
    }
    return out;
}

void ResourceManager::setCursorVisible(bool visible) {
    if (visible == cursorVisible_) return;
    cursorVisible_ = visible;
    if (visible) ShowCursor();
    else HideCursor();
}

void Control::setupStates(std::unordered_map<std::string, std::unique_ptr<State>> stateDict,
                          const std::string& startState) {
    stateDict_ = std::move(stateDict);
    stateName_ = startState;
    state_ = stateDict_.at(stateName_).get();
    lastRealTime_ = GetTime() * 1000.0;
    currentTime_ = lastRealTime_;
    gameInfo_.currentTime = currentTime_;
    gameInfo_.levelNum = c::START_LEVEL_NUM;
    state_->startup(currentTime_, gameInfo_);
}

void Control::flipState() {
    stateName_ = state_->next;
    GameInfo persist = state_->cleanup();
    state_ = stateDict_.at(stateName_).get();
    state_->startup(currentTime_, persist);
}

MouseInput Control::pollInput() {
    MouseInput m;
    Vector2 pos = GetMousePosition();
    bool left = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool right = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
    if (left || right) {
        m.hasPos = true;
        m.x = static_cast<int>(pos.x);
        m.y = static_cast<int>(pos.y);
        m.leftClick = left;
        m.rightClick = right;
    }
    return m;
}

void Control::mainLoop() {
    while (!done_ && !WindowShouldClose()) {
        lastRealTime_ = GetTime() * 1000.0;
    currentTime_ = lastRealTime_;
        MouseInput mouse = pollInput();

        if (state_->done) {
            flipState();
        }

        BeginDrawing();
        ClearBackground(c::BLACK_COL);
        state_->update(currentTime_, mouse);
        EndDrawing();
    }
}

} // namespace tool
