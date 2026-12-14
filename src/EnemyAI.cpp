#include "EnemyAI.hpp"

#include "Collision.hpp"
#include "raymath.h"

#include <algorithm>
#include <array>
#include <utility>

namespace
{
    constexpr float ArrivalTolerance = 0.001f;

    bool IntersectsSegment(Rectangle solid, Vector2 start, Vector2 end)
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
}

EnemyAI::EnemyAI(Vector2 spawnCenter)
    : bounds{spawnCenter.x - Configuration::EnemySize / 2,
             spawnCenter.y - Configuration::EnemySize / 2,
             Configuration::EnemySize, Configuration::EnemySize}
{
}

Vector2 EnemyAI::Position() const
{
    return {bounds.x, bounds.y};
}

Vector2 EnemyAI::Center() const
{
    return {bounds.x + bounds.width / 2, bounds.y + bounds.height / 2};
}

bool EnemyAI::CanHarm() const
{
    return state == EnemyState::Chasing || state == EnemyState::Patrolling;
}

bool EnemyAI::Detects(Vector2 playerCenter, const std::vector<Rectangle> &solids) const
{
    const Vector2 center = Center();
    const float radius = awakened ? Configuration::EnemyDetectionRadius : Configuration::EnemyActivationRadius;
    return Vector2DistanceSqr(center, playerCenter) <= radius * radius &&
           std::none_of(solids.begin(), solids.end(), [&](Rectangle solid)
           {
               return IntersectsSegment(solid, center, playerCenter);
           });
}

void EnemyAI::ClearRoute()
{
    path.clear();
    waypoint = 0;
    detourStep = detour.size();
    detourRetryRemaining = 0;
    plannedGoal.reset();
    replanRemaining = 0;
}

void EnemyAI::Stun(float duration)
{
    if (duration > 0)
    {
        state = EnemyState::Stunned;
        ClearRoute();
        timeWithoutDetection = 0;
        stunRemaining = std::max(stunRemaining, duration);
    }
}

void EnemyAI::StartRoute(std::vector<Pathfinding::Tile> route, const std::vector<Rectangle> &solids)
{
    path = std::move(route);
    waypoint = 0;
    if (path.size() < 2)
    {
        return;
    }

    const Vector2 center = Center();
    const Vector2 next = Pathfinding::TileCenter(path[1]);
    // Expanding solids by the body's half-size tests clearance for the whole move.
    const bool blocked = std::any_of(solids.begin(), solids.end(), [&](Rectangle solid)
    {
        const Rectangle expanded{solid.x - bounds.width / 2, solid.y - bounds.height / 2,
                                 solid.width + bounds.width, solid.height + bounds.height};
        return IntersectsSegment(expanded, center, next);
    });
    if (!blocked)
    {
        waypoint = 1;
    }
}

void EnemyAI::PlanPatrol(const LevelHandler &level)
{
    using Pathfinding::Tile;
    constexpr std::array<Tile, 4> directions{{{1, 0}, {0, 1}, {-1, 0}, {0, -1}}};
    constexpr std::size_t MaxPatrolWaypoints = 5; // Including the starting tile.
    const Tile start = Pathfinding::WorldToTile(Center());
    // Prefer a destination two tiles away, then fall back to a reachable neighbor.
    for (int distance : {2, 1})
    {
        for (std::size_t offset = 0; offset < directions.size(); ++offset)
        {
            const std::size_t index = (patrolDirection + offset) % directions.size();
            const Tile direction = directions[index];
            const Tile goal{start.column + direction.column * distance, start.row + direction.row * distance};
            auto route = Pathfinding::FindPath(level.Layout(), start, goal);
            if (!route.empty() && route.size() <= MaxPatrolWaypoints)
            {
                StartRoute(std::move(route), level.Solids());
                patrolDirection = (index + 1) % directions.size();
                return;
            }
        }
    }
    ClearRoute();
}

