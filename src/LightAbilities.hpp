#pragma once

#include "raylib.h"

#include <span>
#include <vector>

class EnemyAI;
class LightResource;

/// Purchases light effects and tracks their independent visual timers.
class LightAbilities
{
public:
    /// Advance effects before processing this frame's activation requests.
    void Update(float elapsed);
    void Reset();

    /// Apply Flash once and return targets whose new stun starts this frame.
    std::vector<EnemyAI *> TryFlash(LightResource &light, Vector2 center,
                                   std::span<EnemyAI> enemies, std::span<const Rectangle> solids);
    bool TryReveal(LightResource &light);

    /// Fraction of the visual burst remaining, from zero to one.
    float FlashIntensity() const;
    float RevealRemaining() const { return revealRemaining; }

private:
    float flashRemaining = 0;
    float revealRemaining = 0;
};
