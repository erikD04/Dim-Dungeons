#include "level.hpp"

#include "raylib.h"
#include "raymath.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <stdexcept>

namespace
{
    constexpr int ScreenWidth = 800;
    constexpr int ScreenHeight = 450;
    constexpr float GameplayZoom = 2.0f;
    static_assert(GameplayZoom > 0.0f);
    constexpr float PlayerSpeed = 130.0f; // World units per second.

    // Brightness values are fractions of the unlit scene's original RGB.
    constexpr float AmbientBrightness = 0.04f;
    constexpr float PassiveLightRadius = 12.0f;
    constexpr float PassiveLightStrength = 0.40f;
    constexpr float LocalLightRadius = 96.0f; // Playtest value. SRS FR-04 specifies 48.
    constexpr float LocalLightStrength = 0.58f;

    constexpr int LightCapacity = 100;
    constexpr int LocalLightCost = 1;
    constexpr double LocalLightInterval = 5.0; // Seconds of cumulative active light.
    static_assert(LocalLightCost > 0 && LocalLightCost <= LightCapacity);
    static_assert(LocalLightInterval > 0);

    struct LightResource
    {
        int remaining = LightCapacity;
        double activeTime = 0.0;
        bool localEnabled = false;

        bool TrySpend(int amount)
        {
            if (amount <= 0 || amount > remaining)
                return false;

            remaining -= amount;
            if (remaining < LocalLightCost)
                localEnabled = false;
            return true;
        }

        void Update(double elapsed, bool togglePressed)
        {
            // Elapsed time belongs to the previous frame's lighting state.
            if (localEnabled)
            {
                activeTime += elapsed;
                while (localEnabled && activeTime >= LocalLightInterval)
                {
                    TrySpend(LocalLightCost);
                    activeTime -= LocalLightInterval;
                }
            }

            if (togglePressed)
                localEnabled = !localEnabled && remaining >= LocalLightCost;
        }
    };

    void MovePlayerStep(Rectangle &player, Vector2 displacement,
                        const std::vector<Rectangle> &solids)
    {
        // Clamp each axis to the nearest wall along its path, even if the
        // requested endpoint is beyond that wall. Resolve X first for wall sliding.
        float x = player.x + displacement.x;
        for (const Rectangle &solid : solids)
        {
            if (player.y >= solid.y + solid.height || player.y + player.height <= solid.y)
                continue;

            if (displacement.x > 0 && player.x <= solid.x - player.width)
                x = std::min(x, solid.x - player.width);
            else if (displacement.x < 0 && player.x >= solid.x + solid.width)
                x = std::max(x, solid.x + solid.width);
        }
        player.x = x;

        float y = player.y + displacement.y;
        for (const Rectangle &solid : solids)
        {
            if (player.x >= solid.x + solid.width || player.x + player.width <= solid.x)
                continue;

            if (displacement.y > 0 && player.y <= solid.y - player.height)
                y = std::min(y, solid.y - player.height);
            else if (displacement.y < 0 && player.y >= solid.y + solid.height)
                y = std::max(y, solid.y + solid.height);
        }
        player.y = y;
    }

    void MovePlayer(Rectangle &player, Vector2 displacement,
                    const std::vector<Rectangle> &solids)
    {
        // Keep long diagonal moves close to the intended path around corners.
        constexpr float MaxStepDistance = 10.0f;
        const int steps = std::max(1, static_cast<int>(
                                          std::ceil(Vector2Length(displacement) / MaxStepDistance)));
        const Vector2 step = Vector2Scale(displacement, 1.0f / steps);
        for (int i = 0; i < steps; ++i)
            MovePlayerStep(player, step, solids);
    }

    Color LightBrightness(float brightness)
    {
        const auto channel = static_cast<unsigned char>(
            std::round(std::clamp(brightness, 0.0f, 1.0f) * 255.0f));
        return {channel, channel, channel, 255};
    }

    void DrawRadialLight(Texture2D gradient, Vector2 center, float radius, float strength)
    {
        const Rectangle source{0, 0, static_cast<float>(gradient.width),
                               static_cast<float>(gradient.height)};
        const Rectangle bounds{center.x - radius, center.y - radius,
                               2 * radius, 2 * radius};
        DrawTexturePro(gradient, source, bounds, {0, 0}, 0, LightBrightness(strength));
    }

