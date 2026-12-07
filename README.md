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

For the browser build, rebuild after editing a level to refresh the packaged
assets, then reload the page.

## Developer visualization

- **F1** toggles full-bright rendering. F still controls local illumination and
  its light drain continues normally.
- **F2** toggles a centered full-level overview. Press it again to restore the
  player-following camera and its configured zoom (2× by default).

Both modes start off and can be used together. An indicator in the top-right
corner shows which modes are active. To compile out the developer controls,
configure with `-DDIM_DUNGEONS_DEV_CONTROLS=OFF`.

## WebAssembly build

Use CMake 3.20 or later and Emscripten SDK **7.0.3**. The commands below assume
the SDK is installed at `~/Projects/emsdk` and are run from the repository root.
Activate the SDK environment before building so its bundled Python and Node
are available. The first configure downloads the checksum-pinned raylib 5.5
sources. The web build compiles them for WebGL 1 with Emscripten's GLFW backend.

```sh
source "$HOME/Projects/emsdk/emsdk_env.sh"
emcc --version
export EM_CACHE="$PWD/build-web/emscripten-cache"
emcmake cmake -S . -B build-web -DCMAKE_BUILD_TYPE=Debug -DDIM_DUNGEONS_DEV_CONTROLS=ON
cmake --build build-web --parallel 4
"$EMSDK_PYTHON" -m http.server 8000 --bind 127.0.0.1 --directory build-web
```

Open `http://127.0.0.1:8000/`. Serve `index.html`, `index.js`, `index.wasm`,
and `index.data` together. Emscripten preloads the level files into its virtual
filesystem at `/assets/levels` before the game starts. Use
`-DDIM_DUNGEONS_DEV_CONTROLS=OFF` on the configure command and rebuild to
disable F1 and F2.

The native build uses Homebrew raylib through `pkg-config`. Configure it
without the Emscripten toolchain in the separate `build` directory.
