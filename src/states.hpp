#pragma once

#include <memory>
#include <string>
#include <vector>

#include "constants.hpp"
#include "json_mini.hpp"
#include "map.hpp"
#include "menubar.hpp"
#include "plant.hpp"
#include "tool.hpp"
#include "zombie.hpp"

namespace states {

class Menu : public tool::State {
public:
    void startup(double currentTimeMs, const tool::GameInfo& info) override;
    void update(double currentTimeMs, const tool::MouseInput& mouse) override;

private:
    void setupBackground();
    void setupOption();
    void checkOptionClick(int mx, int my);

    tool::Sprite bgImage_{};
    tool::IntRect bgRect_{};

    std::vector<tool::Sprite> optionFrames_;
    int optionFrameIndex_ = 0;
    tool::Sprite optionImage_{};
    tool::IntRect optionRect_{};
    double optionStart_ = 0.0;
    double optionTimer_ = 0.0;
    bool optionClicked_ = false;
};

class Screen : public tool::State {
public:
    void startup(double currentTimeMs, const tool::GameInfo& info) override;
    void update(double currentTimeMs, const tool::MouseInput& mouse) override;

protected:
    virtual std::string getImageName() const = 0;
    virtual std::string setNextState() const = 0;

    double endTime_ = 3000.0;
    tool::Sprite image_{};
    tool::IntRect rect_{};
};

class GameVictoryScreen : public Screen {
protected:
    std::string getImageName() const override { return c::GAME_VICTORY_IMAGE; }
    std::string setNextState() const override { return c::LEVEL; }
};

class GameLoseScreen : public Screen {
protected:
    std::string getImageName() const override { return c::GAME_LOOSE_IMAGE; }
    std::string setNextState() const override { return c::MAIN_MENU; }
};

struct ZombieSpawn {
    double time = 0.0;
    std::string name;
    int mapY = 0;
};

class Level : public tool::State {
public:
    Level();

    void startup(double currentTimeMs, const tool::GameInfo& info) override;
    void update(double currentTimeMs, const tool::MouseInput& mouse) override;

    map_comp::Map& map() { return map_; }
    void movePlantToLane(const std::shared_ptr<plant_comp::Plant>& plant, int fromLane, int toLane);

private:
    void loadMap();
    void setupBackground();
    void setupGroups();
    void setupZombies();
    void setupCars();
    void initBowlingMap();
    void initState();
    void initChoose();
    void choose(const tool::MouseInput& mouse);
    void initPlay(const std::vector<int>& cardList);
    void play(const tool::MouseInput& mouse);

    void createZombie(const std::string& name, int mapY);
    std::optional<std::pair<int, int>> canSeedPlant() const;
    void addPlant();
    void setupHintImage();
    void setupMouseImage(const std::string& plantName, int selectCardIndex);
    void removeMouseImage();

    void checkBulletCollisions();
    void checkZombieCollisions();
    void checkCarCollisions();
    void boomZombies(int x, int mapY, int yRange, int xRange);
    void freezeZombies(const plant_comp::Plant& iceShroom);
    void killPlant(const std::shared_ptr<plant_comp::Plant>& plant);
    void checkPlant(const std::shared_ptr<plant_comp::Plant>& plant, int lane);
    void checkPlants();
    bool checkVictory() const;
    bool checkLose() const;
    void checkGameState();
    void reapDead();

    void drawMouseShow() const;
    void drawZombieFreezeTrap(int lane) const;
    void handleModHotkeys();
    bool checkModButtonClick(int mx, int my);
    void triggerNuke();
    void triggerFreezeAll();
    void spawnChaosWave();
    void drawModUI() const;
    void draw() const;

    int mapYLen_ = c::GRID_Y_LEN;
    map_comp::Map map_{ c::GRID_X_LEN, c::GRID_Y_LEN };
    mini_json::Value mapData_{};
    int backgroundType_ = c::BACKGROUND_DAY;
    tool::Sprite background_{};
    int barType_ = c::CHOOSEBAR_STATIC;
    c::LevelState levelState_ = c::LevelState::CHOOSE;

    std::unique_ptr<menubar::Panel> panel_;
    std::unique_ptr<menubar::BaseBar> menubar_;

    std::vector<std::shared_ptr<plant_comp::Plant>> sunGroup_;
    zombie_comp::Zombie::Group headGroup_;
    std::vector<plant_comp::Plant::Group> plantGroups_;
    std::vector<zombie_comp::Zombie::Group> zombieGroups_;
    std::vector<zombie_comp::Zombie::Group> hypnoZombieGroups_;
    std::vector<plant_comp::Bullet::Group> bulletGroups_;
    std::vector<plant_comp::Car> cars_;

    std::vector<ZombieSpawn> zombieList_;
    double zombieStartTime_ = 0.0;

    bool produceSun_ = false;
    double sunTimer_ = 0.0;

    bool dragPlant_ = false;
    std::string plantName_;
    int selectCardIndex_ = -1;
    tool::Sprite mouseImage_{};
    tool::IntRect mouseRect_{};
    bool hasHintImage_ = false;
    tool::Sprite hintImage_{};
    tool::IntRect hintRect_{};
    bool hintPlant_ = false;
};

} // namespace states
