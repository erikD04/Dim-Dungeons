# Dim Dungeons — AI Usage Log

This document records AI assistance used during
development of Dim Dungeons.

## Entry Template

Date:
Tool:
Task:
Prompt:
Changes made:
Verification:

## 2026-12-06 — Milestone 1, Player Movement and Collision

- **Tool** — OpenAI Codex
- **Task** — Implement SRS FR-1, FR-8, and FR-9 in the local prototype.
- **Prompt summary** — Use continuous, frame-rate-independent WASD movement with normalized diagonals. Build a grayboxed room with rectangular perimeter walls and one obstacle. Keep speed adjustable and handle diagonal collisions and large frame times.
- **Changes made** — Added normalized input scaled by frame time, a tunable player speed, and a room whose drawn rectangles also serve as collision geometry. Movement clamps each axis to the nearest blocking face and subdivides long displacements to preserve diagonal wall and corner behavior.
- **Verification** — CMake Debug configure and build succeeded. A temporary assertion harness checked diagonal normalization, equal free-space travel at 30 and 120 updates per second, perimeter and obstacle blocking, diagonal sliding, clearing a corner, and large displacements. The executable reached raylib startup and remained running for the two-second smoke test.
- **Manual verification** — I personally launched the application on my MacBook Air M2 and verified WASD movement, collision with perimeter walls and the interior obstacle, and successful window rendering. The application initialized and closed successfully.

## 2026-12-06 — Milestone 2A, Dynamic Lighting Foundation

- **Tool** — OpenAI Codex
- **Task** — Implement ambient darkness, passive glow, and toggleable local illumination under SRS FR-02, FR-03, FR-04, FR-13, NFR-01, NFR-02, and NFR-04.
- **Prompt summary** — Use a raylib 5.5 render texture and light mask to illuminate the existing room. Set ambient brightness to 2%, use 12- and 48-world-unit linear gradients centered on the player, and toggle local light with F. Preserve movement and collision and defer occlusion and resource consumption.
- **Changes made** — Used raylib's official top-down lighting example as a reference for the mask pass. Added separately tunable ambient brightness, radii, and light strengths. The mask adds two opaque grayscale gradients over ambient and multiplies the result into room RGB. The player marker draws after the room is lit. Local illumination starts off.
- **Verification** — Native CMake Debug configure and build passed. Temporary headless assertions checked a raylib-generated gradient, toggle state across a simulated hold and second press, mask size and position after movement, blend pass order, cleanup on normal exit and setup failures, and movement and collision regressions. The GPU pixel-readback test timed out during macOS window initialization, leaving interactive input and visual rendering unverified. The WebAssembly build was not tested.
- **Manual verification** — I personally launched and tested the dynamic lighting implementation. Verified that local illumination follows the player, reveals environmental obstacles, and can be toggled during gameplay. However, I found that the initial 48-world-unit illumination radius was too restrictive for navigation.

## 2026-12-06 — Local illumination radius playtest

- **Tool** — OpenAI Codex
- **Prompt summary** — Increase the local illumination radius from 48 to 96 world units for an isolated navigation playtest before changing falloff.
- **Changes made** — Updated the local radius constant to 96. The approved FR-04 radius remains 48 world units in the SRS.
- **Verification** — The native Debug rebuild and diff whitespace check passed.
- **Manual verification** — Increasing the illumination radius from 48 to 96 world units substantially improved navigation while preserving the intended dark atmosphere. I could more easily identify obstacles and anticipate movement.
- **Balance experimentation** — Experimented with ambient brightness values between 2% and 5%. Retained 4% as the current prototype configuration. Final ambient brightness will be reevaluated following motherboard tileset integration.
- **Requirements deviation** — The 96-world-unit local illumination radius is an experimental departure from SRS v1.0 FR-04, informed by manual playtesting.

## 2026-12-06 — Milestone 2B, Light Occlusion

