#pragma once

namespace Configuration
{
    inline constexpr int ScreenWidth = 800;
    inline constexpr int ScreenHeight = 450;
    inline constexpr float GameplayZoom = 2.0f;
    static_assert(GameplayZoom > 0.0f);
    inline constexpr int TargetFps = 60;
    inline constexpr int TileSize = 32;
    inline constexpr float PlayerSize = 20.0f;
    inline constexpr float PlayerSpeed = 130.0f; // World units per second.

    // Brightness values are fractions of the unlit scene's original RGB.
    inline constexpr float AmbientBrightness = 0.04f;
    inline constexpr float PassiveLightRadius = 12.0f;
    inline constexpr float PassiveLightStrength = 0.40f;
    inline constexpr float LocalLightRadius = 96.0f; // Playtest value. SRS FR-04 specifies 48.
    inline constexpr float LocalLightStrength = 0.58f;

    inline constexpr int LightCapacity = 100;
    inline constexpr int LocalLightCost = 1;
    inline constexpr double LocalLightInterval = 5.0; // Seconds of cumulative active light.
    static_assert(LocalLightCost > 0 && LocalLightCost <= LightCapacity);
    static_assert(LocalLightInterval > 0);
}
