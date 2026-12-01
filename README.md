# Settlers
 
A local hot-seat version of the board game *Settlers of Catan*, written in C++20 with [raylib](https://www.raylib.com/). Four players take turns at the same computer.
 
 
## Features
 
- Random board: 19 tiles with randomized resources and numbers and 9 ports (3:1 and 2:1)
- Setup phase with snake order. The second settlement pays out its starting resources
- Settlements, cities and roads with resource costs and distance rule as well as connected building.
- Dice rolls, resource production, the robber (discard on 7, move and steal)
- Bank trades (4:1, or 3:1 / 2:1 with ports) and 1:1 trades between players
- Development cards: Knight, Road Building, Year of Plenty, Monopoly and Victory Point
- Longest Road and Largest Army (+2 points each); the first player to reach 10 points wins
- Save and load games (JSON files in `saves/`)
## Project structure
 
| File | Purpose |
|---|---|
| `main.cpp` | Window, start screen, game loops, input |
| `game.h/.cpp` | Game class and game rules: setup, building, robber, trading, dev cards, points |
| `board.h/.cpp` | Board topology (tiles, corners, roads, ports) and random board generation |
| `player.h` | Player class: resources, buildings, cards |
| `render.h/.cpp` | Drawing the board and side panel, and mouse picking |
| `save.h/.cpp` | Saving and loading games with nlohmann/json |
| `types.h` | Shared enums |
| `raygui.h`, `json.hpp` | Bundled single-header libraries ([raygui](https://github.com/raysan5/raygui), [nlohmann/json](https://github.com/nlohmann/json)) |
 
## Setup
 
You need a C++20 compiler (GCC 10+, Clang 12+ or MSVC 2019+). raygui and nlohmann/json are already in the repository. Only raylib has to be provided, and there are two ways to do that.
 
### Option A: CMake (recommended)
 
CMake downloads and builds raylib 5.5 automatically, so you only need CMake ≥ 3.16 and a compiler.
 
On Linux, raylib needs the X11/OpenGL development packages:
 
```bash
sudo apt install build-essential cmake git libasound2-dev libx11-dev libxrandr-dev libxi-dev \
     libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev libwayland-dev libxkbcommon-dev
```
 
### Option B: Makefile with an installed raylib
 
Install raylib 5.5 first:
 
- **macOS:** `brew install raylib`
- **Windows (MSYS2 UCRT64):** `pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib make`
- **Linux:** install the packages listed under Option A, then build raylib from source:
```bash
git clone --depth 1 --branch 5.5 https://github.com/raysan5/raylib.git
cd raylib && cmake -B build -DBUILD_SHARED_LIBS=OFF && cmake --build build -j
sudo cmake --install build
```
 
If raylib is installed in a non-standard location, run `make RAYLIB_DIR=/path/to/raylib`. The Makefile then expects `include/raylib.h` and `lib/libraylib.a` inside that folder.
 
## Build and run
 
**CMake:**
 
```bash
cmake -B build
cmake --build build
./build/settlers
```
 
**Makefile:**
 
```bash
make        # build
make run    # build and start
make clean  # remove build files
```
 
On Windows the executable is `settlers.exe`.
 

## Usage of Ai

the files render.h, render.cpp as well es the Link lists in board.h were written by Ai. For the Linked List i provided it with a sketch that showed the indexes. Otherwise i used Ai mainly for correction and Feedback on my own code and to find the fitting libraries for my purposes. 