    void DrawSolidShadow(Rectangle solid, Vector2 center, float radius, Color ambient)
    {
        const float right = solid.x + solid.width;
        const float bottom = solid.y + solid.height;
        const Vector2 closest{std::clamp(center.x, solid.x, right),
                              std::clamp(center.y, solid.y, bottom)};
        const float distance = Vector2Distance(center, closest);
        // Collision keeps the light center outside solids.
        if (distance == 0.0f || distance >= radius)
            return;

        // A shared scale moves the entire far edge beyond the light radius.
        // Extending the two endpoints by a fixed distance can leave the middle short.
        const float scale = (radius + 1.0f) / distance;
        const std::array<Vector2, 4> corners{{
            {solid.x, solid.y},
            {right, solid.y},
            {right, bottom},
            {solid.x, bottom},
        }};
        for (size_t i = 0; i < corners.size(); ++i)
        {
            const Vector2 start = corners[i];
            const Vector2 end = corners[(i + 1) % corners.size()];
            const Vector2 edge = Vector2Subtract(end, start);
            const Vector2 toLight = Vector2Subtract(center, start);
            // The light must be on the exterior side of this clockwise edge.
            if (edge.x * toLight.y - edge.y * toLight.x >= 0.0f)
                continue;

            const Vector2 farStart = Vector2Add(center, Vector2Scale(
                                                            Vector2Subtract(start, center), scale));
            const Vector2 farEnd = Vector2Add(center, Vector2Scale(
                                                          Vector2Subtract(end, center), scale));
            DrawTriangle(start, farEnd, end, ambient);
            DrawTriangle(start, farStart, farEnd, ambient);
        }
    }

    float FollowAxis(float playerPosition, float levelSize, float visibleSize)
    {
        if (levelSize <= visibleSize)
            return levelSize / 2;

        const float halfVisible = visibleSize / 2;
        return std::clamp(playerPosition, halfVisible, levelSize - halfVisible);
    }

    Camera2D ViewCamera(const LevelLayout &level, Vector2 playerCenter, bool overview)
    {
        const float width = static_cast<float>(level.width * TileSize);
        const float height = static_cast<float>(level.height * TileSize);
        const Vector2 offset{ScreenWidth / 2.0f, ScreenHeight / 2.0f};
        if (overview)
            return {offset, {width / 2, height / 2}, 0.0f,
                    std::min(ScreenWidth / width, ScreenHeight / height)};

        const Vector2 target{
            FollowAxis(playerCenter.x, width, ScreenWidth / GameplayZoom),
            FollowAxis(playerCenter.y, height, ScreenHeight / GameplayZoom),
        };
        return {offset, target, 0.0f, GameplayZoom};
    }

    void UpdateLightMask(RenderTexture2D mask, Texture2D gradient, Camera2D camera, Vector2 center,
                         bool localLightEnabled, const std::vector<Rectangle> &solids)
    {
        const Color ambient = LightBrightness(AmbientBrightness);
        BeginTextureMode(mask);
        ClearBackground(ambient);
        BeginMode2D(camera);
        // Add both light contributions as RGB while keeping the mask opaque.
        BeginBlendMode(BLEND_ADD_COLORS);
        DrawRadialLight(gradient, center, PassiveLightRadius, PassiveLightStrength);
        if (localLightEnabled)
            DrawRadialLight(gradient, center, LocalLightRadius, LocalLightStrength);
        EndBlendMode();

        // Opaque ambient overwrites both lights. Overlapping shadows write the same value.
        float shadowRadius = PassiveLightRadius;
        if (localLightEnabled)
            shadowRadius = std::max(shadowRadius, LocalLightRadius);
        for (const Rectangle &solid : solids)
            DrawSolidShadow(solid, center, shadowRadius, ambient);
        EndMode2D();
        EndTextureMode();
    }

    void DrawRoom(const LevelLayout &level, Camera2D camera)
    {
        const Vector2 topLeft = GetScreenToWorld2D({0, 0}, camera);
        const Vector2 bottomRight = GetScreenToWorld2D({ScreenWidth, ScreenHeight}, camera);
        const int firstColumn = std::max(0, static_cast<int>(std::floor(topLeft.x / TileSize)));
        const int firstRow = std::max(0, static_cast<int>(std::floor(topLeft.y / TileSize)));
        const int endColumn = std::min(level.width, static_cast<int>(std::ceil(bottomRight.x / TileSize)));
        const int endRow = std::min(level.height, static_cast<int>(std::ceil(bottomRight.y / TileSize)));

        BeginMode2D(camera);
        for (int row = firstRow; row < endRow; ++row)
        {
            for (int column = firstColumn; column < endColumn; ++column)
            {
                const int tile = level.tiles[row][column];
                Color color = DARKGRAY;
                if (tile == Wall)
                    color = GRAY;
                else if (tile == Exit)
                    color = SKYBLUE;
                DrawRectangleRec(TileBounds(column, row), color);
            }
        }
        EndMode2D();
    }

    void DrawLightMask(RenderTexture2D mask)
    {
        // An opaque mask multiplies the room RGB. Render textures are flipped vertically.
        BeginBlendMode(BLEND_MULTIPLIED);
        const Rectangle source{0, 0, static_cast<float>(mask.texture.width),
                               -static_cast<float>(mask.texture.height)};
        DrawTextureRec(mask.texture, source, {0, 0}, WHITE);
        EndBlendMode();
    }

