#pragma once

#include "Campaign.hpp"
#include "EnemyAI.hpp"
#include "GameState.hpp"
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
    /// Run or schedule the session and return a nonzero status on startup failure.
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
        bool begin = false;
        bool restart = false;
    };

    static InputState PollInput();
    void RunFrame();
    void ShutdownGraphics();
    void UpdatePlaying(const InputState &input, float elapsed);
    void LoadRoom(RoomId destination);
    void StartRun();
    bool CheckDefeat();

    GameState state = GameState::Title;
    RoomId room = RoomId::Introduction;
    LevelHandler level = Campaign::LoadRoom(room);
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
