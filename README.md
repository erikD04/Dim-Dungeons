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
