#pragma once

#include "raylib.h"

#include <vector>

namespace Collision
{
    /// Moves a rectangular body with wall sliding against world-space solids.
    /// Assumes the body does not initially overlap solid geometry.
    void MoveBody(Rectangle &body, Vector2 displacement,
                  const std::vector<Rectangle> &solids);
}
