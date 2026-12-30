#pragma once

#include "arena/Modes.hpp"
#include "arena/Omens.hpp"
#include "arena/Hazards.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <filesystem>
#include <random>
#include <string>
#include <vector>
#include <optional>

#include <nlohmann/json_fwd.hpp>

namespace arena {

enum class Phase { Menu, Playing, Chest, Cards, Artifacts, Lost, Victory, Event };
enum class Kind { Walker, Runner, Shooter, Boss };
enum class Category { Hero, Troop, Spell, Artifact };
// What sets a breed of foes apart. Split: two small ones on death. Burst: a delayed blast on death.
// Charge: stops, then rushes along a marked lane. Fan: three shots at once.
enum class Trait { None, Split, Burst, Charge, Fan };
struct Breed {
    std::string sprite;
    int stage{}, room{}; // Joins the packs of this stage from this room on.
    Kind kind{};
    float hp{}, speed{}, radius{}, damage{}, zoom{}; // Multipliers over its kind, then screen pixels per sprite pixel.
    Trait trait{};
};
enum class Skill { Fissure, Ring, Cross, Nova, Fan, Spiral, Rain, Rush, Pincer, Summon, Vortex, Homing, Beam, Ward, Doom };
using Cast = std::vector<Skill>; // Skills used together.
struct Boss {
    std::string name, sprite;
    float hp{}, speed{}, radius{}, damage{}, period{}, zoom{}; // Zoom 0 scales with the radius.
    std::vector<std::vector<Cast>> phases; // Each phase uses its casts in turn. Health is split evenly.
};
// Heroes, their skills and soldiers each belong to one element. Spells and artifacts have none.
enum class Element { None, Fire, Ice, Storm };
struct ElementInfo {
    const char *name, *effect;
};
inline constexpr std::array<ElementInfo, 4> elementInfo{{{"", ""},
                                                          {"Hỏa", "Đốt cháy quái trúng đòn"},
                                                          {"Băng", "Làm chậm quái trúng đòn"},
                                                          {"Lôi", "Sét lan sang quái bên cạnh"}}};

struct Vec {
    float x{}, y{};
};
enum class Weapon { None, Chakram, Spear, Lantern, Frost };
struct WeaponFx {
    Weapon type{};
    Vec from{}, to{};
    float radius{}, remaining{}, duration{};
    bool dash{};
};
struct Player {
    float x{640}, y{400}, radius{}, hp{}, maxHp{}, invulnerable{}, dash{}, dashCooldown{};
    bool moving{};
    float swing{};
    float aimX{1}, aimY{}, speed{}, damage{}, firePeriod{};
    // Health and shield are whole points. The shield takes a blow first and comes back after a calm moment.
    float shield{}, maxShield{}, calm{};
    float pushX{}, pushY{}; // Speed left from the last shot that struck.
};
struct Enemy {
    Kind kind{};
    int id{};
    float x{}, y{}, radius{}, hp{}, maxHp{}, speed{}, cooldown{}, flash{}, age{};
    float burn{}, burnPower{}; // Seconds left and damage per second.
    int burnCard{-1};
    float daze{}, steady{}; // Seconds of stun left, and seconds until it can be stunned again.
    float chill{}, slow{}; // Seconds left and share of speed lost.
    Affix affix{};
    float power{1}, cast{}, charge{}; // Damage multiplier, windup and rush time left.
    Vec heading{};                    // Direction of a rush.
    bool faceLeft{};
    int breed{-1}; // Index into Run::breeds. -1 is the plain body of its kind.
    int chief{-1}; // Index into Run::bosses, or -1 for the boss of the stage.
    bool small{};  // Half of a split foe or a ward. Leaves nothing behind.
    bool ward{};   // A standing stone. Its boss takes a tenth of all damage while one stands.
    int wrath{};   // Phase of a boss.
    float shift{}; // Seconds a boss stays untouchable while it changes phase.
    bool sentinel{}; // A fort guard, with no individual loot.
    // Last volley of the stars, the timed skill and the dash skill that struck it, and how often.
    std::array<int, 3> volley{}, struck{};
};
enum class FortState { Absent, Sealed, Fighting, Unlocked, Cleared };
struct Fort {
    float x{}, y{};
    FortState state{};
    int guards{};
    static constexpr float trigger = 324, retreat = 590;
};
struct Supply {
    float x{}, y{};
    bool magnet{};
};
enum class Rune { None, Wave, Knife, Bat, Rocket };
struct Shot {
    float x{}, y{}, vx{}, vy{}, radius{}, damage{}, life{};
    bool hostile{};
    int card{-1};  // Catalog index of the source. Hero shots carry the hero card.
    int pierce{};  // Extra enemies this shot may pass through.
    float blast{}; // Explodes on impact when positive.
    bool burning{};
    int hit{}; // Last enemy id, so a piercing shot strikes each body once.
    bool minor{}; // From a turret. Shown without the weight of the hero's own attack.
    int volley{};  // Shots of one cast share a number, so a large body does not take them all.
    float chase{}; // Seconds a hostile shot still bends towards the player.
    Rune rune{};   // A shot that a form adds, with its own look.
};
struct Warning {
    float x{}, y{}, radius{}, remaining{}, duration{}, damage{};
};
// A ray from the boss that turns around it. It only marks its line until warn runs out.
struct Beam {
    float x{}, y{}, angle{}, spin{}, warn{}, life{}, damage{};
    static constexpr float length = 900, width = 15;
};
// When it closes, everybody outside all of them is struck.
struct Haven {
    float x{}, y{}, radius{}, remaining{}, duration{}, damage{};
};
struct Ally {
    float x{}, y{};
    int card{}; // Index into catalog, always a troop.
    float cooldown{};
    int star{1};
    float guard{}; // Seconds until a gold guard can block again.
    bool moving{}, faceLeft{};
    int prey{-1}; // Id of the enemy a guard runs at.
    [[nodiscard]] bool evolved() const { return star >= 3; }
};
// Built by the engineer.
struct Turret {
    float x{}, y{}, life{}, cooldown{}, kick{};
    bool faceLeft{};
};
struct Mine {
    float x{}, y{}, life{}, power{}, age{};
};
struct Effect {
    float x{}, y{}, radius{}, remaining{}, duration{};
    bool hostile{};
};
// Something worth showing. The view drains these each frame and they never affect play.
struct Cue {
    enum Type { Shot, Hit, Kill, Blast, Slash, Cast, Arc } type{};
    float x{}, y{}, dx{1}, dy{}, size{}; // An Arc of lightning ends at x + dx, y + dy.
    int card{-1};
    bool hostile{}, burning{}; // For a Slash, burning marks the gold blade: evolved knight or a critical cut.
    bool minor{};
    float arc{}; // Of a Slash: half the angle it covers, or 0 for a full turn.
};
struct Card {
    Category category{};
    std::string name, description;               // {} is the amount, {%} the same as a percentage.
    std::string evolvedName, evolvedDescription; // From gold up. Empty for artifacts.
    Element element{};
    float amount{}, growth{};                    // Bronze strength, and the exponent over merged copies.
};
// A card with its star: 1 bronze, 2 silver, 3 gold, 4 platinum.
struct Pick {
    int card{}, star{1};
    Pick() = default;
    Pick(int c, int s = 1) : card(c), star(s) {}
    bool operator==(const Pick &) const = default;
};
using Stock = std::array<int, 4>; // Copies held of one card, per star.
struct Synergy {
    std::array<int, 2> cards{};
    std::string name, description;
};
// How a hero looks as it grows. Every part is optional, and a hero without names keeps its own.
struct Look {
    std::vector<std::string> forms;  // Names from the first evolution on.
    std::vector<std::string> powers; // What each form adds, as "Name: effect".
    std::string shape, item, text;  // Another shape, the special item that gives it, and its effect.
    Element element{};              // Of the shape. None keeps the hero's own.
};
struct Bolt { // Only for the eye. Kind 1 belongs to the eclipse.
    float x{}, y{};
    int kind{};
    float remaining{};
};
struct Well { // Drags enemies to its center.
    float x{}, y{}, radius{}, remaining{};
};
// What a campaign carries from room to room, besides the journal.
struct Deck {
    std::vector<Pick> cards;
    std::vector<int> banned;
    int locked{-1}, lockedStar{1}, kills{};
};
// Lasting upgrades. The first three are the original skills, the rest come from data/arena.json.
enum Upgrade { Power, Vitality, Agility, Drill, Sorcery, Mending, Plating, Tempo, Gale, Purse, Greed, Refining };
constexpr int upgradeCount = 12;
constexpr int heroUpgradeCount = 18, arenaHeroCount = 7;
using HeroTrees = std::array<std::array<int, heroUpgradeCount>, arenaHeroCount>;
struct Node {
    std::string name, text; // "{}" in the text stands for the total at a level.
    float value{};          // Per level. Shares are fractions, shown as percentages.
    int levels{}, cost{}, parent{-1};
};
// One bit per accepted pact in stage order. Kept only for this campaign.
struct CurseInfo {
    const char *name, *effect;
};
inline constexpr std::array<CurseInfo, 3> curseInfo{{
    {"Da nứt", "Nhận thêm 20% sát thương từ địch"},
    {"Chân chì", "Giảm 12% tốc chạy"},
    {"Dư ảnh", "Tăng 30% thời gian hồi lướt"}
}};
enum class Prize { Hero, Artifact, Style };
struct Goal {
    const char *name, *task;
    int target;
    Prize prize;
    int item;
};
// Stable save order. Append new goals so old counters keep their meaning.
inline constexpr std::array<Goal, 8> goals{{
    {"Đội tiên phong", "Vượt 3 phòng sinh tồn", 3, Prize::Hero, 6},
    {"Thợ săn", "Hạ 10 quái tinh anh", 10, Prize::Hero, 5},
    {"Công thành", "Chiếm 3 pháo đài", 3, Prize::Hero, 4},
    {"Kẻ du hành", "Ghé 3 phòng bí mật", 3, Prize::Artifact, 10},
    {"Chớp thời cơ", "Hạ một boss trong 2 phút", 1, Prize::Hero, 3},
    {"Gánh nặng", "Hạ boss khi đang chịu lời nguyền", 1, Prize::Artifact, 11},
    {"Ánh bình minh", "Hạ boss ải 1", 1, Prize::Style, 1},
    {"Đêm vĩnh hằng", "Hạ boss ải 3", 1, Prize::Style, 2},
}};
struct Progress {
    int stage{1}, points{};      // Stage 1..stageCount. Points are the coins (xu) that buy upgrades.
    std::array<int, 3> skills{}; // Power, Vitality, Agility. Each level costs one point.
    std::vector<int> artifacts;  // Persistent indices into catalog.
    int curses{};
    int bestRoom{};              // Normal rooms credited for skill points in this stage.
    std::optional<HeroTrees> trees; // Legacy ranks below seed all heroes when the first purchase is made.
    std::array<int, upgradeCount - 3> perks{}; // Levels of the upgrades after the three skills.
    int shapes{}, worn{}; // One bit per hero: the special item is owned, and is in use.
    std::vector<int> heroes;     // Unlocked by coins or missions. Those without a price are always open.
    std::array<int, goals.size()> milestones{};
    int claimed{}, style{};
    int eclipse{}, eclipseOpen{}; // Level of this campaign, and the highest one unlocked.
};

class Run {
  public:
    explicit Run(const std::filesystem::path &dataDir, std::uint32_t seed = std::random_device{}());
    Phase phase{Phase::Menu};
    Progress progress;
    int room{1}, kills{}, maxSkill{};
    std::array<int, 3> dice{}; // Zero outside a draft. Offers from older saves have no third die.
    float elapsed{}, duration{}, dashPeriod{};
    int surgePeriod{}, surgeSize{};
    float left{}, top{}, right{}, bottom{};
    bool canReroll{};
    Player player;
    Weapon weapon{};
    float weaponCooldown{};
    float terrainBurn{};
    [[nodiscard]] Hazard hazardAt(float x, float y) const;
    std::vector<WeaponFx> weaponFx;
    std::vector<Enemy> enemies;
    std::vector<Shot> shots;
    std::vector<Warning> warnings;
    std::vector<Beam> beams;
    std::vector<Haven> havens;
    std::vector<Ally> allies;
    std::vector<Turret> turrets;
    std::vector<Mine> mines;
    std::vector<Effect> effects;
    std::vector<Cue> cues; // At most maxCues wait for the view, and later ones are dropped.
    static constexpr std::size_t maxCues = 192;
    std::vector<Card> catalog;
    // Archer, knight, fire mage, assassin, hammer warlord, blood count, engineer.
    static constexpr int heroCount = arenaHeroCount;
    int hero{1};                  // The one hero. Its first copy of heroCard(hero) is free.
    // Campaign picks. 0..2 heroes, 3..5 troops, 6..8 spells, 15..20 two more skills for each of
    // those heroes. Heroes 3..6 have their own card at 21..24 and their skills at 25..32.
    // Three equal cards of one star count as a single one of the next star.
    std::vector<Pick> cards;
    std::vector<int> banned;      // Cards removed from chests until the campaign ends.
    int locked{-1}, lockedStar{1}; // Card held for the next offer, or -1.
    int maxSoldiers{}, maxBanned{};
    Vec post{}; // Where the soldiers stand, from the hero. {} is all around him.
    std::array<int, heroCount> heroCost{}; // Coins to unlock a hero, 0 for the open ones.
    std::vector<Synergy> pairs;
    std::vector<Node> tree;       // Indexed by Upgrade.
    int unlockLevel{};            // Levels a parent needs before its child opens.
    int roomCoins{};
    std::array<int, stageCount> bossCoins{}; // Paid when the boss falls, beside the artifact chest.
    static constexpr int maxPoints = 99, spareCoins = 2; // Spare: for an artifact already owned.
    std::array<int, 3> choices{}; // A troop, a spell and a hero skill. Or artifacts, at 9..14.
    std::array<int, 3> stars{1, 1, 1};
    std::vector<Breed> breeds;
    // The boss of each stage, then the chiefs of its rooms 2 and 3.
    std::vector<Boss> bosses;
    static constexpr float rushCast = .9f, rushTime = .7f, rushSpeed = 620;     // Bosses.
    static constexpr float chargeCast = .6f, chargeTime = .45f, chargeRate = 3.6f; // Foes, times their speed.
    std::vector<Drop> drops;
    std::vector<Gem> gems;
    int maxLevel{};
    float levelTime{}; // Counts down after a level-up.
    std::vector<int> evolveAt; // Levels that bring the next form.
    int rollEvery{1};          // Levels between two rolls of the dice.
    std::vector<Look> looks;   // One per hero.
    float evolveTime{};        // Counts down after an evolution.
    static constexpr float evolveSpan = 2.6f, wellSpan = .45f;
    std::vector<Well> wells;
    std::vector<Bolt> bolts;
    Portal portal;
    Fort fort;
    std::vector<Supply> supplies;
    Secret secret{};
    int boonOffer{};
    Journal journal, entry; // Running totals, and their state at this room's entrance.
    std::string news;       // Latest announcement, shown while newsTime lasts.
    float newsTime{};

