#include "states.hpp"

#include <algorithm>
#include <filesystem>
#include <string>

namespace fs = std::filesystem;

namespace states {

// ==================== Menu ====================
void Menu::startup(double currentTimeMs, const tool::GameInfo& info) {
    startTime = currentTimeMs;
    currentTime = currentTimeMs;
    next = c::LEVEL;
    persist = info;
    setupBackground();
    setupOption();
}

void Menu::setupBackground() {
    bgImage_ = tool::ResourceManager::instance().getSprite(c::MAIN_MENU_IMAGE, 0, 80, 0, 800, 600, c::BLACK_COL, 1.0, true);
    bgRect_ = { 0, 0, bgImage_.w, bgImage_.h };
}

void Menu::setupOption() {
    optionFrames_.clear();
    auto& rm = tool::ResourceManager::instance();
    optionFrames_.push_back(rm.getSprite(std::string(c::OPTION_ADVENTURE) + "_0", 0, 0, 0, 165, 77, c::BLACK_COL, 1.7, true));
    optionFrames_.push_back(rm.getSprite(std::string(c::OPTION_ADVENTURE) + "_1", 0, 0, 0, 165, 77, c::BLACK_COL, 1.7, true));
    optionFrameIndex_ = 0;
    optionImage_ = optionFrames_[0];
    optionRect_ = { 435, 75, optionImage_.w, optionImage_.h };
    optionStart_ = 0.0;
    optionTimer_ = 0.0;
    optionClicked_ = false;
}

void Menu::checkOptionClick(int mx, int my) {
    if (optionRect_.contains(mx, my)) {
        optionClicked_ = true;
        optionTimer_ = currentTime;
        optionStart_ = currentTime;
    }
}

void Menu::update(double currentTimeMs, const tool::MouseInput& mouse) {
    currentTime = currentTimeMs;
    persist.currentTime = currentTimeMs;

    if (!optionClicked_) {
        if (mouse.hasPos) {
            checkOptionClick(mouse.x, mouse.y);
        }
    } else {
        if ((currentTime - optionTimer_) > 200.0) {
            optionFrameIndex_ = (optionFrameIndex_ + 1) % 2;
            optionTimer_ = currentTime;
            optionImage_ = optionFrames_[static_cast<size_t>(optionFrameIndex_)];
        }
        if ((currentTime - optionStart_) > 1300.0) {
            done = true;
        }
    }

    bgImage_.draw(bgRect_.x, bgRect_.y);
    optionImage_.draw(optionRect_.x, optionRect_.y);
}

// ==================== Screen ====================
void Screen::startup(double currentTimeMs, const tool::GameInfo& info) {
    startTime = currentTimeMs;
    currentTime = currentTimeMs;
    persist = info;
    image_ = tool::ResourceManager::instance().getSprite(getImageName(), 0, 0, 0, 800, 600, c::BLACK_COL, 1.0, true);
    rect_ = { 0, 0, image_.w, image_.h };
    next = setNextState();
}

void Screen::update(double currentTimeMs, const tool::MouseInput& mouse) {
    (void)mouse;
    currentTime = currentTimeMs;
    if ((currentTimeMs - startTime) < endTime_) {
        ClearBackground(c::WHITE_COL);
        image_.draw(rect_.x, rect_.y);
    } else {
        done = true;
    }
}

// ==================== Level ====================
Level::Level() : map_(c::GRID_X_LEN, c::GRID_Y_LEN) {}

void Level::startup(double currentTimeMs, const tool::GameInfo& info) {
    persist = info;
    persist.currentTime = currentTimeMs;
    currentTime = currentTimeMs;
    mapYLen_ = c::GRID_Y_LEN;
    map_ = map_comp::Map(c::GRID_X_LEN, mapYLen_);

    loadMap();
    setupBackground();
    initState();
}

void Level::loadMap() {
    std::string path = "source/data/map/level_" + std::to_string(persist.levelNum) + ".json";
    if (!fs::exists(path)) {
        persist.levelNum = c::START_LEVEL_NUM;
        path = "source/data/map/level_" + std::to_string(persist.levelNum) + ".json";
    }
    mapData_ = mini_json::parseFile(path);
}

void Level::setupBackground() {
    backgroundType_ = mapData_.at(c::BACKGROUND_TYPE).asInt(0);
    auto& rm = tool::ResourceManager::instance();
    const auto& raw = rm.getRawFrame(c::BACKGROUND_NAME, backgroundType_);
    background_ = rm.getSprite(c::BACKGROUND_NAME, backgroundType_, c::BACKGROUND_OFFSET_X, 0,
                               c::SCREEN_WIDTH, raw.height, c::BLACK_COL, 1.0, false);
}

void Level::setupGroups() {
    sunGroup_.clear();
    headGroup_.clear();
    plantGroups_.assign(static_cast<size_t>(mapYLen_), {});
    zombieGroups_.assign(static_cast<size_t>(mapYLen_), {});
    hypnoZombieGroups_.assign(static_cast<size_t>(mapYLen_), {});
    bulletGroups_.assign(static_cast<size_t>(mapYLen_), {});
}

void Level::setupZombies() {
    zombieList_.clear();
    const auto& arr = mapData_.at(c::ZOMBIE_LIST).arrVal;
    for (const auto& d : arr) {
        ZombieSpawn sp;
        sp.time = d.at("time").asDouble(0.0);
        sp.name = d.at("name").asString();
        sp.mapY = d.at("map_y").asInt(0);
        zombieList_.push_back(sp);
    }
    std::sort(zombieList_.begin(), zombieList_.end(), [](const ZombieSpawn& a, const ZombieSpawn& b) {
        return a.time < b.time;
    });
    zombieStartTime_ = 0.0;
}

void Level::setupCars() {
    cars_.clear();
    for (int i = 0; i < mapYLen_; ++i) {
        auto [x, y] = map_.getMapGridPos(0, i);
        (void)x;
        cars_.emplace_back(-25, y + 20, i);
    }
}

void Level::initBowlingMap() {
    for (int x = 3; x < map_.width(); ++x) {
        for (int y = 0; y < map_.height(); ++y) {
            map_.setMapGridType(x, y, c::MAP_EXIST);
        }
    }
}

void Level::initState() {
    if (mapData_.contains(c::CHOOSEBAR_TYPE)) {
        barType_ = mapData_.at(c::CHOOSEBAR_TYPE).asInt(c::CHOOSEBAR_STATIC);
    } else {
        barType_ = c::CHOOSEBAR_STATIC;
    }

    if (barType_ == c::CHOOSEBAR_STATIC) {
        initChoose();
    } else {
        auto cardPool = menubar::getCardPool(mapData_.at(c::CARD_POOL));
        initPlay(cardPool);
        if (barType_ == c::CHOSSEBAR_BOWLING) {
            initBowlingMap();
        }
    }
}

void Level::initChoose() {
    levelState_ = c::LevelState::CHOOSE;
    int initSun = mapData_.at(c::INIT_SUN_NAME).asInt(50);
    panel_ = std::make_unique<menubar::Panel>(menubar::allCardList, initSun);
}

void Level::choose(const tool::MouseInput& mouse) {
    if (mouse.hasPos && mouse.leftClick) {
        panel_->checkCardClick(mouse.x, mouse.y);
        if (panel_->checkStartButtonClick(mouse.x, mouse.y)) {
            initPlay(panel_->getSelectedCards());
        }
    }
}

void Level::initPlay(const std::vector<int>& cardList) {
    levelState_ = c::LevelState::PLAY;
    if (barType_ == c::CHOOSEBAR_STATIC) {
        int initSun = mapData_.at(c::INIT_SUN_NAME).asInt(50);
        menubar_ = std::make_unique<menubar::MenuBar>(cardList, initSun);
    } else {
        menubar_ = std::make_unique<menubar::MoveBar>(cardList);
    }

    dragPlant_ = false;
    hasHintImage_ = false;
    hintPlant_ = false;
    produceSun_ = (backgroundType_ == c::BACKGROUND_DAY && barType_ == c::CHOOSEBAR_STATIC);
    sunTimer_ = currentTime;

    removeMouseImage();
    setupGroups();
    setupZombies();
    setupCars();
}

void Level::movePlantToLane(const std::shared_ptr<plant_comp::Plant>& plant, int fromLane, int toLane) {
    if (fromLane < 0 || fromLane >= mapYLen_ || toLane < 0 || toLane >= mapYLen_) return;
    auto& src = plantGroups_[static_cast<size_t>(fromLane)];
    auto it = std::find(src.begin(), src.end(), plant);
    if (it != src.end()) {
        src.erase(it);
    }
    plantGroups_[static_cast<size_t>(toLane)].push_back(plant);
}

void Level::createZombie(const std::string& name, int mapY) {
    if (mapY < 0 || mapY >= mapYLen_) return;
    auto [x, y] = map_.getMapGridPos(0, mapY);
    (void)x;
    std::shared_ptr<zombie_comp::Zombie> z;
    if (name == c::NORMAL_ZOMBIE)         z = std::make_shared<zombie_comp::NormalZombie>(c::ZOMBIE_START_X, y, &headGroup_);
    else if (name == c::CONEHEAD_ZOMBIE)  z = std::make_shared<zombie_comp::ConeHeadZombie>(c::ZOMBIE_START_X, y, &headGroup_);
    else if (name == c::BUCKETHEAD_ZOMBIE) z = std::make_shared<zombie_comp::BucketHeadZombie>(c::ZOMBIE_START_X, y, &headGroup_);
    else if (name == c::FLAG_ZOMBIE)      z = std::make_shared<zombie_comp::FlagZombie>(c::ZOMBIE_START_X, y, &headGroup_);
    else if (name == c::NEWSPAPER_ZOMBIE) z = std::make_shared<zombie_comp::NewspaperZombie>(c::ZOMBIE_START_X, y, &headGroup_);
    if (z) {
        z->initAfterConstruct();
        zombieGroups_[static_cast<size_t>(mapY)].push_back(z);
    }
}

std::optional<std::pair<int, int>> Level::canSeedPlant() const {
    Vector2 mp = GetMousePosition();
    return map_.showPlant(static_cast<int>(mp.x), static_cast<int>(mp.y));
}

void Level::addPlant() {
    auto pos = canSeedPlant();
    if (!pos.has_value()) return;

    if (!hasHintImage_) {
        setupHintImage();
    }
    int x = hintRect_.centerX();
    int y = hintRect_.bottom();
    auto [mapX, mapY] = map_.getMapIndex(x, y);
    if (!map_.isValid(mapX, mapY)) return;

    std::shared_ptr<plant_comp::Plant> newPlant;
    if (plantName_ == c::SUNFLOWER)             newPlant = std::make_shared<plant_comp::SunFlower>(x, y, &sunGroup_);
    else if (plantName_ == c::PEASHOOTER)       newPlant = std::make_shared<plant_comp::PeaShooter>(x, y, &bulletGroups_[static_cast<size_t>(mapY)]);
    else if (plantName_ == c::SNOWPEASHOOTER)   newPlant = std::make_shared<plant_comp::SnowPeaShooter>(x, y, &bulletGroups_[static_cast<size_t>(mapY)]);
    else if (plantName_ == c::WALLNUT)          newPlant = std::make_shared<plant_comp::WallNut>(x, y);
    else if (plantName_ == c::CHERRYBOMB)       newPlant = std::make_shared<plant_comp::CherryBomb>(x, y);
    else if (plantName_ == c::THREEPEASHOOTER)  newPlant = std::make_shared<plant_comp::ThreePeaShooter>(x, y, &bulletGroups_, mapY);
    else if (plantName_ == c::REPEATERPEA)      newPlant = std::make_shared<plant_comp::RepeaterPea>(x, y, &bulletGroups_[static_cast<size_t>(mapY)]);
    else if (plantName_ == c::CHOMPER)          newPlant = std::make_shared<plant_comp::Chomper>(x, y);
    else if (plantName_ == c::PUFFSHROOM)       newPlant = std::make_shared<plant_comp::PuffShroom>(x, y, &bulletGroups_[static_cast<size_t>(mapY)]);
    else if (plantName_ == c::POTATOMINE)       newPlant = std::make_shared<plant_comp::PotatoMine>(x, y);
    else if (plantName_ == c::SQUASH)           newPlant = std::make_shared<plant_comp::Squash>(x, y);
    else if (plantName_ == c::SPIKEWEED)        newPlant = std::make_shared<plant_comp::Spikeweed>(x, y);
    else if (plantName_ == c::JALAPENO)         newPlant = std::make_shared<plant_comp::Jalapeno>(x, y);
    else if (plantName_ == c::SCAREDYSHROOM)    newPlant = std::make_shared<plant_comp::ScaredyShroom>(x, y, &bulletGroups_[static_cast<size_t>(mapY)]);
    else if (plantName_ == c::SUNSHROOM)        newPlant = std::make_shared<plant_comp::SunShroom>(x, y, &sunGroup_);
    else if (plantName_ == c::ICESHROOM)        newPlant = std::make_shared<plant_comp::IceShroom>(x, y);
    else if (plantName_ == c::HYPNOSHROOM)      newPlant = std::make_shared<plant_comp::HypnoShroom>(x, y);
    else if (plantName_ == c::WALLNUTBOWLING)   newPlant = std::make_shared<plant_comp::WallNutBowling>(x, y, mapY, this);
    else if (plantName_ == c::REDWALLNUTBOWLING) newPlant = std::make_shared<plant_comp::RedWallNutBowling>(x, y);

    if (!newPlant) return;

    if (newPlant->canSleep && backgroundType_ == c::BACKGROUND_DAY) {
        newPlant->setSleep();
    }
    plantGroups_[static_cast<size_t>(mapY)].push_back(newPlant);

    if (barType_ == c::CHOOSEBAR_STATIC) {
        menubar_->decreaseSunValue(menubar_->cardSunCost(selectCardIndex_));
        menubar_->setCardFrozenTime(plantName_);
    } else {
        menubar_->deleteMoveCard(selectCardIndex_);
    }

    if (barType_ != c::CHOSSEBAR_BOWLING) {
        map_.setMapGridType(mapX, mapY, c::MAP_EXIST);
    }
    removeMouseImage();
}

void Level::setupHintImage() {
    auto pos = canSeedPlant();
    if (pos.has_value() && mouseImage_.valid()) {
        if (hasHintImage_ && pos->first == hintRect_.x && pos->second == hintRect_.y) {
            return;
        }
        hintImage_ = mouseImage_;
        hintRect_.w = hintImage_.w;
        hintRect_.h = hintImage_.h;
        hintRect_.setCenterX(pos->first);
        hintRect_.setBottom(pos->second);
        hasHintImage_ = true;
        hintPlant_ = true;
    } else {
        hintPlant_ = false;
    }
}

void Level::setupMouseImage(const std::string& plantName, int selectCardIndex) {
    auto& rm = tool::ResourceManager::instance();
    const auto& pr = rm.plantRects();
    int x = 0, y = 0, w = 0, h = 0;
    auto it = pr.find(plantName);
    if (it != pr.end()) {
        x = it->second.x;
        y = it->second.y;
        w = it->second.width;
        h = it->second.height;
    } else if (rm.frameCount(plantName) > 0) {
        const auto& raw = rm.getRawFrame(plantName, 0);
        w = raw.width;
        h = raw.height;
    }

    bool useWhite = (plantName == c::POTATOMINE || plantName == c::SQUASH ||
                     plantName == c::SPIKEWEED || plantName == c::JALAPENO ||
                     plantName == c::SCAREDYSHROOM || plantName == c::SUNSHROOM ||
                     plantName == c::ICESHROOM || plantName == c::HYPNOSHROOM ||
                     plantName == c::WALLNUTBOWLING || plantName == c::REDWALLNUTBOWLING);
    Color key = useWhite ? c::WHITE_COL : c::BLACK_COL;

    mouseImage_ = rm.getSprite(plantName, 0, x, y, w, h, key, 1.0, false);
    mouseRect_.w = mouseImage_.w;
    mouseRect_.h = mouseImage_.h;
    rm.setCursorVisible(false);
    dragPlant_ = true;
    plantName_ = plantName;
    selectCardIndex_ = selectCardIndex;
}

void Level::removeMouseImage() {
    tool::ResourceManager::instance().setCursorVisible(true);
    dragPlant_ = false;
    mouseImage_ = tool::Sprite{};
    hasHintImage_ = false;
    hintImage_ = tool::Sprite{};
    hintPlant_ = false;
}

void Level::play(const tool::MouseInput& mouse) {
    if (zombieStartTime_ == 0.0) {
        zombieStartTime_ = currentTime;
    } else if (!zombieList_.empty()) {
        const auto& data = zombieList_.front();
        if (data.time <= (currentTime - zombieStartTime_)) {
            createZombie(data.name, data.mapY);
            zombieList_.erase(zombieList_.begin());
        }
    }

    for (int i = 0; i < mapYLen_; ++i) {
        size_t lane = static_cast<size_t>(i);
        auto bSnap = bulletGroups_[lane];
        for (auto& b : bSnap) b->update(persist);

        auto pSnap = plantGroups_[lane];
        for (auto& p : pSnap) p->update(persist);

        auto zSnap = zombieGroups_[lane];
        for (auto& z : zSnap) z->update(persist);

        auto hSnap = hypnoZombieGroups_[lane];
        for (auto& hz : hSnap) {
            hz->update(persist);
            if (hz->rect.x > c::SCREEN_WIDTH) hz->kill();
        }
    }

    auto headSnap = headGroup_;
    for (auto& h : headSnap) h->update(persist);

    auto sunSnap = sunGroup_;
    for (auto& s : sunSnap) s->update(persist);

    if (!dragPlant_ && mouse.hasPos && mouse.leftClick) {
        auto result = menubar_->checkCardClick(mouse.x, mouse.y);
        if (result.has_value()) {
            setupMouseImage(result->first, result->second);
        }
    } else if (dragPlant_) {
        if (mouse.rightClick) {
            removeMouseImage();
        } else if (mouse.leftClick) {
            if (menubar_->checkMenuBarClick(mouse.x, mouse.y)) {
                removeMouseImage();
            } else {
                addPlant();
            }
        } else if (!mouse.hasPos) {
            setupHintImage();
        }
    }

    if (produceSun_) {
        if ((currentTime - sunTimer_) > c::PRODUCE_SUN_INTERVAL) {
            sunTimer_ = currentTime;
            auto [mx, my] = map_.getRandomMapIndex();
            auto [x, y] = map_.getMapGridPos(mx, my);
            sunGroup_.push_back(std::make_shared<plant_comp::Sun>(x, 0, x, y, true));
        }
    }

    if (!dragPlant_ && mouse.hasPos && mouse.leftClick) {
        for (auto& p : sunGroup_) {
            auto sun = std::static_pointer_cast<plant_comp::Sun>(p);
            if (sun->checkCollision(mouse.x, mouse.y)) {
                menubar_->increaseSunValue(sun->sunValue);
            }
        }
    }

    for (auto& car : cars_) {
        car.update(persist);
    }

    menubar_->update(currentTime);

    checkBulletCollisions();
    checkZombieCollisions();
    checkPlants();
    checkCarCollisions();
    reapDead();
    checkGameState();
}

void Level::checkBulletCollisions() {
    for (int i = 0; i < mapYLen_; ++i) {
        size_t lane = static_cast<size_t>(i);
        for (auto& bullet : bulletGroups_[lane]) {
            if (bullet->alive && bullet->state == c::EntityState::FLY) {
                for (auto& zombie : zombieGroups_[lane]) {
                    if (zombie->alive && zombie->state != c::EntityState::DIE &&
                        tool::collideCircleRatio(0.7, bullet->rect, zombie->rect)) {
                        zombie->setDamage(bullet->damage, bullet->ice);
                        bullet->setExplode();
                        break;
                    }
                }
            }
        }
    }
}

void Level::checkZombieCollisions() {
    double ratio = (barType_ == c::CHOSSEBAR_BOWLING) ? 0.6 : 0.7;
    for (int i = 0; i < mapYLen_; ++i) {
        size_t lane = static_cast<size_t>(i);
        for (auto& zombie : zombieGroups_[lane]) {
            if (!zombie->alive || zombie->state != c::EntityState::WALK) continue;
            for (auto& plant : plantGroups_[lane]) {
                if (!plant->alive) continue;
                if (tool::collideCircleRatio(ratio, zombie->rect, plant->rect)) {
                    if (plant->name == c::WALLNUTBOWLING) {
                        if (plant->canHit(i)) {
                            zombie->setDamage(c::WALLNUT_BOWLING_DAMAGE, false);
                            plant->changeDirection(i);
                        }
                    } else if (plant->name == c::REDWALLNUTBOWLING) {
                        if (plant->state == c::EntityState::IDLE) {
                            plant->setAttack();
                        }
                    } else if (plant->name != c::SPIKEWEED) {
                        zombie->setAttackPlant(plant);
                    }
                    break;
                }
            }
        }

        for (auto& hypnoZombie : hypnoZombieGroups_[lane]) {
            if (!hypnoZombie->alive || hypnoZombie->health <= 0) continue;
            for (auto& zombie : zombieGroups_[lane]) {
                if (!zombie->alive || zombie->state == c::EntityState::DIE) continue;
                if (tool::collideCircleRatio(ratio, hypnoZombie->rect, zombie->rect)) {
                    if (zombie->state == c::EntityState::WALK) {
                        zombie->setAttackZombie(hypnoZombie);
                    }
                    if (hypnoZombie->state == c::EntityState::WALK) {
                        hypnoZombie->setAttackZombie(zombie);
                    }
                }
            }
        }
    }
}

void Level::checkCarCollisions() {
    for (auto& car : cars_) {
        if (car.mapY >= 0 && car.mapY < mapYLen_) {
            for (auto& zombie : zombieGroups_[static_cast<size_t>(car.mapY)]) {
                if (zombie->alive && zombie->state != c::EntityState::DIE &&
                    tool::collideCircleRatio(0.8, car.rect, zombie->rect)) {
                    car.setWalk();
                    zombie->setDie();
                }
            }
        }
    }
    cars_.erase(std::remove_if(cars_.begin(), cars_.end(), [](const plant_comp::Car& car) {
        return car.dead;
    }), cars_.end());
}

void Level::boomZombies(int x, int mapY, int yRange, int xRange) {
    for (int i = 0; i < mapYLen_; ++i) {
        if (std::abs(i - mapY) > yRange) continue;
        for (auto& zombie : zombieGroups_[static_cast<size_t>(i)]) {
            if (zombie->alive && std::abs(zombie->rect.centerX() - x) <= xRange) {
                zombie->setBoomDie();
            }
        }
    }
}

void Level::freezeZombies(const plant_comp::Plant& iceShroom) {
    if (iceShroom.trapFrames.empty()) return;
    const auto& trap = iceShroom.trapFrames[0];
    for (int i = 0; i < mapYLen_; ++i) {
        for (auto& zombie : zombieGroups_[static_cast<size_t>(i)]) {
            if (zombie->alive && zombie->rect.centerX() < c::SCREEN_WIDTH) {
                zombie->setFreeze(trap);
            }
        }
    }
}

void Level::killPlant(const std::shared_ptr<plant_comp::Plant>& plant) {
    auto [x, y] = plant->getPosition();
    auto [mapX, mapY] = map_.getMapIndex(x, y);
    if (barType_ != c::CHOSSEBAR_BOWLING) {
        map_.setMapGridType(mapX, mapY, c::MAP_EMPTY);
    }

    if (plant->name == c::CHERRYBOMB || plant->name == c::JALAPENO ||
        (plant->name == c::POTATOMINE && !plant->isInit) ||
        plant->name == c::REDWALLNUTBOWLING) {
        boomZombies(plant->rect.centerX(), mapY, plant->explodeYRange, plant->explodeXRange);
    } else if (plant->name == c::ICESHROOM && plant->state != c::EntityState::SLEEP) {
        freezeZombies(*plant);
    } else if (plant->name == c::HYPNOSHROOM && plant->state != c::EntityState::SLEEP) {
        auto z = plant->killZombie;
        if (z && z->alive) {
            z->setHypno();
            auto [zx, zy] = map_.getMapIndex(z->rect.centerX(), z->rect.bottom());
            (void)zx;
            if (zy >= 0 && zy < mapYLen_) {
                auto& zGroup = zombieGroups_[static_cast<size_t>(zy)];
                auto it = std::find(zGroup.begin(), zGroup.end(), z);
                if (it != zGroup.end()) zGroup.erase(it);
                hypnoZombieGroups_[static_cast<size_t>(zy)].push_back(z);
            }
        }
    }
    plant->kill();
}

void Level::checkPlant(const std::shared_ptr<plant_comp::Plant>& plant, int i) {
    size_t lane = static_cast<size_t>(i);
    size_t zombieLen = zombieGroups_[lane].size();

    if (plant->name == c::THREEPEASHOOTER) {
        bool hasTarget = zombieLen > 0 ||
                         ((i - 1) >= 0 && !zombieGroups_[static_cast<size_t>(i - 1)].empty()) ||
                         ((i + 1) < mapYLen_ && !zombieGroups_[static_cast<size_t>(i + 1)].empty());
        if (plant->state == c::EntityState::IDLE && hasTarget) {
            plant->setAttack();
        } else if (plant->state == c::EntityState::ATTACK && !hasTarget) {
            plant->setIdle();
        }
    } else if (plant->name == c::CHOMPER) {
        for (auto& zombie : zombieGroups_[lane]) {
            if (plant->canAttack(*zombie)) {
                plant->setAttackZombie(zombie, &zombieGroups_[lane]);
                break;
            }
        }
    } else if (plant->name == c::POTATOMINE) {
        for (auto& zombie : zombieGroups_[lane]) {
            if (plant->canAttack(*zombie)) {
                plant->setAttack();
                break;
            }
        }
    } else if (plant->name == c::SQUASH) {
        for (auto& zombie : zombieGroups_[lane]) {
            if (plant->canAttack(*zombie)) {
                plant->setAttackZombie(zombie, &zombieGroups_[lane]);
                break;
            }
        }
    } else if (plant->name == c::SPIKEWEED) {
        bool canAtk = false;
        for (auto& zombie : zombieGroups_[lane]) {
            if (plant->canAttack(*zombie)) {
                canAtk = true;
                break;
            }
        }
        if (plant->state == c::EntityState::IDLE && canAtk) {
            plant->setAttackGroup(&zombieGroups_[lane]);
        } else if (plant->state == c::EntityState::ATTACK && !canAtk) {
            plant->setIdle();
        }
    } else if (plant->name == c::SCAREDYSHROOM) {
        bool needCry = false;
        bool canAtk = false;
        for (auto& zombie : zombieGroups_[lane]) {
            if (plant->needCry(*zombie)) {
                needCry = true;
                break;
            } else if (plant->canAttack(*zombie)) {
                canAtk = true;
            }
        }
        if (needCry) {
            if (plant->state != c::EntityState::CRY) plant->setCry();
        } else if (canAtk) {
            if (plant->state != c::EntityState::ATTACK) plant->setAttack();
        } else if (plant->state != c::EntityState::IDLE) {
            plant->setIdle();
        }
    } else if (plant->name == c::WALLNUTBOWLING || plant->name == c::REDWALLNUTBOWLING) {
        // handled by collisions
    } else {
        bool canAtk = false;
        if (plant->state == c::EntityState::IDLE && zombieLen > 0) {
            for (auto& zombie : zombieGroups_[lane]) {
                if (plant->canAttack(*zombie)) {
                    canAtk = true;
                    break;
                }
            }
        }
        if (plant->state == c::EntityState::IDLE && canAtk) {
            plant->setAttack();
        } else if (plant->state == c::EntityState::ATTACK && !canAtk) {
            plant->setIdle();
        }
    }
}

void Level::checkPlants() {
    for (int i = 0; i < mapYLen_; ++i) {
        auto snap = plantGroups_[static_cast<size_t>(i)];
        for (auto& plant : snap) {
            if (!plant->alive) continue;
            if (plant->state != c::EntityState::SLEEP) {
                checkPlant(plant, i);
            }
            if (plant->health <= 0) {
                killPlant(plant);
            }
        }
    }
}

void Level::reapDead() {
    for (int i = 0; i < mapYLen_; ++i) {
        size_t lane = static_cast<size_t>(i);
        auto& pg = plantGroups_[lane];
        pg.erase(std::remove_if(pg.begin(), pg.end(), [](const auto& p) { return !p->alive; }), pg.end());

        auto& zg = zombieGroups_[lane];
        zg.erase(std::remove_if(zg.begin(), zg.end(), [](const auto& z) { return !z->alive; }), zg.end());

        auto& hg = hypnoZombieGroups_[lane];
        hg.erase(std::remove_if(hg.begin(), hg.end(), [](const auto& z) { return !z->alive; }), hg.end());

        auto& bg = bulletGroups_[lane];
        bg.erase(std::remove_if(bg.begin(), bg.end(), [](const auto& b) { return !b->alive; }), bg.end());
    }

    headGroup_.erase(std::remove_if(headGroup_.begin(), headGroup_.end(), [](const auto& h) { return !h->alive; }), headGroup_.end());
    sunGroup_.erase(std::remove_if(sunGroup_.begin(), sunGroup_.end(), [](const auto& s) { return !s->alive; }), sunGroup_.end());
}

bool Level::checkVictory() const {
    if (!zombieList_.empty()) return false;
    for (int i = 0; i < mapYLen_; ++i) {
        if (!zombieGroups_[static_cast<size_t>(i)].empty()) return false;
    }
    return true;
}

bool Level::checkLose() const {
    for (int i = 0; i < mapYLen_; ++i) {
        for (const auto& zombie : zombieGroups_[static_cast<size_t>(i)]) {
            if (zombie->rect.right() < 0) return true;
        }
    }
    return false;
}

void Level::checkGameState() {
    if (checkVictory()) {
        removeMouseImage();
        persist.levelNum += 1;
        next = c::GAME_VICTORY;
        done = true;
    } else if (checkLose()) {
        removeMouseImage();
        next = c::GAME_LOSE;
        done = true;
    }
}

void Level::update(double currentTimeMs, const tool::MouseInput& mouse) {
    currentTime = currentTimeMs;
    persist.currentTime = currentTimeMs;

    if (levelState_ == c::LevelState::CHOOSE) {
        choose(mouse);
    } else if (levelState_ == c::LevelState::PLAY) {
        play(mouse);
    }

    draw();
}

void Level::drawMouseShow() const {
    if (hintPlant_ && hasHintImage_) {
        hintImage_.draw(hintRect_.x, hintRect_.y, 128);
    }
    Vector2 mp = GetMousePosition();
    int mx = static_cast<int>(mp.x) - mouseRect_.w / 2;
    int my = static_cast<int>(mp.y) - mouseRect_.h / 2;
    mouseImage_.draw(mx, my, 255);
}

void Level::drawZombieFreezeTrap(int lane) const {
    for (const auto& zombie : zombieGroups_[static_cast<size_t>(lane)]) {
        zombie->drawFreezeTrap();
    }
}

void Level::draw() const {
    background_.draw(0, 0);
    if (levelState_ == c::LevelState::CHOOSE) {
        if (panel_) panel_->draw();
    } else if (levelState_ == c::LevelState::PLAY) {
        if (menubar_) menubar_->draw();
        for (int i = 0; i < mapYLen_; ++i) {
            size_t lane = static_cast<size_t>(i);
            for (const auto& p : plantGroups_[lane]) p->draw();
            for (const auto& z : zombieGroups_[lane]) z->draw();
            for (const auto& hz : hypnoZombieGroups_[lane]) hz->draw();
            for (const auto& b : bulletGroups_[lane]) b->draw();
            drawZombieFreezeTrap(i);
        }
        for (const auto& car : cars_) car.draw();
        for (const auto& h : headGroup_) h->draw();
        for (const auto& s : sunGroup_) s->draw();

        if (dragPlant_) {
            drawMouseShow();
        }
    }
}

} // namespace states
