#pragma once

#include "Configuration.hpp"

/// Owns the shared light balance and local illumination timing.
class LightResource
{
public:
    /// Spend a positive amount only if the balance can cover it.
    bool TrySpend(int amount);

    /// Deduct damage even if it exceeds the remaining balance.
    void TakeDamage(int amount);
    void Reset();

    /// Charge elapsed active time, then apply the current toggle request.
    void Update(double elapsed, bool togglePressed);
    int Remaining() const { return remaining; }
    bool LocalEnabled() const { return localEnabled; }

private:
    void Deduct(int amount);

    int remaining = Configuration::LightCapacity;
    double activeTime = 0.0;
    bool localEnabled = false;
};
