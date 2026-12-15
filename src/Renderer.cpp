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
    constexpr int PlayerFrameSize = 20;
    constexpr int EnemyFrameSize = 20;

    Color PlayerTint(int remaining, bool immune)
    {
        if (immune)
        {
            const auto &rgb = Configuration::PlayerDamageColor;
            return {rgb[0], rgb[1], rgb[2], 255};
        }

        const float light = static_cast<float>(remaining) / Configuration::LightCapacity;
        const bool upperHalf = light >= 0.5f;
        const auto &from = upperHalf ? Configuration::PlayerHalfLight : Configuration::PlayerLowLight;
        const auto &to = upperHalf ? Configuration::PlayerFullLight : Configuration::PlayerHalfLight;
        const float blend = upperHalf ? (light - 0.5f) * 2 : light * 2;
        const auto channel = [&](int index)
        {
            return static_cast<unsigned char>(std::lround(std::lerp(float(from[index]), float(to[index]), blend)));
        };
        return {channel(0), channel(1), channel(2), 255};
    }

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

    void DrawEnemy(Texture2D texture, const EnemyAI &enemy, [[maybe_unused]] bool fullBright)
    {
        int row = 0;
        switch (enemy.State())
        {
            case EnemyState::Dormant:
                row = 0;
                break;
            case EnemyState::Patrolling:
                row = 1;
                break;
            case EnemyState::Chasing:
                row = 2;
                break;
            case EnemyState::Stunned:
                row = 3;
                break;
        }

        const float frameX = static_cast<int>(enemy.Facing()) * EnemyFrameSize;
        const float frameY = row * EnemyFrameSize;
        const Rectangle source{frameX, frameY, EnemyFrameSize, EnemyFrameSize};
        const Vector2 center = enemy.Center();
        constexpr float size = Configuration::EnemyRenderSize;
        const Rectangle destination{center.x - size / 2, center.y - size / 2, size, size};
        DrawTexturePro(texture, source, destination, {0, 0}, 0, WHITE);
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

bool Renderer::Initialize()
{
    struct TileAsset
    {
        TileId tile;
        const char *path;
    };
    constexpr std::array assets{
        TileAsset{Floor, "assets/textures/floor.png"},
        TileAsset{Wall, "assets/textures/wall.png"},
        TileAsset{Exit, "assets/textures/exit_primary.png"},
        TileAsset{SecondaryExit, "assets/textures/exit_secondary.png"},
    };
    for (const auto &asset : assets)
    {
        Texture2D &texture = tileTextures[asset.tile];
        texture = LoadTexture(asset.path);
        if (!IsTextureValid(texture) || texture.width != Configuration::TileSize ||
            texture.height != Configuration::TileSize)
        {
            TraceLog(LOG_ERROR, "Expected a valid %d x %d tile texture at %s",
                     Configuration::TileSize, Configuration::TileSize, asset.path);
            Shutdown();
            return false;
        }
        SetTextureFilter(texture, TEXTURE_FILTER_POINT);
    }

    constexpr const char *PlayerSpritePath = "assets/textures/player_spritesheet.png";
    playerTexture = LoadTexture(PlayerSpritePath);
    if (!IsTextureValid(playerTexture) || playerTexture.width != 4 * PlayerFrameSize ||
        playerTexture.height != PlayerFrameSize)
    {
        TraceLog(LOG_ERROR, "Expected a valid %d x %d player sprite sheet at %s",
                 4 * PlayerFrameSize, PlayerFrameSize, PlayerSpritePath);
        Shutdown();
        return false;
    }
    SetTextureFilter(playerTexture, TEXTURE_FILTER_POINT);

    constexpr const char *EnemySpritePath = "assets/textures/floppy_spritesheet.png";
    constexpr int EnemySheetSize = 4 * EnemyFrameSize;
    enemyTexture = LoadTexture(EnemySpritePath);
    if (!IsTextureValid(enemyTexture) || enemyTexture.width != EnemySheetSize ||
        enemyTexture.height != EnemySheetSize)
    {
        TraceLog(LOG_ERROR, "Expected a valid %d x %d enemy sprite sheet at %s",
                 EnemySheetSize, EnemySheetSize, EnemySpritePath);
        Shutdown();
        return false;
    }
    SetTextureFilter(enemyTexture, TEXTURE_FILTER_POINT);
    return true;
}

void Renderer::Shutdown()
{
    if (enemyTexture.id != 0)
    {
        UnloadTexture(enemyTexture);
        enemyTexture = {};
    }
    if (playerTexture.id != 0)
    {
        UnloadTexture(playerTexture);
        playerTexture = {};
    }
    for (Texture2D &texture : tileTextures)
    {
        if (texture.id != 0)
        {
            UnloadTexture(texture);
            texture = {};
        }
    }
}

void Renderer::DrawRoom(const LevelLayout &level, Camera2D camera) const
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
            const Texture2D texture = tileTextures[tile == Spawn || tile == EnemySpawn ? Floor : tile];
            const Rectangle source{0, 0, static_cast<float>(texture.width), static_cast<float>(texture.height)};
            DrawTexturePro(texture, source, TileBounds(column, row), {0, 0}, 0, WHITE);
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
        lighting.UpdateMask(camera, playerCenter, light.LocalEnabled(), flash, fullBright,
                            level.ShadowEdges(), level.Solids());
    }
    ClearBackground(BLACK);
    DrawRoom(level.Layout(), camera);
    BeginMode2D(camera);
    for (const EnemyAI &enemy : enemies)
    {
        DrawEnemy(enemyTexture, enemy, debug.fullBright);
    }
    EndMode2D();
    if (useMask)
    {
        lighting.CompositeMask(fullBright);
    }
    BeginMode2D(camera);
    const float frameX = static_cast<int>(player.Facing()) * PlayerFrameSize;
    const Rectangle source{frameX, 0, PlayerFrameSize, PlayerFrameSize};
    DrawTexturePro(playerTexture, source, player.Bounds(), {0, 0}, 0,
                   PlayerTint(light.Remaining(), player.IsImmune()));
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
