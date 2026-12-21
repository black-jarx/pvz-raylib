#include "plant.hpp"
#include "mods.hpp"
#include "states.hpp"

#include <algorithm>
#include <cmath>

namespace plant_comp {

static double shootIntervalMs(double baseMs) {
    return mods::state().rapidFire ? (baseMs / 3.0) : baseMs;
}

// ==================== Car ====================
Car::Car(int x, int y, int mapY_) : mapY(mapY_) {
    image_ = tool::ResourceManager::instance().getFullSingle(c::CAR, c::BLACK_COL, 1.0);
    rect.x = x;
    rect.w = image_.w;
    rect.h = image_.h;
    rect.setBottom(y);
}

void Car::update(const tool::GameInfo& gameInfo) {
    currentTime_ = gameInfo.currentTime;
    if (state == c::EntityState::WALK) {
        rect.x += 4;
    }
    if (rect.x > c::SCREEN_WIDTH) {
        dead = true;
    }
}

void Car::setWalk() {
    if (state == c::EntityState::IDLE) {
        state = c::EntityState::WALK;
    }
}

void Car::draw() const {
    if (!dead) image_.draw(rect.x, rect.y);
}

// ==================== Bullet ====================
Bullet::Bullet(int x, int startY, int destY_, const std::string& name_, int damage_, bool ice_)
    : name(name_), destY(destY_), damage(mods::state().superPeas ? damage_ * 5 : damage_), ice(ice_) {
    yVel = (destY > startY) ? 4 : -4;
    std::string explodeName = (name == c::BULLET_MUSHROOM) ? "BulletMushRoomExplode" : "PeaNormalExplode";
    loadFrames(flyFrames_, name);
    loadFrames(explodeFrames_, explodeName);
    frames_ = &flyFrames_;
    if (!frames_->empty()) {
        image_ = (*frames_)[0];
        rect.w = image_.w;
        rect.h = image_.h;
    }
    rect.x = x;
    rect.y = startY;
}

void Bullet::loadFrames(std::vector<tool::Sprite>& out, const std::string& frameName) {
    auto& rm = tool::ResourceManager::instance();
    const auto& pr = rm.plantRects();
    int x = 0, y = 0, w = 0, h = 0;
    auto it = pr.find(frameName);
    if (it != pr.end()) {
        x = it->second.x;
        y = it->second.y;
        w = it->second.width;
        h = it->second.height;
    } else if (rm.frameCount(frameName) > 0) {
        const auto& raw = rm.getRawFrame(frameName, 0);
        w = raw.width;
        h = raw.height;
    }
    out = rm.getAllFramesCropped(frameName, x, y, w, h, c::BLACK_COL, 1.0);
}

void Bullet::update(const tool::GameInfo& gameInfo) {
    currentTime_ = gameInfo.currentTime;
    if (state == c::EntityState::FLY) {
        if (rect.y != destY) {
            rect.y += yVel;
            if (yVel * (destY - rect.y) < 0) {
                rect.y = destY;
            }
        }
        rect.x += xVel;
        if (rect.x > c::SCREEN_WIDTH) {
            kill();
        }
    } else if (state == c::EntityState::EXPLODE) {
        if ((currentTime_ - explodeTimer_) > 500.0) {
            kill();
        }
    }
}

void Bullet::setExplode() {
    state = c::EntityState::EXPLODE;
    explodeTimer_ = currentTime_;
    frames_ = &explodeFrames_;
    if (!frames_->empty()) {
        image_ = (*frames_)[static_cast<size_t>(frameIndex_ % frames_->size())];
    }
}

void Bullet::draw() const {
    if (alive) image_.draw(rect.x, rect.y);
}

// ==================== Plant ====================
Plant::Plant(int x, int y, const std::string& name_, int health_, Bullet::Group* bulletGroup, double scale)
    : name(name_), health(health_), bulletGroup_(bulletGroup) {
    (void)scale;
    rect.x = x;
    rect.y = y;
}

void Plant::initAfterConstruct(double scale) {
    loadImages(name, scale);
    if (currentFrames_ && !currentFrames_->empty()) {
        frameNum_ = static_cast<int>(currentFrames_->size());
        frameIndex_ = 0;
        currentImage_ = (*currentFrames_)[0];
        int cx = rect.x;
        int bot = rect.y;
        rect.w = currentImage_.w;
        rect.h = currentImage_.h;
        rect.setCenterX(cx);
        rect.setBottom(bot);
    }
}

void Plant::loadFrames(std::vector<tool::Sprite>& out, const std::string& frameName, double scale, Color colorkey) {
    auto& rm = tool::ResourceManager::instance();
    const auto& pr = rm.plantRects();
    int x = 0, y = 0, w = 0, h = 0;
    auto it = pr.find(frameName);
    if (it != pr.end()) {
        x = it->second.x;
        y = it->second.y;
        w = it->second.width;
        h = it->second.height;
    } else if (rm.frameCount(frameName) > 0) {
        const auto& raw = rm.getRawFrame(frameName, 0);
        w = raw.width;
        h = raw.height;
    }
    out = rm.getAllFramesCropped(frameName, x, y, w, h, colorkey, scale);
}

void Plant::loadImages(const std::string& n, double scale) {
    loadFrames(frames_, n, scale, c::BLACK_COL);
    currentFrames_ = &frames_;
}

void Plant::changeFrames(const std::vector<tool::Sprite>* newFrames) {
    if (!newFrames || newFrames->empty()) return;
    currentFrames_ = newFrames;
    frameNum_ = static_cast<int>(currentFrames_->size());
    frameIndex_ = 0;

    int bottom = rect.bottom();
    int x = rect.x;
    currentImage_ = (*currentFrames_)[0];
    rect.w = currentImage_.w;
    rect.h = currentImage_.h;
    rect.setBottom(bottom);
    rect.x = x;
}

void Plant::update(const tool::GameInfo& gameInfo) {
    currentTime_ = gameInfo.currentTime;
    handleState();
    animation();
}

void Plant::handleState() {
    switch (state) {
        case c::EntityState::IDLE:   idling();    break;
        case c::EntityState::ATTACK: attacking(); break;
        case c::EntityState::DIGEST: digest();    break;
        default: break;
    }
}

void Plant::animation() {
    if ((currentTime_ - animateTimer_) > animateInterval_) {
        ++frameIndex_;
        if (frameIndex_ >= frameNum_) {
            frameIndex_ = 0;
        }
        animateTimer_ = currentTime_;
    }
    if (currentFrames_ && !currentFrames_->empty() && frameIndex_ < static_cast<int>(currentFrames_->size())) {
        currentImage_ = (*currentFrames_)[static_cast<size_t>(frameIndex_)];
    }
    alpha_ = (currentTime_ - hitTimer_) >= 200.0 ? 255 : 192;
}

bool Plant::canAttack(const zombie_comp::Zombie& zombie) const {
    return state != c::EntityState::SLEEP &&
           zombie.state != c::EntityState::DIE &&
           rect.x <= zombie.rect.right();
}

void Plant::setAttack() {
    state = c::EntityState::ATTACK;
}

void Plant::setIdle() {
    state = c::EntityState::IDLE;
    isAttacked = false;
}

void Plant::setSleep() {
    state = c::EntityState::SLEEP;
    changeFrames(&sleepFrames_);
}

void Plant::setDamage(int dmg, const std::shared_ptr<zombie_comp::Zombie>& zombie) {
    health -= dmg;
    hitTimer_ = currentTime_;
    if (health == 0) {
        killZombie = zombie;
    }
}

void Plant::draw() const {
    if (alive) currentImage_.draw(rect.x, rect.y, alpha_);
}

// ==================== Sun ====================
Sun::Sun(int x, int y, int destX, int destY, bool isBig)
    : Plant(x, y, c::SUN, 0, nullptr, isBig ? 0.9 : 0.6),
      sunValue(isBig ? c::SUN_VALUE : 12),
      destX_(destX), destY_(destY) {
    initAfterConstruct(isBig ? 0.9 : 0.6);
}

void Sun::handleState() {
    if (rect.centerX() != destX_) {
        rect.x += (rect.centerX() < destX_) ? moveSpeed_ : -moveSpeed_;
    }
    if (rect.bottom() != destY_) {
        rect.y += (rect.bottom() < destY_) ? moveSpeed_ : -moveSpeed_;
    }
    if (rect.centerX() == destX_ && rect.bottom() == destY_) {
        if (dieTimer_ == 0.0) {
            dieTimer_ = currentTime_;
        } else if ((currentTime_ - dieTimer_) > c::SUN_LIVE_TIME) {
            state = c::EntityState::DIE;
            kill();
        }
    }
}

bool Sun::checkCollision(int mx, int my) {
    if (state == c::EntityState::DIE || !alive) return false;
    if (rect.contains(mx, my)) {
        state = c::EntityState::DIE;
        kill();
        return true;
    }
    return false;
}

// ==================== SunFlower ====================
SunFlower::SunFlower(int x, int y, Group* sunGroup)
    : Plant(x, y, c::SUNFLOWER, c::PLANT_HEALTH, nullptr), sunGroup_(sunGroup) {
    initAfterConstruct(1.0);
}

void SunFlower::idling() {
    if (sunTimer_ == 0.0) {
        sunTimer_ = currentTime_ - (c::FLOWER_SUN_INTERVAL - 6000.0);
    } else if ((currentTime_ - sunTimer_) > c::FLOWER_SUN_INTERVAL) {
        sunGroup_->push_back(std::make_shared<Sun>(rect.centerX(), rect.bottom(), rect.right(), rect.bottom() + rect.h / 2, true));
        sunTimer_ = currentTime_;
    }
}

// ==================== PeaShooter ====================
PeaShooter::PeaShooter(int x, int y, Bullet::Group* bulletGroup)
    : Plant(x, y, c::PEASHOOTER, c::PLANT_HEALTH, bulletGroup) {
    initAfterConstruct(1.0);
}

void PeaShooter::attacking() {
    if ((currentTime_ - shootTimer_) > shootIntervalMs(2000.0)) {
        bulletGroup_->push_back(std::make_shared<Bullet>(rect.right(), rect.y, rect.y, c::BULLET_PEA, c::BULLET_DAMAGE_NORMAL, false));
        shootTimer_ = currentTime_;
    }
}

// ==================== RepeaterPea ====================
RepeaterPea::RepeaterPea(int x, int y, Bullet::Group* bulletGroup)
    : Plant(x, y, c::REPEATERPEA, c::PLANT_HEALTH, bulletGroup) {
    initAfterConstruct(1.0);
}

void RepeaterPea::attacking() {
    if ((currentTime_ - shootTimer_) > shootIntervalMs(2000.0)) {
        bulletGroup_->push_back(std::make_shared<Bullet>(rect.right(), rect.y, rect.y, c::BULLET_PEA, c::BULLET_DAMAGE_NORMAL, false));
        bulletGroup_->push_back(std::make_shared<Bullet>(rect.right() + 40, rect.y, rect.y, c::BULLET_PEA, c::BULLET_DAMAGE_NORMAL, false));
        shootTimer_ = currentTime_;
    }
}

// ==================== ThreePeaShooter ====================
ThreePeaShooter::ThreePeaShooter(int x, int y, std::vector<Bullet::Group>* bulletGroups, int mapY)
    : Plant(x, y, c::THREEPEASHOOTER, c::PLANT_HEALTH, nullptr), mapY_(mapY), bulletGroups_(bulletGroups) {
    initAfterConstruct(1.0);
}

void ThreePeaShooter::attacking() {
    if ((currentTime_ - shootTimer_) > shootIntervalMs(2000.0)) {
        const int offsetY = 9;
        for (int i = 0; i < 3; ++i) {
            int tmpY = mapY_ + (i - 1);
            if (tmpY < 0 || tmpY >= c::GRID_Y_LEN) continue;
            int destY = rect.y + (i - 1) * c::GRID_Y_SIZE + offsetY;
            (*bulletGroups_)[static_cast<size_t>(tmpY)].push_back(
                std::make_shared<Bullet>(rect.right(), rect.y, destY, c::BULLET_PEA, c::BULLET_DAMAGE_NORMAL, false));
        }
        shootTimer_ = currentTime_;
    }
}

// ==================== SnowPeaShooter ====================
SnowPeaShooter::SnowPeaShooter(int x, int y, Bullet::Group* bulletGroup)
    : Plant(x, y, c::SNOWPEASHOOTER, c::PLANT_HEALTH, bulletGroup) {
    initAfterConstruct(1.0);
}

void SnowPeaShooter::attacking() {
    if ((currentTime_ - shootTimer_) > shootIntervalMs(2000.0)) {
        bulletGroup_->push_back(std::make_shared<Bullet>(rect.right(), rect.y, rect.y, c::BULLET_PEA_ICE, c::BULLET_DAMAGE_NORMAL, true));
        shootTimer_ = currentTime_;
    }
}

// ==================== WallNut ====================
WallNut::WallNut(int x, int y)
    : Plant(x, y, c::WALLNUT, c::WALLNUT_HEALTH, nullptr) {
    initAfterConstruct(1.0);
}

void WallNut::loadImages(const std::string& n, double scale) {
    loadFrames(frames_, n, scale, c::BLACK_COL);
    loadFrames(cracked1Frames_, n + "_cracked1", 1.0, c::BLACK_COL);
    loadFrames(cracked2Frames_, n + "_cracked2", 1.0, c::BLACK_COL);
    currentFrames_ = &frames_;
}

void WallNut::idling() {
    if (!cracked1_ && health <= c::WALLNUT_CRACKED1_HEALTH) {
        changeFrames(&cracked1Frames_);
        cracked1_ = true;
    } else if (!cracked2_ && health <= c::WALLNUT_CRACKED2_HEALTH) {
        changeFrames(&cracked2Frames_);
        cracked2_ = true;
    }
}

// ==================== CherryBomb ====================
CherryBomb::CherryBomb(int x, int y)
    : Plant(x, y, c::CHERRYBOMB, c::WALLNUT_HEALTH, nullptr) {
    state = c::EntityState::ATTACK;
    explodeYRange = 1;
    explodeXRange = c::GRID_X_SIZE;
    initAfterConstruct(1.0);
}

void CherryBomb::setBoom() {
    tool::Sprite boom = tool::ResourceManager::instance().getFullSingle(c::CHERRY_BOOM_IMAGE, c::BLACK_COL, 1.0);
    int cx = rect.centerX();
    int cy = rect.centerY();
    currentImage_ = boom;
    rect.w = boom.w;
    rect.h = boom.h;
    rect.setCenter(cx, cy);
    startBoom_ = true;
}

void CherryBomb::animation() {
    if (startBoom_) {
        if (bombTimer_ == 0.0) {
            bombTimer_ = currentTime_;
        } else if ((currentTime_ - bombTimer_) > 500.0) {
            health = 0;
        }
    } else {
        if ((currentTime_ - animateTimer_) > 100.0) {
            ++frameIndex_;
            if (frameIndex_ >= frameNum_) {
                setBoom();
                return;
            }
            animateTimer_ = currentTime_;
        }
        if (currentFrames_ && !currentFrames_->empty()) {
            currentImage_ = (*currentFrames_)[static_cast<size_t>(frameIndex_)];
        }
    }
}

// ==================== Chomper ====================
Chomper::Chomper(int x, int y)
    : Plant(x, y, c::CHOMPER, c::PLANT_HEALTH, nullptr) {
    animateInterval_ = 250.0;
    initAfterConstruct(1.0);
}

void Chomper::loadImages(const std::string& n, double scale) {
    (void)scale;
    loadFrames(idleFrames_, n, 1.0, c::BLACK_COL);
    loadFrames(attackFrames_, n + "Attack", 1.0, c::BLACK_COL);
    loadFrames(digestFrames_, n + "Digest", 1.0, c::BLACK_COL);
    currentFrames_ = &idleFrames_;
}

bool Chomper::canAttack(const zombie_comp::Zombie& zombie) const {
    return state == c::EntityState::IDLE &&
           zombie.state != c::EntityState::DIGEST &&
           rect.x <= zombie.rect.right() &&
           (rect.right() + c::GRID_X_SIZE / 3) >= zombie.rect.x;
}

void Chomper::setIdle() {
    state = c::EntityState::IDLE;
    changeFrames(&idleFrames_);
}

void Chomper::setAttackZombie(const std::shared_ptr<zombie_comp::Zombie>& zombie, zombie_comp::Zombie::Group* zGroup) {
    attackZombie_ = zombie;
    zombieGroup_ = zGroup;
    state = c::EntityState::ATTACK;
    changeFrames(&attackFrames_);
}

void Chomper::setDigest() {
    state = c::EntityState::DIGEST;
    changeFrames(&digestFrames_);
}

void Chomper::attacking() {
    if (frameIndex_ == (frameNum_ - 3) && zombieGroup_ && attackZombie_) {
        auto it = std::find(zombieGroup_->begin(), zombieGroup_->end(), attackZombie_);
        if (it != zombieGroup_->end()) zombieGroup_->erase(it);
    }
    if ((frameIndex_ + 1) == frameNum_) {
        setDigest();
    }
}

void Chomper::digest() {
    if (digestTimer_ == 0.0) {
        digestTimer_ = currentTime_;
    } else if ((currentTime_ - digestTimer_) > digestInterval_) {
        digestTimer_ = 0.0;
        if (attackZombie_) {
            attackZombie_->kill();
            attackZombie_.reset();
        }
        setIdle();
    }
}

// ==================== PuffShroom ====================
PuffShroom::PuffShroom(int x, int y, Bullet::Group* bulletGroup)
    : Plant(x, y, c::PUFFSHROOM, c::PLANT_HEALTH, bulletGroup) {
    canSleep = true;
    initAfterConstruct(1.0);
}

void PuffShroom::loadImages(const std::string& n, double scale) {
    (void)scale;
    loadFrames(idleFrames_, n, 1.0, c::BLACK_COL);
    loadFrames(sleepFrames_, n + "Sleep", 1.0, c::BLACK_COL);
    currentFrames_ = &idleFrames_;
}

void PuffShroom::attacking() {
    if ((currentTime_ - shootTimer_) > shootIntervalMs(3000.0)) {
        bulletGroup_->push_back(std::make_shared<Bullet>(rect.right(), rect.y + 10, rect.y + 10, c::BULLET_MUSHROOM, c::BULLET_DAMAGE_NORMAL, true));
        shootTimer_ = currentTime_;
    }
}

bool PuffShroom::canAttack(const zombie_comp::Zombie& zombie) const {
    return rect.x <= zombie.rect.right() && (rect.right() + c::GRID_X_SIZE * 4) >= zombie.rect.x;
}

// ==================== PotatoMine ====================
PotatoMine::PotatoMine(int x, int y)
    : Plant(x, y, c::POTATOMINE, c::PLANT_HEALTH, nullptr) {
    animateInterval_ = 300.0;
    isInit = true;
    explodeYRange = 0;
    explodeXRange = (c::GRID_X_SIZE / 3) * 2;
    initAfterConstruct(1.0);
}

void PotatoMine::loadImages(const std::string& n, double scale) {
    (void)scale;
    loadFrames(initFrames_, n + "Init", 1.0, c::WHITE_COL);
    loadFrames(idleFrames_, n, 1.0, c::WHITE_COL);
    loadFrames(explodeFrames_, n + "Explode", 1.0, c::WHITE_COL);
    currentFrames_ = &initFrames_;
}

void PotatoMine::idling() {
    if (isInit) {
        if (initTimer_ == 0.0) {
            initTimer_ = currentTime_;
        } else if ((currentTime_ - initTimer_) > 15000.0) {
            changeFrames(&idleFrames_);
            isInit = false;
        }
    }
}

bool PotatoMine::canAttack(const zombie_comp::Zombie& zombie) const {
    return !isInit && zombie.rect.right() >= rect.x && (zombie.rect.x - rect.x) <= explodeXRange;
}

void PotatoMine::attacking() {
    if (bombTimer_ == 0.0) {
        bombTimer_ = currentTime_;
        changeFrames(&explodeFrames_);
    } else if ((currentTime_ - bombTimer_) > 500.0) {
        health = 0;
    }
}

// ==================== Squash ====================
Squash::Squash(int x, int y)
    : Plant(x, y, c::SQUASH, c::PLANT_HEALTH, nullptr), origPos_{ x, y } {
    initAfterConstruct(1.0);
}

void Squash::loadImages(const std::string& n, double scale) {
    (void)scale;
    loadFrames(idleFrames_, n, 1.0, c::WHITE_COL);
    loadFrames(aimFrames_, n + "Aim", 1.0, c::WHITE_COL);
    loadFrames(attackFrames_, n + "Attack", 1.0, c::WHITE_COL);
    currentFrames_ = &idleFrames_;
}

bool Squash::canAttack(const zombie_comp::Zombie& zombie) const {
    return state == c::EntityState::IDLE &&
           rect.x <= zombie.rect.right() &&
           (rect.right() + c::GRID_X_SIZE) >= zombie.rect.x;
}

void Squash::setAttackZombie(const std::shared_ptr<zombie_comp::Zombie>& zombie, zombie_comp::Zombie::Group* zGroup) {
    attackZombie_ = zombie;
    zombieGroup_ = zGroup;
    state = c::EntityState::ATTACK;
}

void Squash::attacking() {
    if (squashing_) {
        if (frameIndex_ == 2 && zombieGroup_ && attackZombie_) {
            auto it = std::find(zombieGroup_->begin(), zombieGroup_->end(), attackZombie_);
            if (it != zombieGroup_->end()) zombieGroup_->erase(it);
        }
        if ((frameIndex_ + 1) == frameNum_) {
            if (attackZombie_) attackZombie_->kill();
            health = 0;
        }
    } else if (aimTimer_ == 0.0) {
        aimTimer_ = currentTime_;
        changeFrames(&aimFrames_);
    } else if ((currentTime_ - aimTimer_) > 1000.0) {
        changeFrames(&attackFrames_);
        if (attackZombie_) rect.setCenterX(attackZombie_->rect.centerX());
        squashing_ = true;
        animateInterval_ = 300.0;
    }
}

// ==================== Spikeweed ====================
Spikeweed::Spikeweed(int x, int y)
    : Plant(x, y, c::SPIKEWEED, c::PLANT_HEALTH, nullptr) {
    animateInterval_ = 200.0;
    initAfterConstruct(1.0);
}

void Spikeweed::loadImages(const std::string& n, double scale) {
    (void)scale;
    loadFrames(frames_, n, 0.9, c::WHITE_COL);
    currentFrames_ = &frames_;
}

void Spikeweed::setIdle() {
    animateInterval_ = 200.0;
    state = c::EntityState::IDLE;
}

bool Spikeweed::canAttack(const zombie_comp::Zombie& zombie) const {
    return rect.x <= zombie.rect.right() && rect.right() >= zombie.rect.x;
}

void Spikeweed::setAttackGroup(zombie_comp::Zombie::Group* zGroup) {
    zombieGroup_ = zGroup;
    animateInterval_ = 50.0;
    state = c::EntityState::ATTACK;
}

void Spikeweed::attacking() {
    if ((currentTime_ - attackTimer_) > 2000.0 && zombieGroup_) {
        attackTimer_ = currentTime_;
        for (auto& zombie : *zombieGroup_) {
            if (canAttack(*zombie)) {
                zombie->setDamage(1, false);
            }
        }
    }
}

// ==================== Jalapeno ====================
Jalapeno::Jalapeno(int x, int y)
    : Plant(x, y, c::JALAPENO, c::PLANT_HEALTH, nullptr), origPos_{ x, y } {
    state = c::EntityState::ATTACK;
    explodeYRange = 0;
    explodeXRange = 377;
    initAfterConstruct(1.0);
}

void Jalapeno::loadImages(const std::string& n, double scale) {
    (void)scale;
    loadFrames(explodeFrames_, n + "Explode", 1.0, c::WHITE_COL);
    loadFrames(frames_, n, 1.0, c::WHITE_COL);
    currentFrames_ = &frames_;
}

void Jalapeno::setExplode() {
    changeFrames(&explodeFrames_);
    animateTimer_ = currentTime_;
    rect.x = c::MAP_OFFSET_X;
    startExplode_ = true;
}

void Jalapeno::animation() {
    if (startExplode_) {
        if ((currentTime_ - animateTimer_) > 100.0) {
            ++frameIndex_;
            if (frameIndex_ >= frameNum_) {
                health = 0;
                return;
            }
            animateTimer_ = currentTime_;
        }
    } else {
        if ((currentTime_ - animateTimer_) > 100.0) {
            ++frameIndex_;
            if (frameIndex_ >= frameNum_) {
                setExplode();
                return;
            }
            animateTimer_ = currentTime_;
        }
    }
    if (currentFrames_ && !currentFrames_->empty()) {
        currentImage_ = (*currentFrames_)[static_cast<size_t>(frameIndex_)];
    }
}

// ==================== ScaredyShroom ====================
ScaredyShroom::ScaredyShroom(int x, int y, Bullet::Group* bulletGroup)
    : Plant(x, y, c::SCAREDYSHROOM, c::PLANT_HEALTH, bulletGroup) {
    canSleep = true;
    initAfterConstruct(1.0);
}

void ScaredyShroom::loadImages(const std::string& n, double scale) {
    (void)scale;
    loadFrames(idleFrames_, n, 1.0, c::WHITE_COL);
    loadFrames(cryFrames_, n + "Cry", 1.0, c::WHITE_COL);
    loadFrames(sleepFrames_, n + "Sleep", 1.0, c::WHITE_COL);
    currentFrames_ = &idleFrames_;
}

bool ScaredyShroom::needCry(const zombie_comp::Zombie& zombie) const {
    return zombie.state != c::EntityState::DIE &&
           rect.x <= zombie.rect.right() &&
           (rect.x + cryXRange_) > zombie.rect.x;
}

void ScaredyShroom::setCry() {
    state = c::EntityState::CRY;
    changeFrames(&cryFrames_);
}

void ScaredyShroom::setAttack() {
    state = c::EntityState::ATTACK;
    changeFrames(&idleFrames_);
}

void ScaredyShroom::setIdle() {
    state = c::EntityState::IDLE;
    changeFrames(&idleFrames_);
}

void ScaredyShroom::attacking() {
    if ((currentTime_ - shootTimer_) > shootIntervalMs(2000.0)) {
        bulletGroup_->push_back(std::make_shared<Bullet>(rect.right(), rect.y + 40, rect.y + 40, c::BULLET_MUSHROOM, c::BULLET_DAMAGE_NORMAL, true));
        shootTimer_ = currentTime_;
    }
}

// ==================== SunShroom ====================
SunShroom::SunShroom(int x, int y, Group* sunGroup)
    : Plant(x, y, c::SUNSHROOM, c::PLANT_HEALTH, nullptr), sunGroup_(sunGroup) {
    canSleep = true;
    animateInterval_ = 200.0;
    initAfterConstruct(1.0);
}

void SunShroom::loadImages(const std::string& n, double scale) {
    (void)scale;
    loadFrames(idleFrames_, n, 1.0, c::WHITE_COL);
    loadFrames(bigFrames_, n + "Big", 1.0, c::WHITE_COL);
    loadFrames(sleepFrames_, n + "Sleep", 1.0, c::WHITE_COL);
    currentFrames_ = &idleFrames_;
}

void SunShroom::idling() {
    if (!isBig_) {
        if (changeTimer_ == 0.0) {
            changeTimer_ = currentTime_;
        } else if ((currentTime_ - changeTimer_) > 25000.0) {
            changeFrames(&bigFrames_);
            isBig_ = true;
        }
    }
    if (sunTimer_ == 0.0) {
        sunTimer_ = currentTime_ - (c::FLOWER_SUN_INTERVAL - 6000.0);
    } else if ((currentTime_ - sunTimer_) > c::FLOWER_SUN_INTERVAL) {
        sunGroup_->push_back(std::make_shared<Sun>(rect.centerX(), rect.bottom(), rect.right(), rect.bottom() + rect.h / 2, isBig_));
        sunTimer_ = currentTime_;
    }
}

// ==================== IceShroom ====================
IceShroom::IceShroom(int x, int y)
    : Plant(x, y, c::ICESHROOM, c::PLANT_HEALTH, nullptr), origPos_{ x, y } {
    canSleep = true;
    initAfterConstruct(1.0);
}

void IceShroom::loadImages(const std::string& n, double scale) {
    (void)scale;
    loadFrames(idleFrames_, n, 1.0, c::WHITE_COL);
    loadFrames(snowFrames_, n + "Snow", 1.5, c::WHITE_COL);
    loadFrames(sleepFrames_, n + "Sleep", 1.0, c::WHITE_COL);
    loadFrames(trapFrames, n + "Trap", 1.0, c::WHITE_COL);
    currentFrames_ = &idleFrames_;
}

void IceShroom::setFreeze() {
    changeFrames(&snowFrames_);
    animateTimer_ = currentTime_;
    rect.x = c::MAP_OFFSET_X;
    rect.y = c::MAP_OFFSET_Y;
    startFreeze_ = true;
}

void IceShroom::animation() {
    if (startFreeze_) {
        if ((currentTime_ - animateTimer_) > 500.0) {
            ++frameIndex_;
            if (frameIndex_ >= frameNum_) {
                health = 0;
                return;
            }
            animateTimer_ = currentTime_;
        }
    } else {
        if ((currentTime_ - animateTimer_) > 100.0) {
            ++frameIndex_;
            if (frameIndex_ >= frameNum_) {
                if (state == c::EntityState::SLEEP) {
                    frameIndex_ = 0;
                } else {
                    setFreeze();
                    return;
                }
            }
            animateTimer_ = currentTime_;
        }
    }
    if (currentFrames_ && !currentFrames_->empty()) {
        currentImage_ = (*currentFrames_)[static_cast<size_t>(frameIndex_)];
    }
}

// ==================== HypnoShroom ====================
HypnoShroom::HypnoShroom(int x, int y)
    : Plant(x, y, c::HYPNOSHROOM, 1, nullptr) {
    canSleep = true;
    animateInterval_ = 200.0;
    initAfterConstruct(1.0);
}

void HypnoShroom::loadImages(const std::string& n, double scale) {
    (void)scale;
    loadFrames(idleFrames_, n, 1.0, c::WHITE_COL);
    loadFrames(sleepFrames_, n + "Sleep", 1.0, c::WHITE_COL);
    currentFrames_ = &idleFrames_;
}

// ==================== WallNutBowling ====================
WallNutBowling::WallNutBowling(int x, int y, int mapY, states::Level* level)
    : Plant(x, y, c::WALLNUTBOWLING, 1, nullptr), mapY_(mapY), level_(level) {
    animateInterval_ = 200.0;
    velX_ = GetRandomValue(12, 15);
    initAfterConstruct(1.0);
    initRect_ = rect;
}

void WallNutBowling::loadImages(const std::string& n, double scale) {
    (void)scale;
    loadFrames(frames_, n, 1.0, c::WHITE_COL);
    currentFrames_ = &frames_;
}

void WallNutBowling::idling() {
    if (moveTimer_ == 0.0) {
        moveTimer_ = currentTime_;
    } else if ((currentTime_ - moveTimer_) >= moveInterval_) {
        rotateDegree_ -= 30.0f;
        if (rotateDegree_ < 0.0f) rotateDegree_ += 360.0f;
        initRect_.x += velX_;
        initRect_.y += velY_;
        handleMapYPosition();
        if (shouldChangeDirection()) {
            changeDirection(-1);
        }
        if (initRect_.x > c::SCREEN_WIDTH) {
            health = 0;
        }
        moveTimer_ += moveInterval_;
    }
}

bool WallNutBowling::canHit(int mapY) const {
    return disableHitY_ != mapY;
}

void WallNutBowling::handleMapYPosition() {
    auto [mx1, my1] = level_->map().getMapIndex(initRect_.x, initRect_.centerY());
    auto [mx2, my2] = level_->map().getMapIndex(initRect_.x, initRect_.bottom());
    (void)mx1; (void)mx2;
    if (mapY_ != my1 && my1 == my2 && my1 >= 0 && my1 < c::GRID_Y_LEN) {
        level_->movePlantToLane(shared_from_this(), mapY_, my1);
        mapY_ = my1;
    }
}

bool WallNutBowling::shouldChangeDirection() const {
    return initRect_.centerY() <= c::MAP_OFFSET_Y || (initRect_.bottom() + 20) >= c::SCREEN_HEIGHT;
}

void WallNutBowling::changeDirection(int mapY) {
    if (velY_ == 0) {
        int direc = 1;
        if (mapY_ == 0) direc = 1;
        else if (mapY_ == c::GRID_Y_LEN - 1) direc = -1;
        else direc = (GetRandomValue(0, 1) == 0) ? 1 : -1;
        velY_ = velX_ * direc;
    } else {
        velY_ = -velY_;
    }
    disableHitY_ = mapY;
}

void WallNutBowling::animation() {
    if ((currentTime_ - animateTimer_) > animateInterval_) {
        ++frameIndex_;
        if (frameIndex_ >= frameNum_) frameIndex_ = 0;
        animateTimer_ = currentTime_;
    }
    if (currentFrames_ && !currentFrames_->empty()) {
        currentImage_ = (*currentFrames_)[static_cast<size_t>(frameIndex_)];
    }
    rect.w = currentImage_.w;
    rect.h = currentImage_.h;
    rect.setCenter(initRect_.centerX(), initRect_.centerY());
}

void WallNutBowling::draw() const {
    if (alive) {
        currentImage_.drawRotatedCCW(initRect_.centerX(), initRect_.centerY(), rotateDegree_, 255);
    }
}

// ==================== RedWallNutBowling ====================
RedWallNutBowling::RedWallNutBowling(int x, int y)
    : Plant(x, y, c::REDWALLNUTBOWLING, 1, nullptr), origY_(y) {
    explodeYRange = 1;
    explodeXRange = c::GRID_X_SIZE;
    animateInterval_ = 200.0;
    velX_ = GetRandomValue(12, 15);
    initAfterConstruct(1.0);
    initRect_ = rect;
}

void RedWallNutBowling::loadImages(const std::string& n, double scale) {
    (void)scale;
    loadFrames(idleFrames_, n, 1.0, c::WHITE_COL);
    loadFrames(explodeFrames_, n + "Explode", 1.0, c::WHITE_COL);
    currentFrames_ = &idleFrames_;
}

void RedWallNutBowling::idling() {
    if (moveTimer_ == 0.0) {
        moveTimer_ = currentTime_;
    } else if ((currentTime_ - moveTimer_) >= moveInterval_) {
        rotateDegree_ -= 30.0f;
        if (rotateDegree_ < 0.0f) rotateDegree_ += 360.0f;
        initRect_.x += velX_;
        if (initRect_.x > c::SCREEN_WIDTH) {
            health = 0;
        }
        moveTimer_ += moveInterval_;
    }
}

void RedWallNutBowling::attacking() {
    if (explodeTimer_ == 0.0) {
        explodeTimer_ = currentTime_;
        changeFrames(&explodeFrames_);
    } else if ((currentTime_ - explodeTimer_) > 500.0) {
        health = 0;
    }
}

void RedWallNutBowling::animation() {
    if ((currentTime_ - animateTimer_) > animateInterval_) {
        ++frameIndex_;
        if (frameIndex_ >= frameNum_) frameIndex_ = 0;
        animateTimer_ = currentTime_;
    }
    if (currentFrames_ && !currentFrames_->empty()) {
        currentImage_ = (*currentFrames_)[static_cast<size_t>(frameIndex_)];
    }
    rect.w = currentImage_.w;
    rect.h = currentImage_.h;
    rect.setCenter(initRect_.centerX(), initRect_.centerY());
}

void RedWallNutBowling::draw() const {
    if (!alive) return;
    if (state == c::EntityState::IDLE) {
        currentImage_.drawRotatedCCW(initRect_.centerX(), initRect_.centerY(), rotateDegree_, 255);
    } else {
        currentImage_.draw(rect.x, rect.y, 255);
    }
}

// ==================== LaserMine ====================
LaserMine::LaserMine(int x, int y, zombie_comp::Zombie::Group* laneZombies)
    : Plant(x, y, c::LASERMINE, c::PLANT_HEALTH, nullptr), laneZombies_(laneZombies) {
    explodeYRange = 1;
    explodeXRange = static_cast<int>(c::GRID_X_SIZE * 1.5);
    rect.w = 60;
    rect.h = 66;
    rect.setCenterX(x);
    rect.setBottom(y);
}

void LaserMine::loadImages(const std::string& n, double scale) {
    (void)n;
    (void)scale;
}

bool LaserMine::canAttack(const zombie_comp::Zombie& zombie) const {
    return zombie.alive && zombie.state != c::EntityState::DIE && rect.x <= zombie.rect.right();
}

void LaserMine::setAttack() {
    state = c::EntityState::ATTACK;
}

void LaserMine::setIdle() {
    state = c::EntityState::IDLE;
}

void LaserMine::fireLaser() {
    beamVisibleUntil_ = currentTime_ + 260.0;
    if (!laneZombies_) return;
    int dmg = mods::state().superPeas ? (c::LASER_DAMAGE * 5) : c::LASER_DAMAGE;
    for (auto& z : *laneZombies_) {
        if (z->alive && z->state != c::EntityState::DIE && rect.centerX() <= z->rect.right()) {
            z->setDamage(dmg, false);
        }
    }
}

void LaserMine::update(const tool::GameInfo& gameInfo) {
    currentTime_ = gameInfo.currentTime;
    pulsePhase_ = currentTime_ * 0.008;

    if (!exploding_ && laneZombies_) {
        for (const auto& z : *laneZombies_) {
            if (z->alive && z->state != c::EntityState::DIE) {
                int dist = std::abs(z->rect.centerX() - rect.centerX());
                if (dist <= static_cast<int>(c::GRID_X_SIZE * 0.75)) {
                    exploding_ = true;
                    explodeArmTimer_ = currentTime_;
                    break;
                }
            }
        }
    }

    if (exploding_) {
        if ((currentTime_ - explodeArmTimer_) > 220.0) {
            health = 0;
        }
        return;
    }

    if (state == c::EntityState::ATTACK) {
        if ((currentTime_ - laserTimer_) > shootIntervalMs(c::LASER_INTERVAL)) {
            fireLaser();
            laserTimer_ = currentTime_;
        }
    }
}

void LaserMine::drawPreview(int cx, int cy, unsigned char alpha) {
    // Steel tripod base
    DrawRectangle(cx - 22, cy + 16, 44, 14, Color{ 70, 82, 102, alpha });
    DrawRectangle(cx - 18, cy + 10, 36, 8, Color{ 105, 120, 145, alpha });
    // Glowing crystal turret
    DrawRectangle(cx - 16, cy - 16, 32, 28, Color{ 0, 225, 215, alpha });
    DrawRectangle(cx - 10, cy - 10, 20, 16, Color{ 255, 55, 85, alpha });
    // Lens barrel
    DrawRectangle(cx + 12, cy - 6, 16, 12, Color{ 50, 62, 82, alpha });
    DrawRectangle(cx + 24, cy - 4, 5, 8, Color{ 255, 255, 255, alpha });
}

void LaserMine::draw() const {
    if (!alive) return;
    int cx = rect.centerX();
    int cy = rect.centerY();

    // Draw laser beam when recently fired
    if (currentTime_ < beamVisibleUntil_ && !exploding_) {
        float ratio = static_cast<float>((beamVisibleUntil_ - currentTime_) / 260.0);
        if (ratio < 0.0f) ratio = 0.0f;
        if (ratio > 1.0f) ratio = 1.0f;
        int beamX = cx + 26;
        int beamY = cy - 4;
        int beamW = c::SCREEN_WIDTH - beamX;
        unsigned char outerA = static_cast<unsigned char>(180.0f * ratio);
        unsigned char midA = static_cast<unsigned char>(240.0f * ratio);
        DrawRectangle(beamX, beamY - 6, beamW, 18, Color{ 255, 40, 80, outerA });
        DrawRectangle(beamX, beamY - 2, beamW, 10, Color{ 255, 140, 200, midA });
        DrawRectangle(beamX, beamY + 1, beamW, 4, Color{ 255, 255, 255, midA });
    }

    // Draw warning/explosion rings if zombie is very close
    if (exploding_) {
        float p = static_cast<float>((currentTime_ - explodeArmTimer_) / 220.0);
        if (p < 0.0f) p = 0.0f;
        if (p > 1.0f) p = 1.0f;
        int rOuter = static_cast<int>(28 + p * 95);
        int rInner = static_cast<int>(16 + p * 60);
        DrawRectangle(cx - rOuter, cy - rOuter / 2, rOuter * 2, rOuter, Color{ 255, 90, 20, static_cast<unsigned char>(180 * (1.0f - p * 0.3f)) });
        DrawRectangle(cx - rInner, cy - rInner / 2, rInner * 2, rInner, Color{ 255, 240, 120, static_cast<unsigned char>(230 * (1.0f - p * 0.4f)) });
    }

    // Steel base & glowing emitter body
    unsigned char a = (currentTime_ - hitTimer_) >= 200.0 ? 255 : 192;
    DrawRectangle(cx - 22, rect.bottom() - 14, 44, 14, Color{ 70, 82, 102, a });
    DrawRectangle(cx - 18, rect.bottom() - 20, 36, 8, Color{ 105, 120, 145, a });

    Color outerGlow = exploding_ ? Color{ 255, 45, 45, a } : Color{ 0, 225, 215, a };
    DrawRectangle(cx - 16, cy - 16, 32, 28, outerGlow);

    unsigned char pulse = static_cast<unsigned char>(160 + 90 * (0.5 + 0.5 * std::sin(pulsePhase_)));
    Color coreCol = exploding_ ? Color{ 255, 255, 160, a } : Color{ 255, 55, 85, pulse };
    DrawRectangle(cx - 10, cy - 10, 20, 16, coreCol);

    // Barrel on right side
    DrawRectangle(cx + 12, cy - 6, 16, 12, Color{ 50, 62, 82, a });
    DrawRectangle(cx + 24, cy - 4, 5, 8, Color{ 255, 255, 255, a });

    // Small proximity fuse light on top
    Color fuse = exploding_ ? Color{ 255, 255, 0, a } : Color{ 255, 60, 60, pulse };
    DrawRectangle(cx - 3, cy - 22, 6, 6, fuse);
}

} // namespace plant_comp
