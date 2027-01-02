#pragma once

#include "arena/Modes.hpp"
#include "arena/Omens.hpp"
#include "arena/Hazards.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <functional>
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
// Charge: stops, then rushes along a marked lane. Fan: three shots at once. Ring: eight around it.
// Sniper: a line, then a ray along it. Bomb: lobs a blast ahead of the hero. Leap: jumps onto a marked spot.
// Blink: vanishes, comes back right beside him and cuts along a marked line. Foes up close without a trait of their own lunge or leap too.
// Herald: rouses the others. Guard: carries a great shield. Both only come through nextEscort().
enum class Trait { None, Split, Burst, Charge, Fan, Ring, Sniper, Bomb, Leap, Blink, Herald, Guard };
struct Breed {
    std::string sprite;
    int stage{}, room{}; // Joins the packs of this stage from this room on.
    Kind kind{};
    float hp{}, speed{}, radius{}, damage{}, zoom{}; // Multipliers over its kind, then screen pixels per sprite pixel.
    Trait trait{};
};
enum class Skill {
    Fissure, Ring, Cross, Nova, Fan, Spiral, Rain, Rush, Pincer, Summon, Vortex, Homing, Beam, Ward, Doom,
    Slam,    // Leaps onto a marked spot, some shots fly out.
    Blink,   // Vanishes, then strikes from one of three marked spots.
    Volley,  // Aimed bursts, some ahead of the hero.
    Blades,  // Two wide fans, the second through the gaps of the first.
    Lances,  // Marked lines, then rays.
    Swirl,   // Arms of shots that change direction without notice.
    Bubbles, // A slow ring that hangs in the air.
    Hover,   // Shots stop in the air, then fly at the hero one by one.
    Shatter, // Large orbs that break into rings.
    Bounce,  // Shots that come back from the wall.
    Cage,    // A closing ring with one way out.
    Curtain, // A wall of shots with one door.
    Meteors, // Blasts ahead of the hero, twice.
    Quake,   // Waves over the ground with a door. A dash passes too.
    Pull,    // Drags the hero closer, then bursts.
    Sweep,   // Two rays close like scissors.
    Guard,   // Shrugs off damage, then answers with a ring.
    Moons,   // Companions that shoot on their own.
    Storm,   // A flood of rings with a turning door.
    Checker, // Half the tiles of the arena burn, then the other half.
    InOut,   // The ground near the boss bursts, then all the rest, or the other way round.
    Leech,   // Crawl from the hero to the boss and heal it, unless shot.
    Ritual,  // Copies stand around a circle. Wound the real one to break it.
    Twin,    // A second body with its own mind and the same health.
    Armor,   // Plates that must break first. Then it reels.
    Frost,   // Blocks of ice that burst, unless all are smashed in time.
    Gale,    // Wind pushes the hero, then turns.
    Dive,    // A marked lane across the whole arena, then the body follows.
    Lattice, // Parallel rays, then rays across them.
    Spears,  // Rays from all around, ahead of the hero.
    Eclipse, // One safe circle, and it walks.
    Dark,    // The light goes out for a while.
    Barrels, // Armor, and powder kegs around it. One that goes off beside the boss breaks the armor.
    Arms, Tide, Maelstrom, Trident, Flood, Reap, Hunt, Return, Crescent, Pillars, Sandballs, Flyby, Breath
};
using Cast = std::vector<Skill>; // Skills used together.
// The manner of a boss: how its shots fly, and what all its blows are made of. Rows of assets_custom/fx/bossfx.png.
enum class Style { None, Ember, Abyss, Scythe, Sand, Frost, Sun, Rot, Silk, Blade, Rune, Crystal, Feather, Gale };
// As in data/arena.json and in the names of files.
inline constexpr std::array styleNames{"none", "ember", "abyss", "scythe", "sand", "frost", "sun", "rot", "silk", "blade", "rune", "crystal", "feather", "gale"};
struct Boss {
    std::string name, sprite;
    float hp{}, speed{}, radius{}, damage{}, period{}, zoom{}; // Zoom 0 scales with the radius.
    std::vector<std::vector<Cast>> phases; // Each phase draws from its casts. Health is split evenly.
    std::string spare;  // Drawn while the sprite has no art.
    std::string twin;   // Sprite of its second body. Its own if empty.
    int pool{};         // Pool::Kind its blows leave behind, or 0.
    bool rooted{};      // Does not walk until its first bar is empty.
    Style style{};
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
// Spent on use, and felt by every monster on the screen. Picked up in the purple pit. See Spells.cpp.
enum class Spell { Freeze, Meteor, Storm, Quake };
constexpr int spellCount = 4;
using Spells = std::array<int, spellCount>; // How many of each are at hand.
struct Rock { // A meteor on its way down.
    float x{}, y{}, remaining{};
};
struct Ritual { // The spell at work.
    Spell kind{};
    float time{}, span{}; // Seconds left, and in all.
    int beats{};          // Rocks, bolts or shocks so far.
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
    float snare{}; // Seconds of slow steps left. A dash is free of them.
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
    float ice{};           // Seconds left inside a block of ice. It wounds as it bursts.
    Affix affix{};
    float power{1}, cast{}, charge{}; // Damage multiplier, windup and rush time left.
    Vec heading{};                    // Direction of a rush.
    bool faceLeft{};
    int breed{-1}; // Index into Run::breeds. -1 is the plain body of its kind.
    int chief{-1}; // Index into Run::bosses, or -1 for the boss of the stage.
    bool small{};  // Half of a split foe or a ward. Leaves nothing behind.
    // A helper of the boss: crawls to it, waits to burst, only looks like it, or fights beside it.
    enum Role { Plain, Leech, Block, Decoy, Second, Barrel, Tentacle, Pillar, Stinger, IceWall, Snowball, ShadowDragon, Mirror, Half, Satellite } role{};
    float armor{}, maxArmor{}; // Takes the blows first.
    bool ward{};   // A standing stone. Its boss takes a tenth of all damage while one stands.
    int wrath{};   // Phase of a boss.
    float shift{}; // Seconds a boss stays untouchable while it changes phase.
    bool sentinel{}; // A fort guard, with no individual loot.
    float hop{}, hopSpan{}; // Jump time left and in all. In the air nothing touches it.
    float veil{};           // Seconds until it comes back at goal. Unseen and unhurt.
    Vec from{}, goal{};
    // The blow of a foe that blinks: time until the blade falls along heading, and until its trail is gone.
    float slash{}, trail{};
    static constexpr float slashTime = .45f, trailTime = .28f, blinkTime = .5f;
    [[nodiscard]] float slashReach() const { return affix == Affix::None ? 165.f : 215.f; }
    [[nodiscard]] float slashHalf() const { return affix == Affix::None ? 21.f : 30.f; }
    float tell{}, tellSpan{}; // Gathers for the next attack. The last quarter second glows.
    float tired{};            // Worn out: stands still and takes half more damage.
    float guard{};            // Shrugs off nine tenths of all damage.
    bool bodily{};            // Its attack is a blow of the body, not a spell. Only the drawing asks.
    float strike{}, strikeSpan{}; // The attack is under way. Only the drawing asks.
    float swing{}, swingSpan{};   // Winds up for a blow at close range.
    float orbit{-1};          // Angle of a companion around its boss, or -1.
    // Escorts.cpp.
    float lure{}; // Seconds a shield bearer still holds it at bait. Below zero: seconds until it can be drawn again.
    Vec bait{};
    float fervor{};    // Seconds of frenzy left: faster, stronger, tougher and red.
    int patron{-1};    // Id of the herald who called it.
    float shout{};     // Of a herald: seconds the wave of its call is still seen.
    float bulwark{}, maxBulwark{}, facing{}, clang{}; // Strength of a great shield, where it looks, and a fresh hit on it.
    static constexpr float shieldArc = 1.15f, shieldReach = 25, shoutTime = .5f; // Half its angle, and its distance from the body.
};
// Ground that harms or hinders the hero for a while.
struct Pool {
    enum Kind { None, Fire, Poison, Ice } kind{};
    float x{}, y{}, radius{}, remaining{}, duration{}, power{}; // Points per second.
};
// A growing circle over the ground. It hurts where it passes, except through its door.
struct Wave {
    float x{}, y{}, radius{}, speed{}, damage{}, door{}, half{}; // Angle of the door and half its width.
    Style style{};
    static constexpr float edge = 13, reach = 760;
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
enum class Water { None, Eel, Jet, Bubble, Drop, Coil, Column };
struct Shot {
    float x{}, y{}, vx{}, vy{}, radius{}, damage{}, life{};
    bool hostile{};
    int card{-1};  // Catalog index of the source. Hero shots carry the hero card.
    int pierce{};  // Extra enemies this shot may pass through.
    float blast{}; // Explodes on impact when positive.
    bool burning{};
    int hit{}; // Last enemy id, so a piercing shot strikes each body once.
    bool minor{}; // From a turret. Shown without the weight of the hero's own attack.
    float chase{}; // Seconds a hostile shot still bends towards the player.
    Rune rune{};   // A shot that a form adds, with its own look.
    float wait{}, dart{}; // Slows down for wait seconds, then flies at the hero with speed dart.
    int split{};          // Breaks into a ring of so many at its end.
    int bounce{};         // Times it still comes back from the wall of the arena.
    float turn{};         // Curve of its path, in radians per second.
    Style style{};        // Of the boss who cast it. The speed above is only the mean, see Run::flight.
    float sway{1}, age{}; // Side to which it swings first, and seconds in the air.
    Water water{};
    bool soul{}, needle{};
    Vec landing{};
};
struct Warning {
    float x{}, y{}, radius{}, remaining{}, duration{}, damage{};
    Style style{};
};
// A ray from the boss that turns around it. It only marks its line until warn runs out.
struct Beam {
    float x{}, y{}, angle{}, spin{}, warn{}, life{}, damage{};
    float half{15};   // Half its width.
    bool pinned{};    // Stays where it was cast.
    Style style{};
    static constexpr float length = 1300;
};
// A blow at close range: a sector around the boss, marked while it winds up.
struct Swing {
    float x{}, y{}, angle{}, half{}, reach{}, remaining{}, duration{}, damage{};
    Style style{};
    [[nodiscard]] bool covers(float px, float py, float margin) const {
        const float dx = px - x, dy = py - y, far = std::hypot(dx, dy);
        return far < reach + margin && std::abs(std::remainder(std::atan2(dy, dx) - angle, 6.2831853f)) < half + margin / std::max(40.f, far);
    }
};
// When it closes, everybody outside all of them is struck.
struct Haven {
    float x{}, y{}, radius{}, remaining{}, duration{}, damage{};
    float vx{}, vy{}; // It may walk.
};
// Shape items retain slots 34..40 in old journals. New recruits start after them.
enum Recruit { Shieldman = 41, Drummer, Mortar, Lancer, Raider, Smith };
inline constexpr std::array<int,9> troopIds{3,4,5,Shieldman,Drummer,Mortar,Lancer,Raider,Smith};
constexpr bool troop(int id) { return (id >= 3 && id <= 5) || (id >= Shieldman && id <= Smith); }
struct Shell { Vec from, to; float age, power, radius; };
struct Ally {
    float x{}, y{};
    int card{}; // Index into catalog, always a troop.
    float cooldown{};
    int star{1};
    float guard{}; // Seconds until a gold guard can block again.
    bool moving{}, faceLeft{};
    float facing{}, fury{}, action{};
    int blocks{};
    float taunt{}, rest{}; // Of a shield bearer: seconds it still holds the foes it drew, and until it calls again.
    static constexpr int drawn = 5, crowd = 5; // Foes drawn by one call, and how many must be near for it.
    static constexpr float callRange = 280;
    static float drumRange(int rank) { return 122 + rank*28.f; }
    int prey{-1}; // Id of the enemy a guard runs at.
    [[nodiscard]] bool evolved() const { return star >= 3; }
};
// Built by the engineer.
struct Turret {
    float x{}, y{}, life{}, cooldown{}, kick{};
    bool faceLeft{};
};
struct Effect {
    float x{}, y{}, radius{}, remaining{}, duration{};
    bool hostile{};
    Style style{};
};
// Something worth showing. The view drains these each frame and they never affect play.
struct Cue {
    enum Type { Shot, Hit, Kill, Blast, Slash, Cast, Arc,
                Dash, Block, Wounded, Roar, Gem, OpenChest, LevelUp, Coin, Heal,
                Tell, Volley, Wave, Ray, Break, // These five come from bosses with a style.
                Magic, Lightning, Shock, Shatter, SeaArms, SeaTide, SeaPull, SeaSpear, SeaFlood, SeaLash, Fin, Splash, Inhale, Spit, Gurgle, Pop, Skim, Wake, Boil, Breach, SeaSurge, SeaRise, SeaCoil, SeaRain, ReaperSound, SandSound, DragonSound, SlimeSound, SunSound, RecruitAction } type{}; // Spells: one is cast, a bolt falls, the ground jolts, ice bursts.
    float x{}, y{}, dx{1}, dy{}, size{}; // An Arc of lightning ends at x + dx, y + dy.
    int card{-1};
    bool hostile{}, burning{}; // For a Slash, burning marks the gold blade: evolved knight or a critical cut.
    bool minor{}; // For a Blast: it happens around the hero, so it stays low on the ground.
    float arc{}; // Of a Slash: half the angle it covers, or 0 for a full turn.
    Style style{}; // Of the boss behind it.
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
    int locked{-1}, lockedStar{1}, kills{};
    Spells spells{};
};
// What the nodes of the skill tree raise, in the order of tree.stats in data/arena.json.
enum Upgrade { Power, Vitality, Agility, Drill, Sorcery, Mending, Plating, Tempo, Gale, Purse, Greed, Refining };
constexpr int upgradeCount = 12;
constexpr int arenaHeroCount = 7;
using HeroTrees = std::array<std::vector<int>, arenaHeroCount>; // Nodes of each hero, in the order they were taken.
struct TreeStat {
    std::string name, text;      // "{}" in the text stands for the points.
    std::array<float, 3> gain{}; // Points of a small, a medium and a large node.
    float worth{};               // Of one point, in the unit the simulation counts with.
};
struct Node { // One step each. Laid out by tools/draw_tree.py.
    float x{}, y{};
    int what{}, size{}; // An Upgrade, or -1..-6 for a skill of the hero. 0 small, 1 medium, 2 large.
};
struct TreeLink { // Between two nodes, or from the portrait at -1. Bend: how far the arc leaves the straight line.
    int a{}, b{};
    float bend{};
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
    {"Kẻ du hành", "Ghé 3 hố tím", 3, Prize::Artifact, 10},
    {"Chớp thời cơ", "Hạ một boss trong 2 phút", 1, Prize::Hero, 3},
    {"Gánh nặng", "Hạ boss khi đang chịu lời nguyền", 1, Prize::Artifact, 11},
    {"Ánh bình minh", "Hạ boss ải 1", 1, Prize::Style, 1},
    {"Đêm vĩnh hằng", "Hạ boss ải 3", 1, Prize::Style, 2},
}};
struct Progress {
    int stage{1}, points{};      // Stage 1..stageCount. Points are the coins (xu) that open heroes.
    int merits{};                // Steps of the tree still to take. Every boss and sub-boss beaten gives some.
    std::vector<int> artifacts;  // Persistent indices into catalog.
    int curses{};
    int bestRoom{};              // Normal rooms credited for skill points in this stage.
    HeroTrees trees;
    std::array<int, arenaHeroCount> stones{}; // Evolution stones of each hero. Won from the last boss, spent on use.
    std::vector<int> heroes;     // Unlocked by coins or missions. Those without a price are always open.
    std::array<int, goals.size()> milestones{};
    int claimed{}, style{};
    int eclipse{}, eclipseOpen{}; // Level of this campaign, and the highest one unlocked.
};

class Run {
  public:
    explicit Run(const std::filesystem::path &dataDir, std::uint32_t seed = std::random_device{}());
    // For the bots: a copy of the run that no longer knows the choices to come.
    void stir(std::uint32_t seed) { fate_.seed(seed); herd_.seed(seed + 1); magic_.seed(seed + 2); rng_.seed(seed + 3); brawl_.seed(seed + 4); }
    Phase phase{Phase::Menu};
    Progress progress;
    int room{1}, kills{};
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
    std::vector<Swing> swings;
    struct Chain {
        int left{}, repeats{}, last{-1};
        bool special{};
    };
    struct Reaper : Chain {
        enum Move { Throw, Blink, Souls, Dash, Moon, Spin, Copies, Hunt, Night, Doom, Shift, Idle };
        Move preview{Idle}, move{Idle}, skill{Idle};
        float age{}, span{}, pace{1}, angle{};
        int body{}, remaining{}, wave{};
        float chase{}, distant{}, bearing{}, volley{}, huntClock{}, recovery{};
        bool chained{}, paired{};
        int singles{};
        struct Fan {
            Vec origin;
            float angle, step, speed, wait;
            int count;
        };
        std::vector<Fan> fans;
        bool judged{}, lead{};
        Vec blade{}, shades[3]{};
        struct Path {
            enum Kind { Loop, Rush, Echo, Crescent, Mill, Recall, Chase } kind;
            Vec start, dir;
            float age, duration, length, radius, damage;
            Vec home{};
            Vec at(float time) const;
            bool covers(float x, float y, float margin, float time) const;
        };
        std::vector<Path> paths;
    } reaper;
    struct BlackSun : Chain {
        enum Move { Orbit, Dive, Pulse, Whip, Glide, Rings, Spears, Eclipse, Star, Core, Shift, Idle, Return, Ember, Impact };
        struct Zone {
            Move kind;
            Vec at;
            float angle, radius, wait, duration, length{};
            int index{};
            float turn{};
            Vec point(float future=0,int bead=0) const;
            bool covers(float x,float y,float margin,float future=0) const;
        };
        std::vector<Zone> zones;
        Move move{Idle}, preview{Idle};
        float age{}, tell{}, span{}, far{}, chase{}, direction{};
        int singles{}, next{}, satellite{};
        bool pair{}, exposed{};
    } sun;
    struct Slime : Chain {
        enum Move { Gem, Slide, Press, Drop, Stretch, Ring, Split, Mirrors, Shift, Idle, Pass, Trail };
        struct Zone {
            Move kind;
            Vec at;
            float angle, radius, wait, duration, length{};
            int depth{};
            Vec point(float future=0) const;
            bool covers(float x,float y,float margin,float future=0) const;
        };
        std::vector<Zone> zones;
        Move move{Idle}, preview{Idle}, previous{Idle};
        float age{}, tell{}, span{}, far{}, chase{}, mirrors{};
        Vec joint{}, drift{};
        bool slipping{};
    } slime;
    struct Dragon : Chain {
        enum Move { Hover, Dive, Spikes, Snow, Tail, Fly, Breath, Blocks, Gale, Twin, Shift, Idle, Blast, Ice };
        Move move{Idle}, preview{Idle}, skill{Idle};
        struct Zone {
            Move kind;
            Vec at;
            float angle, radius, wait, duration, length{}, half{};
            Vec point(float t) const;
            bool covers(float x,float y,float margin,float future=0) const;
        };
        std::vector<Zone> zones;
        Vec origin{}, target{}, wind{}, drift{};
        float age{}, tell{}, span{}, far{}, chase{}, storm{}, twins{}, heading{}, blockTime{}, windAngle{};
        int count{}, singles{};
        bool outside{}, paired{}, shadow{}, slipping{};
    } dragon;
    struct Scorpion : Chain {
        enum Move { Needles, Burrow, Sting, Crab, Balls, Claws, Shell, Forest, Sink, Tail, Shift, Idle };
        Move preview{Idle}, move{Idle};
        int chase{}, singles{};
        float distant{}, sinceChase{}, crabTell{};
        bool lead{}, paired{};
        float age{}, duration{}, tail{}, next{}, pace{1};
        bool diving{}, resting{}, slow{};
        Vec start{}, elbow{}, end{};
        Vec crabAt(float time) const;
        struct Trace {
            Move kind;
            Vec from, to;
            float wait, span, radius;
            bool covers(float x,float y,float margin,float future=0) const;
        };
        std::vector<Trace> traces;
    } sand;
    struct Queen : Chain {
        enum Move { Eels, Jet, Lash, Bubbles, Slide, Surge, Idle };
        static constexpr float breath=.75f; // Rest after a skill.
        Move move{Idle};
        bool stunned{};
        float since{}, distant{}, warning{}, wind{}, delay{}, travel{}, rise{}, nextDrop{};
        int passes{}, singles{};
        Vec start{}, end{};
        float length() const { return std::hypot(end.x-start.x,end.y-start.y); }
        Vec fin(float seconds=0) const {
            float k=std::clamp((travel+seconds-warning)*680/std::max(1.f,length()),0.f,1.f);
            return {start.x+(end.x-start.x)*k,start.y+(end.y-start.y)*k};
        }
        Move preview{Idle};
        float angle{}, slide{}, turn{}, startRadius{};
        Vec center{};
        struct Wake { Vec at; float life; };
        std::vector<Wake> wake;
        Vec onArc(float time) const {
            const float a = angle + turn * std::clamp(time/.8f,0.f,1.f);
            return {center.x+230*std::cos(a),center.y+230*std::sin(a)};
        }
    } queen;
    struct Sea {
        Skill skill{Skill::Arms};
        float age{}, span{}, gap{}, edge{}, direction{};
        Vec origin{}, tip{}, rainCenter{};
        float opening{}, curl{}, next{}, wind{.9f}, rainAt{}, launch{}, spearAge{};
        int rings{}, throws{}, walls{};
        float offset{};
        bool shifting{};
        std::array<Vec, 3> sites{};
        int broken{};
        static constexpr int columns=19;
        float column(int i) const { return opening+.48f+i*5.323185f/(columns-1); }
        float tether() const { return wind+.35f; }
        static constexpr float haul=1100; // Of her body along the thrown trident.
        Skill companion{};
        float companionSpan{};
        bool active(Skill s) const {
            return span > 0 && (skill == s || (companionSpan > age && companion == s));
        }
        static constexpr float gapHalf = 78, speed = 560, island = 98, pulse = 1.7f, interval = 1.3f;
        float gate(int i) const { return gap+(i%2)*offset; }
        float wall(float ahead = 0, int i=0) const {
            float x=edge+direction*speed*std::max(0.f,age+ahead-wind-i*interval);
            return i%2 ? 2*origin.x-x : x;
        }
        int sunk() const { return int(age / pulse); }
        float spearDistance(float x, float y) const {
            auto line = [x,y](Vec a, Vec b) {
                const float dx = b.x-a.x, dy = b.y-a.y;
                const float t = std::clamp(((x-a.x)*dx+(y-a.y)*dy)/std::max(1.f,dx*dx+dy*dy),0.f,1.f);
                return std::hypot(x-a.x-t*dx, y-a.y-t*dy);
            };
            return line(origin,tip);
        }
    } sea;
    std::vector<Haven> havens;
    std::vector<Pool> pools;
    std::vector<Wave> waves;
    float dark{}; // Seconds without light.
    struct Arena { // Closed around the hero and the boss. No radius, no wall.
        float x{}, y{}, radius{};
    } arena;
    std::vector<Shell> shells;
    std::vector<Ally> allies;
    std::vector<Turret> turrets;
    std::vector<Effect> effects;
    std::vector<Cue> cues; // At most maxCues wait for the view, and later ones are dropped.
    static constexpr std::size_t maxCues = 192;
    std::vector<Card> catalog;
    // Archer, knight, fire mage, assassin, hammer warlord, blood count, engineer.
    static constexpr int heroCount = arenaHeroCount;
    int hero{1};                  // The one hero. Its first copy of heroCard(hero) is free.
    // Campaign picks, all of them soldiers. In the catalog, 0..2 are heroes, 3..5 soldiers, 9..14 relics and
    // 21..24 heroes 3..6. The spells are 8, 7, 33 and 6, see spellCard(). 15..20 and 25..32 were skills
    // of the heroes, which old records still name.
    // Three equal cards of one star count as a single one of the next star.
    std::vector<Pick> cards;
    Spells spells{};
    static constexpr int maxSpells = 9; // Of each kind.
    int locked{-1}, lockedStar{1}; // Card held for the next offer, or -1.
    int maxSoldiers{};
    Vec post{}; // Where the soldiers stand, from the hero. {} is all around him.
    std::array<int, heroCount> heroCost{}; // Coins to unlock a hero, 0 for the open ones.
    std::vector<Synergy> pairs;
    std::vector<TreeStat> stats;  // Indexed by Upgrade.
    std::vector<Node> tree;
    std::vector<TreeLink> links;
    int layout{};                 // Rises when the numbers of the nodes change. Old saves then get their steps back.
    int bossSteps{}, subSteps{};  // Steps of the tree for a main boss and for a sub-boss.
    int roomCoins{};
    bool bossTree{}; // Main bosses open the steps of the tree. Otherwise coins buy them.
    [[nodiscard]] int budget() const { return bossTree ? progress.merits : progress.points; }
    [[nodiscard]] int stepCost(int node) const { return bossTree ? 1 : 1 + tree.at(node).size; }
    std::array<int, stageCount> bossCoins{}; // Paid when the boss falls, beside the artifact chest.
    static constexpr int maxPoints = 99, spareCoins = 2; // Spare: for an artifact already owned.
    std::array<int, 3> choices{}; // The three soldiers. Or artifacts, at 9..14.
    std::array<int, 3> stars{1, 1, 1};
    std::vector<Breed> breeds;
    // The boss of each stage, then two chiefs per stage, then the sub-boss of each stage.
    std::vector<Boss> bosses;
    static constexpr float rushCast = .9f, rushTime = .7f, rushSpeed = 620;     // Bosses.
    static constexpr float chargeCast = .6f, chargeTime = .45f; // Foes.
    [[nodiscard]] float chargeSpeed(const Enemy &enemy) const; // Always faster than the hero.
    static constexpr std::size_t maxHostile = 420;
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
    Spell spellOffer{}; // What the pit gives.
    Journal journal, entry; // Running totals, and their state at this room's entrance.
    std::string news;       // Latest announcement, shown while newsTime lasts.
    float newsTime{};

