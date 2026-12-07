#include "LightResource.hpp"

bool LightResource::TrySpend(int amount)
{
    if (amount <= 0 || amount > remaining)
    {
        return false;
    }

    remaining -= amount;
    if (remaining < Configuration::LocalLightCost)
    {
        localEnabled = false;
    }
    return true;
}

void LightResource::Update(double elapsed, bool togglePressed)
{
    // Elapsed time belongs to the previous frame's lighting state.
    if (localEnabled)
    {
        activeTime += elapsed;
        while (localEnabled && activeTime >= Configuration::LocalLightInterval)
        {
            TrySpend(Configuration::LocalLightCost);
            activeTime -= Configuration::LocalLightInterval;
        }
    }

    if (togglePressed)
    {
        localEnabled = !localEnabled && remaining >= Configuration::LocalLightCost;
    }
}
