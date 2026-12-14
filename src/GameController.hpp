#pragma once

#include "EnemyAI.hpp"
#include "LevelHandler.hpp"
#include "LightAbilities.hpp"
#include "LightResource.hpp"
#include "LightingHandler.hpp"
#include "PlayerHandler.hpp"
#include "Renderer.hpp"
#include "UIHandler.hpp"

/// Owns the native game components and coordinates their frame updates.
class GameController
{
public:
    /// Run the desktop session and return a nonzero status on startup failure.
    int Run();

private:
    struct InputState
    {
        Vector2 movement{};
        bool toggleLocalLight = false;
        bool toggleFullBright = false;
        bool toggleOverview = false;
        bool togglePerformance = false;
        bool flash = false;
        bool reveal = false;
    };

    static InputState PollInput();
    void RunFrame();

    LevelHandler level{"assets/levels/test_room.txt"};
    PlayerHandler player{level.SpawnCenter()};
    LightResource light;
    LightAbilities abilities;
    std::vector<EnemyAI> enemies;
    std::vector<Rectangle> otherEnemyBounds;
    LightingHandler lighting;
    Renderer renderer;
    UIHandler ui;
    DebugView debug;
};
