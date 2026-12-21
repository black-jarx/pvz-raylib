#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "constants.hpp"
#include "tool.hpp"
#include "zombie.hpp"

namespace states {
class Level;
}

namespace plant_comp {

class Car {
public:
    Car(int x, int y, int mapY);

    void update(const tool::GameInfo& gameInfo);
    void setWalk();
    void draw() const;

    tool::IntRect rect{};
    int mapY = 0;
    c::EntityState state = c::EntityState::IDLE;
    bool dead = false;

private:
    tool::Sprite image_{};
    double currentTime_ = 0.0;
};

class Bullet {
public:
    using Group = std::vector<std::shared_ptr<Bullet>>;

    Bullet(int x, int startY, int destY, const std::string& name, int damage, bool ice);

    void update(const tool::GameInfo& gameInfo);
    void setExplode();
    void draw() const;
    void kill() { alive = false; }

    std::string name;
    tool::IntRect rect{};
    int destY = 0;
    int yVel = 4;
    int xVel = 4;
    int damage = 1;
    bool ice = false;
    c::EntityState state = c::EntityState::FLY;
    bool alive = true;

private:
    void loadFrames(std::vector<tool::Sprite>& out, const std::string& frameName);

    std::vector<tool::Sprite> flyFrames_;
    std::vector<tool::Sprite> explodeFrames_;
    const std::vector<tool::Sprite>* frames_ = nullptr;
    int frameIndex_ = 0;
    tool::Sprite image_{};
    double currentTime_ = 0.0;
    double explodeTimer_ = 0.0;
};

class Plant : public std::enable_shared_from_this<Plant> {
public:
    using Group = std::vector<std::shared_ptr<Plant>>;

    Plant(int x, int y, const std::string& name, int health, Bullet::Group* bulletGroup, double scale = 1.0);
    virtual ~Plant() = default;

    void initAfterConstruct(double scale = 1.0);

    virtual void update(const tool::GameInfo& gameInfo);
    virtual void draw() const;
    virtual bool canAttack(const zombie_comp::Zombie& zombie) const;
    virtual bool needCry(const zombie_comp::Zombie& zombie) const { (void)zombie; return false; }

    virtual void setAttack();
    virtual void setIdle();
    void setSleep();
    void setDamage(int dmg, const std::shared_ptr<zombie_comp::Zombie>& zombie);
    void kill() { alive = false; }

    virtual std::pair<int, int> getPosition() const { return { rect.centerX(), rect.bottom() }; }

    std::string name;
    tool::IntRect rect{};
    int health = 0;
    c::EntityState state = c::EntityState::IDLE;
    bool canSleep = false;
    bool alive = true;
    bool isAttacked = false;

    // Special properties checked by Level
    bool isInit = true;
    int explodeYRange = 0;
    int explodeXRange = 0;
    std::shared_ptr<zombie_comp::Zombie> killZombie;
    std::vector<tool::Sprite> trapFrames;

    // Bowling helper
    virtual bool canHit(int mapY) const { (void)mapY; return false; }
    virtual void changeDirection(int mapY) { (void)mapY; }

    // Setters for plants that interact with a zombie group
    virtual void setAttackZombie(const std::shared_ptr<zombie_comp::Zombie>& zombie, zombie_comp::Zombie::Group* zGroup) {
        (void)zombie; (void)zGroup;
    }
    virtual void setAttackGroup(zombie_comp::Zombie::Group* zGroup) {
        (void)zGroup;
    }
    virtual void setCry() {}

protected:
    virtual void loadImages(const std::string& name, double scale);
    void loadFrames(std::vector<tool::Sprite>& out, const std::string& frameName, double scale, Color colorkey = c::BLACK_COL);
    void changeFrames(const std::vector<tool::Sprite>* newFrames);

    virtual void handleState();
    virtual void idling() {}
    virtual void attacking() {}
    virtual void digest() {}
    virtual void animation();

    Bullet::Group* bulletGroup_ = nullptr;
    std::vector<tool::Sprite> frames_;
    const std::vector<tool::Sprite>* currentFrames_ = nullptr;
    std::vector<tool::Sprite> sleepFrames_;
    int frameIndex_ = 0;
    int frameNum_ = 0;
    tool::Sprite currentImage_{};
    unsigned char alpha_ = 255;

    double currentTime_ = 0.0;
    double animateTimer_ = 0.0;
    double animateInterval_ = 100.0;
    double hitTimer_ = 0.0;
};

class Sun : public Plant {
public:
    Sun(int x, int y, int destX, int destY, bool isBig = true);