- **Tool** — OpenAI Codex
- **Task** — Implement SRS FR-15 using the existing collision rectangles to block local illumination and passive glow.
- **Prompt summary** — Project hard shadows from rectangle edges, preserve the lighting and movement settings, and keep the existing mask pipeline. Use the raylib 5.5 Top Down Lights example as a reference.
- **Changes made** — Selected rectangle edges facing the light using a cross product. Scaled each edge away from the light center so the entire far edge clears the largest enabled light radius. Drew the projected triangles as opaque ambient brightness after the radial gradients, so overlaps keep the same ambient level. The existing render target and player draw order remained sufficient. The 96-world-unit experimental radius remains in use.
- **Verification** — Native CMake Debug configure and build passed. A temporary headless harness compared projected coverage to segment–rectangle intersections from 14 light positions at both radii. It checked edge and corner alignment, adjacent perimeter walls, overlapping shadows, ambient overwrite and blend order, the simulated F-key sequence, movement and collision, and normal-exit resource cleanup. The desktop launch reached raylib startup but did not finish window initialization before the smoke-test timeout. The automated run did not verify on-screen shadows, live controls, or the browser build.
- **Manual verification** — I personally launched and tested the application. Verified that solid environmental objects block illumination, shadows respond dynamically to player movement, and gradual radial light falloff is preserved. Light occlusion was tested around the interior obstacle and its corners.
- **Balance experimentation** — During manual playtesting, I noticed that shadow transitions occurred very quickly when rounding corners. I experimented with player movement speeds of 90, 130, and 150 world units per second, compared to the original value of 180. At 90, movement felt too slow despite improving the visual pacing of the shadows. At 150, rapid shadow transitions remained a concern. Approximately 130 provided a better balance between responsiveness and visual pacing.
- **Design findings** — Movement speed may influence gameplay beyond navigation. Players may be able to evade, bait, or juke enemies through their understanding of enemy behavior and environmental geometry. This possibility will be explored during enemy AI and level design development.
- **Design decision** — Retain shadow projection and hard shadows. Establish 130 world units per second as the provisional player movement speed, subject to further evaluation after enemy behavior and level design are implemented.

## 2026-12-06 — Milestone 3, Light Resource and HUD

- **Tool** — OpenAI Codex
- **Task** — Implement timed local-light consumption, a shared light balance, and the gameplay meter for SRS FR-04, FR-07, and FR-10 through FR-14.
- **Prompt summary** — Start at 100 units and spend one per five seconds of accumulated local illumination. Pause the timer across toggles, prevent overspending and regeneration, and keep passive glow and movement available at depletion. Draw a top-left LIGHT label, percentage, and gold meter outside the environmental lighting pass.
- **Changes made** — Added tunable capacity, cost, and interval constants. The shared spending function rejects invalid or unaffordable costs. The frame update charges elapsed time to the previous lighting state, processes all affordable elapsed intervals, and applies the toggle before rendering. The HUD uses the current balance for both its fill and percentage. The experimental 96-unit local radius remains in use.
- **Verification** — Native CMake Debug configure and build and the diff whitespace check passed. A temporary headless harness verified cumulative time across toggles, no drain while off, multiple elapsed intervals, invalid and unaffordable spending, depletion and blocked reactivation, displayed percentages and bar widths, and movement and collision. The desktop smoke test reached raylib startup and timed out before window initialization completed. Five-second HUD discoverability for first-time players and WebAssembly remain unverified.
- **Manual verification** — I personally launched and tested the application. Verified that the light meter updates during active illumination, resource consumption pauses when illumination is disabled, and partially accumulated consumption time is preserved across illumination toggles. The HUD remains clearly visible independently of environmental lighting. I also tested complete resource depletion, confirming that active illumination automatically disables at 0% and cannot be reactivated by pressing F. The player remains visible after depletion.
- **Balance observations** — The initial consumption rate of one unit every five seconds felt potentially too slow during manual playtesting.
- **Design decision** — Retain the current consumption rate until enemy behavior, light-based abilities, and test levels have been implemented. Resource consumption will be balanced in the context of level length, encounter difficulty, and the overall gameplay experience.

## 2026-12-06 — Milestone 4A, Tilemap and Level Loading

