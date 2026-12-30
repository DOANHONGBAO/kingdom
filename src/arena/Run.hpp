#pragma once

#include "arena/Omens.hpp"

#include <algorithm>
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
    float burn{}, burnPower{}; // Seconds left and damage per second.
    int burnCard{-1};
    Affix affix{};
    float power{1}, cast{}, charge{}; // Damage multiplier, windup and rush time left.
    Vec heading{};                    // Direction of a rush.
};
struct Shot {
    float x{}, y{}, vx{}, vy{}, radius{}, damage{}, life{};
    bool hostile{};
    int card{-1};  // Catalog index of the source. Hero shots carry the hero card.
    int pierce{};  // Extra enemies this shot may pass through.
    float blast{}; // Explodes on impact when positive.
    bool burning{};
    int hit{}; // Last enemy id, so a piercing shot strikes each body once.
};
struct Warning {
    float x{}, y{}, radius{}, remaining{}, duration{}, damage{};
};
struct Ally {
    float x{}, y{};
    int card{}; // Index into catalog, always a troop.
    float cooldown{};
    bool evolved{};
    float guard{}; // Seconds until an evolved guard can block again.
};
struct Effect {
    float x{}, y{}, radius{}, remaining{}, duration{};
    bool hostile{};
};
// Something worth showing. The view drains these each frame and they never affect play.
struct Cue {
    enum Type { Shot, Hit, Kill, Blast, Slash, Cast } type{};
    float x{}, y{}, dx{1}, dy{}, size{};
    int card{-1};
    bool hostile{}, burning{}; // For a Slash, burning marks the evolved gold blade.
};
struct Card {
    Category category{};
    std::string name, description;
    std::string evolvedName, evolvedDescription; // Empty for artifacts.
};
struct Synergy {
    std::array<int, 2> cards{};
    std::string name, description;
};
// Lasting upgrades. The first three are the original skills, the rest come from data/arena.json.
enum Upgrade { Power, Vitality, Agility, Drill, Sorcery, Mending, Plating, Tempo, Gale, Purse, Greed, Refining };
constexpr int upgradeCount = 12;
struct Node {
    std::string name, text; // "{}" in the text stands for the total at a level.
    float value{};          // Per level. Shares are fractions, shown as percentages.
    int levels{}, cost{}, parent{-1};
};
struct Progress {
    int stage{1}, points{};      // Stage 1..3. Points are the coins (xu) that buy upgrades.
    std::array<int, 3> skills{}; // Power, Vitality, Agility. Each level costs one point.
    std::vector<int> artifacts;  // Persistent indices into catalog.
    int bestRoom{};              // Normal rooms credited for skill points in this stage.
    std::array<int, upgradeCount - 3> perks{}; // Levels of the upgrades after the three skills.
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
    std::vector<Cue> cues; // At most maxCues wait for the view, and later ones are dropped.
    static constexpr std::size_t maxCues = 192;
    std::vector<Card> catalog;
    int hero{1};                  // The one hero, 0..2. Counts as the first copy of its card.
    std::vector<int> cards;       // Campaign picks. 0..2 heroes, 3..5 troops, 6..8 spells.
    std::vector<int> banned;      // Cards removed from chests until the campaign ends.
    int locked{-1};               // Card held for the next offer, or -1.
    int maxSoldiers{}, maxBanned{};
    std::vector<Synergy> pairs;
    std::vector<Node> tree;       // Indexed by Upgrade.
    int unlockLevel{};            // Levels a parent needs before its child opens.
    int roomCoins{};
    std::array<int, 3> bossCoins{}; // Paid when the boss falls, beside the artifact chest.
    static constexpr int maxPoints = 99;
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
    bool resume(const std::vector<int> &picks, int atRoom); // Start a room with the saved deck.
    bool start();           // Menu -> room 1 with the current deck, or Lost -> retry current room.
    bool setHero(int id);   // Menu only. Copies already collected follow the new hero.
    bool lock(int slot);    // Cards only. Toggles the card kept for the next offer.
    bool banish(int slot);  // Cards only. Removes a troop or spell and deals a replacement.
    bool addCard(int card); // Grants a card at any time and refreshes stats and soldiers.
    [[nodiscard]] int count(int card) const;
    [[nodiscard]] bool evolved(int card) const { return card >= 0 && card < 9 && count(card) >= 3; }
    [[nodiscard]] bool canTake(int card) const; // Still useful in a chest.
    [[nodiscard]] bool active(int synergy) const;
    [[nodiscard]] int completes(int card) const; // Synergy this card would open, or -1.
    void tick(float dx = 0, float dy = 0, bool dash = false); // Once per 1/60 s.
    bool openChest();                                         // Chest -> Cards, die 1..6.
    bool reroll();                                            // Once in Cards.
    bool choose(int slot);    // 0..2. Cards -> next room. Artifacts -> Menu/Victory.
    bool upgrade(int node);   // An Upgrade. Not during a fight or after the victory.
    [[nodiscard]] int level(int node) const;
    [[nodiscard]] bool unlocked(int node) const;
    [[nodiscard]] float bonus(int node) const { return tree.at(node).value * float(level(node)); }
    bool newCampaign();       // Menu only. Back to stage 1 with upgrades, points and artifacts kept.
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
    std::array<Stats, 3> heroes_{}; // Multipliers over base_. Radius holds the blast size.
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
    float aftershock_{}, squadPower_{1}, spellPower_{1}, armor_{1}, stageHealth_{}, stageDamage_{};
    bool revived_{};
    Vec direction_{1, 0};
    void beginRoom();
    void refresh();
    void updateSquad();
    void castSpells();
    void deal(bool artifacts);
    void earn(int coins) { progress.points = std::min(maxPoints, progress.points + coins); }
    void spawn(Kind kind);
    void placeOutsideView(Enemy &enemy);
    void move(float dx, float dy, bool dash);
    void updateEnemies();
    void shoot();
    void updateShots();
    void bossSkill(Enemy &enemy);
    void hurt(float amount);
    float strike(Enemy &enemy, float power, int card); // All damage to enemies passes here.
    void ignite(Enemy &enemy, int card);
    void explode(float x, float y, float radius, float power, bool hostile, int card = -1,
                 bool burning = false);
    bool fire(float x, float y, Shot shot, bool main);
    void beginOmens();
    void tickOmens();
    void empower(Enemy &enemy);
    void spawnElite(Affix affix);
    float driveElite(Enemy &enemy, Vec toward);
    void defeated(const Enemy &enemy);
    void collect(const Drop &drop);
    void sweep();
    void enterSecret();
    void applyBoon(int boon);
    void grant(int boon);
    void announce(std::string message);
    float chance(float min, float max);
    int pick(int n);
    bool slash();
    void cue(const Cue &c);
    [[nodiscard]] float random(float min, float max);
};

} // namespace arena