    bool checkCollision(int mx, int my);
    int sunValue = c::SUN_VALUE;

protected:
    void handleState() override;

private:
    int moveSpeed_ = 1;
    int destX_ = 0;
    int destY_ = 0;
    double dieTimer_ = 0.0;
};

class SunFlower : public Plant {
public:
    SunFlower(int x, int y, Group* sunGroup);
protected:
    void idling() override;
private:
    double sunTimer_ = 0.0;
    Group* sunGroup_ = nullptr;
};

class PeaShooter : public Plant {
public:
    PeaShooter(int x, int y, Bullet::Group* bulletGroup);
protected:
    void attacking() override;
private:
    double shootTimer_ = 0.0;
};

class RepeaterPea : public Plant {
public:
    RepeaterPea(int x, int y, Bullet::Group* bulletGroup);
protected:
    void attacking() override;
private:
    double shootTimer_ = 0.0;
};

class ThreePeaShooter : public Plant {
public:
    ThreePeaShooter(int x, int y, std::vector<Bullet::Group>* bulletGroups, int mapY);
protected:
    void attacking() override;
private:
    double shootTimer_ = 0.0;
    int mapY_ = 0;
    std::vector<Bullet::Group>* bulletGroups_ = nullptr;
};

class SnowPeaShooter : public Plant {
public:
    SnowPeaShooter(int x, int y, Bullet::Group* bulletGroup);
protected:
    void attacking() override;
private:
    double shootTimer_ = 0.0;
};

class WallNut : public Plant {
public:
    WallNut(int x, int y);
protected:
    void loadImages(const std::string& name, double scale) override;
    void idling() override;
private:
    std::vector<tool::Sprite> cracked1Frames_;
    std::vector<tool::Sprite> cracked2Frames_;
    bool cracked1_ = false;
    bool cracked2_ = false;
};

class CherryBomb : public Plant {
public:
    CherryBomb(int x, int y);
protected:
    void animation() override;
private:
    void setBoom();
    bool startBoom_ = false;
    double bombTimer_ = 0.0;
};

class Chomper : public Plant {
public:
    Chomper(int x, int y);
    bool canAttack(const zombie_comp::Zombie& zombie) const override;
    void setIdle() override;
    void setAttackZombie(const std::shared_ptr<zombie_comp::Zombie>& zombie, zombie_comp::Zombie::Group* zGroup) override;
protected:
    void loadImages(const std::string& name, double scale) override;
    void attacking() override;
    void digest() override;
private:
    void setDigest();
    std::vector<tool::Sprite> idleFrames_;
    std::vector<tool::Sprite> attackFrames_;
    std::vector<tool::Sprite> digestFrames_;
    double digestTimer_ = 0.0;
    double digestInterval_ = 15000.0;
    std::shared_ptr<zombie_comp::Zombie> attackZombie_;
    zombie_comp::Zombie::Group* zombieGroup_ = nullptr;
};

class PuffShroom : public Plant {
public:
    PuffShroom(int x, int y, Bullet::Group* bulletGroup);
    bool canAttack(const zombie_comp::Zombie& zombie) const override;
protected:
    void loadImages(const std::string& name, double scale) override;
    void attacking() override;
private:
    std::vector<tool::Sprite> idleFrames_;
    double shootTimer_ = 0.0;
};

class PotatoMine : public Plant {
public:
    PotatoMine(int x, int y);
    bool canAttack(const zombie_comp::Zombie& zombie) const override;
protected:
    void loadImages(const std::string& name, double scale) override;
    void idling() override;
    void attacking() override;
private:
    std::vector<tool::Sprite> initFrames_;
    std::vector<tool::Sprite> idleFrames_;
    std::vector<tool::Sprite> explodeFrames_;
    double initTimer_ = 0.0;
    double bombTimer_ = 0.0;
};

class Squash : public Plant {
public:
    Squash(int x, int y);
    bool canAttack(const zombie_comp::Zombie& zombie) const override;
    void setAttackZombie(const std::shared_ptr<zombie_comp::Zombie>& zombie, zombie_comp::Zombie::Group* zGroup) override;
    std::pair<int, int> getPosition() const override { return origPos_; }
protected:
    void loadImages(const std::string& name, double scale) override;
    void attacking() override;
private:
    std::vector<tool::Sprite> idleFrames_;
    std::vector<tool::Sprite> aimFrames_;
    std::vector<tool::Sprite> attackFrames_;
    std::pair<int, int> origPos_{ 0, 0 };
    double aimTimer_ = 0.0;
    bool squashing_ = false;
    std::shared_ptr<zombie_comp::Zombie> attackZombie_;
    zombie_comp::Zombie::Group* zombieGroup_ = nullptr;
};

class Spikeweed : public Plant {
public:
    Spikeweed(int x, int y);
    void setIdle() override;
    bool canAttack(const zombie_comp::Zombie& zombie) const override;
    void setAttackGroup(zombie_comp::Zombie::Group* zGroup) override;
protected:
    void loadImages(const std::string& name, double scale) override;
    void attacking() override;
private:
    double attackTimer_ = 0.0;
    zombie_comp::Zombie::Group* zombieGroup_ = nullptr;
};

class Jalapeno : public Plant {
public:
    Jalapeno(int x, int y);
    std::pair<int, int> getPosition() const override { return origPos_; }
protected:
    void loadImages(const std::string& name, double scale) override;
    void animation() override;
private:
    void setExplode();
    std::vector<tool::Sprite> explodeFrames_;
    std::pair<int, int> origPos_{ 0, 0 };
    bool startExplode_ = false;
};

class ScaredyShroom : public Plant {
public:
    ScaredyShroom(int x, int y, Bullet::Group* bulletGroup);
    bool needCry(const zombie_comp::Zombie& zombie) const override;
    void setCry() override;
    void setAttack() override;
    void setIdle() override;
protected:
    void loadImages(const std::string& name, double scale) override;
    void attacking() override;
private:
    std::vector<tool::Sprite> idleFrames_;
    std::vector<tool::Sprite> cryFrames_;
    double shootTimer_ = 0.0;
    int cryXRange_ = c::GRID_X_SIZE * 2;
};

class SunShroom : public Plant {
public:
    SunShroom(int x, int y, Group* sunGroup);
protected:
    void loadImages(const std::string& name, double scale) override;
    void idling() override;
private:
    std::vector<tool::Sprite> idleFrames_;
    std::vector<tool::Sprite> bigFrames_;
    double sunTimer_ = 0.0;
    double changeTimer_ = 0.0;
    bool isBig_ = false;
    Group* sunGroup_ = nullptr;
};

class IceShroom : public Plant {
public:
    IceShroom(int x, int y);
    std::pair<int, int> getPosition() const override { return origPos_; }
protected:
    void loadImages(const std::string& name, double scale) override;
    void animation() override;
private:
    void setFreeze();
    std::vector<tool::Sprite> idleFrames_;
    std::vector<tool::Sprite> snowFrames_;
    std::pair<int, int> origPos_{ 0, 0 };
    bool startFreeze_ = false;
};

class HypnoShroom : public Plant {
public:
    HypnoShroom(int x, int y);
protected:
    void loadImages(const std::string& name, double scale) override;
private:
    std::vector<tool::Sprite> idleFrames_;
};

class WallNutBowling : public Plant {
public:
    WallNutBowling(int x, int y, int mapY, states::Level* level);
    bool canHit(int mapY) const override;
    void changeDirection(int mapY) override;
    void draw() const override;
protected:
    void loadImages(const std::string& name, double scale) override;
    void idling() override;
    void animation() override;
private:
    void handleMapYPosition();
    bool shouldChangeDirection() const;