    // What players cannot reach for now, from "locks" in arena.json. Only the real game applies it: tests see everything.
    struct Locks {
        int stages{stageCount};   // The last stage that can be played.
        unsigned heroes{}, modes{}; // One bit each. Mode::Campaign stands for its eclipse levels.
    };
    Locks locks;
    void applyLocks() { locks = plannedLocks_; }
    [[nodiscard]] bool heroShut(int id) const { return locks.heroes >> id & 1; }
    [[nodiscard]] bool modeShut(Mode m) const { return locks.modes >> int(m) & 1; }
    [[nodiscard]] bool stageShut() const { return !trial() && progress.stage > locks.stages; } // The campaign waits here.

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

    // Room.cpp. The fight in a room without a boss as text, or nothing where a room starts over.
    [[nodiscard]] std::string freeze() const;
    bool thaw(const std::string &kept); // After resume(). False leaves the room at its entrance.

    // A lost room restarts from its entrance, and loses what was won inside. So does a boss room that is left.
    [[nodiscard]] bool midRoom() const {
        return phase == Phase::Playing || phase == Phase::Event || phase == Phase::Lost ||
               (phase == Phase::Cards && !cleared_);
    }
    [[nodiscard]] Deck kept() const { return midRoom() ? entryDeck_ : deck(); }
    static constexpr int lastRoom = 3; // Foes and elites, the sub-boss, then the main boss.
    [[nodiscard]] bool gusty() const { return gale_ > 0; }
    [[nodiscard]] Vec wind() const { return wind_; }
    [[nodiscard]] bool bossRoom() const { return room > 1; }
    [[nodiscard]] bool finalRoom() const { return room == lastRoom; }
    [[nodiscard]] int depth() const { return (progress.stage - 1) * 3 + (bossRoom() ? 2 : 1); } // How far into the campaign, for growth.
    [[nodiscard]] bool warded() const;
    [[nodiscard]] static Vec flight(Style style, float age);
    [[nodiscard]] const Enemy *boss() const; // Also a chief on the field.
    [[nodiscard]] bool shielded(const Enemy &enemy) const { return enemy.shift > 0 || enemy.guard > 0 || (enemy.kind == Kind::Boss && warded()); }
    [[nodiscard]] static bool chief(const Enemy &enemy) { return enemy.chief >= stageCount && enemy.chief < 3 * stageCount; } // Of the first room.
    [[nodiscard]] const Boss &bossOf(const Enemy &enemy) const {
        return bosses.at(std::size_t(enemy.chief < 0 ? progress.stage - 1 : enemy.chief)); // The rivals too.
    }
    [[nodiscard]] Trait escort(const Enemy &enemy) const; // Herald, Guard or None.
    [[nodiscard]] bool raging(const Enemy &enemy) const;
    [[nodiscard]] float fervorRange() const { return escorts_.range; }
    [[nodiscard]] Vec cameraCenter() const;
    bool restore(const Progress &saved);        // Menu only.
    bool resume(const std::vector<Pick> &picks, int atRoom); // Start a room with the saved deck.
    bool start();           // Menu -> room 1 with the current deck, or Lost -> retry current room.
    // Menu only, open heroes only. A campaign already under way keeps its hero, even one shut since.
    // Copies already collected follow the new hero.
    bool setHero(int id, bool bound = false);
    [[nodiscard]] bool heroOwned(int id) const; // Free, or unlocked before.
    [[nodiscard]] bool heroOpen(int id) const;  // Owned and not shut for now.
    bool unlockHero(int id); // Menu only. Completed goals waive the usual price.
    [[nodiscard]] int heroPrice(int id) const;
    [[nodiscard]] bool ready(int index) const;
    [[nodiscard]] int pending() const;
    bool claim(int index);
    bool wear(int style); // A look from the goal board, 0 for none. Changes no numbers.
    void placeSquad(float x, float y); // World position of the post. On the hero himself it resets.
    [[nodiscard]] Vec station(int ally) const; // Where this soldier belongs now.
    bool lock(int slot);    // Cards only. Toggles the card kept for the next offer.
    static constexpr int spellCard(Spell spell) { return std::array{8, 7, 33, 6}[std::size_t(spell)]; } // In the catalog.
    bool castSpell(Spell spell); // Playing only. False, with a word why, when there is nothing to cast or to hit.
    std::optional<Ritual> ritual;
    std::vector<Rock> rocks;
    static constexpr float rockFall = .8f, rockRadius = 130;
    // Decks from before the spells were spent: hero cards become soldiers, and spell cards become spells.
    static void modernize(std::vector<Pick> &cards, Spells &spells);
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
    // In the first stage a hero who shoots could keep every foe away, so there they attack in greater numbers and more often.
    [[nodiscard]] bool hunted() const { return progress.stage == 1 && !trial() && !melee(hero); }
    [[nodiscard]] Stock stock(int card, Pick extra = {-1}) const; // Copies after merging.
    [[nodiscard]] int star(int card) const;   // Best star held, 0 without any.
    [[nodiscard]] int merges(Pick pick) const; // Best star this pick would forge, or 0.
    // The element a card strikes with. The twin shot relic copies the hero's own weapon.
    [[nodiscard]] Element element(int card) const;
    [[nodiscard]] bool kindred(int card) const; // Shares the hero's element, so its effect is stronger.
    [[nodiscard]] bool evolved(int card) const; // Gold or better.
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
    bool upgrade(int node);   // Not during a fight or after the victory.
    [[nodiscard]] bool owned(int node) const;
    [[nodiscard]] bool unlocked(int node) const; // Owned, or beside the portrait or an owned node.
    [[nodiscard]] std::vector<int> wayTo(int node) const; // The fewest nodes still to take, ending with this one.
    [[nodiscard]] int statOf(int node) const;    // The Upgrade it raises for this hero.
    [[nodiscard]] std::string nodeName(int node) const;
    [[nodiscard]] float gain(int node) const { return stats[statOf(node)].gain[tree[node].size]; }
    [[nodiscard]] float points(int stat) const;  // From every node this hero owns.
    [[nodiscard]] float bonus(int stat) const { return stats.at(stat).worth * points(stat); }
    // Menu only. Back to stage 1. A forfeited campaign also costs the trees, the stones and the artifacts.
    bool newCampaign(int eclipse = 0, bool forfeit = false);
    [[nodiscard]] float darkness() const;     // 0 in daylight, 1 at full eclipse.
    [[nodiscard]] int price(int slot) const;  // Gold for an option of the pit.
    [[nodiscard]] bool canDecide(int slot) const;
    bool decide(int slot);    // 0..2 in the pit. Event -> Playing.
    [[nodiscard]] int tradeCost() const; // Rises with every boon already held.
    bool trade();             // Chest: spend tradeCost() shards on a random boon.
    [[nodiscard]] int xpNeeded() const; // For the next level.
    [[nodiscard]] float levelBonus(int stat) const; // Points of health, then damage as a fraction. Nothing else grows with levels.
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
    [[nodiscard]] bool shifted() const { return shapeTime > 0; }
    [[nodiscard]] bool canShift() const; // A stone is at hand in a fight of the campaign.
    bool useStone();                     // Spends one stone and turns the hero for a while.
    float shapeTime{}, shapeSpan{};
    static constexpr int maxStones = 9;
    float eclipseTime{}; // Counts down during the great strike of the last form.
    static constexpr float eclipseSpan = 1.5f;
    [[nodiscard]] std::vector<Vec> guards() const; // Blades that circle the hero from the second form on.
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
    std::array<float, heroCount> crowd_{};  // Multiplies the hero's own attack against everybody but bosses.
    std::array<float, heroCount> firstCrowd_{}; // The same in the first stage of a campaign.
    std::array<float, heroCount> firstDamage_{}; // Factor on all of his damage there.
    struct Traits {
        float crit{}, stun{}, rest{}, bossStun{}, bossRest{}, drain{}, rage{}, steal{}, turret{},
            turretPeriod{}, turretLife{}, build{};
    } traits_;
    float knack_{};     // Strength of the special trait of heroes 3..6, from copies of their card.
    int beat_{};        // Cuts since the last critical one.
    float decoy_{}, heart_{}, immune_{}, buildClock_{};
    struct Omen {
        std::array<float, 2> elites{};
        float eliteHp{}, dusk{}, hp{}, hpRoom{}, speed{}, damage{}, shard{}, shardDark{}, portalChance{},
            portalSeconds{}, pitPrice{};
    } omen_;
    struct Elements {
        float burn{}, burnTime{}, slow{}, slowTime{}, bossSlow{}, arc{}, arcRange{}, kindred{};
    } elements_;
    struct Growth {
        float first{}, step{}, curve{}, magnet{}, damage{};
        int hpEvery{1}; // Levels for one more point of health.
        std::array<int, 5> worth{}; // Walker, runner, shooter, elite, boss.
    } growth_;
    float shieldDelay_{}, shieldPeriod_{}, push_{};
    std::array<float, heroCount> shields_{};
    float mend_{}, chip_{.5f}; // Parts of a point: of healing still to come, and of damage not yet dealt.
    struct Evolution {
        float damage{}, burst{}, blow{}, eclipse{};
    } evolution_;
    int firstShape_{}, cuts_{};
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
    std::mt19937 magic_; // Where rocks and bolts fall.
    struct SpellTuning {
        float power{}, part{}, bossPart{}; // Of one blow: times the hero's damage, and shares of all health.
        float seconds{}, stun{};           // Of the whole spell, and of a stun. Bosses shake off half of it.
    };
    std::array<SpellTuning, spellCount> magics_{};
    std::vector<Vec> summons_;
    std::vector<Enemy> stones_; // Wards wait for the next tick, because the caller iterates enemies.
    int rushes_{}; // Rushes that still follow this one.
    int portalTick_{-1};
    std::mt19937 rng_;
    int ticks_{}, limit_{}, nextId_{}, maxEnemies_{};
    float shotClock_{}, spawnClock_{}, bossClock_{}, regen_{}, haste_{1};
    void readLocks(const nlohmann::json &cfg);
    Locks plannedLocks_;
    float spawnPeriod_{}, shotSpeed_{}, hostileSpeed_{}, dashTime_{}, dashSpeed_{}, immunity_{};
    float threat_{}, waveGrowth_{}, shotRadius_{}, shotLife_{}, minSpawnPeriod_{};
    float warningTime_{}, dashBase_{};
    float recycleRange_{}, spawnMargin_{}, pursuitRange_{};
    float armor_{1}, stageHealth_{}, stageGrowth_{1};
    float firstHaste_{1}; // Stage 1 against a hero who fights from afar, see hunted().
    int firstAttackers_{};
    // How much harder each stage of a campaign is made. Trials have their own scales.
    struct Climb {
        float foe{1}, elite{1}, sub{1}, main{1}, haste{1}, tempo{1}; // Tempo shortens the pauses of bosses.
        int attackers{};
        float archers{}; // The most archers of the first room for each living melee foe. 0 sets no limit.
    };
    std::array<Climb, stageCount> climb_{};
    [[nodiscard]] Climb climb() const { return trial() ? Climb{} : climb_.at(progress.stage - 1); }
    [[nodiscard]] float haste() const { return climb().haste * (hunted() ? firstHaste_ : pressed() ? pressure_[hero] : 1); }
    // After the first stage a hero who can stand in a crowd draws a larger, quicker and heavier one.
    [[nodiscard]] bool pressed() const { return progress.stage > 1 && !trial(); }
    std::array<float, heroCount> pressure_{};
    std::array<int, heroCount> pressers_{};
    bool cleared_{}, fallen_{};
    Deck entryDeck_; // As it was at this room's entrance.
    [[nodiscard]] Deck deck() const { return {cards, locked, lockedStar, kills, spells}; }
    void carry(const Deck &deck);
    [[nodiscard]] int rollStar() const;
    Vec direction_{1, 0};
    void recordGoals();
    void tickTreeRecovery(float pace);
    std::vector<std::vector<int>> beside_; // The neighbours of each node.
    std::vector<int> roots_;               // The nodes beside the portrait.
    struct HealthTuning {
        int terrainDamage{};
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
    float drum(float x, float y) const;
    bool taunt(Ally &ally, float power);
    void shove(Enemy &enemy, Vec way, int star);
    void recruit(Ally &, float power, float haste);
    bool intercept(const Shot &);
    void tickShells();
    bool march(Ally &ally, Vec to, float near); // True once within near of the goal.
    void guard(Ally &ally, Vec home);
    void tickSpells();
    void blastOf(Enemy &enemy, Spell spell); // One blow of a spell.
    void daze(Enemy &enemy, float seconds);
    [[nodiscard]] bool inView(const Enemy &enemy) const;
    void earn(int coins) { progress.points = std::min(maxPoints, progress.points + coins); }
    void deal(bool artifacts, bool fresh = true);
    void nextDraft();
    void cut();
    void stun(Enemy &enemy, float scale = 1);
    void heal(float amount); // Parts of a point add up. A negative amount bleeds, past the shield.
    void tickGadgets();
    [[nodiscard]] std::string filled(int card, bool evolved, float value) const;
    [[nodiscard]] float might(int card) const; // Effect of all copies of a card together.
    void spawn(Kind kind);
    [[nodiscard]] bool archersFull() const;
    void placeOutsideView(Enemy &enemy);
    void move(float dx, float dy, bool dash);
    void updateEnemies();
    void shoot();
    void tickWeapon(bool dashed);
    void updateShots();
    // Bosses.cpp.
    Style voice_{};  // Whose manner a new shot, mark, ray or wave takes.
    float sway_{1};  // Changes sides with every cast, so that all shots of one cast keep their gaps.
    [[nodiscard]] Style manner(const Enemy &enemy) const;
    void ray(Beam b) {
        b.style = voice_;
        beams.push_back(b);
    }
    struct Step {
        float time{};
        std::function<void(Run &, Enemy &)> act; // Must not add enemies. The caller iterates them.
    };
    std::vector<Step> script_; // What the boss still does.
    std::mt19937 brawl_;       // Its choices, apart from every other stream.
    int combo_{}, cast_{-1}; // Skills left in the chain, and the last cast.
    bool fresh_{}, frosted_{}; // A new bar opens with its new skill. Blocks of ice stand.
    float healed_{}, rite_{}, riteHp_{};
    [[nodiscard]] int rage(const Enemy &enemy) const { return enemy.wrath * 3 / int(bossOf(enemy).phases.size()); } // 0 to 2.
    void helper(Enemy::Role role, Vec at, float hp, float radius);
    void driveHelper(Enemy &enemy);

