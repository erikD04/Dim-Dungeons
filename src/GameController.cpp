#include "GameController.hpp"

#include "Configuration.hpp"
#include "raylib.h"

int GameController::Run()
{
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

    renderer.Draw(level, player, light, lighting, ui, debug);
}
