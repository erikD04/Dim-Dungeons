#include "Pathfinding.hpp"

#include "Configuration.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <queue>

namespace
{
    bool Walkable(const LevelLayout &level, Pathfinding::Tile tile)
    {
        return tile.column >= 0 && tile.column < level.width &&
               tile.row >= 0 && tile.row < level.height &&
               level.tiles[tile.row][tile.column] != Wall;
    }
}

Pathfinding::Tile Pathfinding::WorldToTile(Vector2 position)
{
    return {static_cast<int>(std::floor(position.x / Configuration::TileSize)),
            static_cast<int>(std::floor(position.y / Configuration::TileSize))};
}

Vector2 Pathfinding::TileCenter(Tile tile)
{
    const Rectangle bounds = TileBounds(tile.column, tile.row);
    return {bounds.x + bounds.width / 2, bounds.y + bounds.height / 2};
}

std::vector<Pathfinding::Tile> Pathfinding::FindPath(const LevelLayout &level, Tile start, Tile goal)
{
    if (!Walkable(level, start) || !Walkable(level, goal))
    {
        return {};
    }
    if (start == goal)
    {
        return {start};
    }

    const auto indexOf = [&](Tile tile)
    {
        return tile.row * level.width + tile.column;
    };
    const auto tileAt = [&](int index)
    {
        return Tile{index % level.width, index / level.width};
    };
    const auto heuristic = [&](Tile tile)
    {
        return std::abs(tile.column - goal.column) + std::abs(tile.row - goal.row);
    };

    struct Candidate
    {
        int index;
        int distance;
        int estimate;
        bool operator<(const Candidate &other) const
        {
            return estimate == other.estimate ? distance < other.distance : estimate > other.estimate;
        }
    };
    constexpr std::array<Tile, 4> directions{{{1, 0}, {0, 1}, {-1, 0}, {0, -1}}};
    const int startIndex = indexOf(start);
    const int goalIndex = indexOf(goal);
    std::vector<int> distance(level.width * level.height, std::numeric_limits<int>::max());
    std::vector<int> parent(distance.size(), -1);
    std::priority_queue<Candidate> open;
    distance[startIndex] = 0;
    open.push({startIndex, 0, heuristic(start)});

    while (!open.empty())
    {
        const Candidate current = open.top();
        open.pop();
        if (current.distance != distance[current.index])
        {
            continue;
        }
        if (current.index == goalIndex)
        {
            std::vector<Tile> path;
            for (int index = goalIndex; index != -1; index = parent[index])
            {
                path.push_back(tileAt(index));
            }
            std::reverse(path.begin(), path.end());
            return path;
        }

        const Tile tile = tileAt(current.index);
        for (Tile direction : directions)
        {
            const Tile next{tile.column + direction.column, tile.row + direction.row};
            if (!Walkable(level, next))
            {
                continue;
            }
            const int index = indexOf(next);
            const int nextDistance = current.distance + 1;
            if (nextDistance < distance[index])
            {
                distance[index] = nextDistance;
                parent[index] = current.index;
                open.push({index, nextDistance, nextDistance + heuristic(next)});
            }
        }
    }
    return {};
}
