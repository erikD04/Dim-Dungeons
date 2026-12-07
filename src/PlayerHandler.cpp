#include "PlayerHandler.hpp"

#include "Collision.hpp"
#include "Configuration.hpp"
#include "raymath.h"

PlayerHandler::PlayerHandler(Vector2 spawnCenter)
    : bounds{spawnCenter.x - Configuration::PlayerSize / 2,
             spawnCenter.y - Configuration::PlayerSize / 2,
             Configuration::PlayerSize, Configuration::PlayerSize}
{
}

void PlayerHandler::Update(Vector2 input, float elapsed, const std::vector<Rectangle> &solids)
{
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
