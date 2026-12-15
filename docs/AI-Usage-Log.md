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

## 2026-12-14 — Milestone 5, Enemy AI and Pathfinding

- **Tool** — OpenAI Codex
- **Task** — Add one reusable native enemy with dormant, chasing, patrolling, and stunned states.
- **Prompt summary** — Use proximity and solid-rectangle line of sight for detection, tile-based A* for navigation, shared world collision for movement, and the existing light mask to conceal enemies.
- **Changes made** — Added tile ID 4 and two test-room spawns. Enemies record the last visible player position, investigate it after losing detection, and then cycle through short reachable patrol routes. Chase searches are reused while the destination tile stays the same and throttled to 0.25 seconds when it changes. The enemy can finish a route at the player's precise position within the goal tile. The renderer draws enemies beneath the light mask and shows state labels in developer full-bright mode.
- **Design decisions** — Dormant and stunned enemies report harmless contact. F4 is a developer-only stun test that affects enemies within 128 world units even through walls and spends no light. It exercises stun recovery before Flash is implemented.
- **Verification** — Native Debug builds passed with developer controls enabled and disabled. Temporary checks covered zero and multiple spawns, perimeter validation, dormant detection and wall occlusion, pursuit, last-known-position investigation, patrol and reacquisition, stun recovery, four-way routes and unreachable goals, search cadence, same-tile approach, collision, light drain and depletion, and the render order, camera application, HUD, and conditional labels. The desktop launch reached raylib startup but timed out before an interactive check. Visual playtesting and balance remain outstanding. The diff whitespace check passed.

### Milestone 5 follow-up — Corner navigation

- **Issue and root cause** — A stationary player near a wall corner reproduced 69 Chasing/Patrolling transitions in 200 updates at 60 Hz. Each visibility change immediately cleared the route, and the next A* route started by steering the enemy back to its current tile center. That reversal crossed the visibility boundary again.
- **Correction** — Added a configurable 0.5-second detection grace period. Enemies pursue the last visible position through brief interruptions and retain their route when changing from chase to investigation. New routes skip the starting tile center only if a swept clearance check passes for the full enemy body. Blocked movement invalidates the route and retries after the existing cooldown. The A* search and shared collision resolution were preserved.
- **Verification** — The same stationary-player fixture reached the player with zero state transitions in 200 updates. Headless checks also covered 30, 60, and 120 Hz movement, collision, renewed detection resetting the grace timer, sustained detection loss, hidden-player position isolation, patrol reacquisition, dormant activation, stun recovery, and recovery after an injected blocked move or failed path search. Native Debug build and `git diff --check` passed. See the multi-enemy follow-up below for manual verification.

### Milestone 5 follow-up — Multi-enemy collision and local avoidance

- **Issue and root cause** — Manual playtesting confirmed the corner oscillation was resolved and exposed a separate overlap issue. Enemy movement considered only environmental rectangles, so multiple enemies could occupy the same space.
- **Correction** — Update enemies in spawn order and use each peer's latest bounds as temporary movement obstacles. Reuse the same axis-resolved collision pass for both sets of obstacles. Enemies probe short detours to either side and yield when neither fits. Temporary contact preserves the current tile route. Detour retries use the existing 0.25-second interval, so no new gameplay configuration was added. Sight, lighting, A*, and player movement still use only environmental geometry.
- **Verification** — Native Debug builds passed with developer controls on and off. Headless scenarios covered convergence, single-file traffic, opposing traffic, dormant and stunned blockers, movement after a blocker cleared, independent detection loss, and the original corner regression. Checked for enemy and wall overlap after each update. A stationary corridor blocker held an enemy for 600 updates without another A* search, and the enemy resumed on the same route when the blocker cleared. A four-enemy Debug test averaged about 0.05 ms per simulated frame on this Mac, including harness checks and excluding rendering. Player movement, light drain, headless lighting pass and developer overlay checks, and `git diff --check` passed. Opposing traffic can remain stopped in a corridor too narrow to pass.
- **Manual verification** — I personally launched and playtested the updated enemy implementation. Verified enemy pursuit, patrolling, navigation around environmental obstacles, and separation between multiple enemies. The previously observed state oscillation and enemy overlap issues no longer appeared during manual playtesting.
- **Design decision** — Retain independent enemy behavior with physical separation and basic local avoidance. Accept narrow-corridor navigation limitations within the reduced scope of the prototype and account for them during level design.
- **Control design decision** — Retain F4 as a temporary developer-only stun control. Introduce Spacebar for the actual Flash ability and E for Reveal during Milestone 6A.

