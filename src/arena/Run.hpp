#pragma once

#include "arena/Omens.hpp"

#include <array>
#include <cstdint>
#include <filesystem>
#include <random>
#include <string>
#include <vector>

namespace arena {

enum class Phase { Menu, Playing, Chest, Cards, Artifacts, Lost, Victory, Event };
enum class Kind { Walker, Runner, Shooter, Boss };
enum class Category { Hero, Troop, Spell, Artifact };

struct Vec {
    float x{}, y{};
};
struct Player {
    float x{640}, y{400}, radius{}, hp{}, maxHp{}, invulnerable{}, dash{}, dashCooldown{};
    bool moving{};
    float swing{};
    float aimX{1}, aimY{}, speed{}, damage{}, firePeriod{};
};
struct Enemy {
    Kind kind{};
    int id{};
    float x{}, y{}, radius{}, hp{}, maxHp{}, speed{}, cooldown{}, flash{}, age{};
    Affix affix{};
    float power{1}, cast{}, charge{}; // Damage multiplier, windup and rush time left.
    Vec heading{};                    // Direction of a rush.
};
struct Shot {
    float x{}, y{}, vx{}, vy{}, radius{}, damage{}, life{};
    bool hostile{};
    int card{-1}; // Catalog index that fired it. -1 is the player's own attack.
};
struct Warning {
    float x{}, y{}, radius{}, remaining{}, duration{}, damage{};
};
struct Ally {
    float x{}, y{};
    int card{}; // Index into catalog.
    float cooldown{};
};
struct Effect {
    float x{}, y{}, radius{}, remaining{}, duration{};
    bool hostile{};
};
struct Card {
    Category category{};
    std::string name, description;
};
struct Progress {
    int stage{1}, points{};      // Stage 1..3. The run begins at room 1 of this stage.
    std::array<int, 3> skills{}; // Power, Vitality, Agility. Each level costs one point.
    std::vector<int> artifacts;  // Persistent indices into catalog.
    int bestRoom{};              // Normal rooms credited for skill points in this stage.
};

class Run {
  public:
    explicit Run(const std::filesystem::path &dataDir, std::uint32_t seed = std::random_device{}());
    Phase phase{Phase::Menu};
    Progress progress;
    int room{1}, kills{}, die{}, maxSkill{};
    float elapsed{}, duration{}, dashPeriod{};
    int surgePeriod{}, surgeSize{};
    float left{}, top{}, right{}, bottom{};
    bool canReroll{};
    Player player;
    std::vector<Enemy> enemies;
    std::vector<Shot> shots;
    std::vector<Warning> warnings;
    std::vector<Ally> allies;
    std::vector<Effect> effects;
    std::vector<Card> catalog;
    std::vector<int> cards;       // Current stage picks. 0..2 heroes, 3..5 troops, 6..8 spells.
    std::array<int, 3> choices{}; // Catalog indices. Artifacts at 9..14.
    std::array<std::string, 3> bossNames;
    std::vector<Drop> drops;
    Portal portal;
    Secret secret{};
    int boonOffer{};
    Journal journal, entry; // Running totals, and their state at this room's entrance.
    std::string news;       // Latest announcement, shown while newsTime lasts.
    float newsTime{};

    [[nodiscard]] bool bossRoom() const { return room == 4; }
    [[nodiscard]] const Enemy *boss() const;
    [[nodiscard]] Vec cameraCenter() const;
    bool restore(const Progress &saved);        // Menu only.
    bool resume(const std::vector<int> &picks); // Start the next unclaimed room in the saved deck.
    bool start();                               // Menu -> fresh stage, or Lost -> retry current room.
    void tick(float dx = 0, float dy = 0, bool dash = false); // Once per 1/60 s.
    bool openChest();                                         // Chest -> Cards, die 1..6.
    bool reroll();                                            // Once in Cards.
    bool choose(int slot);    // 0..2. Cards -> next room. Artifacts -> Menu/Victory.
    bool upgrade(int branch); // 0..2. Menu, Chest, Cards, Artifacts or Lost.
    [[nodiscard]] float darkness() const;     // 0 in daylight, 1 at full eclipse.
    [[nodiscard]] int price(int slot) const;  // Shards for a secret room option.
    bool decide(int slot);    // 0..2. Event -> Playing.
    [[nodiscard]] int tradeCost() const; // Rises with every boon already held.
    bool trade();             // Chest: spend tradeCost() shards on a random boon.
    void menu();              // Abandon stage to Menu, preserve permanent progress.

  private:
    struct Stats {
        float hp{}, speed{}, radius{}, damage{}, period{};
    };
    std::array<Stats, 6> stats_{};
    Stats base_{};
    struct Omen {
        std::array<float, 2> elites{};
        float eliteHp{}, dusk{}, hp{}, hpRoom{}, speed{}, damage{}, shard{}, shardDark{}, portalChance{},
            portalSeconds{};
    } omen_;
    std::mt19937 fate_; // Separate stream, so events do not shift spawns or card offers.
    std::vector<Vec> summons_;
    int portalTick_{-1};
    std::array<float, 3> skills_{};
    std::mt19937 rng_;
    int ticks_{}, limit_{}, nextId_{}, bossPattern_{}, maxEnemies_{};
    float shotClock_{}, spawnClock_{}, spellClock_{}, bossClock_{}, regen_{};
    float spawnPeriod_{}, shotSpeed_{}, hostileSpeed_{}, dashTime_{}, dashSpeed_{}, immunity_{};
    float threat_{}, waveGrowth_{}, shotRadius_{}, shotLife_{}, minSpawnPeriod_{};
    float warningTime_{}, spellPeriod_{}, dashBase_{};
    float recycleRange_{}, spawnMargin_{}, pursuitRange_{};
    Vec direction_{1, 0};
    void beginRoom();
    void deal(bool artifacts);
    void spawn(Kind kind);
    void placeOutsideView(Enemy &enemy);
    void move(float dx, float dy, bool dash);
    void updateEnemies();
    void shoot();
    void updateShots();
    void bossSkill(Enemy &enemy);
    void hurt(float amount);
    void explode(float x, float y, float radius, float power, bool hostile, int card = -1);
    void beginOmens();
    void tickOmens();
    void empower(Enemy &enemy);
    void spawnElite(Affix affix);
    float driveElite(Enemy &enemy, Vec toward);
    float strike(Enemy &enemy, float power, int card);
    void defeated(const Enemy &enemy);
    void collect(const Drop &drop);
    void sweep();
    void enterSecret();
    void applyBoon(int boon);
    void grant(int boon);
    void announce(std::string message);
    float chance(float min, float max);
    int pick(int n);
    [[nodiscard]] int count(int card) const;
    [[nodiscard]] float random(float min, float max);
};

} // namespace arena
