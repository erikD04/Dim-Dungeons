#pragma once

#include "raylib.h"

#include <span>

namespace Visibility
{
    /// Returns true if the segment touches or crosses the rectangle.
    bool IntersectsSegment(Rectangle solid, Vector2 start, Vector2 end);

    /// Tests sight between two world points against environmental solids.
    bool HasLineOfSight(Vector2 start, Vector2 end, std::span<const Rectangle> solids);
}