## 2026-12-14 — Milestone 6A, Flash and Reveal

- **Tool** — OpenAI Codex
- **Task** — Add the approved player-facing Flash and Reveal abilities for SRS FR-05 and FR-06, using the existing shared resource and affordability rules.
- **Changes made** — Spacebar spends 10 units for a 128-unit Flash with a 0.3-second fading burst and a five-second stun. E spends 25 units for five seconds of full-room lighting and overview. Flash uses the same environmental visibility test as enemy detection. Removed the temporary F4 stun and added HUD controls, low-light indicators, and a Reveal countdown. F1–F3 remain available.
- **Design decisions** — Existing timers advance before input is applied. Flash is purchased first when both keys are pressed and newly stunned enemies skip the movement update on the activation frame. Both effects run independently of the remaining balance after purchase. During Reveal or developer full-bright, only Flash is composited additively so the burst still respects wall occlusion over the otherwise visible room.
- **Verification** — Native Debug builds passed with developer controls enabled and disabled. Automated checks covered costs, repeat rejection, range, walls, intervening enemies, stun and recovery, resource depletion, concurrent effects, continued light drain, and player movement at zero. Headless draw checks verified camera and mask changes and restoration, passive glow, HUD, and independence from developer labels. Enemy collision, pathfinding, and the prior corner and separation regressions passed. The desktop smoke test reached raylib startup but timed out before interactive verification. The diff whitespace check passed.
- **Manual verification** — I personally launched and playtested Flash and Reveal. Verified the player-facing controls, shared light expenditure, enemy stunning, temporary full-room illumination and camera overview, and restoration of normal gameplay after the abilities expire. No significant issues were observed during initial manual playtesting.

## 2026-12-14 — Milestone 6B, Core Gameplay Loop

- **Tool** — OpenAI Codex
- **Task** — Implement the playable native loop with shared light and life, contact damage, branching room progression, terminal screens, and restart.
- **Changes made** — Added 15-unit contact damage, 1.5 seconds of player-wide immunity with pink feedback, and a four-state session. Four grayboxed room files define a shortcut and a detour that converge on the final exit. Room transitions preserve light, cumulative drain, local illumination, immunity, and developer flags. They clear temporary ability effects and replace enemies. Restart resets the run using the same graphics resources.
- **Design decision** — Zero light ends the run immediately, including after a successful ability purchase. Each frame checks drain first, processes Flash before Reveal and enemy movement, and resolves contact damage before exits. Milestone 6B revises depletion behavior in FR-13 and FR-14 and extends FR-10 to cover the unified life balance. The requirements revision is documented separately from the original SRS.
- **Verification** — Native Debug builds passed with developer controls enabled and disabled. Headless session checks covered 15-unit hits, immunity and sustained contact, Flash protection, all four defeat paths, same-frame defeat precedence, both branches, carried and reset state, and restart after victory and defeat. Every exit was reachable on the supplied tilemaps. The executable rejected a room missing its secondary exit. Ability, enemy navigation and separation, and headless rendering regressions passed. The automated desktop smoke test timed out during window initialization. The diff whitespace check passed.
- **Manual verification** — I personally launched and playtested the complete gameplay loop. Confirmed that enemy contact deducts 15 light units, the player turns pink during damage immunity, and repeated damage respects the 1.5-second immunity period. Verified both branching routes, persistence of light between rooms, and termination of Reveal during room transitions. Confirmed that complete light depletion triggers SIGNAL LOST, reaching the final exit triggers SIGNAL RESTORED, and pressing R successfully restarts the campaign. No significant functional issues were observed during manual acceptance testing.

