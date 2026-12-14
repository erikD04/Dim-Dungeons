#include "LightAbilities.hpp"

#include "Configuration.hpp"
#include "EnemyAI.hpp"
#include "LightResource.hpp"
#include "Visibility.hpp"
#include "raymath.h"

#include <algorithm>

void LightAbilities::Update(float elapsed)
{
    flashRemaining = std::max(0.0f, flashRemaining - elapsed);
    revealRemaining = std::max(0.0f, revealRemaining - elapsed);
}

void LightAbilities::Reset()
{
    *this = LightAbilities{};
}

std::vector<EnemyAI *> LightAbilities::TryFlash(LightResource &light, Vector2 center,
                                                std::span<EnemyAI> enemies, std::span<const Rectangle> solids)
{
    if (flashRemaining > 0 || !light.TrySpend(Configuration::FlashCost))
    {
        return {};
    }

    flashRemaining = Configuration::FlashDuration;
    std::vector<EnemyAI *> targets;
    for (EnemyAI &enemy : enemies)
    {
        const Vector2 target = enemy.Center();
        if (Vector2DistanceSqr(center, target) <= Configuration::FlashRadius * Configuration::FlashRadius &&
            Visibility::HasLineOfSight(center, target, solids))
        {
            enemy.Stun();
            targets.push_back(&enemy);
        }
    }
    return targets;
}

bool LightAbilities::TryReveal(LightResource &light)
{
    if (revealRemaining > 0 || !light.TrySpend(Configuration::RevealCost))
    {
        return false;
    }

    revealRemaining = Configuration::RevealDuration;
    return true;
}

float LightAbilities::FlashIntensity() const
{
    return flashRemaining / Configuration::FlashDuration;
}
