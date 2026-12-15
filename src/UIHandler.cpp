#include "UIHandler.hpp"

#include "Configuration.hpp"
#include "raylib.h"

namespace
{
    void DrawCentered(const char *text, int y, int size, Color color)
    {
        DrawText(text, (Configuration::ScreenWidth - MeasureText(text, size)) / 2, y, size, color);
    }

    int LightPercent(int remaining)
    {
        return static_cast<int>(100LL * remaining / Configuration::LightCapacity);
    }

    void DrawLightHud(int remaining)
    {
        constexpr Rectangle track{20, 42, 172, 10};
        constexpr int fontSize = 20;
        DrawRectangle(12, 12, 188, 48, {28, 28, 28, 255});
        DrawText("LIGHT", 20, 18, fontSize, RAYWHITE);

        const int percentage = LightPercent(remaining);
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
        constexpr int Left = 20;
        constexpr int Gap = 14;
        constexpr int Padding = 8;
        const char *lightHint = "F - Light";
        const int flashX = Left + MeasureText(lightHint, FontSize) + Gap;
        // Reserve room for both warnings so the hints stay in place as light changes.
        const int revealX = flashX + MeasureText(TextFormat("SPACE - Flash (%d%%) LOW", FlashPercent), FontSize) + Gap;
        const int right = revealX + MeasureText(TextFormat("E - Reveal (%d%%) LOW", RevealPercent), FontSize);
        const bool canFlash = remaining >= Configuration::FlashCost;
        const bool canReveal = remaining >= Configuration::RevealCost;
        DrawRectangle(Left - Padding, Y - 5, right - Left + 2 * Padding, 24, {28, 28, 28, 255});
        DrawText(lightHint, Left, Y, FontSize, RAYWHITE);
        DrawText(TextFormat("SPACE - Flash (%d%%)%s", FlashPercent, canFlash ? "" : " LOW"),
                 flashX, Y, FontSize, canFlash ? RAYWHITE : ORANGE);
        DrawText(TextFormat("E - Reveal (%d%%)%s", RevealPercent, canReveal ? "" : " LOW"),
                 revealX, Y, FontSize, canReveal ? RAYWHITE : ORANGE);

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

void UIHandler::Draw(int remainingLight, float revealRemaining, [[maybe_unused]] const DebugView &debug, int room) const
{
    DrawLightHud(remainingLight);
    constexpr const char *RoomNames[] = {"BOOT SECTOR", "CORRUPTED CACHE", "MEMORY BANKS", "OUTPUT TERMINAL"};
    DrawText(RoomNames[room - 1], 20, 66, 16, RAYWHITE);
    if (remainingLight <= Configuration::CriticalLightThreshold)
    {
        DrawText("LIGHT CRITICAL", 20, 86, 16, ORANGE);
    }
    DrawAbilityHints(remainingLight, revealRemaining);
#ifdef DIM_DUNGEONS_DEV_CONTROLS
    DrawDebugIndicator(debug.fullBright, debug.overview);
    if (debug.performance)
    {
        DrawPerformance();
    }
#endif
}

void UIHandler::DrawScreen(GameState state, int remainingLight) const
{
    switch (state)
    {
        case GameState::Title:
            DrawCentered("DIM DUNGEONS", 65, 44, GOLD);
            DrawCentered("Find the final exit and escape the corrupted system.", 143, 20, RAYWHITE);
            DrawCentered("WASD - Move    F - Local illumination", 201, 20, RAYWHITE);
            DrawCentered("SPACE - Flash    E - Reveal", 233, 20, RAYWHITE);
            DrawCentered("Light is life. If it reaches zero, your run ends.", 289, 20, ORANGE);
            DrawCentered("Press ENTER to begin", 357, 24, GOLD);
            break;
        case GameState::Defeat:
            DrawCentered("SIGNAL LOST", 126, 44, ORANGE);
            DrawCentered("Your light has been extinguished.", 203, 20, RAYWHITE);
            DrawCentered("Press R to try again", 278, 24, GOLD);
            break;
        case GameState::Victory:
            DrawCentered("SIGNAL RESTORED", 113, 44, GOLD);
            DrawCentered("You escaped the corrupted system.", 187, 20, RAYWHITE);
            DrawCentered(TextFormat("Remaining light: %d%%", LightPercent(remainingLight)), 227, 20, GOLD);
            DrawCentered("Press R to play again", 290, 24, GOLD);
            break;
        case GameState::Playing:
            break;
    }
}
