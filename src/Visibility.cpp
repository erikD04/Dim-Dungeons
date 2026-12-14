#include "Visibility.hpp"

#include <algorithm>

bool Visibility::IntersectsSegment(Rectangle solid, Vector2 start, Vector2 end)
{
    float enter = 0.0f;
    float leave = 1.0f;
    const auto clipAxis = [&](float origin, float direction, float low, float high)
    {
        if (direction == 0.0f)
        {
            return origin >= low && origin <= high;
        }
        const float a = (low - origin) / direction;
        const float b = (high - origin) / direction;
        enter = std::max(enter, std::min(a, b));
        leave = std::min(leave, std::max(a, b));
        return enter <= leave;
    };
    // Clip the segment to each rectangle slab. Tangency blocks sight.
    return clipAxis(start.x, end.x - start.x, solid.x, solid.x + solid.width) &&
           clipAxis(start.y, end.y - start.y, solid.y, solid.y + solid.height);
}

bool Visibility::HasLineOfSight(Vector2 start, Vector2 end, std::span<const Rectangle> solids)
{
    return std::none_of(solids.begin(), solids.end(), [&](Rectangle solid)
    {
        return IntersectsSegment(solid, start, end);
    });
}
