#pragma once

#include "raylib.h"

#include <vector>

/// Owns the player's world-space position and collision bounds.
class PlayerHandler
{
public:
    /// Center the player on the level's spawn point.
    explicit PlayerHandler(Vector2 spawnCenter);

    /// Normalize directional input and move for the elapsed seconds.
    void Update(Vector2 input, float elapsed, const std::vector<Rectangle> &solids);

    /// Returns the top-left world-space position of the player.
    Vector2 Position() const;

    /// Returns the world-space center of the player.
    Vector2 Center() const;

    /// Returns the player's rectangular collision bounds.
    Rectangle Bounds() const { return bounds; }

private:
    Rectangle bounds;
};
