# Plants vs. Zombies (C++ / Raylib)

A complete 1:1 C++17 rewrite of **PythonPlantsVsZombies** using **raylib 5.5**, including all original assets, JSON level/entity configs, plants, zombies, bowling mode, and a GitHub Actions workflow to build the Windows 64-bit executable.

## Features (1:1 Parity)
- **States:** Main Menu (`Adventure` button animation & transition), Level Gameplay (`CHOOSE` card-selection panel & `PLAY`), Victory Screen, and Game Over Screen.
- **Levels:** All 6 JSON maps (`level_0.json` – `level_5.json`), supporting Day/Night backgrounds, static card chooser, conveyor move bar (`level_4`), and Wall-nut Bowling (`level_5`).
- **19 Plants & Mechanics:** Sun, SunFlower, Peashooter, SnowPea, WallNut (with cracked1/cracked2 frames), CherryBomb, Threepeater, RepeaterPea, Chomper (eat + digest), PuffShroom (sleep in day), PotatoMine (arm + explode), Squash (aim + jump), Spikeweed, Jalapeno (row burn), ScaredyShroom (cry + sleep), SunShroom (grow + sleep), IceShroom (global freeze + sleep), HypnoShroom (convert zombie + sleep), WallNutBowling (bounce diagonally), and RedWallNutBowling (explode).
- **5 Zombies + Head Drop:** NormalZombie, ConeheadZombie, BucketheadZombie, FlagZombie, NewspaperZombie (loses paper → speeds up to 2×), plus detached `ZombieHead`, ice-slow, freeze trap, hit flash, hypnotized reverse walk/flip, and `BoomDie`.
- **Lawn Mowers:** One `Car` per lane triggered on zombie contact.
- **Zero extra dependencies:** Includes a minimal built-in JSON parser (`src/json_mini.hpp`). CMake automatically fetches `raylib 5.5`.

## Building Locally

### Prerequisites
- CMake 3.16+
- C++17 compiler (MSVC 2022, MinGW-w64, GCC, or Clang)
- Git (for `FetchContent` to download `raylib 5.5` if not installed locally)

### Windows (MSVC x64)
```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
.\build\Release\PlantsVsZombies.exe
```

### Linux / macOS
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/PlantsVsZombies
```

## GitHub Actions (Windows 64-bit)
Push this repository to GitHub (or run **Build Windows 64-bit** manually from the **Actions** tab). The workflow in `.github/workflows/build-windows.yml` compiles a Release x64 binary on `windows-latest`, bundles `resources/` and `source/data/`, and uploads `PlantsVsZombies-win64.zip` as a workflow artifact.

## Project Layout
- `src/constants.hpp` – Game constants & identifiers
- `src/json_mini.hpp` – Zero-dependency JSON parser
- `src/tool.hpp` / `src/tool.cpp` – State machine, main loop, asset/texture manager, collision math
- `src/map.hpp` / `src/map.cpp` – 9×5 lawn grid
- `src/menubar.hpp` / `src/menubar.cpp` – Card, MenuBar, Panel, MoveCard, MoveBar
- `src/zombie.hpp` / `src/zombie.cpp` – All zombie classes
- `src/plant.hpp` / `src/plant.cpp` – Car, Bullet, Sun, and all 18 plant classes
- `src/states.hpp` / `src/states.cpp` – Menu, Victory/Lose screens, Level controller
- `src/main.cpp` – Entry point
- `resources/` & `source/data/` – Original sprites and JSON data files
