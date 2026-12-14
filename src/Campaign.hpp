#pragma once

#include "LevelHandler.hpp"

enum class RoomId
{
    None,
    Introduction,
    Shortcut,
    Detour,
    Final,
    Victory,
};

namespace Campaign
{
    /// Load and validate the tilemap against its configured exit destinations.
    LevelHandler LoadRoom(RoomId room);

    /// Resolve an exit to the next room or the final victory outcome.
    RoomId Destination(RoomId room, TileId exit);
}
