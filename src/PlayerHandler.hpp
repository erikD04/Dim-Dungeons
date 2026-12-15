#pragma once

#include "raylib.h"

#include <vector>

enum class PlayerFacing
{
    Left,
    Right,
    Up,
    Down,
};

/// Owns the player's world-space position and collision bounds.
class PlayerHandler
{
public:
    /// Center the player on the level's spawn point.
    explicit PlayerHandler(Vector2 spawnCenter);

    /// Normalize directional input and move for the elapsed seconds.
    void Update(Vector2 input, float elapsed, const std::vector<Rectangle> &solids);

    /// Move to a new room's spawn without resetting damage immunity.
    void PlaceAtSpawn(Vector2 spawnCenter);
    void AdvanceImmunity(float elapsed);

    /// Start damage immunity if the player can take a hit now.
    bool RegisterHit();
    bool IsImmune() const { return immunityRemaining > 0; }

    /// Returns the top-left world-space position of the player.
    Vector2 Position() const;

    /// Returns the world-space center of the player.
    Vector2 Center() const;

    /// Returns the player's rectangular collision bounds.
    Rectangle Bounds() const { return bounds; }
    PlayerFacing Facing() const { return facing; }

private:
    Rectangle bounds{};
    PlayerFacing facing = PlayerFacing::Right;
    float immunityRemaining = 0;
};
