#include "LevelHandler.hpp"

#include "Configuration.hpp"

#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

Rectangle TileBounds(int column, int row)
{
    return {static_cast<float>(column) * Configuration::TileSize, static_cast<float>(row) * Configuration::TileSize,
            Configuration::TileSize, Configuration::TileSize};
}

LevelHandler::LevelHandler(const char *path)
{
    const auto invalid = [path](const std::string &reason)
    {
        return std::runtime_error(std::string(path) + ": " + reason);
    };

    std::ifstream file(path);
    if (!file)
    {
        throw invalid("could not open level file");
    }

    std::string line;
    std::getline(file, line);
    std::istringstream header(line);
    std::string extra;
    constexpr int MaxMapDimension = 1024;
    if (!(header >> layout.width) || !std::isspace(header.peek()) ||
        !(header >> layout.height) || (header >> extra) ||
        layout.width < 3 || layout.height < 3 ||
        layout.width > MaxMapDimension || layout.height > MaxMapDimension)
    {
        throw invalid("expected width and height between 3 and 1024 on the first line");
    }

    bool foundSpawn = false;
    for (int row = 0; row < layout.height; ++row)
    {
        const std::string rowLabel = "tile row " + std::to_string(row + 1);
        if (!std::getline(file, line))
        {
            throw invalid("missing " + rowLabel);
        }

        std::istringstream fields(line);
        auto &tiles = layout.tiles.emplace_back();
        for (int column = 0; column < layout.width; ++column)
        {
            // Parse whole tokens so adjacent values such as 1+1 are invalid.
            std::string token;
            if (!(fields >> token))
            {
                throw invalid(rowLabel + " has too few tiles");
            }
            if (token.size() != 1 || token[0] < '0' || token[0] > '5')
            {
                throw invalid(rowLabel + " contains an invalid tile ID: " + token);
            }
            const int tile = token[0] - '0';

            const bool boundary = row == 0 || row == layout.height - 1 ||
                                  column == 0 || column == layout.width - 1;
            if (boundary && tile != Wall)
            {
                throw invalid(rowLabel + " has a non-solid boundary tile");
            }

            if (tile == Wall)
            {
                solids.push_back(TileBounds(column, row));
            }
            else if (tile == Spawn)
            {
                if (foundSpawn)
                {
                    throw invalid("expected exactly one player spawn, found multiple");
                }
                foundSpawn = true;
                const Rectangle bounds = TileBounds(column, row);
                spawnCenter = {bounds.x + bounds.width / 2, bounds.y + bounds.height / 2};
            }
            else if (tile == EnemySpawn)
            {
                const Rectangle bounds = TileBounds(column, row);
                enemySpawnCenters.push_back({bounds.x + bounds.width / 2, bounds.y + bounds.height / 2});
            }
            else if (tile == Exit || tile == SecondaryExit)
            {
                exits.push_back({TileBounds(column, row), static_cast<TileId>(tile)});
            }
            tiles.push_back(tile);
        }
        if (fields >> extra)
        {
            throw invalid(rowLabel + " has too many tiles");
        }
    }
    if (file >> extra)
    {
        throw invalid("unexpected data after the last tile row");
    }
    if (file.bad())
    {
        throw invalid("error reading level file");
    }
    if (!foundSpawn)
    {
        throw invalid("expected exactly one player spawn, found none");
    }
    BuildShadowEdges();
}

void LevelHandler::BuildShadowEdges()
{
    const auto isWall = [&](int column, int row)
    {
        return column >= 0 && column < layout.width && row >= 0 && row < layout.height &&
               layout.tiles[row][column] == Wall;
    };

    // Scan horizontal and vertical grid lines. Shared edges cancel, and runs of
    // the same sign merge without joining edges whose solid sides differ.
    for (bool horizontal : {true, false})
    {
        const int lineCount = horizontal ? layout.height : layout.width;
        const int lineLength = horizontal ? layout.width : layout.height;
        for (int line = 0; line <= lineCount; ++line)
        {
            int runStart = 0;
            int runDirection = 0;
            for (int along = 0; along <= lineLength; ++along)
            {
                int direction = 0;
                if (along < lineLength)
                {
                    direction = horizontal ? isWall(along, line) - isWall(along, line - 1) :
                                             isWall(line - 1, along) - isWall(line, along);
                }
                if (direction == runDirection)
                {
                    continue;
                }
                if (runDirection != 0)
                {
                    const auto pointAt = [&](int offset)
                    {
                        const Rectangle tile = horizontal ? TileBounds(offset, line) : TileBounds(line, offset);
                        return Vector2{tile.x, tile.y};
                    };
                    const Vector2 start = pointAt(runStart);
                    const Vector2 end = pointAt(along);
                    shadowEdges.push_back(runDirection > 0 ? ShadowEdge{start, end} : ShadowEdge{end, start});
                }
                runStart = along;
                runDirection = direction;
            }
        }
    }
}
