# Dim Dungeons — Development Instructions

## Project Overview

Dim Dungeons is a 2D top-down survival-horror game developed for CSS 490: Theory of Game Design at the University of Washington Bothell.

The player is a luminous entity attempting to escape a corrupted computer while managing a finite light resource. The intended experience emphasizes uncertainty, vulnerability, exploration, resource management, and learning through repeated attempts.

The game is about escaping with limited resources, not defeating every enemy.

## Technology

- C++20
- raylib
- Local desktop development on macOS
- Eventual desktop browser deployment through WebAssembly
- Keyboard and mouse input

## Build and Verification

The project uses CMake.

Configure:
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug

Build:
cmake --build build

Run:
./build/dim-dungeons

Do not change the build system or introduce new dependencies
without discussing the reason first.

## Sources of Truth

Consult the documentation in the `docs/` directory before implementing functionality:

- Software Requirements Specification v1.0
- System Context Diagram
- Development View Diagram
- Lighting State Transition Diagrams

The SRS defines required behavior. Architectural diagrams describe proposed organization and responsibilities, not mandatory class hierarchies.

Do not silently resolve open design decisions or modify approved requirements.

The lighting mechanics are central to the intended player
experience. Do not simplify, remove, or substitute their
required behavior solely for implementation convenience.

If a requirement is technically difficult, explain the
problem and propose alternatives before changing the design.

## Native Architecture

- Keep `main.cpp` to the entry point and application-level error reporting. `GameController` owns the components, collects input, and coordinates initialization, frame execution, and shutdown.
- `LevelHandler` owns the validated tile layout and exposes solid rectangles for both collision and lighting. `PlayerHandler` owns player bounds and delegates collision resolution to the stateless `Collision` namespace.
- `LightResource` owns light balance and drain timing. Keep it independent of rendering and input APIs.
- `GameController` owns the title, playing, defeat, and victory states and resolves depletion before room progression. `Campaign` maps exits to validated room definitions. `LightResource` is also the player's life balance, while `PlayerHandler` owns damage immunity.
- `LightAbilities` owns activation rules and effect timers and spends through `LightResource`. Flash applies stuns through `EnemyAI` and shares the environmental visibility test with enemy detection. Render Reveal independently of developer visualization flags.
- `GameController` owns enemy instances and supplies current peer bounds for movement. `EnemyAI` owns detection, encounter state, and waypoint following. `Pathfinding` searches the tile layout. Keep peer bounds out of sight tests, lighting, path searches, and player collision.
- `Renderer` owns camera calculations and the rendering pass order. `LightingHandler` owns the light textures and private shadow projection. Initialize those textures after opening the window and release them before closing it. `UIHandler` draws the HUD and developer overlays in screen space.
- Keep shared tunables in `Configuration.hpp` and algorithm-specific constants in their implementation files. Use raylib and raymath directly for shared geometry and mathematics.
- Prefer concise `///` comments on public interfaces. Document units, assumptions, return values, or lifecycle requirements when they are not obvious. Use ordinary inline comments to explain non-obvious algorithms.

## C++ Coding Style

- Require explicit braces for every `if`, `else if`, `else`, `for`, `while`, and `do-while` body, including single-statement bodies.
- Use Allman style for blocks, with opening and closing braces on separate lines. Concise single-line getters in headers may remain on one line.

## Development Approach

- Develop iteratively, one milestone at a time.
- Inspect existing code before proposing structural changes.
- Preserve working functionality where possible.
- Prefer simple, readable implementations over unnecessary abstractions.
- Maintain separation of concerns without overengineering.
- Use placeholder assets and grayboxed environments during early development.
- Keep gameplay parameters adjustable without modifying underlying logic.
- Do not implement future features unless explicitly requested.

## Collaboration

The project owner is a computer science student who wants to understand and review the implementation.

For each development task:

1. Explain the proposed approach.
2. Identify relevant requirements and affected files.
3. Implement only the agreed scope.
4. Compile and test the changes where possible.
5. Summarize the implementation and explain significant technical decisions.
6. Identify limitations, assumptions, and any deviations from the requirements.

Do not proceed to the next milestone without the project owner's approval.

## Version Control

- Preserve existing user changes.
- Keep changes focused on the current task.
- Do not commit or push changes without explicit authorization.
- Report build failures and unresolved issues accurately.

## Academic Documentation

Record significant AI-assisted implementation tasks, prompts, decisions, and methods in the project's AI usage log to support the course's documentation requirements.
