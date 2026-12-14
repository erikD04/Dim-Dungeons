#include "Collision.hpp"

#include "raymath.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace
{
    void MoveBodyStep(Rectangle &body, Vector2 displacement,
                      const std::array<std::span<const Rectangle>, 2> &obstacleSets)
    {
        // Clamp each axis to the nearest wall along its path, even if the
        // requested endpoint is beyond that wall. Resolve X first for wall sliding.
        float x = body.x + displacement.x;
        for (const auto obstacles : obstacleSets)
        {
            for (const Rectangle &solid : obstacles)
            {
                if (body.y >= solid.y + solid.height || body.y + body.height <= solid.y)
                {
                    continue;
                }

                if (displacement.x > 0 && body.x <= solid.x - body.width)
                {
                    x = std::min(x, solid.x - body.width);
                }
                else if (displacement.x < 0 && body.x >= solid.x + solid.width)
                {
                    x = std::max(x, solid.x + solid.width);
                }
            }
        }
        body.x = x;

        float y = body.y + displacement.y;
        for (const auto obstacles : obstacleSets)
        {
            for (const Rectangle &solid : obstacles)
            {
                if (body.x >= solid.x + solid.width || body.x + body.width <= solid.x)
                {
                    continue;
                }

                if (displacement.y > 0 && body.y <= solid.y - body.height)
                {
                    y = std::min(y, solid.y - body.height);
                }
                else if (displacement.y < 0 && body.y >= solid.y + solid.height)
                {
                    y = std::max(y, solid.y + solid.height);
                }
            }
        }
        body.y = y;
    }
}

void Collision::MoveBody(Rectangle &body, Vector2 displacement,
                         std::span<const Rectangle> solids, std::span<const Rectangle> obstacles)
{
    // Keep long diagonal moves close to the intended path around corners.
    constexpr float MaxStepDistance = 10.0f;
    const int steps = std::max(1, static_cast<int>(
                                      std::ceil(Vector2Length(displacement) / MaxStepDistance)));
    const Vector2 step = Vector2Scale(displacement, 1.0f / steps);
    const std::array obstacleSets{solids, obstacles};
    for (int i = 0; i < steps; ++i)
    {
        MoveBodyStep(body, step, obstacleSets);
    }
}
