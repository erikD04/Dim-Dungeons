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

    void DrawAbilityHints(int remaining, float revealRemaining)
    {
        constexpr int FontSize = 14;
        constexpr int Y = Configuration::ScreenHeight - 27;
        constexpr int FlashPercent = 100 * Configuration::FlashCost / Configuration::LightCapacity;
        constexpr int RevealPercent = 100 * Configuration::RevealCost / Configuration::LightCapacity;
        const bool canFlash = remaining >= Configuration::FlashCost;
        const bool canReveal = remaining >= Configuration::RevealCost;
        DrawRectangle(12, Y - 5, 376, 24, {28, 28, 28, 255});
        DrawText("F - Light", 20, Y, FontSize, RAYWHITE);
        DrawText(TextFormat("SPACE - Flash (%d%%)%s", FlashPercent, canFlash ? "" : " LOW"),
                 86, Y, FontSize, canFlash ? RAYWHITE : ORANGE);
        DrawText(TextFormat("E - Reveal (%d%%)%s", RevealPercent, canReveal ? "" : " LOW"),
                 254, Y, FontSize, canReveal ? RAYWHITE : ORANGE);

        if (revealRemaining > 0.0f)
        {
            const char *label = TextFormat("REVEAL %.1fs", revealRemaining);
            const int width = MeasureText(label, FontSize);
            const int x = (Configuration::ScreenWidth - width) / 2;
            DrawRectangle(x - 8, 12, width + 16, 24, {28, 28, 28, 255});
            DrawText(label, x, 17, FontSize, GOLD);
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

void UIHandler::Draw(int remainingLight, float revealRemaining, [[maybe_unused]] const DebugView &debug) const
{
    DrawLightHud(remainingLight);
    DrawAbilityHints(remainingLight, revealRemaining);
#ifdef DIM_DUNGEONS_DEV_CONTROLS
    DrawDebugIndicator(debug.fullBright, debug.overview);
    if (debug.performance)
    {
        DrawPerformance();
    }
#endif
}
