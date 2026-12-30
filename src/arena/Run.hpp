#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <random>
#include <string>
#include <vector>

namespace arena {

enum class Phase { Menu, Playing, Chest, Cards, Artifacts, Lost, Victory };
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
};
struct Shot {
    float x{}, y{}, vx{}, vy{}, radius{}, damage{}, life{};
    bool hostile{};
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
    void menu();              // Abandon stage to Menu, preserve permanent progress.

  private:
    struct Stats {
        float hp{}, speed{}, radius{}, damage{}, period{};
    };
    std::array<Stats, 6> stats_{};
    Stats base_{};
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
    void explode(float x, float y, float radius, float power, bool hostile);
    [[nodiscard]] int count(int card) const;
    [[nodiscard]] float random(float min, float max);
};

} // namespace arena
