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

Click or touch a game, then **Back** to return to the launcher. Close the window to quit.

| Game | Controls |
| --- | --- |
| Hello World | Development reference |
| Pong | Drag the left paddle or hold UP/DOWN; first to seven |
| Frogger | Hold or tap the four direction buttons; guide five frogs home |
| Pac-Man | Tap a direction to steer; collect pellets and avoid ghosts |
| Space Invaders | LEFT/RIGHT and FIRE, or drag along the bottom of the field to move and fire |
| Ninja Chess | Timo edition: tap a piece and a highlighted square. Play white against the computer or choose 2 players. Includes castling, en passant, four promotion choices, checkmate and draws. |
| IRIE | Pure RASTA pixel surf: drag in the playfield or hold LEFT/RIGHT, catch green leaf tokens and dodge coconuts. Keep the combo alive; tap AGAIN after a wipeout. |
| Blockworld (2026) | First-person voxel sandbox. Drag the view to look; LEFT/FWD/RIGHT/REV move; select a material at the top; MINE/PLACE edit the block under the crosshair. The world resets when reopened. |
| KNOTS | Marielle edition: drag a colored rope pin to a vacant socket (or tap a pin then a socket). Untangle every rope, use HINT for a reversible step toward a solution, RESET to retry, NEXT for a new level. |
| Doekie Test Park | Pick a rail icon, tap one of eight track columns, then press the green play triangle. Doekie alone rides. Fix failed tracks and retry. The brick icon toggles free build; the next icon advances after a successful puzzle. |
| PRISM (2026) | Tap tiles to rotate clockwise; connect every node to the amber source and align every link. HINT rotates one tile toward a solution; RESET retries; NEXT unlocks a new procedural sector. |

The games are original C++ toy implementations. The retro titles are inspired by arcade classics; PRISM is a modern, procedurally generated light-network puzzle with animated neon graphics. They advance per rendered frame. Each entry starts a fresh game. Game acceptance is manual; existing infrastructure smoke tests remain.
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
The build reuses the pinned RAITH game facade and dependency scripts without modifying RAITH. The native host boots the independent RAITH kernel through pinned ATUM (d2ada88328e58b2dc6575d9a066e4eb950cc0cc9); the game remains a C++ caller callback. On web the same C++ application is a separately compiled WASM module. The presenter crops the 800x480 logical framebuffer from the existing 1280x720 RAITH kernel without drawing graphics.

## Four required ATUM targets + Windows bonus

| Target | Start |
| --- | --- |
| NULL | `sh build.sh null` (CMake, headless framebuffer and navigation acceptance) |
| Ubuntu | `pio run -e linux`, then `.pio/build/linux/program` |
| Windows (optional) | Extract the ATUM-RAITH-ARCADE-win64 CI artifact and run START-ARCADE.cmd; or `sh build.sh windows` in UCRT64 with CMake, Ninja, SDL3 and Python |
| iPad | In a-Shell: `sh build.sh ipad`, open http://localhost:8080 and explicitly install arcade.atum once |
| LLM | `Boot github.com/vincentteuben/arcade` (see [llms.txt](llms.txt)) |

Web artifacts are published to atum-dist only after CI passes. A successful CI test is not physical device acceptance. iPad and LLM require an actual WASM/IndexedDB-capable host. After the first explicit installation, Boot stored reads the verified package. No automatic storage writes. The iPad script retrieves the published distribution rather than compiling C++ on iPad. Native storage lives alongside the executable.

All routes compile the same src/launcher.cpp and src/games/*.cpp. No duplicate game implementation.

## Test

```sh
pio test -e test_arcade
```

The test renders the actual launcher and Hello World using RAITH, checks framebuffer pixels,
simulates touch navigation in both directions and checks that a held touch cannot reopen or close a screen repeatedly.

### Blockworld provenance

Blockworld is a new, original Minecraft-inspired sandbox, not a port of Minecraft or the old PocketOS application. The current PocketOS RC1 archive and available historical source paths were inspected; the original Minecraft app was not located. Blockworld uses a compact procedural voxel world and ray traversal, with RAITH rectangle and text primitives for presentation. No external graphics or engine changes.

### IRIE — One pixel, one love

IRIE uses the pinned upstream RASTA rasterizer (including Vincent's TISNATOS system bitmap font) on a write-through 200x120 logical pixel surface, scaled 4x into the same RAITH framebuffer. No vector text, KEHMRA drawing, external assets, or separate framebuffer in this game. The shared launcher and other games still use their existing graphics. Touch is supplied by the existing RAITH API. No audio API is exposed by this pinned game facade.

### Ninja Chess — Timo edition

Original ninja-themed chess using the same RAITH rectangle and text primitives on every target. Choose COMPUTER or 2 PLAYERS to start a new match. Computer plays black with a shallow material/position search, not a grandmaster engine. The game automatically declares threefold repetition and the fifty-move rule instead of requiring a player claim. No network, external assets or changes to the runtime. Doekie is an original stylized mascot inspired by the conversation.

### KNOTS — Marielle edition

Original geometric rope puzzle inspired by a photo, not a port of an existing game. Deterministic solvable levels scramble disjoint pairs using legal moves; locked pins remain fixed. Crossing detection includes overlapping and touching segments. Warm wood-and-rope graphics use RAITH primitives only. No timer, purchases, ads, external assets or runtime changes.

## CrowPanel ESP32-S3 (800×480 multitouch)

```sh
pio run -e crowpanel -t upload
pio device monitor -e crowpanel
```

This target uses the physically accepted RAITH backend at
[363ba67](https://github.com/vincentteuben/raith/commit/363ba67931a6d73a2fa74a786148957aefe8af32)
([accepted/crowpanel-touch](https://github.com/vincentteuben/raith/tree/accepted/crowpanel-touch)),
including the corrected GT911 coordinate mapping, 10 MHz RGB565 scanout
and the pinned ESP32-S3 ATUM backend. The upstream Xtensa kernel builder
runs unchanged; the same Arcade launcher and all eleven games are compiled
as the application callback. No game code or launcher changes. Other
targets keep their existing dependency pins. No touch crosshair overlay
in Arcade. Actual gameplay performance and responsiveness need physical
acceptance, especially for the more expensive vector and voxel games.
CI checks compilation and the existing infrastructure test, not gameplay.
For manual acceptance: open Hello World, return to the menu, open KNOTS
(Marielle edition), drag a rope pin, and return using Back.

### Doekie Test Park — Timo edition

Original 2D toy coaster builder. Four editable starter puzzles, unlimited free construction, six rail types plus erase, visual feedback and a loop piece unlocked after the first successful puzzle (always available in free build). Doekie is an indestructible cloth mascot; failures are gentle cartoon tumbles, not injuries. Timo never rides. Toy speed and height rules are deliberately simplified, not a real coaster simulation. Uses only RAITH rectangles and limited text; idle build screens are retained. The ride advances per rendered frame. No private photos, paid content, network, external assets or runtime changes. Progress is session-only and resets when reopening the game. Manual device acceptance remains required.
