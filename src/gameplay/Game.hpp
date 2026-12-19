#pragma once

#include "world/World.hpp"

#include <deque>
#include <filesystem>
#include <optional>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

namespace kingdom {

inline constexpr float tickSeconds = 1.0f / 60.0f;

enum class Order { Wait, Attack, Gather };

struct Unit {
    int id{};
    bool enemy{};
    std::string kind;
    float x{}, y{}, hp{}, maxHp{}, xAttack{}, xGather{}, reveal{};
    Order order{Order::Attack};
    bool retaliating{}, mining{};
    int target{-1};
    std::vector<Cell> path;
    [[nodiscard]] Cell cell() const;

    float leash{}, speed{}, range{}, power{}, period{}, cooldown{}, missileSpeed{}, gatherPower{};
    Cell home{}, anchor{};
    std::optional<Cell> destination, mine;
    int revealTicks{};
    bool priority{};
};

struct Projectile {
    float x{}, y{};
    bool enemy{};
    int source{}, target{};
    float speed{}, power{};
};

class Game {
  public:
    explicit Game(const std::filesystem::path &dataDir);
    World world;
    std::vector<Unit> units;
    std::vector<Projectile> shots;
    int wave{}, cap{}, maxWaves{};
    float countdown{}, keepHp{}, keepMax{};
    bool victory{}, defeat{};
    float keepSight() const { return keepSight_; }

    void tick(); // One 1/60 s simulation step.
    void callWave();
    [[nodiscard]] int nextGrunts() const;
    [[nodiscard]] int nextShamans() const;
    [[nodiscard]] int queued() const { return static_cast<int>(pending_.size()); }
    bool command(int id, Order order, std::optional<Cell> move = std::nullopt, int target = -1);
    [[nodiscard]] bool seen(Cell cell) const;
    [[nodiscard]] bool seen(const Unit &unit) const;
    // Returns a positive id, or -1 on invalid type, faction, tile or cap.
    int spawn(std::string kind, Cell where, bool enemy);
    void damage(int victim, int attacker, float amount);
    [[nodiscard]] Unit *find(int id);
    [[nodiscard]] const Unit *find(int id) const;

  private:
    struct Wave {
        int grunts{}, shamans{};
    };
    struct Arrival {
        int wave;
        bool shaman;
    };
    std::vector<Wave> waves_;
    std::deque<Arrival> pending_;
    std::unordered_map<std::string, Unit> types_;
    std::vector<std::vector<int>> buckets_;
    int nextId_{1};
    float interval_{}, keepSight_{}, waveHp_{}, waveDamage_{}, spawnGap_{}, nextSpawn_{};
    std::mt19937 random_;
    void releaseEnemy();
    void update(Unit &unit);
    void projectiles();
    bool attack(Unit &unit, Unit *target);
    [[nodiscard]] bool clearShot(float x, float y, float endX, float endY) const;
    void advance(Unit &unit);
    bool route(Unit &unit, Cell goal, bool chasing = false);
    void gather(Unit &unit);
    [[nodiscard]] int acquire(const Unit &unit) const;
    [[nodiscard]] bool detects(const Unit &observer, const Unit &target) const;
};

} // namespace kingdom