    // Modes.cpp. A trial borrows the run, and menu() hands the campaign back.
    Mode mode{};
    unsigned laws{}; // One bit per Law that holds in this room.
    int wave{}, lap{}; // Rooms cleared in a trial, and how often its last stage was.
    float clock{};     // Seconds spent in those rooms.
    DailyPlan plan;
    [[nodiscard]] bool trial() const { return mode != Mode::Campaign; }
    [[nodiscard]] bool law(Law l) const { return laws >> int(l) & 1; }
    [[nodiscard]] int stages() const { return stageCount; }
    [[nodiscard]] float survived() const { return clock + elapsed; }
    [[nodiscard]] int score() const;
    [[nodiscard]] int bossPay() const { return bossCoins.at(progress.stage - 1) + progress.eclipse; }
    [[nodiscard]] DailyPlan daily(int date) const;
    bool enter(Mode next, int who, int date = 0); // Menu only. The daily challenge brings its own hero.

    bool rolled{}; // Cards: dice of a level-up, or the silver reward of a cleared room.
    static constexpr std::size_t maxPicks = 200;

    // Unfinished rooms restart from their entrance, and lose what was won inside.
    [[nodiscard]] bool midRoom() const {
        return phase == Phase::Playing || phase == Phase::Event || phase == Phase::Lost ||
               (phase == Phase::Cards && !cleared_);
    }
    [[nodiscard]] Deck kept() const { return midRoom() ? entryDeck_ : deck(); }
    [[nodiscard]] bool bossRoom() const { return room == 4; }
    [[nodiscard]] bool warded() const;
    [[nodiscard]] const Enemy *boss() const; // Also a chief on the field.
    [[nodiscard]] bool shielded(const Enemy &enemy) const { return enemy.shift > 0 || (enemy.kind == Kind::Boss && warded()); }
    [[nodiscard]] const Boss &bossOf(const Enemy &enemy) const {
        return bosses.at(std::size_t(enemy.chief < 0 ? progress.stage - 1 : enemy.chief));
    }
    [[nodiscard]] Vec cameraCenter() const;
    bool restore(const Progress &saved);        // Menu only.
    bool resume(const std::vector<Pick> &picks, int atRoom); // Start a room with the saved deck.
    bool start();           // Menu -> room 1 with the current deck, or Lost -> retry current room.
    bool setHero(int id);   // Menu only, unlocked heroes only. Copies already collected follow the new hero.
    [[nodiscard]] bool heroOpen(int id) const;
    bool unlockHero(int id); // Menu only. Completed goals waive the usual price.
    [[nodiscard]] int heroPrice(int id) const;
    [[nodiscard]] bool ready(int index) const;
    [[nodiscard]] int pending() const;
    bool claim(int index);
    bool wear(int style); // A look from the goal board, 0 for none. Changes no numbers.
    void placeSquad(float x, float y); // World position of the post. On the hero himself it resets.
    [[nodiscard]] Vec station(int ally) const; // Where this soldier belongs now.
    bool lock(int slot);    // Cards only. Toggles the card kept for the next offer.
    bool banish(int slot);  // Cards only. Removes a troop or spell and deals another of its kind.
    bool addCard(Pick pick); // Grants a card at any time and refreshes stats and soldiers.
    [[nodiscard]] int count(int card) const;
    static int quality(std::array<int, 3> roll); // Three alike give 3 stars, a run such as 1-2-3 gives 2, the rest 1.
    static constexpr int heroCard(int hero, int kind = 0) { // Kind 0 is the hero, 1 its timed skill, 2 its dash skill.
        return kind == 0 ? (hero < 3 ? hero : 18 + hero) : (hero < 3 ? 14 : 18) + 2 * hero + kind;
    }
    static constexpr int ownerOf(int card) { // Hero index of a hero card, or -1.
        return card < 0 || (card > 2 && card < 15) || card > 32 ? -1
               : card < 3                                       ? card
               : card < 21                                      ? (card - 15) / 2
               : card < 25                                      ? card - 18
                                                                : 3 + (card - 25) / 2;
    }
    static constexpr int kindOf(int card) { // As in heroCard, or -1.
        return ownerOf(card) < 0                                ? -1
               : card < 3 || (card > 20 && card < 25)           ? 0
               : 1 + (card - (card < 21 ? 15 : 25)) % 2;
    }
    static constexpr bool melee(int hero) { return hero == 1 || (hero >= 3 && hero <= 5); }
    static int skillOf(int card, int hero); // The same kind of hero card for another hero.
    [[nodiscard]] Stock stock(int card, Pick extra = {-1}) const; // Copies after merging.
    [[nodiscard]] int star(int card) const;   // Best star held, 0 without any.
    [[nodiscard]] int merges(Pick pick) const; // Best star this pick would forge, or 0.
    // The element a card strikes with. The twin shot relic copies the hero's own weapon.
    [[nodiscard]] Element element(int card) const;
    [[nodiscard]] bool kindred(int card) const; // Shares the hero's element, so its effect is stronger.
    [[nodiscard]] bool evolved(int card) const; // Gold or better. A hero needs one such skill.
    [[nodiscard]] std::string blurb(Pick pick) const; // Description with its numbers filled in.
    [[nodiscard]] std::string holding(int card) const; // The same, for everything held of a card.
    [[nodiscard]] bool canTake(int card) const; // May come out of a chest.
    [[nodiscard]] bool active(int synergy) const;
    [[nodiscard]] int completes(int card) const; // Synergy this card would open, or -1.
    void tick(float dx = 0, float dy = 0, bool dash = false); // Once per 1/60 s.
    [[nodiscard]] Pick pactReward() const; // -1 when no pact can be offered.
    bool openChest(bool acceptPact = false);                                         // Chest -> Cards.
    bool reroll();                                            // Once in Cards.
    bool choose(int slot);    // 0..2. Cards -> next room, or back to the fight. Artifacts -> Menu/Victory.
    bool upgrade(int node);   // An Upgrade. Not during a fight or after the victory.
    [[nodiscard]] int level(int node) const;
    [[nodiscard]] bool unlocked(int node) const;
    [[nodiscard]] const Node &upgradeNode(int node) const;
    [[nodiscard]] float bonus(int node) const { return tree.at(node).value * float(level(node)); }
    bool newCampaign(int eclipse = 0); // Menu only. Back to stage 1 with upgrades, points and artifacts kept.
    [[nodiscard]] float darkness() const;     // 0 in daylight, 1 at full eclipse.
    [[nodiscard]] int price(int slot) const;  // Shards for a secret room option.
    bool decide(int slot);    // 0..2. Event -> Playing.
    [[nodiscard]] int tradeCost() const; // Rises with every boon already held.
    bool trade();             // Chest: spend tradeCost() shards on a random boon.
    [[nodiscard]] int xpNeeded() const; // For the next level.
    [[nodiscard]] float levelBonus(int stat) const; // Health, then damage and energy as fractions.
    // Level whose dice are on the table, while a roll is being chosen. 0 for a roll that no level brought:
    // the gifts of a trial, and those left from when every level had one.
    [[nodiscard]] int rollLevel() const {
        return trial() ? 0 : std::max(0, (journal.level / rollEvery - journal.rolls) * rollEvery);
    }
    [[nodiscard]] int form() const;                 // 0 at first, then one more per evolution.
    [[nodiscard]] const std::string &title() const; // Name of the hero's present form.
    [[nodiscard]] int shapeCard(int id) const { return firstShape_ + id; } // Special item of a hero.
    [[nodiscard]] int shapeOf(int card) const;      // Hero of a special item, or -1 for other cards.
    [[nodiscard]] bool ownsShape(int id) const;
    [[nodiscard]] bool wears(int id) const { return ownsShape(id) && (progress.worn >> id & 1); }
    // The worn item fills with kills and time, then turns the hero for a while.
    [[nodiscard]] bool shifted() const { return shapeTime > 0; }
    float fury{}, shapeTime{}, shapeSpan{};
    float eclipseTime{}; // Counts down during the great strike of the last form.
    static constexpr float eclipseSpan = 1.5f;
    [[nodiscard]] std::vector<Vec> guards() const; // Blades that circle the hero from the second form on.
    bool wear(int id, bool on);         // Menu only.
    void await(Phase reward); // After resume(): go back to the reward of a finished room.
    void menu();              // Abandon stage to Menu, preserve permanent progress.

