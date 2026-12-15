#include "GameController.hpp"

#include "Configuration.hpp"
#include "raylib.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <cstdio>
#include <exception>
#endif

#include <algorithm>
#include <utility>

int GameController::Run()
{
    InitWindow(Configuration::ScreenWidth, Configuration::ScreenHeight, "Dim Dungeons");
    if (!IsWindowReady())
    {
        return 1;
    }

    if (!lighting.Initialize())
    {
        CloseWindow();
        return 1;
    }

    if (!renderer.Initialize())
    {
        lighting.Shutdown();
        CloseWindow();
        return 1;
    }

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop_arg([](void *context)
    {
        auto &game = *static_cast<GameController *>(context);
        try
        {
            game.RunFrame();
        }
        catch (const std::exception &error)
        {
            emscripten_cancel_main_loop();
            game.ShutdownGraphics();
            std::fprintf(stderr, "Dim Dungeons: %s\n", error.what());
        }
        catch (...)
        {
            emscripten_cancel_main_loop();
            game.ShutdownGraphics();
            std::fprintf(stderr, "Dim Dungeons: unexpected browser frame error\n");
        }
    }, this, 0, false);
#else
    SetTargetFPS(Configuration::TargetFps);
    try
    {
        while (!WindowShouldClose())
        {
            RunFrame();
        }
    }
    catch (...)
    {
        ShutdownGraphics();
        throw;
    }

    ShutdownGraphics();
#endif
    return 0;
}

void GameController::ShutdownGraphics()
{
    renderer.Shutdown();
    lighting.Shutdown();
    CloseWindow();
}

GameController::InputState GameController::PollInput()
{
    InputState input;
    input.movement = {
        static_cast<float>(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
        static_cast<float>(IsKeyDown(KEY_S) - IsKeyDown(KEY_W)),
    };
    input.toggleLocalLight = IsKeyPressed(KEY_F);
    input.flash = IsKeyPressed(KEY_SPACE);
    input.reveal = IsKeyPressed(KEY_E);
    input.begin = IsKeyPressed(KEY_ENTER);
    input.restart = IsKeyPressed(KEY_R);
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

    if ((state == GameState::Title && input.begin) ||
        ((state == GameState::Defeat || state == GameState::Victory) && input.restart))
    {
        StartRun();
    }
    else if (state == GameState::Playing)
    {
        UpdatePlaying(input, GetFrameTime());
    }

    if (state == GameState::Playing)
    {
        renderer.Draw(level, player, enemies, light, abilities, lighting, ui, debug, static_cast<int>(room));
    }
    else
    {
        renderer.DrawScreen(ui, state, light.Remaining());
    }
}

void GameController::LoadRoom(RoomId destination)
{
    LevelHandler nextLevel = Campaign::LoadRoom(destination);
    std::vector<EnemyAI> nextEnemies;
    nextEnemies.reserve(nextLevel.EnemySpawnCenters().size());
    for (Vector2 spawn : nextLevel.EnemySpawnCenters())
    {
        nextEnemies.emplace_back(spawn);
    }
    otherEnemyBounds.clear();
    otherEnemyBounds.reserve(nextEnemies.size());
    level = std::move(nextLevel);
    enemies = std::move(nextEnemies);
    room = destination;
    player.PlaceAtSpawn(level.SpawnCenter());
    abilities.Reset();
}

void GameController::StartRun()
{
    LoadRoom(RoomId::Introduction);
    player = PlayerHandler(level.SpawnCenter());
    light.Reset();
    state = GameState::Playing;
}

bool GameController::CheckDefeat()
{
    if (light.Remaining() == 0)
    {
        abilities.Reset();
        state = GameState::Defeat;
        return true;
    }
    return false;
}

void GameController::UpdatePlaying(const InputState &input, float elapsed)
{
    // Age prior effects and charge local light before processing this frame's actions.
    light.Update(elapsed, input.toggleLocalLight);
    if (CheckDefeat())
    {
        return;
    }
    player.AdvanceImmunity(elapsed);
    abilities.Update(elapsed);
    player.Update(input.movement, elapsed, level.Solids());
    const Vector2 playerCenter = player.Center();

    {
        std::vector<EnemyAI *> flashTargets;
        if (input.flash)
        {
            flashTargets = abilities.TryFlash(light, playerCenter, enemies, level.Solids());
            if (CheckDefeat())
            {
                return;
            }
        }
        if (input.reveal)
        {
            abilities.TryReveal(light);
            if (CheckDefeat())
            {
                return;
            }
        }

        for (EnemyAI &enemy : enemies)
        {
            // A new stun starts now, so the previous frame's elapsed time cannot shorten it.
            if (std::find(flashTargets.begin(), flashTargets.end(), &enemy) != flashTargets.end())
            {
                continue;
            }
            otherEnemyBounds.clear();
            for (const EnemyAI &other : enemies)
            {
                if (&other != &enemy)
                {
                    otherEnemyBounds.push_back(other.Bounds());
                }
            }
            enemy.Update(playerCenter, elapsed, level, otherEnemyBounds);
        }
    }

    // Resolve at most one harmful contact before testing any exit.
    for (const EnemyAI &enemy : enemies)
    {
        if (enemy.CanHarm() && CheckCollisionRecs(player.Bounds(), enemy.Bounds()) && player.RegisterHit())
        {
            light.TakeDamage(Configuration::EnemyContactDamage);
            if (CheckDefeat())
            {
                return;
            }
            break;
        }
    }

    for (const auto &exit : level.Exits())
    {
        if (CheckCollisionPointRec(playerCenter, exit.bounds))
        {
            const RoomId destination = Campaign::Destination(room, exit.type);
            if (destination == RoomId::Victory)
            {
                state = GameState::Victory;
            }
            else
            {
                LoadRoom(destination);
            }
            return;
        }
    }
}
