#pragma once

#include "raylib.h"

struct DebugView;
struct LevelLayout;
class LevelHandler;
class LightingHandler;
class LightResource;
class PlayerHandler;
class UIHandler;

/// Coordinates the world, light mask, player, and screen-space UI passes.
class Renderer
{
public:
    /// Render one frame without changing gameplay state.
    void Draw(const LevelHandler &level, const PlayerHandler &player, const LightResource &light,
              const LightingHandler &lighting, const UIHandler &ui, const DebugView &debug) const;

private:
    static Camera2D ViewCamera(const LevelLayout &level, Vector2 playerCenter, bool overview);
    static void DrawRoom(const LevelLayout &level, Camera2D camera);
};
