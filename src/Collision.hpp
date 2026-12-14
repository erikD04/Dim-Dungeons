#pragma once

#include "raylib.h"

#include <span>

namespace Collision
{
    /// Moves a rectangular body with wall sliding against solids and optional temporary obstacles.
    /// Assumes the body does not initially overlap either set.
    void MoveBody(Rectangle &body, Vector2 displacement,
                  std::span<const Rectangle> solids, std::span<const Rectangle> obstacles = {});
}
