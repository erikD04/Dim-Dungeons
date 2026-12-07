#pragma once

#include "raylib.h"

#include <vector>

constexpr int TileSize = 32;

enum TileId
{
    Floor = 0,
    Wall = 1,
    Spawn = 2,
    Exit = 3,
};

struct LevelLayout
{
    int width = 0;
    int height = 0;
    std::vector<std::vector<int>> tiles;
};

Rectangle TileBounds(int column, int row);

class LevelHandler
{
public:
    // Throws std::runtime_error with the path and reason if the level is invalid.
    explicit LevelHandler(const char *path);

    const LevelLayout &Layout() const { return layout; }
    const std::vector<Rectangle> &Solids() const { return solids; }
    Vector2 SpawnCenter() const { return spawnCenter; }

private:
    LevelLayout layout;
    std::vector<Rectangle> solids;
    Vector2 spawnCenter{};
};
