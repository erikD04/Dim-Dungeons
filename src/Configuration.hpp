#pragma once

#include <array>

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
    inline constexpr std::array<unsigned char, 3> PlayerFullLight{255, 255, 200};
    inline constexpr std::array<unsigned char, 3> PlayerHalfLight{214, 201, 74};
    inline constexpr std::array<unsigned char, 3> PlayerLowLight{168, 155, 58};
    inline constexpr std::array<unsigned char, 3> PlayerDamageColor{255, 48, 48};

    inline constexpr float EnemySize = 20.0f;
    inline constexpr float EnemyRenderSize = 24.0f; // Presentation size, independent of collision bounds.
    inline constexpr float EnemyChaseSpeed = 110.0f;
    inline constexpr float EnemyPatrolSpeed = 65.0f;
    inline constexpr float EnemyActivationRadius = 64.0f;
    inline constexpr float EnemyDetectionRadius = 128.0f;
    inline constexpr float EnemyLostSightGrace = 0.5f; // Seconds to pursue the last visible position.
    inline constexpr float EnemyReplanInterval = 0.25f; // Seconds between route searches.
    inline constexpr float EnemyStunDuration = 5.0f;

    inline constexpr int FlashCost = 10;
    inline constexpr float FlashRadius = 128.0f;
    inline constexpr float FlashDuration = 0.3f;
    inline constexpr int RevealCost = 25;
    inline constexpr float RevealDuration = 2.5f;

    // Brightness values are fractions of the unlit scene's original RGB.
    inline constexpr float AmbientBrightness = 0.04f;
    inline constexpr float WallIlluminationMultiplier = 0.25f;
    static_assert(WallIlluminationMultiplier >= 0.0f && WallIlluminationMultiplier <= 1.0f);
    inline constexpr float PassiveLightRadius = 12.0f;
    inline constexpr float PassiveLightStrength = 0.40f;
    inline constexpr float LocalLightRadius = 96.0f; // Playtest value. SRS FR-04 specifies 48.
    inline constexpr float LocalLightStrength = 0.58f;

    inline constexpr int LightCapacity = 100;
    inline constexpr int EnemyContactDamage = 15;
    inline constexpr float DamageImmunityDuration = 1.5f;
    inline constexpr int CriticalLightThreshold = 20;
    inline constexpr int LocalLightCost = 1;
    inline constexpr double LocalLightInterval = 3.0; // Seconds of cumulative active light.
    static_assert(LocalLightCost > 0 && LocalLightCost <= LightCapacity);
    static_assert(LocalLightInterval > 0);
}
