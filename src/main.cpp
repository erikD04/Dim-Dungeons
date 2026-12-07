#include "GameController.hpp"

#include <cstdio>
#include <stdexcept>

int main() try
{
    GameController game;
    return game.Run();
}
catch (const std::runtime_error &error)
{
    std::fprintf(stderr, "Dim Dungeons: %s\n", error.what());
    return 1;
}
