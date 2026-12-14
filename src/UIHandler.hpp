#pragma once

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
    void Draw(int remainingLight, float revealRemaining, const DebugView &debug) const;
};