## 2026-12-15 — Milestone 7, Final Level Design and Gameplay Balancing

- **Tool** — ChatGPT and OpenAI Codex
- **Task** — Integrate the four approved campaign tilemaps and verify the existing gameplay on the larger layouts.
- **Design and provenance** — The layouts were collaboratively designed using ChatGPT, converted into the existing numeric tilemap format, and validated programmatically before integration. Boot Sector introduces exploration and enemy detection. Corrupted Cache is the shorter, riskier route. Memory Banks is the longer maze with separated encounters. Output Terminal combines navigation, resource management, and enemy pressure for the final challenge.
- **Changes made** — Imported all four archived room files byte for byte, including the two approved wall openings in Memory Banks. Preserved the separate mechanical test map, campaign routing, and existing gameplay parameters. Balance changes await manual playtesting.
- **Verification** — Native Debug builds passed with developer controls enabled and disabled. All four files loaded through the existing campaign loader. Dimensions, solid borders, spawn and exit counts, and four-way reachability passed validation. All nine enemies initialized and reached an adjacent target, and scripted crowd updates found no overlap with walls or peers. Headless checks covered both routes, resource carryover, victory, defeat, restart, and camera, lighting, shadow, and ability passes. CPU-only enemy updates averaged about 0.016 ms per frame across the new rooms versus 0.005 ms on the grayboxes. Mocked draw passes took 0.010–0.012 ms per frame on the new layouts. The desktop smoke test timed out during window initialization, so actual frame rate, live visuals, and encounter balance remain unverified.

### Milestone 7 follow-up — Playtesting and balancing

- **Playtesting feedback** — Both campaign routes were manually verified after integration. An external playtester provided feedback on difficulty and player awareness of the branching routes.
- **Approved changes** — Local illumination now spends one light unit per three accumulated seconds, and Reveal lasts three seconds at the same 25-light cost. The HUD shows the four campaign room names. Boot Sector labels identify the shorter route with more enemies and the longer route with fewer enemies.
- **Implementation decision** — Draw the exit labels in screen space near their tiles at a fixed text size. During ordinary play, a label requires an on-screen exit, enough local or Flash light, and clear line of sight. Reveal displays both labels. The archived room geometry and enemy placement remain byte-for-byte unchanged.
- **Verification** — Native Debug builds passed with developer controls enabled and disabled. Headless checks verified three-second drain, partial timing across toggles and room transitions, Reveal cost and countdown, both campaign routes, all room names, label visibility before entry and during Reveal, and suppression in darkness and behind walls. The desktop smoke test timed out during window initialization. Live label readability and the revised difficulty await manual playtesting. The diff whitespace check passed.

### Milestone 7 follow-up — Final balancing and exit communication

- **Playtesting findings** — The three-second illumination drain encouraged more conservative resource management. The alternative routes encouraged different spending strategies, and Boot Sector's contextual exit labels made the branching choice clearer. Increasing enemy density remains a consideration after further playtesting.
- **Approved changes** — Reduced Reveal from 3.0 to 2.5 seconds to emphasize reconnaissance. Kept its 25-unit cost and the three-second light drain. Rooms 2 and 3 now label their exits OUTPUT TERMINAL, and Room 4 labels its exit ESCAPE GATEWAY.
- **Implementation decision** — Reused the existing exit visibility checks and label renderer. Labels try nearby screen-space positions to avoid the player and stay clear of the HUD. The approved geometry and enemy placements still match the archive byte for byte.
- **Verification** — Native Debug builds passed with developer controls enabled and disabled. Headless checks covered the revised Reveal duration and countdown, exit labels before entry and during Reveal, darkness and wall occlusion, both campaign routes, resource persistence, defeat, victory, and restart. The diff whitespace check passed.
- **Manual verification** — I personally playtested the revised campaign and confirmed that both alternative routes remain completable. Verified the revised light consumption interval, 2.5-second Reveal duration, contextual exit labels, and improved label positioning.
- **Playtesting observations** — The increased local illumination consumption rate encourages more conservative resource management. The alternative routes support different strategies, allowing players to balance enemy encounters against navigational complexity.
- **Design decision** — Retain the current room layouts, enemy populations, and gameplay configuration for the initial release. Additional difficulty adjustments may be considered following further playtesting of the polished game.

