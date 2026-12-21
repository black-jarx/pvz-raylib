#pragma once

#include <cmath>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <raylib.h>

#include "constants.hpp"

namespace tool {

struct IntRect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    int right() const { return x + w; }
    int bottom() const { return y + h; }
    int centerX() const { return x + w / 2; }
    int centerY() const { return y + h / 2; }

    void setRight(int r) { x = r - w; }
    void setBottom(int b) { y = b - h; }
    void setCenterX(int cx) { x = cx - w / 2; }
    void setCenterY(int cy) { y = cy - h / 2; }
    void setCenter(int cx, int cy) { setCenterX(cx); setCenterY(cy); }

    bool contains(int px, int py) const {
        return px >= x && px <= right() && py >= y && py <= bottom();
    }
};

struct Sprite {
    Texture2D tex{};
    int w = 0;
    int h = 0;

    bool valid() const { return tex.id != 0 && w > 0 && h > 0; }

    void draw(int x, int y, unsigned char alpha = 255, bool flipX = false) const {
        if (!valid()) return;
        Rectangle src{ 0.0f, 0.0f, flipX ? -static_cast<float>(tex.width) : static_cast<float>(tex.width), static_cast<float>(tex.height) };
        Rectangle dst{ static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h) };
        Color tint{ 255, 255, 255, alpha };
        DrawTexturePro(tex, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, tint);
    }

    void drawCroppedWidth(int x, int y, int cropW, unsigned char alpha = 255) const {
        if (!valid() || cropW <= 0) return;
        float cw = static_cast<float>(cropW > w ? w : cropW);
        float srcW = cw * (static_cast<float>(tex.width) / static_cast<float>(w));
        Rectangle src{ 0.0f, 0.0f, srcW, static_cast<float>(tex.height) };
        Rectangle dst{ static_cast<float>(x), static_cast<float>(y), cw, static_cast<float>(h) };
        DrawTexturePro(tex, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, Color{ 255, 255, 255, alpha });
    }

    void drawCroppedY(int x, int y, int srcY, int cropH, unsigned char alpha = 255) const {
        if (!valid() || cropH <= 0) return;
        if (srcY < 0) srcY = 0;
        if (srcY >= h) return;
        if (srcY + cropH > h) cropH = h - srcY;
        float scaleY = static_cast<float>(tex.height) / static_cast<float>(h);
        Rectangle src{ 0.0f, static_cast<float>(srcY) * scaleY, static_cast<float>(tex.width), static_cast<float>(cropH) * scaleY };
        Rectangle dst{ static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(cropH) };
        DrawTexturePro(tex, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, Color{ 255, 255, 255, alpha });
    }

    // Rotate counter-clockwise by degCCW degrees (matching pygame.transform.rotate)
    void drawRotatedCCW(int centerX, int centerY, float degCCW, unsigned char alpha = 255) const {
        if (!valid()) return;
        Rectangle src{ 0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height) };
        Rectangle dst{ static_cast<float>(centerX), static_cast<float>(centerY), static_cast<float>(w), static_cast<float>(h) };
        Vector2 origin{ static_cast<float>(w) * 0.5f, static_cast<float>(h) * 0.5f };
        DrawTexturePro(tex, src, dst, origin, -degCCW, Color{ 255, 255, 255, alpha });
    }
};

struct RawImage {
    Image image{};
    bool hasAlpha = false;
    int width = 0;
    int height = 0;
};

struct PlantRectInfo {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

struct ZombieRectInfo {
    int x = 0;
    int width = 0;
};

struct GameInfo {
    double currentTime = 0.0;
    int levelNum = c::START_LEVEL_NUM;
};

struct MouseInput {
    bool hasPos = false;
    int x = 0;
    int y = 0;
    bool leftClick = false;
    bool rightClick = false;
};

class ResourceManager {
public:
    static ResourceManager& instance();

    void init();
    void shutdown();

    bool hasSingle(const std::string& name) const;
    bool hasFrames(const std::string& name) const;
    int frameCount(const std::string& name) const;
    const RawImage& getRawSingle(const std::string& name) const;
    const RawImage& getRawFrame(const std::string& name, int idx) const;

    // Matching tool.get_image(sheet, x, y, width, height, colorkey=BLACK, scale=1)
    Sprite getSprite(const std::string& name, int frameIdx, int x, int y, int width, int height,
                     Color colorkey = c::BLACK_COL, double scale = 1.0, bool isSingle = false);

    Sprite getFullSingle(const std::string& name, Color colorkey = c::WHITE_COL, double scale = 1.0);
    Sprite getFullFrame(const std::string& name, int frameIdx, Color colorkey = c::BLACK_COL, double scale = 1.0);

    std::vector<Sprite> getAllFramesCropped(const std::string& name, int x, int y, int width, int height,
                                            Color colorkey = c::BLACK_COL, double scale = 1.0);

    const std::unordered_map<std::string, PlantRectInfo>& plantRects() const { return plantRects_; }
    const std::unordered_map<std::string, ZombieRectInfo>& zombieRects() const { return zombieRects_; }

    void setCursorVisible(bool visible);
    bool isCursorVisible() const { return cursorVisible_; }

private:
    ResourceManager() = default;
    void loadAllGfx(const std::string& directory, Color colorkey);
    std::vector<RawImage> loadImageFrames(const std::string& directory, const std::string& imageName, Color colorkey);
    RawImage loadOneImage(const std::string& path, Color colorkey);
    void loadZombieImageRect(const std::string& path);
    void loadPlantImageRect(const std::string& path);

    std::unordered_map<std::string, RawImage> singleGfx_;
    std::unordered_map<std::string, std::vector<RawImage>> frameGfx_;
    std::unordered_map<std::string, Texture2D> textureCache_;
    std::unordered_map<std::string, PlantRectInfo> plantRects_;
    std::unordered_map<std::string, ZombieRectInfo> zombieRects_;
    bool initialized_ = false;
    bool cursorVisible_ = true;
};

inline bool collideCircleRatio(double ratio, const IntRect& a, const IntRect& b) {
    double dx = static_cast<double>(a.centerX() - b.centerX());
    double dy = static_cast<double>(a.centerY() - b.centerY());
    double ra = 0.5 * std::hypot(static_cast<double>(a.w), static_cast<double>(a.h)) * ratio;
    double rb = 0.5 * std::hypot(static_cast<double>(b.w), static_cast<double>(b.h)) * ratio;
    double r = ra + rb;
    return (dx * dx + dy * dy) < (r * r);
}

class State {
public:
    virtual ~State() = default;

    double startTime = 0.0;
    double currentTime = 0.0;
    bool done = false;
    std::string next;
    GameInfo persist{};

    virtual void startup(double currentTimeMs, const GameInfo& info) = 0;

    virtual GameInfo cleanup() {
        done = false;
        return persist;
    }

    virtual void update(double currentTimeMs, const MouseInput& mouse) = 0;
};

class Control {
public:
    Control() = default;

    void setupStates(std::unordered_map<std::string, std::unique_ptr<State>> stateDict,
                     const std::string& startState);
    void mainLoop();

private:
    void flipState();
    MouseInput pollInput();

    bool done_ = false;
    double currentTime_ = 0.0;
    double lastRealTime_ = 0.0;
    std::unordered_map<std::string, std::unique_ptr<State>> stateDict_;
    std::string stateName_;
    State* state_ = nullptr;
    GameInfo gameInfo_{};
};

} // namespace tool