  private:
    struct Stats {
        float hp{}, speed{}, radius{}, damage{}, period{};
    };
    std::array<Stats, 3> stats_{}; // By kind.
    Stats base_{};
    std::array<Stats, heroCount> heroes_{}; // Multipliers over base_. Radius holds the blast size or reach.
    std::array<float, heroCount> sweep_{};  // Half the angle of the cut, or 0 for a full turn.
    std::array<float, heroCount> blade_{};  // Multiplies the hero's own attack only, not soldiers or spells.
    struct Traits {
        float crit{}, stun{}, rest{}, bossStun{}, bossRest{}, drain{}, rage{}, steal{}, turret{},
            turretPeriod{}, turretLife{}, build{};
    } traits_;
    float knack_{};     // Strength of the special trait of heroes 3..6, from copies of their card.
    int beat_{};        // Cuts since the last critical one.
    float decoy_{}, heart_{}, immune_{}, buildClock_{};
    std::vector<int> grazed_; // Enemies already cut by this dash.
    bool refunded_{};
    struct Omen {
        std::array<float, 2> elites{};
        float eliteHp{}, dusk{}, hp{}, hpRoom{}, speed{}, damage{}, shard{}, shardDark{}, portalChance{},
            portalSeconds{};
    } omen_;
    struct Elements {
        float burn{}, burnTime{}, slow{}, slowTime{}, bossSlow{}, arc{}, arcRange{}, kindred{};
    } elements_;
    struct Growth {
        float first{}, step{}, curve{}, magnet{}, damage{}, energy{};
        std::array<int, 5> worth{}; // Walker, runner, shooter, elite, boss.
    } growth_;
    float shieldDelay_{}, shieldPeriod_{}, push_{};
    std::array<float, heroCount> shields_{};
    float mend_{}, chip_{.5f}; // Parts of a point: of healing still to come, and of damage not yet dealt.
    struct Evolution {
        float hp{}, damage{}, energy{}, reach{}, burst{}, blow{}, furyKills{}, furySeconds{}, eclipse{};
    } evolution_;
    int firstShape_{}, cuts_{}, volleys_{};
    float guardClock_{}, eclipseClock_{}, lastDash_{};
    struct Trial {
        float hp{}, damage{}, rushHeal{}, nightHeal{}, waveHp{}, waveDamage{};
        int level{}, levelStep{}, rolls{}, rollsNext{}, seconds{}, nightRolls{}, bossRolls{}, startRolls{};
        float bossHp{}, bossDamage{}, rushHp{}, rushDamage{};
    } trial_;
    struct Parked {
        Progress progress;
        Journal journal, entry;
        Deck deck;
        int hero{};
        Weapon weapon{};
    } parked_;
    int roomTicks_{}, drafts_{};
    float toughness_{1}, menace_{1}, meteorClock_{};
    bool raged_{}, risen_{};
    std::mt19937 fate_; // Separate stream, so events do not shift spawns or card offers.
    std::mt19937 herd_; // Picks breeds, apart from both.
    std::vector<Vec> summons_;
    std::vector<Enemy> stones_; // Wards wait for the next tick, because the caller iterates enemies.
    int spiral_{}; // Volleys left in a boss spiral.
    int rushes_{}; // Rushes that still follow this one.
    float spiralTurn_{};
    int portalTick_{-1};
    std::array<float, 3> skills_{};
    std::mt19937 rng_;
    int ticks_{}, limit_{}, nextId_{}, bossPattern_{}, maxEnemies_{};
    float shotClock_{}, spawnClock_{}, spellClock_{}, bossClock_{}, regen_{};
    float spawnPeriod_{}, shotSpeed_{}, hostileSpeed_{}, dashTime_{}, dashSpeed_{}, immunity_{};
    float threat_{}, waveGrowth_{}, shotRadius_{}, shotLife_{}, minSpawnPeriod_{};
    float warningTime_{}, spellPeriod_{}, dashBase_{};
    float recycleRange_{}, spawnMargin_{}, pursuitRange_{};
    float aftershock_{}, skillClock_{}, armor_{1}, stageHealth_{};
    bool revived_{}, cleared_{}, fallen_{};
    Deck entryDeck_; // As it was at this room's entrance.
    [[nodiscard]] Deck deck() const { return {cards, banned, locked, lockedStar, kills}; }
    [[nodiscard]] int rollStar() const;
    Vec direction_{1, 0};
    void recordGoals();
    void applyHeroTree();
    void initHeroTrees();
    void tickTreeRecovery(float pace);
    std::array<std::array<Node, heroUpgradeCount - upgradeCount>, heroCount> heroNodes_;
    struct HealthTuning {
        int healPerRank{}, terrainDamage{};
        float healInterval{}, terrainInterval{}, burnSeconds{}, brambleWalk{};
    } healthTuning_;
    float treeRecovery_{}, treeRecoveryClock_{}, terrainDamageClock_{};
    Vec terrainVelocity_{};
    Vec terrainMotion(Vec requested, Hazard ground, bool dashing);
    void tickTerrain();
    [[nodiscard]] bool validHeroTrees(const Progress &saved) const;
    void beginRoom();
    void refresh();
    void updateSquad();
    bool march(Ally &ally, Vec to, float near); // True once within near of the goal.
    void guard(Ally &ally, Vec home);
    void castSpells();
    void earn(int coins) { progress.points = std::min(maxPoints, progress.points + coins); }
    void deal(bool artifacts, bool fresh = true);
    void nextDraft();
    [[nodiscard]] bool shown(int card) const;
    void heroSkill();
    void cut();
    void stun(Enemy &enemy, float scale = 1);
    void dashCut();
    void dashEnd();
    void heal(float amount); // Parts of a point add up. A negative amount bleeds, past the shield.
    void tickGadgets();
    void dashSkill();
    void volley(int count, float arc, float power, int card);
    [[nodiscard]] std::string filled(int card, bool evolved, float value) const;
    [[nodiscard]] float might(int card) const; // Effect of all copies of a card together.
    void spawn(Kind kind);
    void placeOutsideView(Enemy &enemy);
    void move(float dx, float dy, bool dash);
    void updateEnemies();
    void shoot();
    void tickWeapon(bool dashed);
    void updateShots();
    void bossSkill(Enemy &enemy); // Foes.cpp, with the rest of this group.
    float driveBoss(Enemy &enemy, Vec &toward, float &look); // Forward speed.
    bool driveCharge(Enemy &enemy, Vec &toward, float &forward, float &look);
    void readFoes(const std::filesystem::path &dataDir);
    [[nodiscard]] int pickBreed(Kind kind);
    void spawnChief();
    void tickHazards(); // Beams and havens.