- **Tool** — OpenAI Codex
- **Task** — Replace the hard-coded test room with a validated external 32 × 32 tilemap while preserving movement, lighting, the light resource, and HUD.
- **Prompt summary** — Load integer tile IDs from a text file, center the player on the spawn tile, and reuse solid tile rectangles for collision and hard shadows. Render a walkable exit marker and document future browser asset packaging.
- **Changes made** — Added `LevelLayout` and `LevelHandler` and a 24 × 14 test map with perimeter walls, corridors, a spawn, and an exit marker. The native prototype reads the map from the repository root on startup. The README documents the format and future Emscripten preload path.
- **Verification** — Native CMake Debug configure and build passed. Temporary checks covered invalid and missing files, external edits picked up without recompiling, spawn and rectangle coordinates, exit reachability, continuous movement and collision, shadow geometry on generated walls, resource depletion, and HUD values. The desktop smoke test timed out during window initialization. The WebAssembly build remains unverified.
- **Manual verification** — I personally launched and tested the tile-based environment. Verified that continuous player movement, environmental collision, local illumination, dynamic shadow projection, resource consumption, and HUD rendering remain functional within the new environment. The placeholder exit marker renders at its designated location but does not yet trigger level progression.
- **Design decision** — Retain the 32 × 32 world-unit tile dimensions and external integer-based text-file representation. The current environment will serve as a mechanical testing ground rather than a finalized level. Camera following and zoom will be introduced in Milestone 4B.

## 2026-12-06 — Milestone 4B, Camera and Debug Visualization

- **Tool** — OpenAI Codex
- **Task** — Add a bounded 2× follow camera and independent full-bright and full-level overview controls.
- **Prompt summary** — Introduce a player-following camera with a configurable 2.0 zoom factor, preserve world-space collision and lighting, and keep the HUD in screen coordinates. Implement independent full-bright and full-level overview developer controls without modifying gameplay state.
- **Changes made** — The camera tracks the player's center, clamps to the map on large axes, and centers small axes. Overview fits the map using the smaller viewport-to-map ratio. The camera transforms tiles, player, gradients, and shadow triangles consistently. The viewport-sized mask composites in screen space before the player and fixed HUD are drawn. F1 skips the mask passes while normal light drain continues. The CMake developer-controls option gates F1, F2, and their indicator.
- **Verification** — Native Debug builds passed with developer controls enabled and disabled. Temporary headless checks covered raylib camera transforms, boundary clamping, small and mixed-size levels, overview fit and restoration, matching camera transforms for the room and lighting, screen-space HUD and mask, debug mode combinations, and continued collision, light consumption, and depletion. The automated desktop smoke test timed out during window initialization. WebAssembly remains unverified.
- **Manual verification** — I personally launched and tested the application. Verified camera following, boundary handling, lighting and shadow alignment, stationary HUD rendering, and preservation of existing movement, collision, and light resource functionality. Tested the full-bright and full-level overview controls independently and simultaneously, confirming that normal gameplay rendering can be restored.
- **Playtesting observations** — The introduction of the player-following camera substantially improved the intended atmosphere of the game. Despite retaining the same placeholder environment, the restricted viewport made the environment feel larger and reinforced the sensation of being trapped within an unfamiliar computer.
- **Design decision** — Retain the 2.0 camera zoom as the current prototype configuration. Preserve the developer visualization controls to facilitate future level design, asset integration, and enemy behavior testing.

## 2026-12-06 — Milestone 4C, WebAssembly Compatibility and Build Pipeline

