# RAITH Arcade

One C++ arcade launcher, many games. RAITH is the engine; this repository is the application.

## Linux

Requires Git, PlatformIO, a C++17 compiler and SDL3 development libraries.

```sh
git clone https://github.com/vincentteuben/arcade.git
cd arcade
pio run -e linux
.pio/build/linux/program
```

Click or touch **Hello World**, then **Back** to return to the launcher. Close the window to quit.
The first build fetches the pinned RAITH revision and its dependencies automatically.

## Develop a game

Edit `src/games/hello_world.cpp` or add a new game in `src/games/`.
The launcher lives in `src/launcher.cpp`. Its game registry selects a game by its frame callback.
The RAITH host calls `frame(raith::Game& game)` each frame.

```cpp
#include "raith_game.h"

void hello_world(raith::Game& game)
{
    game.clear(raith::Black);
    game.text(100, 260, "Hello World!", 48, raith::White);
}
```

Games use RAITH's public C++ API, never SDL or a second renderer. All colors are 0xRRGGBBAA.
The launcher reserves a small Back button at the bottom of the screen and supplies the same game object to each game.

`scripts/raith.py` pins RAITH to `cf14e68f115d8d3f5ddd5e6767cfb7ee6c3490ca`, the native Hello World revision.
The build reuses the upstream RAITH SDL host, game facade and dependency scripts, without modifying RAITH.
Only the Linux target and headless framebuffer test are provided initially; ATUM-based deployment and the other targets are not yet integrated.

## Test

```sh
pio test -e test_arcade
```

The test renders the actual launcher and Hello World using RAITH, checks framebuffer pixels,
simulates touch navigation in both directions and checks that a held touch cannot reopen or close a screen repeatedly.
