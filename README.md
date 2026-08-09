# Xonix

A modern C++ remake of the classic arcade game Xonix built with SFML. Capture territory by drawing trails, avoid enemies, and compete in single-player or local two-player modes.

## Features

- Single-player and local two-player modes
- Multiple difficulty modes: Easy, Medium, Hard and Continuous
- Enemy behaviors: linear, zig-zag and circular movement patterns
- Rounded UI elements, HUD and polished button interactions
- Persistent top-5 high scores stored in `scores.txt`
- Visual and audio assets in `images/` and `sounds/`

##🛠️ Stack

- Language: C++ (C++11 compatible)
- Framework: SFML 2.5 (graphics, window, audio, network, system)
- Build system: CMake (requires CMake 3.10+)

## Repository layout

```
CMakeLists.txt        # CMake project file (copies images/ and sounds/ into build dir)
CMakePresets.json     # Optional CMake presets
CMakeSettings.json    # Visual Studio CMake settings
main.cpp              # Game implementation and entry point
Theme.h               # UI/theme colors and constants
images/               # Image assets (tiles, enemy, font, power-ups)
sounds/               # Sound assets (sfx)
README.md             # This file
```

## Requirements

- A C++ compiler (g++, clang, or MSVC) supporting C++11
- CMake 3.10 or newer
- SFML 2.5 (graphics, window, audio, network, system)

On Debian/Ubuntu:
```bash
sudo apt update
sudo apt install build-essential cmake libsfml-dev
```

On Windows: install SFML and use an MSVC or MinGW toolchain compatible with your compiler. The included `CMakePresets.json` may help with Visual Studio.

## Build and run

Shortest path (out-of-source build):

```bash
git clone https://github.com/tahreem7926/Xonix.git
cd Xonix
mkdir build && cd build
cmake ..
cmake --build . --config Release
# Run the produced executable (name: xonix)
./xonix      # Linux/macOS
xonix.exe    # Windows (from build output folder)
```

If your CMake supports presets:
```bash
cmake --preset default
cmake --build --preset default
```

Note: CMakeLists.txt copies the `images/` and `sounds/` folders into the build directory so the executable can find assets at runtime.

##🎮 Controls

Single-player (Player 1)
- Arrow keys — move
- Right Shift — use power-up (if available)
- Esc — open pause / game menu

Two-player (Player 2)
- W/A/S/D — move
- Left Shift — use power-up

Menus: mouse-driven (click buttons).

##👾 Gameplay details

- Draw trails to enclose and capture territory. Enemies moving through a trail will kill the player who built it.
- Capturing tiles grants points; special reward logic and power-ups are implemented in the code.
- Difficulty modes change number/speed/behavior of enemies; the Continuous mode periodically adds enemies.
- The game persists the top 5 high scores in `scores.txt`. The game will create this file if it doesn't exist.

## Files created at runtime

- scores.txt — stores top-5 high scores (score and time). The game reads and writes this file automatically.

## License
MIT
---

What I did: I reviewed the repository files (main.cpp, Theme.h, CMakeLists.txt) and used them to craft the README above with accurate build instructions, controls, and file layout. Next step: paste this content into your README.md in the repo (or tell me if you want a different tone, extra sections like screenshots or a LICENSE snippet, or a shortened/expanded version).
