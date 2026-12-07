# Dim-Dungeons

A 2D survival-horror game prototype developed for CSS 490: Theory of Game Design.

The player controls a luminous pixel navigating a dark, malfunctioning computer while managing limited light for exploration and defense.

## Prototype level

Run `./build/dim-dungeons` from the repository root. The game reads
`assets/levels/test_room.txt` on startup. Edit the file and relaunch to try a
new layout without rebuilding.

The first line contains the width and height in tiles. Each following line
contains one row of space-separated tile IDs. Use `0` for floor, `1` for a
solid tile, `2` for the single player spawn, and `3` for an exit marker.
The perimeter must be solid. The exit marker is walkable.

Tiles measure 32 × 32 world units. Tile `(column, row)` starts at
`(column * 32, row * 32)`. To find the tile at a world position, divide
each coordinate by 32 and round down.

For a future Emscripten build, pass
`--preload-file assets/levels@/assets/levels` at link time from the repository
root. Serve the generated asset data file alongside the browser build so the
same relative level path resolves in Emscripten's virtual filesystem.

## Developer visualization

- **F1** toggles full-bright rendering. F still controls local illumination and
  its light drain continues normally.
- **F2** toggles a centered full-level overview. Press it again to restore the
  player-following camera and its configured zoom (2× by default).
- **F3** toggles an FPS and frame-time readout. Frame time is shown in
  milliseconds below the top-right developer indicator.

All three controls start off and can be used together. An indicator in the
top-right corner shows when full-bright or overview is active. To compile out
the developer controls, configure with `-DDIM_DUNGEONS_DEV_CONTROLS=OFF`.

## Native code organization

`GameController` owns the game session and coordinates each frame.
`LevelHandler` loads the map and provides solid rectangles for
`PlayerHandler` and `Collision` to resolve movement. `LightResource` owns
light balance and drain timing. `Renderer` sets the camera and coordinates
the world, light mask, player, and screen-space UI passes.
`LightingHandler` owns the light textures and `UIHandler` draws the HUD and
overlays. Shared settings live in `src/Configuration.hpp`.