    void DrawLightHud(int remaining)
    {
        constexpr Rectangle track{20, 42, 172, 10};
        constexpr int fontSize = 20;
        DrawRectangle(12, 12, 188, 48, {28, 28, 28, 255});
        DrawText("LIGHT", 20, 18, fontSize, RAYWHITE);

        const int percentage = static_cast<int>(100LL * remaining / LightCapacity);
        const char *label = TextFormat("%d%%", percentage);
        const int labelX = static_cast<int>(track.x + track.width) - MeasureText(label, fontSize);
        DrawText(label, labelX, 18, fontSize, RAYWHITE);

        DrawRectangleRec(track, DARKGRAY);
        const float fraction = static_cast<float>(remaining) / LightCapacity;
        if (remaining > 0)
            DrawRectangleRec({track.x, track.y, track.width * fraction, track.height}, GOLD);
    }

#ifdef DIM_DUNGEONS_DEV_CONTROLS
    void DrawDebugIndicator(bool fullBright, bool overview)
    {
        if (!fullBright && !overview)
            return;

        const char *label = fullBright && overview ? "F1 FULL-BRIGHT  F2 OVERVIEW"
                            : fullBright           ? "F1 FULL-BRIGHT"
                                                   : "F2 OVERVIEW";
        constexpr int fontSize = 16;
        const int width = MeasureText(label, fontSize) + 16;
        const int x = ScreenWidth - 12 - width;
        DrawRectangle(x, 12, width, 28, {28, 28, 28, 255});
        DrawText(label, x + 8, 18, fontSize, RAYWHITE);
    }
#endif

    struct Game
    {
        LevelHandler level{"assets/levels/test_room.txt"};
        RenderTexture2D lightMask{};
        Texture2D lightGradient{};
        Rectangle player{};
        LightResource light;
        bool fullBright = false;
        bool overview = false;

        void RunFrame()
        {
            const Vector2 input{
                static_cast<float>(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
                static_cast<float>(IsKeyDown(KEY_S) - IsKeyDown(KEY_W)),
            };
            const Vector2 direction = Vector2Normalize(input);
            const float frameTime = GetFrameTime();
            MovePlayer(player, Vector2Scale(direction, PlayerSpeed * frameTime), level.Solids());
            light.Update(frameTime, IsKeyPressed(KEY_F));

#ifdef DIM_DUNGEONS_DEV_CONTROLS
            if (IsKeyPressed(KEY_F1))
                fullBright = !fullBright;
            if (IsKeyPressed(KEY_F2))
                overview = !overview;
#endif
            const Vector2 playerCenter{player.x + player.width / 2, player.y + player.height / 2};
            const Camera2D camera = ViewCamera(level.Layout(), playerCenter, overview);
            BeginDrawing();
            if (!fullBright)
                UpdateLightMask(lightMask, lightGradient, camera, playerCenter,
                                light.localEnabled, level.Solids());
            ClearBackground(BLACK);
            DrawRoom(level.Layout(), camera);
            if (!fullBright)
                DrawLightMask(lightMask);
            BeginMode2D(camera);
            DrawRectangleRec(player, YELLOW);
            EndMode2D();
            DrawLightHud(light.remaining);
#ifdef DIM_DUNGEONS_DEV_CONTROLS
            DrawDebugIndicator(fullBright, overview);
#endif
            EndDrawing();
        }
    };
}

int main() try
{
    // Static lifetime keeps the browser callback state valid after main returns.
    static Game game;
    InitWindow(ScreenWidth, ScreenHeight, "Dim Dungeons - Lighting Test");
    if (!IsWindowReady())
        return 1;

    game.lightMask = LoadRenderTexture(ScreenWidth, ScreenHeight);
    if (!IsRenderTextureValid(game.lightMask))
    {
        CloseWindow();
        return 1;
    }

    constexpr int GradientSize = 256;
    // Zero density gives linear falloff from white at the center to black at the edge.
    const Image gradientImage = GenImageGradientRadial(GradientSize, GradientSize, 0, WHITE, BLACK);
    game.lightGradient = LoadTextureFromImage(gradientImage);
    UnloadImage(gradientImage);
    if (!IsTextureValid(game.lightGradient))
    {
        UnloadRenderTexture(game.lightMask);
        CloseWindow();
        return 1;
    }
    SetTextureFilter(game.lightGradient, TEXTURE_FILTER_BILINEAR);

#ifndef __EMSCRIPTEN__
    SetTargetFPS(60);
#endif
    constexpr float PlayerSize = 20.0f;
    const Vector2 spawn = game.level.SpawnCenter();
    game.player = {spawn.x - PlayerSize / 2, spawn.y - PlayerSize / 2, PlayerSize, PlayerSize};

#ifdef __EMSCRIPTEN__
    // The browser owns frame scheduling and releases graphics resources with the page.
    emscripten_set_main_loop_arg([](void *state)
    {
        static_cast<Game *>(state)->RunFrame();
    }, &game, 0, false);
#else
    while (!WindowShouldClose())
        game.RunFrame();

    UnloadTexture(game.lightGradient);
    UnloadRenderTexture(game.lightMask);
    CloseWindow();
#endif
    return 0;
}
catch (const std::runtime_error &error)
{
    std::fprintf(stderr, "Dim Dungeons: %s\n", error.what());
    return 1;
}
