#include "GameController.hpp"

#include <cstdio>
#include <stdexcept>

int main() try
{
#ifdef __EMSCRIPTEN__
    // The browser continues calling the controller after main returns.
    static GameController game;
#else
    GameController game;
#endif
    return game.Run();
}
catch (const std::runtime_error &error)
{
    std::fprintf(stderr, "Dim Dungeons: %s\n", error.what());
    return 1;
}
