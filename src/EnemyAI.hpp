#pragma once

#include "Configuration.hpp"
#include "Pathfinding.hpp"

#include <array>
#include <cstddef>
#include <optional>
#include <span>

enum class EnemyState
{
    Dormant,
    Chasing,
    Patrolling,
    Stunned,
};

enum class EnemyFacing
{
    Left,
    Right,
    Up,
    Down,
};

/// Owns one enemy's physical state, detection memory, and navigation.
class EnemyAI
{
public:
    explicit EnemyAI(Vector2 spawnCenter);

    /// Advance by elapsed seconds. Other enemies block movement only.
    void Update(Vector2 playerCenter, float elapsed, const LevelHandler &level,
                std::span<const Rectangle> otherEnemies = {});

    /// Apply a stun in seconds. A repeat application cannot shorten the current stun.
    void Stun(float duration = Configuration::EnemyStunDuration);

    Vector2 Position() const;
    Vector2 Center() const;
    Rectangle Bounds() const { return bounds; }
    EnemyState State() const { return state; }
    EnemyFacing Facing() const { return facing; }
    /// Only chasing and patrolling enemies can deal harmful contact.
    bool CanHarm() const;

private:
    void UpdateBehavior(Vector2 playerCenter, float elapsed, const LevelHandler &level,
                        std::span<const Rectangle> otherEnemies);
    bool Detects(Vector2 playerCenter, const std::vector<Rectangle> &solids) const;
    void ClearRoute();
    void StartRoute(std::vector<Pathfinding::Tile> route, const std::vector<Rectangle> &solids);
    void PlanPatrol(const LevelHandler &level);
    bool FollowPath(float &budget, const std::vector<Rectangle> &solids,
                    std::span<const Rectangle> otherEnemies);
    bool MoveToward(Vector2 target, float &budget, const std::vector<Rectangle> &solids,
                    std::span<const Rectangle> otherEnemies, std::optional<Vector2> next = {});
    bool PlanDetour(Vector2 target, Vector2 blockedTarget, const std::vector<Rectangle> &solids,
                    std::span<const Rectangle> otherEnemies);
    void FollowDetour(float &budget, const std::vector<Rectangle> &solids,
                      std::span<const Rectangle> otherEnemies);

    Rectangle bounds;
    EnemyState state = EnemyState::Dormant;
    EnemyFacing facing = EnemyFacing::Right;
    bool awakened = false;
    float stunRemaining = 0;
    float timeWithoutDetection = 0;
    float replanRemaining = 0;
    std::optional<Vector2> lastKnown;
    std::optional<Pathfinding::Tile> plannedGoal;
    std::vector<Pathfinding::Tile> path;
    std::size_t waypoint = 0;
    std::size_t patrolDirection = 0;
    std::array<Vector2, 2> detour{};
    std::size_t detourStep = detour.size();
    float detourRetryRemaining = 0;
};
