# Dim-Dungeons

A 2D survival-horror game prototype developed for CSS 490: Theory of Game Design.

The player controls a luminous pixel navigating a dark, malfunctioning computer while managing limited light for exploration and defense.

## Prototype level

Run `./build/dim-dungeons` from the repository root. The game reads
`assets/levels/test_room.txt` on startup. Edit the file and relaunch to try a
new layout without rebuilding.

The first line contains the width and height in tiles. Each following line
contains one row of space-separated tile IDs. Use `0` for floor, `1` for a
solid tile, `2` for the single player spawn, `3` for an exit marker, and
`4` for an enemy spawn. The perimeter must be solid. Exit and spawn tiles
are walkable. A map may contain zero or more enemy spawns.

Tiles measure 32 × 32 world units. Tile `(column, row)` starts at
`(column * 32, row * 32)`. To find the tile at a world position, divide
each coordinate by 32 and round down.

For a future Emscripten build, pass
`--preload-file assets/levels@/assets/levels` at link time from the repository
root. Serve the generated asset data file alongside the browser build so the
same relative level path resolves in Emscripten's virtual filesystem.

## Prototype enemies

Enemies start dormant. When the player comes within 64 world units and
has a clear line of sight, they wake and pursue using four-way A*. Awakened
enemies detect the player within 128 units when sight is clear. After losing
sight or range, they investigate the last known position and patrol nearby
reachable tiles. Contact consequences are reserved for a later milestone.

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

- **WASD** moves the player. **F** toggles local illumination.
- **Spacebar** spends 10 light units on Flash. The 0.3-second burst stuns
  enemies within 128 world units for five seconds when there is clear line
  of sight. Walls block Flash. A successful burst spends light even when
  it hits no enemies.
- **E** spends 25 light units on Reveal. For five seconds, the camera shows
  the entire lit room while movement, enemies, and ordinary light drain continue.

Flash and Reveal share the light meter and can run together. Each ability
rejects another activation while its visual effect is active. The controls
at the bottom show **LOW** when an ability is unaffordable.

## Native code organization

`GameController` owns the game session and coordinates each frame.
`LevelHandler` loads the map and provides solid rectangles for
`PlayerHandler` and `Collision` to resolve movement. `LightResource` owns
light balance and drain timing. `Renderer` sets the camera and coordinates
the world, light mask, player, and screen-space UI passes.
`LightingHandler` owns the light textures and `UIHandler` draws the HUD and
overlays. Shared settings live in `src/Configuration.hpp`.
