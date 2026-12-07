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