bool EnemyAI::PlanDetour(Vector2 target, Vector2 blockedTarget, const std::vector<Rectangle> &solids,
                        std::span<const Rectangle> otherEnemies)
{
    const Vector2 center = Center();
    const Vector2 delta = Vector2Subtract(blockedTarget, center);
    const bool horizontal = std::abs(delta.x) >= std::abs(delta.y);
    constexpr float Clearance = 0.5f;

    for (Rectangle enemy : otherEnemies)
    {
        const Rectangle expanded{enemy.x - bounds.width / 2, enemy.y - bounds.height / 2,
                                 enemy.width + bounds.width, enemy.height + bounds.height};
        if (!IntersectsSegment(expanded, center, blockedTarget))
        {
            continue;
        }

        const float sideLow = (horizontal ? expanded.y : expanded.x) - Clearance;
        const float sideHigh = horizontal ? expanded.y + expanded.height + Clearance
                                          : expanded.x + expanded.width + Clearance;
        const float sidePosition = horizontal ? center.y : center.x;
        const float forwardLow = horizontal ? expanded.x : expanded.y;
        const float forwardHigh = horizontal ? expanded.x + expanded.width : expanded.y + expanded.height;
        const float forward = (horizontal ? delta.x : delta.y) >= 0 ? forwardHigh + Clearance
                                                                    : forwardLow - Clearance;
        const bool lowFirst = std::abs(sidePosition - sideLow) <= std::abs(sidePosition - sideHigh);
        const std::array sides = lowFirst ? std::array{sideLow, sideHigh} : std::array{sideHigh, sideLow};
        for (float side : sides)
        {
            const Vector2 beside = horizontal ? Vector2{center.x, side} : Vector2{side, center.y};
            const Vector2 beyond = horizontal ? Vector2{forward, side} : Vector2{side, forward};
            Rectangle probe = bounds;
            bool clear = true;
            // Probe both sides without moving the real body or changing the tile route.
            for (Vector2 point : {beside, beyond, target})
            {
                const Vector2 probeCenter{probe.x + probe.width / 2, probe.y + probe.height / 2};
                Collision::MoveBody(probe, Vector2Subtract(point, probeCenter), solids, otherEnemies);
                const Vector2 actual{probe.x + probe.width / 2, probe.y + probe.height / 2};
                if (Vector2DistanceSqr(actual, point) > ArrivalTolerance * ArrivalTolerance)
                {
                    clear = false;
                    break;
                }
            }
            if (clear)
            {
                detour = {beside, beyond};
                detourStep = 0;
                return true;
            }
        }
    }
    return false;
}

void EnemyAI::FollowDetour(float &budget, const std::vector<Rectangle> &solids,
                           std::span<const Rectangle> otherEnemies)
{
    while (detourStep < detour.size())
    {
        const Vector2 center = Center();
        const Vector2 delta = Vector2Subtract(detour[detourStep], center);
        const float distance = Vector2Length(delta);
        if (distance <= ArrivalTolerance)
        {
            ++detourStep;
            continue;
        }
        const float step = std::min(budget, distance);
        if (step <= 0)
        {
            return;
        }
        const Vector2 move = Vector2Scale(delta, step / distance);
        Collision::MoveBody(bounds, move, solids, otherEnemies);
        budget -= step;
        if (Vector2DistanceSqr(Center(), Vector2Add(center, move)) > ArrivalTolerance * ArrivalTolerance)
        {
            // Another enemy moved into the detour. Yield and retain the tile route.
            detourStep = detour.size();
            budget = 0;
            detourRetryRemaining = Configuration::EnemyReplanInterval;
            return;
        }
    }
}

bool EnemyAI::MoveToward(Vector2 target, float &budget, const std::vector<Rectangle> &solids,
                         std::span<const Rectangle> otherEnemies, std::optional<Vector2> next)
{
    const Vector2 center = Center();
    const Vector2 delta = Vector2Subtract(target, center);
    const float distance = Vector2Length(delta);
    if (distance <= ArrivalTolerance)
    {
        return true;
    }
    const float step = std::min(budget, distance);
    if (step <= 0)
    {
        return false;
    }

    const Vector2 displacement = Vector2Scale(delta, step / distance);
    const Rectangle original = bounds;
    Collision::MoveBody(bounds, displacement, solids, otherEnemies);
    budget -= step;
    if (Vector2DistanceSqr(Center(), Vector2Add(center, displacement)) <= ArrivalTolerance * ArrivalTolerance)
    {
        return Vector2DistanceSqr(Center(), target) <= ArrivalTolerance * ArrivalTolerance;
    }

    Rectangle wallsOnly = original;
    if (!otherEnemies.empty())
    {
        Collision::MoveBody(wallsOnly, displacement, solids);
        if (Vector2DistanceSqr({bounds.x, bounds.y}, {wallsOnly.x, wallsOnly.y}) >
            ArrivalTolerance * ArrivalTolerance)
        {
            if (detourRetryRemaining <= 0)
            {
                detourRetryRemaining = Configuration::EnemyReplanInterval;
                if (!PlanDetour(target, target, solids, otherEnemies) && next &&
                    PlanDetour(*next, target, solids, otherEnemies))
                {
                    // The occupied waypoint can be passed if the detour rejoins the next one safely.
                    ++waypoint;
                }
            }
            return false;
        }
    }

    ClearRoute();
    replanRemaining = Configuration::EnemyReplanInterval;
    return false;
}

