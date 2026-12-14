#include "GameController.hpp"

#include "Configuration.hpp"
#include "raylib.h"
#include "raymath.h"

int GameController::Run()
{
    enemies.reserve(level.EnemySpawnCenters().size());
    otherEnemyBounds.reserve(level.EnemySpawnCenters().size());
    for (Vector2 spawn : level.EnemySpawnCenters())
    {
        enemies.emplace_back(spawn);
    }
    InitWindow(Configuration::ScreenWidth, Configuration::ScreenHeight, "Dim Dungeons - Lighting Test");
    if (!IsWindowReady())
    {
        return 1;
    }

    if (!lighting.Initialize())
    {
        CloseWindow();
        return 1;
    }

    SetTargetFPS(Configuration::TargetFps);
    while (!WindowShouldClose())
    {
        RunFrame();
    }

    lighting.Shutdown();
    CloseWindow();
    return 0;
}

GameController::InputState GameController::PollInput()
{
    InputState input;
    input.movement = {
        static_cast<float>(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
        static_cast<float>(IsKeyDown(KEY_S) - IsKeyDown(KEY_W)),
    };
    input.toggleLocalLight = IsKeyPressed(KEY_F);
#ifdef DIM_DUNGEONS_DEV_CONTROLS
    input.toggleFullBright = IsKeyPressed(KEY_F1);
    input.toggleOverview = IsKeyPressed(KEY_F2);
    input.togglePerformance = IsKeyPressed(KEY_F3);
    input.testStun = IsKeyPressed(KEY_F4);
#endif
    return input;
}

void GameController::RunFrame()
{
    const InputState input = PollInput();
    const float frameTime = GetFrameTime();
    player.Update(input.movement, frameTime, level.Solids());
    light.Update(frameTime, input.toggleLocalLight);

    if (input.toggleFullBright)
    {
        debug.fullBright = !debug.fullBright;
    }
    if (input.toggleOverview)
    {
        debug.overview = !debug.overview;
    }
    if (input.togglePerformance)
    {
        debug.performance = !debug.performance;
    }

    const Vector2 playerCenter = player.Center();
    for (EnemyAI &enemy : enemies)
    {
#ifdef DIM_DUNGEONS_DEV_CONTROLS
        if (input.testStun && Vector2DistanceSqr(enemy.Center(), playerCenter) <=
                                  Configuration::EnemyDetectionRadius * Configuration::EnemyDetectionRadius)
        {
            enemy.Stun();
            continue;
        }
#endif
        otherEnemyBounds.clear();
        // Earlier enemies have already moved, and later enemies still occupy their old bounds.
        for (const EnemyAI &other : enemies)
        {
            if (&other != &enemy)
            {
                otherEnemyBounds.push_back(other.Bounds());
            }
        }
        enemy.Update(playerCenter, frameTime, level, otherEnemyBounds);
    }

    renderer.Draw(level, player, enemies, light, lighting, ui, debug);
}
