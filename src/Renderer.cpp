#include "Renderer.hpp"

#include "Configuration.hpp"
#include "EnemyAI.hpp"
#include "LevelHandler.hpp"
#include "LightAbilities.hpp"
#include "LightResource.hpp"
#include "LightingHandler.hpp"
#include "PlayerHandler.hpp"
#include "UIHandler.hpp"

#include <algorithm>
#include <cmath>

namespace
{
    void DrawEnemy(const EnemyAI &enemy, [[maybe_unused]] bool fullBright)
    {
        Color color{52, 52, 52, 255};
        switch (enemy.State())
        {
            case EnemyState::Dormant:
                break;
            case EnemyState::Chasing:
                color = RED;
                break;
            case EnemyState::Patrolling:
                color = ORANGE;
                break;
            case EnemyState::Stunned:
                color = BLUE;
                break;
        }

        DrawRectangleRec(enemy.Bounds(), color);
#ifdef DIM_DUNGEONS_DEV_CONTROLS
        if (fullBright)
        {
            constexpr const char *labels[] = {"Dormant", "Chasing", "Patrolling", "Stunned"};
            const char *label = labels[static_cast<int>(enemy.State())];
            constexpr int FontSize = 10;
            const Vector2 position = enemy.Position();
            DrawText(label, static_cast<int>(position.x), static_cast<int>(position.y) - FontSize, FontSize, RAYWHITE);
        }
#endif
    }

    float FollowAxis(float playerPosition, float levelSize, float visibleSize)
    {
        if (levelSize <= visibleSize)
        {
            return levelSize / 2;
        }

        const float halfVisible = visibleSize / 2;
        return std::clamp(playerPosition, halfVisible, levelSize - halfVisible);
    }
}

Camera2D Renderer::ViewCamera(const LevelLayout &level, Vector2 playerCenter, bool overview)
{
    const float width = static_cast<float>(level.width * Configuration::TileSize);
    const float height = static_cast<float>(level.height * Configuration::TileSize);
    const Vector2 offset{Configuration::ScreenWidth / 2.0f, Configuration::ScreenHeight / 2.0f};
    if (overview)
    {
        return {offset, {width / 2, height / 2}, 0.0f,
                std::min(Configuration::ScreenWidth / width, Configuration::ScreenHeight / height)};
    }

    const Vector2 target{
        FollowAxis(playerCenter.x, width, Configuration::ScreenWidth / Configuration::GameplayZoom),
        FollowAxis(playerCenter.y, height, Configuration::ScreenHeight / Configuration::GameplayZoom),
    };
    return {offset, target, 0.0f, Configuration::GameplayZoom};
}

void Renderer::DrawRoom(const LevelLayout &level, Camera2D camera)
{
    const Vector2 topLeft = GetScreenToWorld2D({0, 0}, camera);
    const Vector2 bottomRight = GetScreenToWorld2D({Configuration::ScreenWidth, Configuration::ScreenHeight}, camera);
    const int firstColumn = std::max(0, static_cast<int>(std::floor(topLeft.x / Configuration::TileSize)));
    const int firstRow = std::max(0, static_cast<int>(std::floor(topLeft.y / Configuration::TileSize)));
    const int endColumn = std::min(level.width, static_cast<int>(std::ceil(bottomRight.x / Configuration::TileSize)));
    const int endRow = std::min(level.height, static_cast<int>(std::ceil(bottomRight.y / Configuration::TileSize)));

    BeginMode2D(camera);
    for (int row = firstRow; row < endRow; ++row)
    {
        for (int column = firstColumn; column < endColumn; ++column)
        {
            const int tile = level.tiles[row][column];
            Color color = DARKGRAY;
            if (tile == Wall)
            {
                color = GRAY;
            }
            else if (tile == Exit)
            {
                color = SKYBLUE;
            }
            else if (tile == SecondaryExit)
            {
                color = LIME;
            }
            DrawRectangleRec(TileBounds(column, row), color);
        }
    }
    EndMode2D();
}

void Renderer::Draw(const LevelHandler &level, const PlayerHandler &player, const std::vector<EnemyAI> &enemies,
                    const LightResource &light, const LightAbilities &abilities,
                    const LightingHandler &lighting, const UIHandler &ui, const DebugView &debug, int room) const
{
    const Vector2 playerCenter = player.Center();
    const float revealRemaining = abilities.RevealRemaining();
    const bool revealActive = revealRemaining > 0.0f;
    const bool fullBright = debug.fullBright || revealActive;
    const float flash = abilities.FlashIntensity();
    const bool useMask = !fullBright || flash > 0.0f;
    const Camera2D camera = ViewCamera(level.Layout(), playerCenter, debug.overview || revealActive);

    BeginDrawing();
    if (useMask)
    {
        lighting.UpdateMask(camera, playerCenter, light.LocalEnabled(), flash, fullBright, level.Solids());
    }
    ClearBackground(BLACK);
    DrawRoom(level.Layout(), camera);
    BeginMode2D(camera);
    for (const EnemyAI &enemy : enemies)
    {
        DrawEnemy(enemy, debug.fullBright);
    }
    EndMode2D();
    if (useMask)
    {
        lighting.CompositeMask(fullBright);
    }
    BeginMode2D(camera);
    DrawRectangleRec(player.Bounds(), player.IsImmune() ? PINK : YELLOW);
    EndMode2D();
    ui.Draw(light.Remaining(), revealRemaining, debug, room);
    EndDrawing();
}

void Renderer::DrawScreen(const UIHandler &ui, GameState state, int remainingLight) const
{
    BeginDrawing();
    ClearBackground(BLACK);
    ui.DrawScreen(state, remainingLight);
    EndDrawing();
}
