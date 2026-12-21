#pragma once

#include <string>
#include <raylib.h>

namespace c {

constexpr int START_LEVEL_NUM = 1;

constexpr const char* ORIGINAL_CAPTION = "Plant VS Zombies Game";

constexpr int SCREEN_WIDTH = 800;
constexpr int SCREEN_HEIGHT = 600;

constexpr int GRID_X_LEN = 9;
constexpr int GRID_Y_LEN = 5;
constexpr int GRID_X_SIZE = 80;
constexpr int GRID_Y_SIZE = 100;

// Colors (matching Python constants.py)
constexpr Color WHITE_COL       = { 255, 255, 255, 255 };
constexpr Color NAVYBLUE_COL    = {  60,  60, 100, 255 };
constexpr Color SKY_BLUE_COL    = {  39, 145, 251, 255 };
constexpr Color BLACK_COL       = {   0,   0,   0, 255 };
constexpr Color LIGHTYELLOW_COL = { 234, 233, 171, 255 };
constexpr Color RED_COL         = { 255,   0,   0, 255 };
constexpr Color PURPLE_COL      = { 255,   0, 255, 255 };
constexpr Color GOLD_COL        = { 255, 215,   0, 255 };
constexpr Color GREEN_COL       = {   0, 255,   0, 255 };

constexpr double SIZE_MULTIPLIER = 1.3;

// GAME INFO KEYS
constexpr const char* CURRENT_TIME = "current time";
constexpr const char* LEVEL_NUM    = "level num";

// STATES FOR ENTIRE GAME
constexpr const char* MAIN_MENU    = "main menu";
constexpr const char* LOAD_SCREEN  = "load screen";
constexpr const char* GAME_LOSE    = "game los";
constexpr const char* GAME_VICTORY = "game victory";
constexpr const char* LEVEL        = "level";

constexpr const char* MAIN_MENU_IMAGE    = "MainMenu";
constexpr const char* OPTION_ADVENTURE   = "Adventure";
constexpr const char* GAME_LOOSE_IMAGE   = "GameLoose";
constexpr const char* GAME_VICTORY_IMAGE = "GameVictory";

// MAP COMPONENTS
constexpr const char* BACKGROUND_NAME = "Background";
constexpr const char* BACKGROUND_TYPE = "background_type";
constexpr const char* INIT_SUN_NAME   = "init_sun_value";
constexpr const char* ZOMBIE_LIST     = "zombie_list";

constexpr int MAP_EMPTY = 0;
constexpr int MAP_EXIST = 1;

constexpr int BACKGROUND_OFFSET_X = 220;
constexpr int MAP_OFFSET_X = 35;
constexpr int MAP_OFFSET_Y = 100;

// MENUBAR
constexpr const char* CHOOSEBAR_TYPE     = "choosebar_type";
constexpr int CHOOSEBAR_STATIC  = 0;
constexpr int CHOOSEBAR_MOVE    = 1;
constexpr int CHOSSEBAR_BOWLING = 2;

constexpr const char* MENUBAR_BACKGROUND = "ChooserBackground";
constexpr const char* MOVEBAR_BACKGROUND = "MoveBackground";
constexpr const char* PANEL_BACKGROUND   = "PanelBackground";
constexpr const char* START_BUTTON       = "StartButton";
constexpr const char* CARD_POOL          = "card_pool";

constexpr double MOVEBAR_CARD_FRESH_TIME = 6000.0;
constexpr double CARD_MOVE_TIME = 60.0;

// PLANT INFO
constexpr const char* PLANT_IMAGE_RECT  = "plant_image_rect";
constexpr const char* CAR               = "car";
constexpr const char* SUN               = "Sun";
constexpr const char* SUNFLOWER         = "SunFlower";
constexpr const char* PEASHOOTER        = "Peashooter";
constexpr const char* SNOWPEASHOOTER    = "SnowPea";
constexpr const char* WALLNUT           = "WallNut";
constexpr const char* CHERRYBOMB        = "CherryBomb";
constexpr const char* THREEPEASHOOTER   = "Threepeater";
constexpr const char* REPEATERPEA       = "RepeaterPea";
constexpr const char* CHOMPER           = "Chomper";
constexpr const char* CHERRY_BOOM_IMAGE = "Boom";
constexpr const char* PUFFSHROOM        = "PuffShroom";
constexpr const char* POTATOMINE        = "PotatoMine";
constexpr const char* SQUASH            = "Squash";
constexpr const char* SPIKEWEED         = "Spikeweed";
constexpr const char* JALAPENO          = "Jalapeno";
constexpr const char* SCAREDYSHROOM     = "ScaredyShroom";
constexpr const char* SUNSHROOM         = "SunShroom";
constexpr const char* ICESHROOM         = "IceShroom";
constexpr const char* HYPNOSHROOM       = "HypnoShroom";
constexpr const char* WALLNUTBOWLING    = "WallNutBowling";
constexpr const char* REDWALLNUTBOWLING = "RedWallNutBowling";
constexpr const char* LASERMINE         = "LaserMine";

constexpr int PLANT_HEALTH           = 5;
constexpr int WALLNUT_HEALTH         = 30;
constexpr int WALLNUT_CRACKED1_HEALTH = 20;
constexpr int WALLNUT_CRACKED2_HEALTH = 10;
constexpr int WALLNUT_BOWLING_DAMAGE = 10;

constexpr double PRODUCE_SUN_INTERVAL = 7000.0;
constexpr double FLOWER_SUN_INTERVAL  = 22000.0;
constexpr double SUN_LIVE_TIME        = 7000.0;
constexpr int SUN_VALUE               = 25;

constexpr double ICE_SLOW_TIME = 2000.0;
constexpr double FREEZE_TIME   = 7500.0;
constexpr const char* ICETRAP  = "IceTrap";

// PLANT CARD INFO
constexpr const char* CARD_SUNFLOWER      = "card_sunflower";
constexpr const char* CARD_PEASHOOTER     = "card_peashooter";
constexpr const char* CARD_SNOWPEASHOOTER = "card_snowpea";
constexpr const char* CARD_WALLNUT        = "card_wallnut";
constexpr const char* CARD_CHERRYBOMB     = "card_cherrybomb";
constexpr const char* CARD_THREEPEASHOOTER = "card_threepeashooter";
constexpr const char* CARD_REPEATERPEA    = "card_repeaterpea";
constexpr const char* CARD_CHOMPER        = "card_chomper";
constexpr const char* CARD_PUFFSHROOM     = "card_puffshroom";
constexpr const char* CARD_POTATOMINE     = "card_potatomine";
constexpr const char* CARD_SQUASH         = "card_squash";
constexpr const char* CARD_SPIKEWEED      = "card_spikeweed";
constexpr const char* CARD_JALAPENO       = "card_jalapeno";
constexpr const char* CARD_SCAREDYSHROOM  = "card_scaredyshroom";
constexpr const char* CARD_SUNSHROOM      = "card_sunshroom";
constexpr const char* CARD_ICESHROOM      = "card_iceshroom";
constexpr const char* CARD_HYPNOSHROOM    = "card_hypnoshroom";
constexpr const char* CARD_REDWALLNUT     = "card_redwallnut";
constexpr const char* CARD_LASERMINE      = "card_lasermine";

// BULLET INFO
constexpr const char* BULLET_PEA      = "PeaNormal";
constexpr const char* BULLET_PEA_ICE  = "PeaIce";
constexpr const char* BULLET_MUSHROOM = "BulletMushRoom";
constexpr int BULLET_DAMAGE_NORMAL    = 1;
constexpr int LASER_DAMAGE            = 2;
constexpr double LASER_INTERVAL       = 1400.0;

// ZOMBIE INFO
constexpr const char* ZOMBIE_IMAGE_RECT = "zombie_image_rect";
constexpr const char* ZOMBIE_HEAD       = "ZombieHead";
constexpr const char* NORMAL_ZOMBIE     = "Zombie";
constexpr const char* CONEHEAD_ZOMBIE   = "ConeheadZombie";
constexpr const char* BUCKETHEAD_ZOMBIE = "BucketheadZombie";
constexpr const char* FLAG_ZOMBIE       = "FlagZombie";
constexpr const char* NEWSPAPER_ZOMBIE  = "NewspaperZombie";
constexpr const char* BOOMDIE           = "BoomDie";

constexpr int LOSTHEAD_HEALTH   = 5;
constexpr int NORMAL_HEALTH     = 10;
constexpr int FLAG_HEALTH       = 15;
constexpr int CONEHEAD_HEALTH   = 20;
constexpr int BUCKETHEAD_HEALTH = 30;
constexpr int NEWSPAPER_HEALTH  = 15;

constexpr double ATTACK_INTERVAL      = 1000.0;
constexpr double ZOMBIE_WALK_INTERVAL = 70.0;

constexpr int ZOMBIE_START_X = SCREEN_WIDTH + 50;

// ENTITY STATE
enum class EntityState {
    IDLE,
    FLY,
    EXPLODE,
    ATTACK,
    ATTACKED,
    DIGEST,
    WALK,
    DIE,
    CRY,
    FREEZE,
    SLEEP
};

// LEVEL STATE
enum class LevelState {
    CHOOSE,
    PLAY
};

// BACKGROUND
constexpr int BACKGROUND_DAY   = 0;
constexpr int BACKGROUND_NIGHT = 1;

} // namespace c
