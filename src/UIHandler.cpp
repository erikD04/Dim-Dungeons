#include "UIHandler.hpp"

#include "Configuration.hpp"
#include "raylib.h"

namespace
{
    void DrawLightHud(int remaining)
    {
        constexpr Rectangle track{20, 42, 172, 10};
        constexpr int fontSize = 20;
        DrawRectangle(12, 12, 188, 48, {28, 28, 28, 255});
        DrawText("LIGHT", 20, 18, fontSize, RAYWHITE);

        const int percentage = static_cast<int>(100LL * remaining / Configuration::LightCapacity);
        const char *label = TextFormat("%d%%", percentage);
        const int labelX = static_cast<int>(track.x + track.width) - MeasureText(label, fontSize);
        DrawText(label, labelX, 18, fontSize, RAYWHITE);

        DrawRectangleRec(track, DARKGRAY);
        const float fraction = static_cast<float>(remaining) / Configuration::LightCapacity;
        if (remaining > 0)
        {
            DrawRectangleRec({track.x, track.y, track.width * fraction, track.height}, GOLD);
        }
    }

#ifdef DIM_DUNGEONS_DEV_CONTROLS
    void DrawDebugIndicator(bool fullBright, bool overview)
    {
        if (!fullBright && !overview)
        {
            return;
        }

        const char *label = fullBright && overview ? "F1 FULL-BRIGHT  F2 OVERVIEW"
                            : fullBright           ? "F1 FULL-BRIGHT"
                                                   : "F2 OVERVIEW";
        constexpr int fontSize = 16;
        const int width = MeasureText(label, fontSize) + 16;
        const int x = Configuration::ScreenWidth - 12 - width;
        DrawRectangle(x, 12, width, 28, {28, 28, 28, 255});
        DrawText(label, x + 8, 18, fontSize, RAYWHITE);
    }

    void DrawPerformance()
    {
        constexpr int fontSize = 16;
        const char *label = TextFormat("FPS %d  FRAME %.2f ms", GetFPS(), GetFrameTime() * 1000.0);
        const int width = MeasureText(label, fontSize) + 16;
        const int x = Configuration::ScreenWidth - 12 - width;
        DrawRectangle(x, 46, width, 28, {28, 28, 28, 255});
        DrawText(label, x + 8, 52, fontSize, RAYWHITE);
    }
#endif
}

void UIHandler::Draw(int remainingLight, [[maybe_unused]] const DebugView &debug) const
{
    DrawLightHud(remainingLight);
#ifdef DIM_DUNGEONS_DEV_CONTROLS
    DrawDebugIndicator(debug.fullBright, debug.overview);
    if (debug.performance)
    {
        DrawPerformance();
    }
#endif
}
