#include "constants.hpp"
#include "states.hpp"
#include "tool.hpp"

#include <iostream>
#include <memory>
#include <string>
#include <unordered_map>

#include <raylib.h>

int main() {
    InitWindow(c::SCREEN_WIDTH, c::SCREEN_HEIGHT, c::ORIGINAL_CAPTION);
    SetTargetFPS(60);

    try {
        tool::ResourceManager::instance().init();

        tool::Control game;
        std::unordered_map<std::string, std::unique_ptr<tool::State>> stateDict;
        stateDict[c::MAIN_MENU]    = std::make_unique<states::Menu>();
        stateDict[c::GAME_VICTORY] = std::make_unique<states::GameVictoryScreen>();
        stateDict[c::GAME_LOSE]    = std::make_unique<states::GameLoseScreen>();
        stateDict[c::LEVEL]        = std::make_unique<states::Level>();

        game.setupStates(std::move(stateDict), c::MAIN_MENU);
        game.mainLoop();
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << "\n";
        tool::ResourceManager::instance().shutdown();
        CloseWindow();
        return 1;
    }

    tool::ResourceManager::instance().shutdown();
    CloseWindow();
    return 0;
}