    float strafeClock_{}, pull_{}, gale_{};
    Vec wind_{};
    void later(float time, std::function<void(Run &, Enemy &)> act) { script_.push_back({time, std::move(act)}); }
    bool close_{};    // The next attack is a blow at close range.
    float hold_{};    // Stands still while it strikes.
    float reachOf(const Enemy &enemy) const;
    float strikeClose(Enemy &enemy); // Returns how long it lasts.
    void swing(Enemy &enemy, float turn, float half, float reach, float wind, float lead = 0);
    void runScript(Enemy &enemy);
    void pickCast(Enemy &enemy);
    float drift(Enemy &, Vec &);
    Vec seaAim(const Enemy &, float speed);
    void surge(Enemy &, int passes, const Vec *target=nullptr);
    void volley(Enemy &, Queen::Move);
    float swim(Enemy &, Vec &);
    void spray(Vec, Water, float, int, float, float, float);
    void pop(Shot &);
    float seaCast(Skill, Enemy &);
    void seaTick(Enemy &);
    void armTick(Enemy &);
    float perform(Skill skill, Enemy &enemy); // Returns how long it lasts.
    [[nodiscard]] float roll(float min, float max) { return std::uniform_real_distribution<float>(min, max)(brawl_); }
    [[nodiscard]] Vec ahead(float seconds) const; // Where the hero will be, walking on.
    [[nodiscard]] Vec inside(Vec at, float margin) const;
    void mark(float x, float y, float radius, float time, float damage);
    Shot *cast(Vec from, float angle, float speed, float damage, float radius = 7);
    void ring(Vec from, int count, float turn, float speed, float damage);
    void leap(Enemy &enemy, Vec goal, float span);
    void spill(int kind, float x, float y, float radius, float power);
    void beginArena();
    void drain(float points); // Damage that no dash and no recent blow prevents, and that grants no respite.
    // Foes.cpp.
    void driveFoe(Enemy &enemy, float gap, float power, float &forward, float &strafe, float &look);
    int busy_{}; // Foes attacking right now. The rest wait for their turn.
    [[nodiscard]] int crowd() const { return 4 + progress.stage / 2 + climb().attackers + (hunted() ? firstAttackers_ : pressed() ? pressers_[hero] : 0); }
    int basic(Chain &, std::vector<float> weights, int preview = -1);
    const Cast &special(Chain &, const Enemy &, bool randomFirst = false, std::optional<Skill> skip = {});
    float reap(Enemy &, Vec &);
    float scuttle(Enemy &, Vec &);
    void sunMove(Enemy &,BlackSun::Move);
    void sunTick(Enemy &);
    void sunDive(Enemy &,float);
    float driftSun(Enemy &,Vec &);
    void slimeMove(Enemy &,Slime::Move);
    void slimeTick(Enemy &);
    float crawl(Enemy &,Vec &);
    void dragonTick(Enemy &);
    void dragonMove(Enemy &,Dragon::Move,int count=0);
    float soar(Enemy &,Vec &);
    void sandTick(Enemy &);
    void sandMove(Enemy &, Scorpion::Move);
    void sandSound(Vec, Scorpion::Move, bool);
    void sandVolley(Vec);
    void sandSting(Vec, float);
    void reapTick(Enemy &);
    void reapMove(Enemy &, Reaper::Move);
    void reapSound(const Enemy &, Reaper::Move, bool release);
    float driveBoss(Enemy &enemy, Vec &toward, float &look); // Forward speed.
    bool driveCharge(Enemy &enemy, Vec &toward, float &forward, float &look);
    void readFoes(const std::filesystem::path &dataDir);
    // Escorts.cpp.
    struct Escorts {
        struct Plan {
            int first{}, every{}, heralds{}, guards{}; // Seconds until the first, between two, and how many at once.
        };
        std::array<Plan, stageCount> stages{};
        float time{}, rest{}, range{}, speed{1}, damage{1}, taken{1}; // Of a frenzy.
        float shield{}, blade{1}; // Strength of a shield per health of its bearer, and factor of a blade against it.
    } escorts_;
    int escortTick_{};
    bool paired_{}; // A herald has come and waits for its shield bearer.
    void readEscorts(const nlohmann::json &cfg);
    [[nodiscard]] int nextEscort();
    void rally(const Enemy &herald);
    void calm();
    bool parry(Enemy &enemy, Vec from, float power, int card, bool blade = false);
    void driveEscort(Enemy &enemy, float power, Vec &toward, float &forward, float &strafe, float &look);
    // Of the hero's own weapon against everybody but bosses.
    [[nodiscard]] float foeFactor() const { return pressed() || (trial() && !melee(hero)) ? crowd_[hero] : firstCrowd_[hero]; }
    [[nodiscard]] int pickBreed(Kind kind);
    void blink(Enemy &enemy);
    void lash(Enemy &enemy, float power);
    void spawnChief();
    void tickHazards(); // Beams and havens.

