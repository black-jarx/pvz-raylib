#pragma once

#include <memory>
#include <string>
#include <vector>

#include "constants.hpp"
#include "tool.hpp"

namespace plant_comp {
class Plant;
}

namespace zombie_comp {

class Zombie : public std::enable_shared_from_this<Zombie> {
public:
    using Group = std::vector<std::shared_ptr<Zombie>>;

    Zombie(int x, int y, const std::string& name, int health, Group* headGroup = nullptr, int damage = 1);
    virtual ~Zombie() = default;

    void initAfterConstruct(); // loads images and initializes rect

    void update(const tool::GameInfo& gameInfo);
    void draw() const;
    void drawFreezeTrap() const;

    void setLostHead();
    void setDamage(int damage, bool ice = false);
    void setIceSlow();
    void setWalk();
    void setAttackPlant(const std::shared_ptr<plant_comp::Plant>& prey);
    void setAttackZombie(const std::shared_ptr<Zombie>& prey);
    void setDie();
    void setBoomDie();
    void setFreeze(const tool::Sprite& iceTrapImage);
    void setHypno();
    void kill() { alive = false; }

    double getTimeRatio() const { return iceSlowRatio; }

    std::string name;
    tool::IntRect rect{};
    int health = 0;
    int damage = 1;
    bool alive = true;
    bool dead = false;
    bool losHead = false;
    bool helmet = false;
    bool isHypno = false;
    c::EntityState state = c::EntityState::WALK;
    c::EntityState oldState = c::EntityState::WALK;
    int speed = 1;

protected:
    virtual void loadImages() = 0;
    void loadFrames(std::vector<tool::Sprite>& out, const std::string& frameName, int imageX, Color colorkey = c::BLACK_COL);
    void changeFrames(const std::vector<tool::Sprite>* newFrames);

    void handleState();
    void walking();
    void attacking();
    void dying();
    void freezing();
    void updateIceSlow();
    void animation();

    const std::vector<tool::Sprite>* frames_ = nullptr;
    std::vector<tool::Sprite> helmetWalkFrames_;
    std::vector<tool::Sprite> helmetAttackFrames_;
    std::vector<tool::Sprite> walkFrames_;
    std::vector<tool::Sprite> attackFrames_;
    std::vector<tool::Sprite> lostheadWalkFrames_;
    std::vector<tool::Sprite> lostheadAttackFrames_;
    std::vector<tool::Sprite> dieFrames_;
    std::vector<tool::Sprite> boomdieFrames_;

    int frameIndex_ = 0;
    int frameNum_ = 0;
    tool::Sprite currentImage_{};
    unsigned char alpha_ = 255;

    Group* headGroup_ = nullptr;
    std::shared_ptr<plant_comp::Plant> preyPlant_;
    std::shared_ptr<Zombie> preyZombie_;
    bool preyIsPlant_ = true;

    double currentTime_ = 0.0;
    double walkTimer_ = 0.0;
    double animateTimer_ = 0.0;
    double attackTimer_ = 0.0;
    double animateInterval_ = 150.0;
    double iceSlowRatio = 1.0;
    double iceSlowTimer_ = 0.0;
    double hitTimer_ = 0.0;
    double freezeTimer_ = 0.0;

    tool::Sprite iceTrapImage_{};
    tool::IntRect iceTrapRect_{};
};

class ZombieHead : public Zombie {
public:
    ZombieHead(int x, int y);
protected:
    void loadImages() override;
};

class NormalZombie : public Zombie {
public:
    NormalZombie(int x, int y, Group* headGroup);
protected:
    void loadImages() override;
};

class ConeHeadZombie : public Zombie {
public:
    ConeHeadZombie(int x, int y, Group* headGroup);
protected:
    void loadImages() override;
};

class BucketHeadZombie : public Zombie {
public:
    BucketHeadZombie(int x, int y, Group* headGroup);
protected:
    void loadImages() override;
};

class FlagZombie : public Zombie {
public:
    FlagZombie(int x, int y, Group* headGroup);
protected:
    void loadImages() override;
};

class NewspaperZombie : public Zombie {
public:
    NewspaperZombie(int x, int y, Group* headGroup);
protected:
    void loadImages() override;
};

} // namespace zombie_comp