- **Tool** — OpenAI Codex
- **Task** — Build and serve the existing prototype locally as WebAssembly while preserving the native build and gameplay.
- **Prompt summary** — Verify the installed Emscripten SDK against raylib 5.5, use a separate build directory, preload external levels, and share the frame logic between desktop and browser.
- **Changes made** — Verified Emscripten 7.0.3 with a scratch raylib 5.5 compile and link. Added a checksum-pinned WebGL 1 build of raylib for the web target, enabled C++ exceptions, and preloaded levels at their existing paths. Desktop and browser now share one frame function. The browser schedules it with Emscripten and keeps its state alive after startup. Documented local build and serving commands in the README.
- **Verification** — The native Debug build and the web Debug builds with developer controls enabled and disabled passed. The WebAssembly link used its own raylib archive, and the packaged level matched the source bytes. A localhost Chrome smoke test verified sustained animation callbacks with the standard scheduler. A separate automated Chrome test used synthetic input, timer-driven frames, and an accelerated clock to check movement, collision, lighting and shadows, the HUD, light drain and depletion, and both developer configurations. A malformed packaged map produced the expected caught C++ error. The healthy runs produced no application console errors. The default HTML shell requested an optional favicon that returned 404, and WebGL pixel readback produced test-only performance warnings. Automated coverage was limited to Chrome.
- **Toolchain setup** — Installed Emscripten SDK 7.0.3 on macOS ARM64. The initial installation encountered a Python syntax compatibility issue because the system Python version was 3.9.6. Installed Python 3.13.18 through Homebrew and configured the Emscripten installer to use it. Successfully compiled and executed a standalone C++ Hello World program in a web browser before integrating WebAssembly into Dim Dungeons.
- **Manual verification** — I personally launched and tested Dim Dungeons through a local HTTP server in a web browser. Verified that the existing level, movement, collision, lighting, shadow projection, camera, light resource, HUD, and developer visualization controls remained functional. I subsequently launched and tested the native macOS application, confirming that the WebAssembly integration did not introduce any apparent functional regressions.
- **Performance observations** — During manual playtesting, I noticed that the browser version felt less smooth than the native application. The cause has not yet been established. Potential factors include compilation optimization, browser frame scheduling, graphics overhead, and display scaling.
- **Performance experimentation** — Compared the Debug and Release WebAssembly builds through manual playtesting. No substantial improvement in perceived smoothness was observed after enabling compiler optimizations. Further performance evaluation will be conducted using an FPS and frame-time indicator.
- **Design decision** — Preserve both native and WebAssembly build targets using a shared gameplay implementation. Prioritize completing the core gameplay mechanics before introducing substantial performance optimizations.
- **Architectural decision** — Conclude Milestone 4C as a successful WebAssembly proof of concept. Preserve the implementation on a separate Git branch rather than integrating it into main. Continue native development while refactoring the architecture and completing the core gameplay mechanics. Browser support will subsequently be integrated into the newer architecture using the knowledge acquired during this milestone.

## 2026-12-07 — Milestone 4D, Architectural Refactoring and Documentation

- **Tool** — OpenAI Codex
- **Task** — Refactor the native prototype along the boundaries in the Development View and add an F3 performance overlay.
- **Prompt summary** — Extract gameplay, presentation, and game management in three stages. Preserve the existing algorithms, configuration, rendering order, and developer controls. Keep the WebAssembly proof of concept on its separate branch.
- **Changes made** — Moved shared tunables into `Configuration.hpp`. Split level, player, collision, and resource responsibilities from rendering, lighting, and UI. `GameController` now owns the session, polls input, and runs each frame from the native loop. F3 displays FPS and frame time in milliseconds beneath the developer mode indicator. Updated the build source list and documented component ownership and comment conventions.
- **Verification** — The native Debug build and targeted regression checks passed after each stage. The final build and headless checks passed with developer controls enabled and disabled. Tests covered level validation and spawn, continuous movement and collision, cumulative light drain and depletion, camera transforms and clamping, shadow drawing, render order, the HUD and F1 through F3, and graphics cleanup on successful and failed initialization. The real executable reported a missing level file as expected. The automated desktop smoke test timed out during macOS window initialization. The diff whitespace check passed.
- **Manual verification** — I personally launched and tested the refactored native application. Existing movement, environmental rendering, lighting, dynamic shadows, light resource consumption, camera behavior, and developer visualization controls appeared to remain functional. Tested the newly introduced F3 performance overlay, which displayed approximately 59 FPS and a frame time of 16.98 milliseconds during one observation.
- **Architectural decision** — Retain GameController as the central coordinating component, with separate classes for player management, level loading, rendering, UI, lighting, and light resource management. Consolidate input collection into GameController, camera functionality into Renderer, and shadow projection into LightingHandler. Preserve reusable collision functionality as a stateless utility.
- **Documentation decision** — Adopt concise one- or two-line documentation comments for meaningful class and function interfaces, supplemented by explanatory inline comments for non-obvious algorithms. Centralize shared gameplay parameters in Configuration.hpp.
- **Playtesting observations** — During testing, I noticed that dynamic shadow projection creates the impression of physical depth despite the environment being entirely two-dimensional. This effect may contribute to the visual atmosphere of the finished game. Future artwork integration will consider the relationship between visual assets, collision geometry, and light occlusion.
- **Coding-style pass** — Audited all 18 C++ source and header files and added Allman braces to 43 control-flow bodies. Documented the brace convention and the exception for concise single-line getters in `AGENTS.md`. Verified that the source changes added only brace lines. The native Debug rebuild and `git diff --check` passed.
