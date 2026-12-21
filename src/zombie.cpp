#include "zombie.hpp"
#include "plant.hpp"

namespace zombie_comp {

Zombie::Zombie(int x, int y, const std::string& name_, int health_, Group* headGroup, int damage_)
    : name(name_), health(health_), damage(damage_), headGroup_(headGroup) {
    rect.x = x;
    rect.y = y;
}

void Zombie::initAfterConstruct() {
    loadImages();
    if (frames_ && !frames_->empty()) {
        frameNum_ = static_cast<int>(frames_->size());
        frameIndex_ = 0;
        currentImage_ = (*frames_)[0];
        int cx = rect.x;
        int bot = rect.y;
        rect.w = currentImage_.w;
        rect.h = currentImage_.h;
        rect.setCenterX(cx);
        rect.setBottom(bot);
    }
}

void Zombie::loadFrames(std::vector<tool::Sprite>& out, const std::string& frameName, int imageX, Color colorkey) {
    auto& rm = tool::ResourceManager::instance();
    int count = rm.frameCount(frameName);
    out.clear();
    out.reserve(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) {
        const auto& raw = rm.getRawFrame(frameName, i);
        int width = raw.width - imageX;
        int height = raw.height;
        out.push_back(rm.getSprite(frameName, i, imageX, 0, width, height, colorkey, 1.0, false));
    }
}

void Zombie::update(const tool::GameInfo& gameInfo) {
    currentTime_ = gameInfo.currentTime;
    handleState();
    updateIceSlow();
    animation();
}

void Zombie::handleState() {
    switch (state) {
        case c::EntityState::WALK:   walking();   break;
        case c::EntityState::ATTACK: attacking(); break;
        case c::EntityState::DIE:    dying();     break;
        case c::EntityState::FREEZE: freezing();  break;
        default: break;
    }
}

void Zombie::walking() {
    if (health <= 0) {
        setDie();
    } else if (health <= c::LOSTHEAD_HEALTH && !losHead) {
        changeFrames(&lostheadWalkFrames_);
        setLostHead();
    } else if (health <= c::NORMAL_HEALTH && helmet) {
        changeFrames(&walkFrames_);
        helmet = false;
        if (name == c::NEWSPAPER_ZOMBIE) {
            speed = 2;
        }
    }

    if ((currentTime_ - walkTimer_) > (c::ZOMBIE_WALK_INTERVAL * getTimeRatio())) {
        walkTimer_ = currentTime_;
        if (isHypno) {
            rect.x += speed;
        } else {
            rect.x -= speed;
        }
    }
}

void Zombie::attacking() {
    if (health <= 0) {
        setDie();
    } else if (health <= c::LOSTHEAD_HEALTH && !losHead) {
        changeFrames(&lostheadAttackFrames_);
        setLostHead();
    } else if (health <= c::NORMAL_HEALTH && helmet) {
        changeFrames(&attackFrames_);
        helmet = false;
    }

    bool preyAlive = preyIsPlant_ ? (preyPlant_ && preyPlant_->health > 0)
                                  : (preyZombie_ && preyZombie_->health > 0);
    if ((currentTime_ - attackTimer_) > (c::ATTACK_INTERVAL * getTimeRatio())) {
        if (preyAlive) {
            if (preyIsPlant_) {
                preyPlant_->setDamage(damage, shared_from_this());
            } else {
                preyZombie_->setDamage(damage, false);
            }
        }
        attackTimer_ = currentTime_;
    }

    preyAlive = preyIsPlant_ ? (preyPlant_ && preyPlant_->health > 0)
                             : (preyZombie_ && preyZombie_->health > 0);
    if (!preyAlive) {
        preyPlant_.reset();
        preyZombie_.reset();
        setWalk();
    }
}

void Zombie::dying() {}

void Zombie::freezing() {
    if (health <= 0) {
        setDie();
    } else if (health <= c::LOSTHEAD_HEALTH && !losHead) {
        if (oldState == c::EntityState::WALK) {
            changeFrames(&lostheadWalkFrames_);
        } else {
            changeFrames(&lostheadAttackFrames_);
        }
        setLostHead();
    }
    if ((currentTime_ - freezeTimer_) > c::FREEZE_TIME) {
        setWalk();
    }
}

void Zombie::setLostHead() {
    losHead = true;
    if (headGroup_ != nullptr) {
        auto head = std::make_shared<ZombieHead>(rect.centerX(), rect.bottom());
        head->initAfterConstruct();
        headGroup_->push_back(head);
    }
}

void Zombie::changeFrames(const std::vector<tool::Sprite>* newFrames) {
    if (!newFrames || newFrames->empty()) return;
    frames_ = newFrames;
    frameNum_ = static_cast<int>(frames_->size());
    frameIndex_ = 0;

    int bottom = rect.bottom();
    int cx = rect.centerX();
    currentImage_ = (*frames_)[0];
    rect.w = currentImage_.w;
    rect.h = currentImage_.h;
    rect.setBottom(bottom);
    rect.setCenterX(cx);
}

void Zombie::animation() {
    if (state == c::EntityState::FREEZE) {
        alpha_ = 192;
        return;
    }

    if ((currentTime_ - animateTimer_) > (animateInterval_ * getTimeRatio())) {
        ++frameIndex_;
        if (frameIndex_ >= frameNum_) {
            if (state == c::EntityState::DIE) {
                kill();
                return;
            }
            frameIndex_ = 0;
        }
        animateTimer_ = currentTime_;
    }

    if (frames_ && !frames_->empty() && frameIndex_ < static_cast<int>(frames_->size())) {
        currentImage_ = (*frames_)[static_cast<size_t>(frameIndex_)];
    }
    alpha_ = (currentTime_ - hitTimer_) >= 200.0 ? 255 : 192;
}

void Zombie::setIceSlow() {
    iceSlowTimer_ = currentTime_;
    iceSlowRatio = 2.0;
}

void Zombie::updateIceSlow() {
    if (iceSlowRatio > 1.0) {
        if ((currentTime_ - iceSlowTimer_) > c::ICE_SLOW_TIME) {
            iceSlowRatio = 1.0;
        }
    }
}

void Zombie::setDamage(int dmg, bool ice) {
    health -= dmg;
    hitTimer_ = currentTime_;
    if (ice) {
        setIceSlow();
    }
}

void Zombie::setWalk() {
    state = c::EntityState::WALK;
    animateInterval_ = 150.0;
    if (helmet) {
        changeFrames(&helmetWalkFrames_);
    } else if (losHead) {
        changeFrames(&lostheadWalkFrames_);
    } else {
        changeFrames(&walkFrames_);
    }
}

void Zombie::setAttackPlant(const std::shared_ptr<plant_comp::Plant>& prey) {
    preyPlant_ = prey;
    preyZombie_.reset();
    preyIsPlant_ = true;
    state = c::EntityState::ATTACK;
    attackTimer_ = currentTime_;
    animateInterval_ = 100.0;
    if (helmet) {
        changeFrames(&helmetAttackFrames_);
    } else if (losHead) {
        changeFrames(&lostheadAttackFrames_);
    } else {
        changeFrames(&attackFrames_);
    }
}

void Zombie::setAttackZombie(const std::shared_ptr<Zombie>& prey) {
    preyZombie_ = prey;
    preyPlant_.reset();
    preyIsPlant_ = false;
    state = c::EntityState::ATTACK;
    attackTimer_ = currentTime_;
    animateInterval_ = 100.0;
    if (helmet) {
        changeFrames(&helmetAttackFrames_);
    } else if (losHead) {
        changeFrames(&lostheadAttackFrames_);
    } else {
        changeFrames(&attackFrames_);
    }
}

void Zombie::setDie() {
    state = c::EntityState::DIE;
    animateInterval_ = 200.0;
    changeFrames(&dieFrames_);
}

void Zombie::setBoomDie() {
    state = c::EntityState::DIE;
    animateInterval_ = 200.0;
    changeFrames(&boomdieFrames_);
}

void Zombie::setFreeze(const tool::Sprite& iceTrapImg) {
    oldState = state;
    state = c::EntityState::FREEZE;
    freezeTimer_ = currentTime_;
    iceTrapImage_ = iceTrapImg;
    iceTrapRect_.w = iceTrapImg.w;
    iceTrapRect_.h = iceTrapImg.h;
    iceTrapRect_.setCenterX(rect.centerX());
    iceTrapRect_.setBottom(rect.bottom());
}

void Zombie::setHypno() {
    isHypno = true;
    setWalk();
}

void Zombie::draw() const {
    if (!alive) return;
    currentImage_.draw(rect.x, rect.y, alpha_, isHypno);
}

void Zombie::drawFreezeTrap() const {
    if (alive && state == c::EntityState::FREEZE) {
        iceTrapImage_.draw(iceTrapRect_.x, iceTrapRect_.y, 255);
    }
}

// ==================== Subclasses ====================

ZombieHead::ZombieHead(int x, int y)
    : Zombie(x, y, c::ZOMBIE_HEAD, 0, nullptr) {
    state = c::EntityState::DIE;
    animateInterval_ = 100.0;
}

void ZombieHead::loadImages() {
    loadFrames(dieFrames_, name, 0, c::BLACK_COL);
    frames_ = &dieFrames_;
}

NormalZombie::NormalZombie(int x, int y, Group* headGroup)
    : Zombie(x, y, c::NORMAL_ZOMBIE, c::NORMAL_HEALTH, headGroup) {}

void NormalZombie::loadImages() {
    const auto& zr = tool::ResourceManager::instance().zombieRects();
    std::string walkName = name;
    std::string attackName = name + "Attack";
    std::string lhWalkName = name + "LostHead";
    std::string lhAttackName = name + "LostHeadAttack";
    std::string dieName = name + "Die";
    std::string boomName = c::BOOMDIE;

    loadFrames(walkFrames_, walkName, zr.at(walkName).x);
    loadFrames(attackFrames_, attackName, zr.at(attackName).x);
    loadFrames(lostheadWalkFrames_, lhWalkName, zr.at(lhWalkName).x);
    loadFrames(lostheadAttackFrames_, lhAttackName, zr.at(lhAttackName).x);
    loadFrames(dieFrames_, dieName, zr.at(dieName).x);
    loadFrames(boomdieFrames_, boomName, zr.at(boomName).x);
    frames_ = &walkFrames_;
}

ConeHeadZombie::ConeHeadZombie(int x, int y, Group* headGroup)
    : Zombie(x, y, c::CONEHEAD_ZOMBIE, c::CONEHEAD_HEALTH, headGroup) {
    helmet = true;
}

void ConeHeadZombie::loadImages() {
    const auto& zr = tool::ResourceManager::instance().zombieRects();
    std::string hWalk = name;
    std::string hAttack = name + "Attack";
    std::string wName = c::NORMAL_ZOMBIE;
    std::string aName = std::string(c::NORMAL_ZOMBIE) + "Attack";
    std::string lwName = std::string(c::NORMAL_ZOMBIE) + "LostHead";
    std::string laName = std::string(c::NORMAL_ZOMBIE) + "LostHeadAttack";
    std::string dName = std::string(c::NORMAL_ZOMBIE) + "Die";
    std::string bName = c::BOOMDIE;

    loadFrames(helmetWalkFrames_, hWalk, zr.at(hWalk).x);
    loadFrames(helmetAttackFrames_, hAttack, zr.at(hAttack).x);
    loadFrames(walkFrames_, wName, zr.at(wName).x);
    loadFrames(attackFrames_, aName, zr.at(aName).x);
    loadFrames(lostheadWalkFrames_, lwName, zr.at(lwName).x);
    loadFrames(lostheadAttackFrames_, laName, zr.at(laName).x);
    loadFrames(dieFrames_, dName, zr.at(dName).x);
    loadFrames(boomdieFrames_, bName, zr.at(bName).x);
    frames_ = &helmetWalkFrames_;
}

BucketHeadZombie::BucketHeadZombie(int x, int y, Group* headGroup)
    : Zombie(x, y, c::BUCKETHEAD_ZOMBIE, c::BUCKETHEAD_HEALTH, headGroup) {
    helmet = true;
}

void BucketHeadZombie::loadImages() {
    const auto& zr = tool::ResourceManager::instance().zombieRects();
    std::string hWalk = name;
    std::string hAttack = name + "Attack";
    std::string wName = c::NORMAL_ZOMBIE;
    std::string aName = std::string(c::NORMAL_ZOMBIE) + "Attack";
    std::string lwName = std::string(c::NORMAL_ZOMBIE) + "LostHead";
    std::string laName = std::string(c::NORMAL_ZOMBIE) + "LostHeadAttack";
    std::string dName = std::string(c::NORMAL_ZOMBIE) + "Die";
    std::string bName = c::BOOMDIE;

    loadFrames(helmetWalkFrames_, hWalk, zr.at(hWalk).x);
    loadFrames(helmetAttackFrames_, hAttack, zr.at(hAttack).x);
    loadFrames(walkFrames_, wName, zr.at(wName).x);
    loadFrames(attackFrames_, aName, zr.at(aName).x);
    loadFrames(lostheadWalkFrames_, lwName, zr.at(lwName).x);
    loadFrames(lostheadAttackFrames_, laName, zr.at(laName).x);
    loadFrames(dieFrames_, dName, zr.at(dName).x);
    loadFrames(boomdieFrames_, bName, zr.at(bName).x);
    frames_ = &helmetWalkFrames_;
}

FlagZombie::FlagZombie(int x, int y, Group* headGroup)
    : Zombie(x, y, c::FLAG_ZOMBIE, c::FLAG_HEALTH, headGroup) {}

void FlagZombie::loadImages() {
    const auto& zr = tool::ResourceManager::instance().zombieRects();
    std::string wName = name;
    std::string aName = name + "Attack";
    std::string lwName = name + "LostHead";
    std::string laName = name + "LostHeadAttack";
    std::string dName = std::string(c::NORMAL_ZOMBIE) + "Die";
    std::string bName = c::BOOMDIE;

    loadFrames(walkFrames_, wName, zr.at(wName).x);
    loadFrames(attackFrames_, aName, zr.at(aName).x);
    loadFrames(lostheadWalkFrames_, lwName, zr.at(lwName).x);
    loadFrames(lostheadAttackFrames_, laName, zr.at(laName).x);
    loadFrames(dieFrames_, dName, zr.at(dName).x);
    loadFrames(boomdieFrames_, bName, zr.at(bName).x);
    frames_ = &walkFrames_;
}

NewspaperZombie::NewspaperZombie(int x, int y, Group* headGroup)
    : Zombie(x, y, c::NEWSPAPER_ZOMBIE, c::NEWSPAPER_HEALTH, headGroup) {
    helmet = true;
}

void NewspaperZombie::loadImages() {
    const auto& zr = tool::ResourceManager::instance().zombieRects();
    std::string hWalk = name;
    std::string hAttack = name + "Attack";
    std::string wName = name + "NoPaper";
    std::string aName = name + "NoPaperAttack";
    std::string lwName = name + "LostHead";
    std::string laName = name + "LostHeadAttack";
    std::string dName = name + "Die";
    std::string bName = c::BOOMDIE;

    loadFrames(helmetWalkFrames_, hWalk, zr.at(hWalk).x, c::WHITE_COL);
    loadFrames(helmetAttackFrames_, hAttack, zr.at(hAttack).x, c::WHITE_COL);
    loadFrames(walkFrames_, wName, zr.at(wName).x, c::WHITE_COL);
    loadFrames(attackFrames_, aName, zr.at(aName).x, c::WHITE_COL);
    loadFrames(lostheadWalkFrames_, lwName, zr.at(lwName).x, c::WHITE_COL);
    loadFrames(lostheadAttackFrames_, laName, zr.at(laName).x, c::WHITE_COL);
    loadFrames(dieFrames_, dName, zr.at(dName).x, c::WHITE_COL);
    loadFrames(boomdieFrames_, bName, zr.at(bName).x, c::BLACK_COL);
    frames_ = &helmetWalkFrames_;
}

} // namespace zombie_comp
