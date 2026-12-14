#include "Campaign.hpp"

#include <array>
#include <stdexcept>
#include <string>

namespace
{
    struct RoomDefinition
    {
        RoomId id;
        const char *path;
        RoomId primary;
        RoomId secondary;
    };

    constexpr std::array Rooms{
        RoomDefinition{RoomId::Introduction, "assets/levels/room_1.txt", RoomId::Shortcut, RoomId::Detour},
        RoomDefinition{RoomId::Shortcut, "assets/levels/room_2.txt", RoomId::Final, RoomId::None},
        RoomDefinition{RoomId::Detour, "assets/levels/room_3.txt", RoomId::Final, RoomId::None},
        RoomDefinition{RoomId::Final, "assets/levels/room_4.txt", RoomId::Victory, RoomId::None},
    };

    const RoomDefinition &Definition(RoomId room)
    {
        for (const auto &definition : Rooms)
        {
            if (definition.id == room)
            {
                return definition;
            }
        }
        throw std::runtime_error("Invalid campaign room ID: " + std::to_string(static_cast<int>(room)));
    }
}

LevelHandler Campaign::LoadRoom(RoomId room)
{
    const auto &definition = Definition(room);
    LevelHandler level(definition.path);
    bool primaryFound = false;
    bool secondaryFound = false;
    for (const auto &exit : level.Exits())
    {
        primaryFound |= exit.type == Exit;
        secondaryFound |= exit.type == SecondaryExit;
    }
    if (!primaryFound || secondaryFound != (definition.secondary != RoomId::None))
    {
        throw std::runtime_error(std::string(definition.path) + ": exit tiles do not match campaign destinations");
    }

    if (definition.primary != RoomId::Victory)
    {
        Definition(definition.primary);
    }
    if (definition.secondary != RoomId::None)
    {
        Definition(definition.secondary);
    }
    return level;
}

RoomId Campaign::Destination(RoomId room, TileId exit)
{
    const auto &definition = Definition(room);
    const RoomId destination = exit == Exit ? definition.primary :
                               exit == SecondaryExit ? definition.secondary : RoomId::None;
    if (destination == RoomId::None)
    {
        throw std::runtime_error(std::string(definition.path) + ": exit has no campaign destination");
    }
    return destination;
}
