#pragma once

#include "raylib.h"

#include <vector>

enum TileId
{
    Floor = 0,
    Wall = 1,
    Spawn = 2,
    Exit = 3,
    EnemySpawn = 4,
};

/// Tile IDs indexed by row, then column.
struct LevelLayout
{
    int width = 0;
    int height = 0;
    std::vector<std::vector<int>> tiles;
};

/// Convert a tile index to its world-space rectangle.
Rectangle TileBounds(int column, int row);

/// Owns the validated map and its derived collision geometry.
class LevelHandler
{
public:
    /// Throws std::runtime_error with the path and reason if the level is invalid.
    explicit LevelHandler(const char *path);

    const LevelLayout &Layout() const { return layout; }
    const std::vector<Rectangle> &Solids() const { return solids; }
    Vector2 SpawnCenter() const { return spawnCenter; }
    const std::vector<Vector2> &EnemySpawnCenters() const { return enemySpawnCenters; }

private:
    LevelLayout layout;
    std::vector<Rectangle> solids;
    Vector2 spawnCenter{};
    std::vector<Vector2> enemySpawnCenters;
};
