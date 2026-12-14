#pragma once

#include "LevelHandler.hpp"

namespace Pathfinding
{
    struct Tile
    {
        int column;
        int row;
        bool operator==(const Tile &) const = default;
    };

    /// Convert world coordinates to the containing tile, including negative coordinates.
    Tile WorldToTile(Vector2 position);
    Vector2 TileCenter(Tile tile);

    /// Find a shortest four-way route including both endpoints, or return an empty route.
    std::vector<Tile> FindPath(const LevelLayout &level, Tile start, Tile goal);
}