    [[nodiscard]] float menace(const Enemy &enemy) const; // Damage of its touch and its shots.
    void lastBreath(const Enemy &enemy, std::vector<Enemy> &young);
    void hurt(float points, Vec push = {}); // The push is a direction, for shots.
    bool loseHealth(float points); // The shield first. Returns true when Suối bất tử revives the player.
    bool ended(); // Turns a death into Lost.
    // Leaves a gap after every dash, so that no haste makes the hero immune for good.
    [[nodiscard]] float shortestDash() const { return 2.5f * dashTime_; }
    // The pact lengthens every pause, the shortest one too.
    [[nodiscard]] float dashCurse() const { return progress.curses & 4 ? 1.30f : 1.f; }
    float strike(Enemy &enemy, float power, int card); // All damage to enemies passes here.
    void wound(Enemy &enemy, float power, int card); // A direct hit: strike, then the element.
    void ignite(Enemy &enemy, int card);
    void scorch(Enemy &enemy, float power, float seconds, int card);
    int explode(float x, float y, float radius, float power, bool hostile, int card = -1,
                bool burning = false, int volley = 0); // Returns how many enemies it hit.
    bool fire(float x, float y, Shot shot, bool main);
    void readModes(const nlohmann::json &cfg);
    void beginTrial();
    void unpark();
    void nextWave();
    void beginLaws();
    void tickLaws();
    void secondLife();
    void leaveCorpse(const Enemy &enemy);
    [[nodiscard]] float dusk() const { return law(Law::LongNight) ? .02f : omen_.dusk; }
    struct Exploration {
        int earliest{}, latest{};
        float heal{}, hp{}, damage{}, chance{};
        int gold{};
    } exploration_;
    std::mt19937 mapRng_;
    int supplyTick_{};
    bool supplyMagnet_{};
    void beginExploration();
    void tickExploration();
    void openSupply(bool magnet);
    void beginOmens();
    void tickOmens();
    void empower(Enemy &enemy);
    void spawnElite(Affix affix);
    float driveElite(Enemy &enemy, Vec toward);
    void defeated(const Enemy &enemy);
    void collect(const Drop &drop);
    void sweep();
    void dropGem(const Enemy &enemy);
    void gainXp(int amount);
    void tickGems();
    void evolve();
    void tickEvolution();
    [[nodiscard]] float formReach() const;
    void foxfire(Shot shot, int most = 3);
    [[nodiscard]] std::vector<const Enemy *> nearest(std::size_t most, float range) const;
    void formStrike();
    void circleGuards();
    void eclipse();
    void enrage(const Enemy &fallen);
    void dragonCut(float reach);
    void openWell(float x, float y, float radius);
    void enterSecret();
    void applyBoon(int boon);
    void grant(int boon);
    void announce(std::string message);
    float chance(float min, float max);
    int pick(int n);
    int slash(float x, float y, float reach, float power, int card, bool gold, float arc = 0);
    // Share of the power that a further hit of the same volley still has.
    static float share(Enemy &enemy, int card, int volley);
    // Whether a body stands within reach and within half an angle of where the hero looks.
    [[nodiscard]] bool faced(const Enemy &enemy, float reach, float half) const;
    void cue(const Cue &c);
    [[nodiscard]] float random(float min, float max);
};

} // namespace arena
