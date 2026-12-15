#pragma once

#include "GameState.hpp"
#include "raylib.h"

#include <array>
#include <vector>

struct DebugView;
struct LevelLayout;
class EnemyAI;
class LevelHandler;
class LightingHandler;
class LightResource;
class LightAbilities;
class PlayerHandler;
class UIHandler;

/// Coordinates the world, light mask, player, and screen-space UI passes.
class Renderer
{
public:
    Renderer() = default;
    Renderer(const Renderer &) = delete;
    Renderer &operator=(const Renderer &) = delete;

    /// Load tile textures after the graphics context is ready.
    bool Initialize();

    /// Release tile textures before closing the graphics context.
    void Shutdown();

    /// Render one frame without changing gameplay state.
    void Draw(const LevelHandler &level, const PlayerHandler &player, const std::vector<EnemyAI> &enemies,
              const LightResource &light, const LightAbilities &abilities,
              const LightingHandler &lighting, const UIHandler &ui, const DebugView &debug, int room) const;

    void DrawScreen(const UIHandler &ui, GameState state, int remainingLight) const;

private:
    static Camera2D ViewCamera(const LevelLayout &level, Vector2 playerCenter, bool overview);
    void DrawRoom(const LevelLayout &level, Camera2D camera) const;

    std::array<Texture2D, 6> tileTextures{};
    Texture2D playerTexture{};
    Texture2D enemyTexture{};
};
