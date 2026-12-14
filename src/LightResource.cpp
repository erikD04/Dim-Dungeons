#include "LightResource.hpp"

bool LightResource::TrySpend(int amount)
{
    if (amount <= 0 || amount > remaining)
    {
        return false;
    }

    Deduct(amount);
    return true;
}

void LightResource::TakeDamage(int amount)
{
    if (amount > 0)
    {
        Deduct(amount > remaining ? remaining : amount);
    }
}

void LightResource::Reset()
{
    *this = LightResource{};
}

void LightResource::Deduct(int amount)
{
    remaining -= amount;
    if (remaining < Configuration::LocalLightCost)
    {
        localEnabled = false;
    }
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
