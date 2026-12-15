#include "Renderer.hpp"

#include "Configuration.hpp"
#include "EnemyAI.hpp"
#include "LevelHandler.hpp"
#include "LightAbilities.hpp"
#include "LightResource.hpp"
#include "LightingHandler.hpp"
#include "PlayerHandler.hpp"
#include "UIHandler.hpp"
#include "Visibility.hpp"
#include "raymath.h"

#include <algorithm>
#include <cmath>

namespace
{
    void DrawExitLabel(Vector2 anchor, Rectangle playerOnScreen, TileId type, int room)
    {
        const bool branching = room == 1;
        const bool shortcut = type == Exit;
        const char *title = branching ? (shortcut ? "SHORTCUT" : "DETOUR") :
                            room == 4 ? "ESCAPE GATEWAY" : "OUTPUT TERMINAL";
        const char *subtitle = branching ? (shortcut ? "Shorter" : "Longer") :
                               room == 4 ? "Exit the corrupted system" : "Continue deeper into the system";
        const char *encounter = shortcut ? "More enemies" : "Fewer enemies";
        constexpr int FontSize = 14;
        constexpr int DashWidth = 10;
        constexpr int Gap = 4;
        constexpr int Height = 42;
        const int subtitleWidth = MeasureText(subtitle, FontSize);
        const int detailWidth = branching ? 2 * Gap + DashWidth + MeasureText(encounter, FontSize) : 0;
        const int width = std::max(MeasureText(title, FontSize), subtitleWidth + detailWidth) + 16;
        const int anchorX = static_cast<int>(anchor.x);
        const int anchorY = static_cast<int>(anchor.y);

        // Prefer above the exit, then try below or beside it if the player is there.
        for (const Vector2 position : {Vector2{float(anchorX - width / 2), float(anchorY - 66)},
                                       Vector2{float(anchorX - width / 2), float(anchorY + 24)},
                                       Vector2{float(anchorX + 28), float(anchorY - Height / 2)},
                                       Vector2{float(anchorX - width - 28), float(anchorY - Height / 2)}})
        {
            const int x = std::clamp(static_cast<int>(position.x), 12, Configuration::ScreenWidth - width - 12);
            const int y = std::clamp(static_cast<int>(position.y), 108, Configuration::ScreenHeight - 76);
            if (CheckCollisionRecs({float(x), float(y), float(width), Height}, playerOnScreen))
            {
                continue;
            }

            DrawRectangle(x, y, width, Height, {28, 28, 28, 245});
            DrawText(title, x + 8, y + 5, FontSize, shortcut ? SKYBLUE : LIME);
            DrawText(subtitle, x + 8, y + 22, FontSize, RAYWHITE);
            if (branching)
            {
                // Draw the em dash as a line because the default font lacks that glyph.
                const int dashX = x + 8 + subtitleWidth + Gap;
                DrawRectangle(dashX, y + 29, DashWidth, 1, RAYWHITE);
                DrawText(encounter, dashX + DashWidth + Gap, y + 22, FontSize, RAYWHITE);
            }
            return;
        }
    }

    void DrawExitLabels(const LevelHandler &level, Camera2D camera, const PlayerHandler &player,
                        bool localLight, float flash, bool reveal, int room)
    {
        const Vector2 playerCenter = player.Center();
        const Rectangle bounds = player.Bounds();
        const Vector2 corner = GetWorldToScreen2D({bounds.x, bounds.y}, camera);
        const Rectangle playerOnScreen{corner.x, corner.y, bounds.width * camera.zoom, bounds.height * camera.zoom};
        for (const auto &exit : level.Exits())
        {
            const Vector2 center{exit.bounds.x + exit.bounds.width / 2,
                                 exit.bounds.y + exit.bounds.height / 2};
            const Vector2 anchor = GetWorldToScreen2D(center, camera);
            if (anchor.x < 0 || anchor.x >= Configuration::ScreenWidth ||
                anchor.y < 0 || anchor.y >= Configuration::ScreenHeight)
            {
                continue;
            }
            if (!reveal)
            {
                const float distance = Vector2Distance(playerCenter, center);
                const float localStrength = localLight ? Configuration::LocalLightStrength : 0.0f;
                const float light = localStrength * std::max(0.0f, 1 - distance / Configuration::LocalLightRadius) +
                                    flash * std::max(0.0f, 1 - distance / Configuration::FlashRadius);
                constexpr float MinimumExitLight = 0.14f;
                if (light < MinimumExitLight || !Visibility::HasLineOfSight(playerCenter, center, level.Solids()))
                {
                    continue;
                }
            }
            DrawExitLabel(anchor, playerOnScreen, exit.type, room);
        }
    }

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
    DrawExitLabels(level, camera, player, light.LocalEnabled(), flash, revealActive, room);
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
