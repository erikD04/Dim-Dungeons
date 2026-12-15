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
    SecondaryExit = 5,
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

struct LevelExit
{
    Rectangle bounds;
    TileId type;
};

/// Wall boundary segment, oriented with solid tiles on its right in world coordinates.
struct ShadowEdge
{
    Vector2 start;
    Vector2 end;
};

/// Owns the validated map and its derived collision and shadow geometry.
class LevelHandler
{
public:
    /// Throws std::runtime_error with the path and reason if the level is invalid.
    explicit LevelHandler(const char *path);

    const LevelLayout &Layout() const { return layout; }
    const std::vector<Rectangle> &Solids() const { return solids; }
    const std::vector<ShadowEdge> &ShadowEdges() const { return shadowEdges; }
    Vector2 SpawnCenter() const { return spawnCenter; }
    const std::vector<Vector2> &EnemySpawnCenters() const { return enemySpawnCenters; }

    const std::vector<LevelExit> &Exits() const { return exits; }

private:
    void BuildShadowEdges();

    std::vector<LevelExit> exits;
    LevelLayout layout;
    std::vector<Rectangle> solids;
    std::vector<ShadowEdge> shadowEdges;
    Vector2 spawnCenter{};
    std::vector<Vector2> enemySpawnCenters;
};
