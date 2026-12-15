#include "PlayerHandler.hpp"

#include "Collision.hpp"
#include "Configuration.hpp"
#include "raymath.h"

#include <algorithm>

PlayerHandler::PlayerHandler(Vector2 spawnCenter)
{
    PlaceAtSpawn(spawnCenter);
}

void PlayerHandler::PlaceAtSpawn(Vector2 spawnCenter)
{
    bounds = {spawnCenter.x - Configuration::PlayerSize / 2,
              spawnCenter.y - Configuration::PlayerSize / 2,
              Configuration::PlayerSize, Configuration::PlayerSize};
}

void PlayerHandler::AdvanceImmunity(float elapsed)
{
    immunityRemaining = std::max(0.0f, immunityRemaining - elapsed);
}

bool PlayerHandler::RegisterHit()
{
    if (IsImmune())
    {
        return false;
    }
    immunityRemaining = Configuration::DamageImmunityDuration;
    return true;
}

void PlayerHandler::Update(Vector2 input, float elapsed, const std::vector<Rectangle> &solids)
{
    if (input.x != 0)
    {
        facing = input.x < 0 ? PlayerFacing::Left : PlayerFacing::Right;
    }
    else if (input.y != 0)
    {
        facing = input.y < 0 ? PlayerFacing::Up : PlayerFacing::Down;
    }

    const Vector2 direction = Vector2Normalize(input);
    Collision::MoveBody(bounds, Vector2Scale(direction, Configuration::PlayerSpeed * elapsed), solids);
}

Vector2 PlayerHandler::Position() const
{
    return {bounds.x, bounds.y};
}

Vector2 PlayerHandler::Center() const
{
    return {bounds.x + bounds.width / 2, bounds.y + bounds.height / 2};
}
