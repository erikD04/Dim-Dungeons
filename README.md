# Dim-Dungeons

A 2D survival-horror game prototype developed for CSS 490: Theory of Game Design.

The player controls a luminous pixel navigating a dark, malfunctioning computer while managing limited light for exploration and defense.

## Prototype level

Build the native macOS target with CMake and raylib 5.5 available via `pkg-config`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

Run `./build/dim-dungeons` from the repository root. Press **Enter** on the
title screen to begin. The campaign loads `assets/levels/room_1.txt` through
`room_4.txt` as you progress. Edit a room file and reload the room to try
a new layout without rebuilding. `assets/levels/test_room.txt` remains
available as a separate mechanical test map.

The first line contains the width and height in tiles. Each following line
contains one row of space-separated tile IDs. Use `0` for floor, `1` for a
solid tile, `2` for the single player spawn, `3` for a primary exit,
`4` for an enemy spawn, and `5` for a secondary exit. The perimeter must be solid. Exit and spawn tiles
are walkable. A map may contain zero or more enemy spawns.

Tiles measure 32 × 32 world units. Tile `(column, row)` starts at
`(column * 32, row * 32)`. To find the tile at a world position, divide
each coordinate by 32 and round down.

## Browser release

The web build was tested with Emscripten **7.0.3** and Python **3.13.18** on
macOS ARM64. CMake builds a checksum-pinned raylib 5.5 with its WebGL 1 backend.
Source the installed SDK first, then run these commands from the repository root.

```sh
source "$HOME/Projects/emsdk/emsdk_env.sh"
emcc --version
export EM_CACHE="$PWD/build-web/emscripten-cache"
emcmake cmake -S . -B build-web -DCMAKE_BUILD_TYPE=Release -DDIM_DUNGEONS_DEV_CONTROLS=OFF
cmake --build build-web --parallel 4
"$EMSDK_PYTHON" -m http.server 8000 --bind 127.0.0.1 --directory build-web
```

Open `http://127.0.0.1:8000/`, click the canvas if it lacks keyboard focus,
and press **Enter**. The browser version requires a keyboard and WebGL support.
Launch it through HTTP so the browser can fetch the WebAssembly and asset files.
Automated browser verification covered desktop Chrome. Safari and Firefox still
await verification.

CMake preloads `assets/levels/*.txt` and `assets/textures/*.png` at their
existing paths in the virtual filesystem. Rebuild after changing an asset.
Serve the HTML, JavaScript, WebAssembly, and data files together.

### itch.io package

```sh
(cd build-web && cmake -E tar cf Dim-Dungeons-itch.zip --format=zip index.html index.js index.wasm index.data)
```

Set **Kind of project** to **HTML**, upload `build-web/Dim-Dungeons-itch.zip`,
and select **This file will be played in the browser**. Use an **800 × 450**
embed. Preview the draft before making it public. [itch.io HTML5 upload guide](https://itch.io/docs/creators/html5)

Record the project's AI-assisted assets in the project page's AI Disclosure
section. Artwork and adaptation details are in the AI usage log. [itch.io disclosure guidelines](https://itch.io/docs/creators/quality-guidelines#ai-disclosure)

## Prototype enemies

Enemies start dormant. When the player comes within 64 world units and
has a clear line of sight, they wake and pursue using four-way A*. Awakened
enemies detect the player within 128 units when sight is clear. After losing
sight or range, they investigate the last known position and patrol nearby
reachable tiles. Harmful contact costs 15 light units and briefly turns the
player pink during 1.5 seconds of damage immunity.

Enemies occupy space in every state. They can sidestep one another in open
areas and wait when a corridor is too narrow to pass. Enemy bodies do not
block the player's movement, sight checks, or light. Dormant and stunned
enemies cannot harm the player.

## Developer visualization

- **F1** toggles full-bright rendering. F still controls local illumination and
  its light drain continues normally. Full-bright also shows enemy state labels.
- **F2** toggles a centered full-level overview. Press it again to restore the
  player-following camera and its configured zoom (2× by default).
- **F3** toggles an FPS and frame-time readout. Frame time is shown in
  milliseconds below the top-right developer indicator.

The visualization toggles start off and can be used together. An indicator in the
top-right corner shows when full-bright or overview is active. To compile out
the developer controls, configure with `-DDIM_DUNGEONS_DEV_CONTROLS=OFF`.

## Player controls

- **WASD** moves the player. **F** toggles local illumination, which consumes
  one light unit per three accumulated seconds.
- **Spacebar** spends 10 light units on Flash. The 0.3-second burst stuns
  enemies within 128 world units for five seconds when there is clear line
  of sight. Walls block Flash. A successful burst spends light even when
  it hits no enemies.
- **E** spends 25 light units on Reveal. For 2.5 seconds, the camera shows
  the entire lit room while movement, enemies, and ordinary light drain continue.

Flash and Reveal share the light meter and can run together. Each ability
rejects another activation while its visual effect is active. The controls
at the bottom show **LOW** when an ability is unaffordable.

## Campaign and life

Light is both ability energy and life. Reaching zero from drain, an ability
purchase, or enemy contact immediately ends the run. The blue primary exit
in Room 1 leads to the dangerous shortcut, and the green secondary exit leads
to the safer detour. Both routes lead to Room 4, where the final exit wins
the run. Transitions carry over light and immunity. Press **R** on either
result screen to restart.

Light an exit to read its label before entering. Boot Sector marks
**SHORTCUT** and **DETOUR**, both branch rooms point to **OUTPUT TERMINAL**,
and the final room marks the **ESCAPE GATEWAY**. Reveal displays exit labels
in the room overview. The HUD shows the current room name.

| Room | Name | Size | Enemies | Design purpose |
| --- | --- | --- | --- | --- |
| 1 | Boot Sector | 20 × 14 | 1 | Introduces exploration, darkness, detection, evasion, and light management. |
| 2 | Corrupted Cache | 20 × 14 | 3 | Offers a shorter, riskier route with more enemy pressure. |
| 3 | Memory Banks | 28 × 20 | 2 | Offers a longer maze with separated encounters and opportunities to use Reveal. |
| 4 | Output Terminal | 26 × 18 | 3 | Tests navigation, light management, and defensive decisions before the final exit. |

The layouts were collaboratively designed using ChatGPT, converted to the
existing numeric tilemap format, and validated programmatically before
integration. Playtesting found that the three-second light drain encourages
more conservative resource use, the two routes reward different spending
strategies, and exit labels make the choice clearer. Reveal now lasts
2.5 seconds to emphasize reconnaissance. Higher enemy density remains a
possibility after further playtesting.

## Native code organization

`GameController` owns the game session and coordinates each frame.
`LevelHandler` loads the map and provides solid rectangles for
`PlayerHandler` and `Collision` to resolve movement. `LightResource` owns
light balance and drain timing. `Renderer` sets the camera and coordinates
the world, light mask, player, and screen-space UI passes.
`LightingHandler` owns the light textures and `UIHandler` draws the HUD and
overlays. Shared settings live in `src/Configuration.hpp`.
