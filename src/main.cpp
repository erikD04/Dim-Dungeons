#include "raylib.h"
#include "raymath.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace
{
constexpr int ScreenWidth = 800;
constexpr int ScreenHeight = 450;
constexpr int WallThickness = 20;
constexpr float PlayerSpeed = 180.0f; // World units per second.

constexpr std::array<Rectangle, 5> Solids{{
    {0, 0, ScreenWidth, WallThickness},
    {0, ScreenHeight - WallThickness, ScreenWidth, WallThickness},
    {0, WallThickness, WallThickness, ScreenHeight - 2 * WallThickness},
    {ScreenWidth - WallThickness, WallThickness, WallThickness, ScreenHeight - 2 * WallThickness},
    {350, 150, 100, 150},
}};

void MovePlayerStep(Rectangle& player, Vector2 displacement)
{
    // Clamp each axis to the nearest wall along its path, even if the
    // requested endpoint is beyond that wall. Resolve X first for wall sliding.
    float x = player.x + displacement.x;
    for (const Rectangle& solid : Solids)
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
    for (const Rectangle& solid : Solids)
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

void MovePlayer(Rectangle& player, Vector2 displacement)
{
    // Keep long diagonal moves close to the intended path around corners.
    constexpr float MaxStepDistance = 10.0f;
    const int steps = std::max(1, static_cast<int>(
        std::ceil(Vector2Length(displacement) / MaxStepDistance)));
    const Vector2 step = Vector2Scale(displacement, 1.0f / steps);
    for (int i = 0; i < steps; ++i)
        MovePlayerStep(player, step);
}
}

int main()
{
    InitWindow(ScreenWidth, ScreenHeight, "Dim Dungeons - Movement Test");
    SetTargetFPS(60);
    Rectangle player{100, 215, 20, 20};

    while (!WindowShouldClose())
    {
        const Vector2 input{
            static_cast<float>(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
            static_cast<float>(IsKeyDown(KEY_S) - IsKeyDown(KEY_W)),
        };
        const Vector2 direction = Vector2Normalize(input);
        MovePlayer(player, Vector2Scale(direction, PlayerSpeed * GetFrameTime()));

        BeginDrawing();
        ClearBackground(DARKGRAY);

        for (const Rectangle& solid : Solids)
            DrawRectangleRec(solid, GRAY);
        DrawRectangleRec(player, YELLOW);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