    [[nodiscard]] float menace(const Enemy &enemy) const; // Damage of its touch and its shots.
    void lastBreath(const Enemy &enemy, std::vector<Enemy> &young);
    void hurt(float points, Vec push = {}); // The push is a direction, for shots.
    void loseHealth(float points); // The shield first.
    bool ended(); // Turns a death into Lost.
    // Leaves a gap after every dash, so that no haste makes the hero immune for good.
    [[nodiscard]] float shortestDash() const { return 2.5f * dashTime_; }
    // The pact lengthens every pause, the shortest one too.
    [[nodiscard]] float dashCurse() const { return progress.curses & 4 ? 1.30f : 1.f; }
    float strike(Enemy &enemy, float power, int card, bool viaTail=false); // All damage to enemies passes here.
    void wound(Enemy &enemy, float power, int card); // A direct hit: strike, then the element.
    void ignite(Enemy &enemy, int card);
    void scorch(Enemy &enemy, float power, float seconds, int card);
    int explode(float x, float y, float radius, float power, bool hostile, int card = -1,
                bool burning = false, bool low = false); // Returns how many enemies it hit.
    bool fire(float x, float y, Shot shot, bool main);
    void readModes(const nlohmann::json &cfg);
    void readTree(const nlohmann::json &cfg);
    void beginTrial();
    void unpark();
    void nextWave();
    void bank(); // Pays for a room once and opens its chest.
    void beginLaws();
    void tickLaws();
    void secondLife();
    void leaveCorpse(const Enemy &enemy);
    [[nodiscard]] float dusk() const { return law(Law::LongNight) ? .02f : omen_.dusk; }
    struct Exploration {
        int earliest{}, latest{};
        float heal{}, hp{}, damage{}, chance{};
        int gold{};
        float firstHp{}; // Guards of stage 1, met with a bare deck.
        int levels{};
    } exploration_;
    std::mt19937 mapRng_;
    int supplyTick_{};
    bool supplyMagnet_{};
    void beginExploration();
    void tickExploration();
    [[nodiscard]] int supplyMiddle() const;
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
    void dragonCut(float reach);
    void openWell(float x, float y, float radius);
    void enterSecret();
    void applyBoon(int boon);
    void grant(int boon);
    void announce(std::string message);
    float chance(float min, float max);
    int pick(int n);
    int slash(float x, float y, float reach, float power, int card, bool gold, float arc = 0);
    // Whether a body stands within reach and within half an angle of where the hero looks.
    [[nodiscard]] bool faced(const Enemy &enemy, float reach, float half) const;
    void cue(const Cue &c);
    int volley_{-1}; // Tick of the last Volley cue.
    [[nodiscard]] float random(float min, float max);
};

} // namespace arena