## 2026-12-15 — Milestone 8, Environmental Textures

- **Tool** — OpenAI Codex
- **Asset provenance** — The project owner supplied the AI-generated floor, wall, primary exit, and secondary exit PNGs in `Dim-Dungeons-Tiles.zip`. Integrated all four files byte for byte after validating their 32 × 32 dimensions.
- **Implementation** — The renderer loads four tile textures once after window creation, uses nearest-neighbor filtering, and draws each visible tile at its existing 32 × 32 world bounds. Both spawn tile types use the floor texture. The lighting mask still composites after the environment. Startup reports an invalid asset by path and releases any textures already loaded. Normal shutdown releases textures before closing the window.
- **Verification** — Native Debug builds passed with developer controls enabled and disabled. Raylib decoded all four PNGs in a headless check. Mocked graphics calls verified tile mapping, dimensions and placement, filtering, culling, mask order, Flash and Reveal, and cleanup after successful and failed initialization. The desktop smoke test timed out before interactive verification, so real GPU upload and visual appearance await manual playtesting. The diff whitespace check passed.

### Milestone 8 follow-up — Illuminated wall surfaces

- **Manual observation** — The environmental textures loaded and displayed correctly. Nearby wall textures were hard to see even with local illumination on.
- **Cause and correction** — The renderer correctly drew the wall texture before compositing. The previous shadow triangles began at the light-facing edges and reduced the wall itself to ambient brightness. The wall texture also has lower median luminance than the floor (28 versus 39 out of 255). Projecting from the far edges lets exposed walls retain the existing radial light while keeping the shadow beyond each wall. No textures, light settings, or gameplay geometry changed.
- **Verification** — A headless fixture reproduced the old self-shadow. Geometry and mocked draw tests verified exposed wall illumination, concealed walls, hard shadows behind obstacles, unchanged radial light passes, and the Flash-only mask. Native Debug builds passed with developer controls enabled and disabled. `git diff --check` passed. The corrected wall appearance still needs manual visual verification.

### Milestone 8 follow-up — Continuous wall shadows

- **Issue and root cause** — Manual playtesting found discontinuities between neighboring wall tiles. The far-edge projection treated shared tile boundaries as places where light left a solid wall.
- **Correction** — Build a separate shadow boundary cache when a level loads. Shared tile edges cancel, and contiguous boundaries with the same solid side merge. Project shadows from ray-exit edges of these boundaries using the existing light mask; the wall textures and per-tile collision rectangles remain in use.
- **Verification** — Compared more than 340,000 projected shadow samples against an independent ray-versus-wall-union check across straight walls, rectangles, L-shaped walls, corners, and separated obstacles. The checks covered passive glow, local light, and Flash, including exposed and concealed wall surfaces. Mocked renderer checks covered textured draws and Reveal compositing. Native builds passed with developer controls enabled and disabled, and `git diff --check` passed. The corrected appearance awaits manual visual playtesting.

### Milestone 8 follow-up — Wall illumination refinement

- **Playtest finding** — Continuous shadows improved lighting between adjacent tiles. The brighter exposed walls reduced the perceived depth and atmosphere.
- **Experiment** — Set the configurable wall illumination multiplier to 0.25. The existing mask blends ordinary wall light toward the unchanged ambient baseline, keeping one quarter of the passive and local light above that baseline. The pass preserves mask opacity and runs before Flash and shadow projection. Reveal and developer full-bright bypass it.
- **Verification** — Native builds passed with developer controls enabled and disabled. Headless checks verified blend factors, ambient preservation, the Flash-only path, texture compositing, and the continuous-shadow geometry across straight walls, clusters, corners, and separated obstacles. `git diff --check` passed. Visual approval remains pending before character sprite integration.

### Milestone 8 follow-up — Player sprite integration

