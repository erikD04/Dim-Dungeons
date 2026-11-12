#include "raylib.h"

int main()
{
    InitWindow(800, 450, "Dim Dungeons - Environment Test");
    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        BeginDrawing();
        ClearBackground(BLACK);

        DrawText("Dim Dungeons", 280, 170, 30, RAYWHITE);
        DrawRectangle(390, 250, 20, 20, YELLOW);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
