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
- **Verification** — CMake Debug configure and build succeeded. A temporary assertion harness checked diagonal normalization, equal free-space travel at 30 and 120 updates per second, perimeter and obstacle blocking, diagonal sliding, clearing a corner, and large displacements. The executable reached raylib startup and remained running for the two-second smoke test. Interactive keyboard input and window rendering were not verified.