- **Asset provenance** — The artwork originated from the project owner's Bright Pixel Player sheet. AI assisted with the four directional poses and preparation for runtime coloration. Integrated the production 80 × 20 PNG byte for byte. The up-facing pose is intentionally eyeless, as supplied.
- **Implementation** — The renderer loads the sheet once with point filtering and draws the selected 20 × 20 frame after the light mask. Facing follows directional input with horizontal priority for diagonals. Idle and room transitions preserve facing, and a new run starts facing right. The renderer interpolates the three light color anchors and applies bright red during existing damage immunity. Tinting preserves the black eyes.
- **Verification** — Raylib decoded the PNG and the frame pixel check confirmed the supplied pose order. Headless render checks covered frame selection, idle and spawn placement behavior, tint anchors and interpolation, immunity, post-mask drawing, texture cleanup, and invalid dimensions. Campaign and native build checks passed with developer controls enabled and disabled. The diff whitespace check passed. Live sprite appearance and contrast at low light await manual visual playtesting.

### Milestone 8 follow-up — Floppy disk enemy sprites

- **Asset provenance** — The enemy artwork originated with the project owner's floppy disk sprite sheet. AI assisted in adapting pixels into four directional orientations and dormant, patrolling, chasing, and stunned variants. The expressions, silhouettes, and colors communicate state while preserving the original character design. Integrated the supplied 80 × 80 RGBA sheet byte for byte.
- **Implementation** — The renderer loads and validates one shared point-filtered texture. Facing follows actual displacement after collision and favors horizontal motion on diagonals. Stationary enemies retain their facing. The renderer explicitly maps each AI state to its sheet row and draws the frame at the existing bounds before compositing the light mask.
- **Verification** — Native builds passed with developer controls enabled and disabled. Headless rendering checks verified all 16 source rectangles, neutral tint, draw order, cleanup and invalid dimensions, Flash changing artwork immediately, and stun recovery. Gameplay checks covered independent directions, a blocked enemy retaining its facing, navigation, separation, contact damage, and campaign progression. `git diff --check` passed. On-screen readability and lighting await manual visual playtesting.

### Milestone 8 follow-up — Enemy visual scale

- **Playtesting observation** — The player and floppy disk sprites rendered successfully, but the enemy appeared smaller and less imposing despite having the same physical dimensions as the player.
- **Experiment** — Added `EnemyRenderSize` at 24 world units. The sprite draws centered on the enemy's existing 20 × 20 physical bounds, extending two units on each side. Source frames, point filtering, lighting, and gameplay behavior are preserved.
- **Verification** — A headless draw check verified 20 × 20 source frames and centered 24 × 24 destination rectangles across the sprite states and directions. The native build and `git diff --check` passed.
- **Manual verification** — The project owner verified both character sprites and accepted their directional rendering and visual state feedback. The enemy initially appeared smaller than the player despite sharing the same 20 × 20 physical dimensions. Manual playtesting confirmed the larger sprite provides better visual presence.
- **Design decision** — Adopt 24 × 24 as the final enemy presentation size, centered on the existing 20 × 20 collision bounds. Sprite frames, lighting, and gameplay balance remain unchanged.
- **HUD correction and verification** — Reserved space for the widest Flash and Reveal hints so both LOW warnings fit without moving adjacent hints. Headless checks verified spacing and panel containment at and around both affordability thresholds. Final native Debug builds passed with developer controls enabled and disabled, and `git diff --check` passed. The adjusted HUD still awaits an on-screen check.

### Milestone 8 — Visual acceptance

- **Manual verification** — I personally launched and playtested the revised visual implementation. Confirmed successful integration of the environmental textures, continuous wall shadow geometry, directional player sprites, light-based player coloration, red damage feedback, and directional enemy sprites representing their behavioral states.
- **Playtesting observations** — Reducing wall illumination to 25% provided a satisfactory compromise between environmental readability, perceived physical depth, and the intended survival-horror atmosphere. Increasing the enemy's rendered dimensions to 24 × 24 world units improved its visual presence relative to the player.
- **Design decision** — Accept the current artwork and lighting configuration for the initial release. Preserve the existing collision geometry and gameplay balancing. Additional artwork, animations, and visual improvements may be considered after submission.