bool EnemyAI::FollowPath(float &budget, const std::vector<Rectangle> &solids,
                         std::span<const Rectangle> otherEnemies)
{
    while (waypoint < path.size())
    {
        std::optional<Vector2> next;
        if (waypoint + 1 < path.size())
        {
            next = Pathfinding::TileCenter(path[waypoint + 1]);
        }
        if (!MoveToward(Pathfinding::TileCenter(path[waypoint]), budget, solids, otherEnemies, next))
        {
            return false;
        }
        ++waypoint;
    }
    return true;
}

void EnemyAI::Update(Vector2 playerCenter, float elapsed, const LevelHandler &level,
                     std::span<const Rectangle> otherEnemies)
{
    if (state == EnemyState::Stunned)
    {
        const float paused = std::min(stunRemaining, elapsed);
        stunRemaining -= paused;
        elapsed -= paused;
        if (stunRemaining > 0)
        {
            return;
        }
    }

    if (Detects(playerCenter, level.Solids()))
    {
        if (state == EnemyState::Patrolling && !lastKnown)
        {
            ClearRoute();
        }
        awakened = true;
        state = EnemyState::Chasing;
        timeWithoutDetection = 0;
        lastKnown = playerCenter;
    }
    else if (state == EnemyState::Chasing)
    {
        timeWithoutDetection += elapsed;
        if (timeWithoutDetection >= Configuration::EnemyLostSightGrace)
        {
            // Investigation has the same destination, so preserve the route and waypoint.
            state = EnemyState::Patrolling;
        }
    }
    else if (state == EnemyState::Stunned)
    {
        state = awakened ? EnemyState::Patrolling : EnemyState::Dormant;
    }
    if (state == EnemyState::Dormant)
    {
        return;
    }

    replanRemaining -= elapsed;
    detourRetryRemaining -= elapsed;
    const bool chasing = state == EnemyState::Chasing;
    float budget = elapsed * (chasing ? Configuration::EnemyChaseSpeed : Configuration::EnemyPatrolSpeed);
    if (detourStep < detour.size())
    {
        FollowDetour(budget, level.Solids(), otherEnemies);
        if (detourStep < detour.size() || budget <= 0)
        {
            return;
        }
    }
    if (lastKnown)
    {
        const auto goal = Pathfinding::WorldToTile(*lastKnown);
        if (goal != plannedGoal && replanRemaining <= 0)
        {
            StartRoute(Pathfinding::FindPath(level.Layout(), Pathfinding::WorldToTile(Center()), goal),
                       level.Solids());
            plannedGoal = goal;
            replanRemaining = Configuration::EnemyReplanInterval;
        }
        if (!chasing && path.empty() && goal == plannedGoal)
        {
            lastKnown.reset();
        }
        else if (chasing && path.empty())
        {
            // A failed pursuit search can be retried after the cooldown.
            plannedGoal.reset();
        }
        if (!path.empty() && FollowPath(budget, level.Solids(), otherEnemies) && goal == plannedGoal &&
            MoveToward(*lastKnown, budget, level.Solids(), otherEnemies) && !chasing)
        {
            lastKnown.reset();
        }
        return;
    }

    if (waypoint == path.size() && replanRemaining <= 0)
    {
        PlanPatrol(level);
        replanRemaining = Configuration::EnemyReplanInterval;
    }
    FollowPath(budget, level.Solids(), otherEnemies);
}
