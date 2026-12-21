#pragma once

#include <string>

namespace mods {

struct ModState {
    bool panelOpen = false;
    bool fastSun = false;        // [1] Unlimited/rapid sky sun
    bool noCooldown = false;     // [2] Zero card recharge time
    bool rapidFire = false;      // [3] 3x shooting speed for plants & LaserMine
    bool turboSpeed = false;     // [4] 2x game speed
    bool superPeas = false;      // [5] 5x bullet & laser damage
    bool autoCollectSun = false; // [6] Automatically collect suns

    // Visual feedback timers (in ms)
    double nukeFlashUntil = 0.0;
    double freezeFlashUntil = 0.0;
    std::string statusMessage;
    double statusUntil = 0.0;

    void notify(const std::string& msg, double currentTimeMs, double durationMs = 1800.0) {
        statusMessage = msg;
        statusUntil = currentTimeMs + durationMs;
    }
};

inline ModState& state() {
    static ModState s;
    return s;
}

} // namespace mods