    int mapY_ = 0;
    states::Level* level_ = nullptr;
    tool::IntRect initRect_{};
    float rotateDegree_ = 0.0f;
    double moveTimer_ = 0.0;
    double moveInterval_ = 70.0;
    int velX_ = 12;
    int velY_ = 0;
    int disableHitY_ = -1;
};

class RedWallNutBowling : public Plant {
public:
    RedWallNutBowling(int x, int y);
    std::pair<int, int> getPosition() const override { return { rect.centerX(), origY_ }; }
    void draw() const override;
protected:
    void loadImages(const std::string& name, double scale) override;
    void idling() override;
    void attacking() override;
    void animation() override;
private:
    std::vector<tool::Sprite> idleFrames_;
    std::vector<tool::Sprite> explodeFrames_;
    int origY_ = 0;
    double explodeTimer_ = 0.0;
    tool::IntRect initRect_{};
    float rotateDegree_ = 0.0f;
    double moveTimer_ = 0.0;
    double moveInterval_ = 70.0;
    int velX_ = 12;
};

class LaserMine : public Plant {
public:
    LaserMine(int x, int y, zombie_comp::Zombie::Group* laneZombies);
    void update(const tool::GameInfo& gameInfo) override;
    void draw() const override;
    bool canAttack(const zombie_comp::Zombie& zombie) const override;
    void setAttack() override;
    void setIdle() override;

    bool isExploding() const { return exploding_; }
    static void drawPreview(int centerX, int centerY, unsigned char alpha);

protected:
    void loadImages(const std::string& name, double scale) override;
    void animation() override {}

private:
    void fireLaser();

    zombie_comp::Zombie::Group* laneZombies_ = nullptr;
    double laserTimer_ = 0.0;
    double beamVisibleUntil_ = 0.0;
    bool exploding_ = false;
    double explodeArmTimer_ = 0.0;
    double pulsePhase_ = 0.0;
};

} // namespace plant_comp
