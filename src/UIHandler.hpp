#pragma once

#include "GameState.hpp"

/// Developer display flags, independent of gameplay state.
struct DebugView
{
    bool fullBright = false;
    bool overview = false;
    bool performance = false;
};

/// Draws the light meter and optional developer overlays in screen space.
class UIHandler
{
public:
    void Draw(int remainingLight, float revealRemaining, const DebugView &debug, int room) const;
    void DrawScreen(GameState state, int remainingLight) const;
};
