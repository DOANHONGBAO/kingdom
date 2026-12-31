#include "arena/Run.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <functional>
#include <numbers>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace arena {
namespace {
constexpr float dt = 1.f / 60.f;
constexpr float circle = 2 * std::numbers::pi_v<float>;
constexpr float halfWidth = 640, halfHeight = 325;
using Json = nlohmann::json;

Vec unit(float x, float y) {
    const float len = std::hypot(x, y);
    return len > 0 ? Vec{x / len, y / len} : Vec{};
}

float squared(float x, float y) { return x * x + y * y; }

bool touches(float x, float y, float radius) { return squared(x, y) <= radius * radius; }

float positive(const Json &obj, const char *field) {
    const auto value = obj.at(field).get<float>();
    if (!(value > 0 && std::isfinite(value)))
        throw std::runtime_error(std::string("Invalid arena value: ") + field);
    return value;
}

Element elementNamed(const std::string &name) {
    for (const auto &[key, element] : {std::pair{"fire", Element::Fire}, {"ice", Element::Ice}, {"storm", Element::Storm}})
        if (name == key) return element;
    throw std::runtime_error("Unknown element: " + name);
}

int integer(const Json &obj, const char *field, int max) {
    const auto &value = obj.at(field);
    if (!value.is_number_integer() || value < 1 || value > max)
        throw std::runtime_error(std::string("Invalid arena integer: ") + field);
    return value.get<int>();
}

bool owns(const std::vector<int> &list, int id) {
    return std::find(list.begin(), list.end(), id) != list.end();
}

// Worth of one copy per star, counted in bronze copies. Slightly over three per step, so
// merging never weakens a deck.
constexpr std::array<float, 4> worth{1, 3.3f, 11, 36};
constexpr int catalogSize = 33;

bool draftable(int card) { return card >= 0 && card < catalogSize && (card < 9 || card > 14); }
bool heroic(int card) { return card < 3 || card > 14; }
} // namespace

Run::Run(const std::filesystem::path &dataDir, std::uint32_t seed) : fate_(seed ^ 0x9e3779b9u), herd_(seed ^ 0x51f15eedu), rng_(seed), brawl_(seed ^ 0x2545f491u), mapRng_(seed ^ 0xbcb1cd5du) {
    std::ifstream file(dataDir / "arena.json");
    if (!file) throw std::runtime_error("Cannot read arena.json");
    const auto cfg = Json::parse(file);
    const auto &world = cfg.at("world");
    const float width = positive(world, "width"), height = positive(world, "height");
    spawnMargin_ = positive(world, "spawn_margin");
    recycleRange_ = positive(world, "recycle_range");
    pursuitRange_ = positive(world, "boss_pursuit_range");
    if (width < 2 * (halfWidth + spawnMargin_ + 60) || height < 2 * (halfHeight + spawnMargin_ + 60) ||
        recycleRange_ <= std::hypot(halfWidth, halfHeight) + spawnMargin_)
        throw std::runtime_error("Arena must have space beyond the camera");
    left = player.x - width * .5f;
    top = player.y - height * .5f;
    right = player.x + width * .5f;
    bottom = player.y + height * .5f;
    const auto &p = cfg.at("player"), &s = cfg.at("spawn"), &k = cfg.at("skills");
    limit_ = integer(cfg, "room_seconds", 3600) * 60;
    duration = limit_ / 60.f;
    maxSkill = integer(k, "max_level", 100);
    const auto &health = cfg.at("health_tuning");
    healthTuning_ = {integer(health, "tree_heal_per_rank", 10),
                     integer(health, "terrain_damage_per_tick", 10), positive(health, "tree_heal_interval_seconds"),
                     positive(health, "terrain_tick_interval_seconds"), positive(health, "lava_burn_seconds"),
                     positive(health, "bramble_walk_multiplier")};
    if (healthTuning_.brambleWalk > 1.f)
        throw std::runtime_error("Bramble walking speed cannot exceed normal walking speed");
    if (healthTuning_.healInterval < dt || healthTuning_.terrainInterval < dt || healthTuning_.burnSeconds < dt)
        throw std::runtime_error("Health intervals must span at least one simulation tick");
    skills_ = {positive(k, "damage_bonus"), positive(k, "hp_bonus"), positive(k, "speed_bonus")};
    tree = {{"Sức mạnh", "+{}% sát thương", skills_[0], maxSkill, 1, -1},
            {"Sinh lực", "+{}% bất tử sau khi trúng đòn", skills_[1], maxSkill, 1, -1},
            {"Nhanh nhẹn", "+{}% tốc chạy", skills_[2], maxSkill, 1, -1}};
    unlockLevel = integer(cfg.at("tree"), "unlock_level", maxSkill);
    for (const auto &row : cfg.at("tree").at("nodes")) {
        const bool recovery = tree.size() == Mending;
        Node node{row.at("name"), recovery ? "+{} máu mỗi phút" : row.at("text").get<std::string>(),
                  recovery ? float(healthTuning_.healPerRank) : positive(row, "value"), integer(row, "levels", 10),
                  integer(row, "cost", 10), row.at("parent")};
        // A parent always comes first, so the tree cannot contain a loop.
        if (node.name.empty() || node.text.find("{}") == std::string::npos || node.parent < -1 ||
            node.parent >= int(tree.size()) || (node.parent >= 0 && tree[node.parent].levels < unlockLevel))
            throw std::runtime_error("Invalid upgrade");
        tree.push_back(std::move(node));
    }
    const std::string pay = cfg.at("tree").at("pay_with");
    if (pay != "boss" && pay != "coins") throw std::runtime_error("The tree is paid with boss or coins");
    bossTree = pay == "boss";
    roomCoins = integer(cfg.at("tree"), "room_coins", 20);
    for (int i = 0; i < stageCount; ++i) {
        bossCoins[i] = cfg.at("tree").at("boss_coins").at(i);
        if (bossCoins[i] < 1 || bossCoins[i] > 20) throw std::runtime_error("Invalid boss coins");
    }
    initHeroTrees();
    if (tree.size() != upgradeCount) throw std::runtime_error("Arena requires 12 upgrades");
    if (tree[Plating].value * tree[Plating].levels >= .9f || tree[Gale].value * tree[Gale].levels >= .5f ||
        tree[Refining].value * tree[Refining].levels >= .8f)
        throw std::runtime_error("Upgrade too strong");
    spawnPeriod_ = positive(s, "period");
    minSpawnPeriod_ = positive(s, "min_period");
    maxEnemies_ = integer(s, "max_alive", 1000);
    threat_ = positive(s, "room_scaling");
    stageHealth_ = positive(s, "stage_health"); // The deck carries over, so later stages hit back.
    stageGrowth_ = positive(s, "stage_growth");
    firstHaste_ = positive(s, "first_haste");
    firstAttackers_ = integer(s, "first_attackers", 20);
    const auto &stages = s.at("stages");
    for (int i = 0; i < stageCount; ++i) {
        auto at = [&](const char *key) {
            const float x = stages.at(key).at(i);
            if (!(x >= .1f && x <= 10)) throw std::runtime_error("Invalid stage strength");
            return x;
        };
        climb_[i] = {at("foe_health"), at("elite_health"), at("sub_health"), at("main_health"), at("haste"), at("boss_tempo"), stages.at("attackers").at(i)};
        if (climb_[i].attackers < 0 || climb_[i].attackers > 20) throw std::runtime_error("Invalid stage strength");
    }
    surgePeriod = integer(s, "surge_seconds", 3600);
    surgeSize = integer(s, "surge_count", 100);
    waveGrowth_ = positive(s, "time_scaling");
    warningTime_ = positive(s, "warning_seconds");
    hostileSpeed_ = positive(s, "hostile_shot_speed");
    shotSpeed_ = positive(p, "shot_speed");
    shotRadius_ = positive(p, "shot_radius");
    shotLife_ = positive(p, "shot_life");
    spellPeriod_ = positive(p, "spell_period");
    immunity_ = positive(p, "invulnerability");
    shieldDelay_ = positive(p, "shield_delay");
    shieldPeriod_ = positive(p, "shield_period");
    push_ = positive(p, "push");
    dashPeriod = dashBase_ = positive(p, "dash_period");
    dashTime_ = positive(p, "dash_duration");
    dashSpeed_ = positive(p, "dash_speed");
    const auto &ex = cfg.at("exploration");
    exploration_ = {integer(ex, "supply_min_seconds", 600), integer(ex, "supply_max_seconds", 600),
                    positive(ex, "heal_fraction"), positive(ex, "guard_hp"), positive(ex, "guard_damage"), positive(ex, "supply_chance"),
                    integer(ex, "fort_gold", 1000), positive(ex, "first_guard_hp"),
                    integer(ex, "fort_levels", 20)};
    if (exploration_.earliest > exploration_.latest || exploration_.heal > 1 || exploration_.chance > 1)
        throw std::runtime_error("Invalid exploration settings");
    const auto &o = cfg.at("omens");
    omen_ = {{positive(o, "elite_first"), positive(o, "elite_second")},
             positive(o, "elite_hp"),
             positive(o, "dusk"),
             positive(o, "enemy_hp"),
             positive(o, "enemy_hp_per_room"),
             positive(o, "enemy_speed"),
             positive(o, "enemy_damage"),
             positive(o, "shard_chance"),
             positive(o, "shard_chance_dark"),
             positive(o, "portal_chance"),
             positive(o, "portal_seconds")};
    const auto &l = cfg.at("levels");
    maxLevel = integer(l, "max_level", 999);
    rollEvery = integer(l, "roll_every", maxLevel);
    growth_ = {positive(l, "first"), positive(l, "step"), positive(l, "curve"), positive(l, "magnet"),
               positive(l, "damage"), positive(l, "energy"), {}};
    if (l.at("worth").size() != growth_.worth.size()) throw std::runtime_error("Arena requires 5 gem values");
    for (std::size_t i = 0; i < growth_.worth.size(); ++i) {
        growth_.worth[i] = l.at("worth").at(i).get<int>();
        if (growth_.worth[i] < 1 || growth_.worth[i] > 10000) throw std::runtime_error("Invalid gem value");
    }
    if (omen_.dusk >= .8f || omen_.elites[0] >= 1 || omen_.elites[1] >= 1)
        throw std::runtime_error("Invalid omen timing");
    if (minSpawnPeriod_ > spawnPeriod_ || dashTime_ >= dashPeriod * 0.55f)
        throw std::runtime_error("Invalid arena timing");
    auto stats = [](const Json &row) {
        Stats result{positive(row, "hp"), positive(row, "speed"), positive(row, "radius"),
                     positive(row, "damage"), positive(row, "period")};
        if (result.radius >= halfHeight) throw std::runtime_error("Arena radius too large");
        return result;
    };
    base_ = stats(p);
    const auto &squad = cfg.at("squad");
    maxSoldiers = integer(squad, "max_soldiers", 40);
    maxBanned = integer(squad, "max_banished", 3); // Each kind keeps at least one card.
    if (cfg.at("heroes").size() != heroCount || cfg.at("synergies").size() != 17)
        throw std::runtime_error("Arena requires 7 heroes and 17 synergies");
    for (int i = 0; i < heroCount; ++i) {
        const auto &row = cfg.at("heroes").at(i);
        heroes_[i] = {positive(row, "hp"), positive(row, "speed"),
                      melee(i) ? positive(row, "slash") : i == 2 ? positive(row, "blast") : 0.f,
                      positive(row, "damage"), positive(row, "period")};
        blade_[i] = row.contains("blade") ? positive(row, "blade") : 1.f;
        crowd_[i] = row.contains("crowd") ? positive(row, "crowd") : 1.f;
        firstCrowd_[i] = row.contains("first_crowd") ? positive(row, "first_crowd") : crowd_[i];
        firstDamage_[i] = row.contains("first_damage") ? positive(row, "first_damage") : 1.f;
        pressure_[i] = row.contains("pressure") ? positive(row, "pressure") : 1.f;
        pressers_[i] = row.contains("pressers") ? integer(row, "pressers", 20) : 0;
        // A hero with an arc cuts only to the front. The others turn all the way around.
        const float arc = row.value("arc", 0.f);
        if (!(arc >= 0 && arc <= 360)) throw std::runtime_error("Invalid blade arc");
        sweep_[i] = arc * circle / 720;
        shields_[i] = positive(row, "shield");
        heroCost[i] = row.value("cost", 0);
        if (heroCost[i] < 0 || heroCost[i] > maxPoints) throw std::runtime_error("Invalid hero price");
    }
    const auto &ev = cfg.at("evolution");
    evolution_ = {positive(ev, "hp"), positive(ev, "damage"), positive(ev, "energy"),
                  positive(ev, "reach"), positive(ev, "burst"), positive(ev, "blow"),
                  positive(ev, "eclipse_period")};
    shapeSpan = positive(ev, "shape_seconds");
    ev.at("levels").get_to(evolveAt);
    if (evolveAt.empty() || evolveAt[0] < 2 || evolveAt.back() > maxLevel ||
        std::adjacent_find(evolveAt.begin(), evolveAt.end(), std::greater_equal<>()) != evolveAt.end())
        throw std::runtime_error("Invalid evolution levels");
    for (const auto &row : cfg.at("heroes")) {
        Look look;
        look.forms = row.value("forms", look.forms);
        look.powers = row.value("powers", look.powers);
        if (row.contains("shape")) {
            const auto &shape = row.at("shape");
            look.shape = shape.at("name");
            look.item = shape.at("item");
            look.text = shape.at("text");
            if (shape.contains("element")) look.element = elementNamed(shape.at("element"));
            if (look.shape.empty() || look.item.empty() || look.text.empty())
                throw std::runtime_error("Missing shape text");
        }
        looks.push_back(std::move(look));
    }
    const auto &t = cfg.at("traits");
    traits_ = {positive(t, "crit"),       positive(t, "stun"),          positive(t, "stun_rest"),
               positive(t, "boss_stun"),  positive(t, "boss_stun_rest"), positive(t, "drain"),
               positive(t, "rage"),       positive(t, "steal"),         positive(t, "turret_damage"),
               positive(t, "turret_period"), positive(t, "turret_life"), positive(t, "turret_build")};
    if (traits_.drain > .1f) throw std::runtime_error("Drain too strong");
    for (const auto &row : cfg.at("synergies")) {
        Synergy s{row.at("cards").get<std::array<int, 2>>(), row.at("name"), row.at("description")};
        if (s.cards[0] < 0 || s.cards[0] >= s.cards[1] || s.cards[1] > 24 || s.name.empty() ||
            s.description.empty())
            throw std::runtime_error("Invalid synergy");
        pairs.push_back(std::move(s));
    }
    const auto &el = cfg.at("elements");
    elements_ = {positive(el, "burn"),      positive(el, "burn_seconds"), positive(el, "slow"),
                 positive(el, "slow_seconds"), positive(el, "boss_slow"), positive(el, "arc"),
                 positive(el, "arc_range"), positive(el, "kindred")};
    if (elements_.slow * elements_.kindred > .8f || elements_.bossSlow > 1)
        throw std::runtime_error("Slow too strong");
    if (cfg.at("enemies").size() != 3 || cfg.at("cards").size() != catalogSize)
        throw std::runtime_error("Arena requires 3 enemies and 33 cards");
    for (int i = 0; i < 3; ++i) {
        stats_[i] = stats(cfg.at("enemies").at(i));
        if (stats_[i].radius > spawnMargin_ || stats_[i].radius > 60)
            throw std::runtime_error("Enemy exceeds off-screen spawn allowance");
    }
    readFoes(dataDir);
    for (int i = 0; i < catalogSize; ++i) {
        const auto &row = cfg.at("cards").at(i);
        Card c{i > 14 ? Category::Hero : static_cast<Category>(std::min(3, i / 3)), row.at(0), row.at(1), {}, {}};
        // Skills follow their hero, so a new hero needs only its own element.
        if (heroic(i))
            c.element = elementNamed(cfg.at("heroes").at(ownerOf(i)).at("element"));
        else if (c.category == Category::Troop)
            c.element = elementNamed(cfg.at("squad").at("elements").at(i - 3));
        if (draftable(i)) {
            c.evolvedName = row.at(2);
            c.evolvedDescription = row.at(3);
            c.amount = row.at(4);
            c.growth = row.at(5);
            if (!(c.amount > 0 && c.growth > 0 && c.growth <= 1.2f)) throw std::runtime_error("Invalid card strength");
        }
        if (c.name.empty() || c.description.empty()) throw std::runtime_error("Missing card text");
        catalog.push_back(std::move(c));
    }
    // Special items follow the last card. Saves name them by hero, so new cards may come before them.
    firstShape_ = catalogSize;
    for (const Look &look : looks)
        catalog.push_back({Category::Artifact, look.item, look.text, {}, {}});
    readModes(cfg);
}

bool Run::restore(const Progress &saved) {
    if (saved.eclipse < 0 || saved.eclipse > saved.eclipseOpen || saved.eclipseOpen > lawCount) return false;
    if (phase != Phase::Menu || saved.stage < 1 || saved.stage > stageCount || saved.bestRoom < 0 ||
        saved.bestRoom >= lastRoom || saved.points < 0 || saved.points > maxPoints || saved.merits < 0 || saved.merits > maxPoints)
        return false;
    for (int n : saved.stones)
        if (n < 0 || n > maxStones) return false;
    if (saved.curses < 0 || saved.curses >= (1 << std::min(saved.stage, int(curseInfo.size())))) return false;
    for (int n : saved.skills)
        if (n < 0 || n > maxSkill) return false;
    for (int i = 3; i < upgradeCount; ++i)
        if (saved.perks[i - 3] < 0 || saved.perks[i - 3] > tree[i].levels) return false;
    for (int id : saved.artifacts)
        if (id < 9 || id > 14 || std::count(saved.artifacts.begin(), saved.artifacts.end(), id) != 1)
            return false;
    for (int id : saved.heroes)
        if (id < 0 || id >= heroCount || std::count(saved.heroes.begin(), saved.heroes.end(), id) != 1) return false;
    if (saved.claimed < 0 || saved.claimed >= (1 << goals.size()) || saved.style < 0 || saved.style > 2)
        return false;
    bool wearable = saved.style == 0;
    for (int i = 0; i < int(goals.size()); ++i) {
        const auto &g = goals[i];
        if (saved.milestones[i] < 0 || saved.milestones[i] > g.target) return false;
        if (!(saved.claimed & (1 << i))) continue;
        if (saved.milestones[i] != g.target) return false;
        if (g.prize == Prize::Hero && heroCost[g.item] && !owns(saved.heroes, g.item)) return false;
        if (g.prize == Prize::Style && saved.style == g.item) wearable = true;
    }
    if (!wearable) return false;
    if (!validHeroTrees(saved)) return false;
    progress = saved;
    return true;
}

void Run::menu() {
    if (phase == Phase::Victory)
        journal = entry = {};
    else if (midRoom())
        journal = entry;
    else
        entry = journal;
    drops.clear();
    gems.clear();
    fort = {};
    supplies.clear();
    portal = {};
    phase = Phase::Menu;
    room = 1;
    kills = 0;
    cards.clear();
    entryDeck_ = {};
    banned.clear();
    locked = -1;
    enemies.clear();
    shots.clear();
    warnings.clear();
    beams.clear();
    swings.clear();
    havens.clear();
    pools.clear();
    waves.clear();
    script_.clear();
    arena = {};
    effects.clear();
    cues.clear();
    weaponCooldown = 0;
    weaponFx.clear();
    terrainBurn = terrainDamageClock_ = treeRecoveryClock_ = 0;
    terrainVelocity_ = {};
    allies.clear();
    turrets.clear();
    mines.clear();
    unpark();
}

bool Run::newCampaign(int eclipse, bool forfeit) {
    if (phase != Phase::Menu || eclipse < 0 || eclipse > progress.eclipseOpen) return false;
    progress.eclipse = eclipse;
    progress.stage = 1;
    progress.curses = 0;
    progress.bestRoom = 0;
    if (forfeit) { // Coins, heroes, missions and records stay.
        progress.skills.fill(0);
        progress.perks.fill(0);
        progress.trees.reset();
        progress.merits = 0;
        progress.stones.fill(0);
        progress.artifacts.clear();
    }
    journal = entry = {};
    menu();
    return true;
}

bool Run::start() {
    if (phase != Phase::Menu && phase != Phase::Lost) return false;
    if (trial()) {
        beginTrial(); // A trial starts over from its first room.
        return true;
    }
    if (phase == Phase::Menu) {
        room = 1;
        kills = 0;
    }
    beginRoom();
    return true;
}

bool Run::resume(const std::vector<Pick> &picks, int atRoom) {
    if (phase != Phase::Menu || atRoom < 1 || atRoom > progress.bestRoom + 1 || picks.size() > maxPicks)
        return false;
    for (const Pick &p : picks)
        if (!draftable(p.card) || p.star < 1 || p.star > 4) return false;
    cards = picks;
    for (Pick &p : cards)
        p.card = skillOf(p.card, hero);
    room = atRoom;
    kills = 0;
    beginRoom();
    return true;
}

void Run::await(Phase reward) {
    phase = reward;
    cleared_ = true;
}

int Run::quality(std::array<int, 3> roll) {
    std::sort(roll.begin(), roll.end());
    const auto [a, b, c] = roll;
    if (a == 0) return b == c ? (b == 6 ? 4 : 3) : b + c >= 8 ? 2 : 1; // An offer saved under the two-dice rule.
    return a == c ? 3 : b == a + 1 && c == b + 1 ? 2 : 1;
}

int Run::skillOf(int card, int hero) {
    return heroic(card) ? heroCard(hero, kindOf(card)) : card;
}

int Run::count(int card) const {
    if (card >= 9 && card < 15) return owns(progress.artifacts, card);
    if (card >= firstShape_) return ownsShape(shapeOf(card));
    return static_cast<int>(std::count_if(cards.begin(), cards.end(), [&](auto &p) { return p.card == card; })) +
           (card == heroCard(hero));
}

Stock Run::stock(int card, Pick extra) const {
    Stock held{};
    auto add = [&](const Pick &p) {
        if (p.card == card) ++held[p.star - 1];
    };
    for (const Pick &p : cards)
        add(p);
    add(extra);
    for (int i = 0; i < 3; ++i) {
        held[i + 1] += held[i] / 3;
        held[i] %= 3;
    }
    return held;
}

int Run::star(int card) const {
    const Stock held = stock(card);
    for (int i = 4; i > 0; --i)
        if (held[i - 1]) return i;
    return 0;
}

int Run::merges(Pick pick) const {
    const Stock before = stock(pick.card), after = stock(pick.card, pick);
    for (int i = 4; i > pick.star; --i)
        if (after[i - 1] > before[i - 1]) return i;
    return 0;
}

Element Run::element(int card) const {
    if (card < 0) return Element::None;
    if (card == 14) card = heroCard(hero);
    // A special shape may turn the hero and the hero's skills to another element.
    if (const int owner = ownerOf(card); owner == hero && shifted() && looks[owner].element != Element::None)
        return looks[owner].element;
    return catalog.at(card).element;
}

bool Run::kindred(int card) const {
    return element(card) != Element::None && element(card) == element(heroCard(hero));
}

bool Run::evolved(int card) const {
    if (kindOf(card) != 0) return star(card) >= 3;
    return card == heroCard(hero) && std::any_of(cards.begin(), cards.end(), [&](auto &p) {
               return heroic(p.card) && star(p.card) >= 3;
           });
}

float Run::might(int card) const {
    const Stock held = stock(card);
    float total = 0;
    for (int i = 0; i < 4; ++i)
        total += worth[i] * held[i];
    // Sorcery covers the damaging spells and the two skills of each hero.
    const float lift = card == 6 || card == 7 || kindOf(card) > 0 ? 1 + bonus(Sorcery) : 1;
    return total > 0 ? lift * catalog[card].amount * std::pow(total, catalog[card].growth) : 0;
}

std::string Run::blurb(Pick pick) const {
    const Card &c = catalog.at(pick.card);
    return filled(pick.card, pick.star >= 3, c.amount * std::pow(worth[pick.star - 1], c.growth));
}

std::string Run::holding(int card) const {
    // Soldiers fight one by one, so theirs is the strength of the best. Copies of the rest add up.
    if (catalog.at(card).category == Category::Troop) return blurb({card, std::max(1, star(card))});
    return filled(card, evolved(card), might(card) + (card == skillOf(0, hero) ? catalog.at(card).amount : 0));
}

std::string Run::filled(int card, bool evolved, float value) const {
    const Card &c = catalog.at(card);
    std::string out = evolved && !c.evolvedDescription.empty() ? c.evolvedDescription : c.description;
    auto fill = [&](const std::string &mark, float v) {
        const auto at = out.find(mark);
        if (at == std::string::npos) return;
        const int tenths = static_cast<int>(std::lround(v * 10));
        std::string number = std::to_string(tenths / 10);
        if (v < 20 && tenths % 10) number += "," + std::to_string(tenths % 10);
        out.replace(at, mark.size(), number);
    };
    fill("{}", value);
    fill("{%}", std::round(value * 100));
    return out;
}

bool Run::setHero(int id) {
    if (phase != Phase::Menu || !heroOpen(id)) return false;
    hero = id;
    for (Pick &p : cards)
        p.card = skillOf(p.card, hero);
    if (locked >= 0) locked = skillOf(locked, hero);
    return true;
}

bool Run::heroOpen(int id) const {
    return id >= 0 && id < heroCount && (!heroCost[id] || owns(progress.heroes, id));
}

bool Run::unlockHero(int id) {
    if (phase != Phase::Menu || id < 0 || id >= heroCount || heroOpen(id)) return false;
    const int price = heroPrice(id);
    if (progress.points < price) return false;
    progress.points -= price;
    progress.heroes.push_back(id);
    for (int i = 0; i < int(goals.size()); ++i)
        if (goals[i].prize == Prize::Hero && goals[i].item == id && ready(i))
            progress.claimed |= 1 << i;
    return true;
}

int Run::rollStar() const { return rolled ? quality(dice) : 2; }

bool Run::canTake(int card) const {
    return draftable(card) && skillOf(card, hero) == card && !owns(banned, card);
}

bool Run::active(int synergy) const {
    const auto &pair = pairs.at(synergy).cards;
    return count(pair[0]) && count(pair[1]);
}

int Run::completes(int card) const {
    if (count(card)) return -1;
    for (int i = 0; i < static_cast<int>(pairs.size()); ++i) {
        const auto [a, b] = pairs[i].cards;
        if ((a == card && count(b)) || (b == card && count(a))) return i;
    }
    return -1;
}

bool Run::addCard(Pick pick) {
    if (!draftable(pick.card) || pick.star < 1 || pick.star > 4 || phase == Phase::Menu) return false;
    pick.card = skillOf(pick.card, hero);
    cards.push_back(pick);
    refresh();
    // refresh() starts from base stats, so blessings go back on top without healing twice.
    const float hp = player.hp, shield = player.shield;
    for (int b = 0; b < boonCount; ++b)
        for (int n = 0; n < journal.boons[b]; ++n)
            applyBoon(b);
    player.hp = std::min(hp, player.maxHp);
    player.shield = std::min(shield, player.maxShield);
    return true;
}

bool Run::lock(int slot) {
    if (phase != Phase::Cards || slot < 0 || slot >= 3 || !canTake(choices[slot])) return false;
    locked = locked == choices[slot] ? -1 : choices[slot];
    lockedStar = stars[slot];
    return true;
}

bool Run::banish(int slot) {
    if (phase != Phase::Cards || slot < 0 || slot >= 3) return false;
    const int old = choices[slot];
    if (heroic(old) || !canTake(old) || static_cast<int>(banned.size()) >= maxBanned) return false;
    std::vector<int> pool;
    int left = 0;
    for (int c = old / 3 * 3; c < old / 3 * 3 + 3; ++c)
        left += c != old && canTake(c);
    if (!left) return false; // The last card of its kind stays.
    for (int c = 0; c < catalogSize; ++c)
        if (canTake(c) && !shown(c) && (catalog[c].category == catalog[old].category || (!rolled && slot == 2)))
            pool.push_back(c);
    if (pool.empty()) // Both other cards of this kind are taken, so a hero skill steps in.
        for (int c = 0; c < catalogSize; ++c)
            if (canTake(c) && !shown(c) && heroic(c)) pool.push_back(c);
    banned.push_back(old);
    if (locked == old) locked = -1;
    stars[slot] = rollStar(); // The banished card may have been a held one.
    choices[slot] = pool[std::uniform_int_distribution<std::size_t>(0, pool.size() - 1)(rng_)];
    return true;
}

void Run::beginRoom() {
    journal.damage.resize(catalog.size() + 1);
    if (phase == Phase::Lost) {
        journal = entry;
        cards = entryDeck_.cards;
        banned = entryDeck_.banned;
        locked = entryDeck_.locked;
        lockedStar = entryDeck_.lockedStar;
        kills = entryDeck_.kills;
    } else
        entryDeck_ = deck();
    // Raising to the purse, not adding it, keeps a reloaded first room from paying twice.
    if (progress.stage == 1 && room == 1 && progress.bestRoom == 0)
        journal.shards = std::max(journal.shards, int(bonus(Purse)));
    entry = journal;
    cleared_ = false;
    phase = Phase::Playing;
    dice = {};
    canReroll = false;
    elapsed = 0;
    ticks_ = 0;
    volley_ = -6;
    nextId_ = 1;
    rushes_ = combo_ = 0;
    cast_ = -1;
    pull_ = strafeClock_ = gale_ = rite_ = healed_ = dark = 0;
    fresh_ = true;
    frosted_ = false;
    script_.clear();
    pools.clear();
    waves.clear();
    shotClock_ = spawnClock_ = 0;
    spellClock_ = spellPeriod_;
    skillClock_ = spellPeriod_ * .5f;
    bossClock_ = 2;
    direction_ = {1, 0};
    enemies.clear();
    shots.clear();
    warnings.clear();
    beams.clear();
    swings.clear();
    havens.clear();
    effects.clear();
    cues.clear();
    weaponCooldown = 0;
    weaponFx.clear();
    allies.clear();
    turrets.clear();
    mines.clear();
    player = {};
    terrainBurn = terrainDamageClock_ = treeRecoveryClock_ = 0;
    terrainVelocity_ = {};
    player.radius = base_.radius;
    aftershock_ = decoy_ = heart_ = mend_ = 0;
    chip_ = .5f;
    buildClock_ = .5f;
    beat_ = 0;
    grazed_.clear();
    wells.clear();
    bolts.clear();
    evolveTime = shapeTime = eclipseTime = guardClock_ = lastDash_ = 0;
    eclipseClock_ = 4;
    cuts_ = 0;
    revived_ = fallen_ = false;
    stones_.clear();
    escortTick_ = 0;
    paired_ = false;
    beginLaws();
    refresh();
    for (std::size_t i = 0; i < allies.size(); ++i) { // Already in place when the room opens.
        const Vec at = station(int(i));
        allies[i].x = at.x;
        allies[i].y = at.y;
    }
    beginOmens();
    beginExploration();
    beginArena();
    hold_ = 0;
    close_ = false;
    if (bossRoom()) spawn(Kind::Boss);
}

void Run::refresh() {
    const auto &h = heroes_[hero];
    const float before = player.maxHp, guarded = player.maxShield, relic = 1 + bonus(Refining);
    // The hero itself already grants one bronze copy of its own card.
    auto own = [&](int c) { return might(c) + (c == heroCard(hero) ? catalog[c].amount : 0); };
    // Only the form of the hero raises his health, and nothing raises the shield. The rest softens blows.
    player.maxHp = base_.hp * h.hp + levelBonus(0);
    player.maxShield = shields_[hero];
    immune_ = immunity_ * (1 + bonus(Vitality));
    player.shield += std::max(0.f, player.maxShield - guarded);
    player.speed = base_.speed * h.speed *
                   (1 + bonus(Agility) + (count(5) ? .1f : 0) + .2f * relic * count(12));
    player.damage =
        base_.damage * h.damage * (1 + bonus(Power) + own(2) + .55f * relic * count(9)) *
        (1 + levelBonus(1)) * (hunted() ? firstDamage_[hero] : 1);
    player.firePeriod = base_.period * h.period / (1 + own(0) + .55f * relic * count(11)) / (1 + bonus(Tempo));
    dashPeriod = dashBase_ * (1 - .45f * relic * count(12)) * (1 - bonus(Gale)) / (1 + levelBonus(2));
    dashPeriod = std::max(dashPeriod, shortestDash());
    knack_ = hero < 3 ? 0 : own(heroCard(hero));
    regen_ = (might(8) + 3 * relic * count(13)) / 60; // The cards count per minute.
    treeRecovery_ = bonus(Mending);
    armor_ = (1 - std::min(.5f, own(1))) * (evolved(1) ? .8f : 1.f) * (active(3) ? .75f : 1.f) * (1 - bonus(Plating));

    applyHeroTree();
    player.hp += std::max(0.f, player.maxHp - before);
    if (progress.curses & 1) armor_ *= 1.20f;
    if (progress.curses & 2) player.speed *= .88f;
    dashPeriod *= dashCurse();

    // The best soldiers march first and types take turns. The rest wait to be merged.
    // Those already in the field keep their place, so a new card does not call everyone back.
    auto veterans = std::move(allies);
    allies.clear();
    std::array<Stock, 3> held{stock(3), stock(4), stock(5)};
    for (int star = 4; star > 0; --star)
        for (bool more = true; more;) {
            more = false;
            for (int i = 0; i < 3; ++i)
                if (held[i][star - 1] > 0 && static_cast<int>(allies.size()) < maxSoldiers) {
                    --held[i][star - 1];
                    Ally ally{player.x, player.y, 3 + i, 0, star};
                    const auto old = std::find_if(veterans.begin(), veterans.end(), [&](auto &a) { return a.card == ally.card; });
                    if (old != veterans.end()) {
                        ally = *old;
                        ally.star = star;
                        veterans.erase(old);
                    }
                    allies.push_back(ally);
                    more = true;
                }
        }
    if (active(8))
        regen_ += .5f / 60 * std::count_if(allies.begin(), allies.end(), [](auto &a) { return a.card == 5; });
}

float Run::random(float min, float max) { return std::uniform_real_distribution<float>(min, max)(rng_); }

void Run::deal(bool artifacts, bool fresh) {
    // The n-th offer of a day is the same for everybody, whatever happened on the field.
    if (mode == Mode::Daily) rng_.seed(unsigned(plan.date) * 1000u + unsigned(2 * (drafts_ += fresh) + !fresh));
    if (artifacts) {
        std::vector<int> pool;
        for (int c = 9; c < 15; ++c)
            if (!count(c)) pool.push_back(c);
        std::shuffle(pool.begin(), pool.end(), rng_);
        if (pool.size() < 3) {
            auto old = progress.artifacts;
            std::shuffle(old.begin(), old.end(), rng_);
            pool.insert(pool.end(), old.begin(), old.end());
        }
        std::copy_n(pool.begin(), 3, choices.begin());
        return;
    }
    // A level-up rolls for a troop, a spell and a hero skill. A cleared room gives silver
    // without any roll, and only spells and skills.
    for (int &d : dice)
        d = rolled ? std::uniform_int_distribution<int>(1, 6)(rng_) : 0;
    if (locked >= 0 && !canTake(locked)) locked = -1;
    // Every card has the star of the roll. A held card keeps its own.
    const auto old = choices;
    choices.fill(-1);
    constexpr std::array order{Category::Troop, Category::Spell, Category::Hero};
    for (int slot = 0; slot < 3; ++slot) {
        const bool any = !rolled && slot == 2; // The last card of a cleared room is of either kind.
        const Category kind = order[rolled ? slot : 1 + slot % 2];
        auto fits = [&](int c) {
            return canTake(c) && !shown(c) && (any ? catalog[c].category != Category::Troop : catalog[c].category == kind);
        };
        stars[slot] = rollStar();
        if (locked >= 0 && fits(locked)) {
            choices[slot] = locked;
            stars[slot] = lockedStar;
            continue;
        }
        std::vector<int> pool, other;
        for (int c = 0; c < catalogSize; ++c)
            if (fits(c)) {
                pool.push_back(c);
                // A reroll shows other cards while there are any.
                if (fresh || std::find(old.begin(), old.end(), c) == old.end()) other.push_back(c);
            }
        if (!other.empty()) pool = other;
        choices[slot] = pool[std::uniform_int_distribution<std::size_t>(0, pool.size() - 1)(rng_)];
    }
}

// Waiting level-ups come first. After them a cleared room pays out, or the fight goes on.
void Run::nextDraft() {
    canReroll = true;
    rolled = journal.rolls > 0;
    if (rolled)
        --journal.rolls;
    else if (!cleared_) {
        phase = Phase::Playing;
        player.invulnerable = std::max(player.invulnerable, 1.f);
        return;
    }
    phase = Phase::Cards;
    deal(false);
}

bool Run::shown(int card) const { return std::find(choices.begin(), choices.end(), card) != choices.end(); }

Pick Run::pactReward() const {
    const int stage = progress.stage;
    if (phase != Phase::Chest || room != 2 || progress.bestRoom != 2 || stage > int(curseInfo.size()) ||
        (progress.curses & (1 << (stage - 1)))) return {-1};
    // Stable across reloads, independent of the dice. Do not consume the ordinary chest reward.
    if (stage == 2)
        for (int id : {11, 10, 9, 13, 12, 14})
            if (!count(id)) return {id};
    if (cards.size() + journal.rolls + 2 > maxPicks) return {-1};
    return {heroCard(hero, stage == 1 ? 1 : 2), stage == 3 ? 4 : 3};
}

bool Run::openChest(bool acceptPact) {
    if (phase != Phase::Chest) return false;
    if (acceptPact) {
        const Pick reward = pactReward();
        if (reward.card < 0) return false;
        if (catalog[reward.card].category == Category::Artifact)
            progress.artifacts.push_back(reward.card);
        else
            cards.push_back(reward);
        progress.curses |= 1 << (progress.stage - 1);
        // The next room rebuilds stats. Never apply the same penalty again on reload.
    }
    cleared_ = true;
    nextDraft();
    cue({Cue::OpenChest, player.x, player.y});
    return true;
}

bool Run::reroll() {
    if (phase != Phase::Cards || !canReroll) return false;
    canReroll = false;
    deal(false, false);
    return true;
}

bool Run::choose(int slot) {
    if (slot < 0 || slot >= 3) return false;
    const int c = choices[slot];
    if (phase == Phase::Cards) {
        if (c == locked) locked = -1;
        if (rolled) {
            addCard({c, stars[slot]});
            nextDraft();
            return true;
        }
        cards.emplace_back(c, stars[slot]);
        ++room;
        beginRoom();
    } else if (phase == Phase::Artifacts) {
        if (const int owner = shapeOf(c); owner >= 0) // Only a chest from an older save holds one.
            progress.stones[owner] = std::min(maxStones, progress.stones[owner] + 1);
        else if (count(c))
            earn(spareCoins);
        else
            progress.artifacts.push_back(c);
        if (progress.stage < stageCount) {
            ++progress.stage;
            progress.bestRoom = 0;
            const auto deck = cards;
            const auto out = banned; // The squad marches on to the next stage.
            const int held = locked;
            menu();
            cards = deck;
            banned = out;
            locked = held;
        } else {
            progress.eclipseOpen = std::max(progress.eclipseOpen, std::min(lawCount, progress.eclipse + 1));
            phase = Phase::Victory;
        }
    } else
        return false;
    return true;
}

const Enemy *Run::boss() const {
    for (const auto &e : enemies)
        if (e.kind == Kind::Boss) return &e;
    return nullptr;
}

Vec Run::cameraCenter() const {
    return {std::clamp(player.x, left + halfWidth, right - halfWidth),
            std::clamp(player.y, top + halfHeight, bottom - halfHeight)};
}

void Run::placeOutsideView(Enemy &e) {
    const Vec c = cameraCenter();
    const float x = halfWidth + spawnMargin_, y = halfHeight + spawnMargin_;
    // When the view reaches a boundary, reflect that spawn to the opposite edge.
    int side = std::uniform_int_distribution<int>(0, 3)(rng_);
    if (player.moving && random(0, 1) < .55f) // More often in the way of a hero who runs than behind him.
        side = std::abs(direction_.x) > std::abs(direction_.y) ? int(direction_.x > 0) : 2 + int(direction_.y > 0);
    const float sign = side % 2 == 0 ? -1.f : 1.f;
    if (side < 2) {
        e.x = c.x + x * sign;
        if (e.x < left + e.radius || e.x > right - e.radius) e.x = c.x - x * sign;
        e.y = random(c.y - halfHeight + e.radius, c.y + halfHeight - e.radius);
    } else {
        e.y = c.y + y * sign;
        if (e.y < top + e.radius || e.y > bottom - e.radius) e.y = c.y - y * sign;
        e.x = random(c.x - halfWidth + e.radius, c.x + halfWidth - e.radius);
    }
}

void Run::spawn(Kind kind) {
    if (static_cast<int>(enemies.size()) >= maxEnemies_) return;
    Enemy e;
    e.kind = kind;
    e.id = nextId_++;
    if (kind == Kind::Boss) {
        e.chief = finalRoom() ? -1 : 3 * stageCount + progress.stage - 1;
        const Boss &b = bossOf(e);
        e.radius = b.radius;
        e.hp = e.maxHp = b.hp * (finalRoom() ? climb().main : climb().sub);
        e.speed = b.speed;
        e.x = player.x;
        e.y = player.y - 230;
        empower(e);
        voice_ = manner(e);
        cue({Cue::Roar, e.x, e.y});
        voice_ = Style::None;
    } else {
        e.breed = pickBreed(kind);
        if (const int helper = nextEscort(); helper >= 0) {
            e.breed = helper;
            e.kind = kind = breeds[helper].kind;
        }
        const auto &s = stats_[static_cast<int>(kind)];
        const float extra = threat_ * float(depth());
        const Breed &b = breeds[e.breed];
        e.radius = s.radius * b.radius;
        e.cooldown = s.period * random(.45f, 1.f);
        e.hp = e.maxHp = s.hp * b.hp * (1 + extra + stageHealth_ * float(progress.stage - 1)) * std::pow(stageGrowth_, float(progress.stage - 1)) * climb().foe;
        e.speed = s.speed * b.speed * (1 + extra * .32f);
        placeOutsideView(e);
        empower(e);
        if (b.trait == Trait::Herald) e.cooldown = 1; // Its first call comes soon.
        if (b.trait == Trait::Guard) {
            e.bulwark = e.maxBulwark = e.maxHp * escorts_.shield;
            e.facing = std::atan2(player.y - e.y, player.x - e.x);
        }
    }
    enemies.push_back(e);
}

void Run::move(float dx, float dy, bool dash) {
    auto &p = player;
    const auto ground = hazardAt(p.x, p.y);
    p.dashCooldown = std::max(0.f, p.dashCooldown - dt * (ground == Hazard::Graves ? .5f : 1.f));
    p.invulnerable = std::max(0.f, p.invulnerable - dt);
    const bool dashing = p.dash > 0;
    p.dash = std::max(0.f, p.dash - dt);
    const Vec movement = unit(dx, dy);
    p.moving = dx != 0 || dy != 0;
    p.swing = std::max(0.f, p.swing - dt);
    if (p.dash == 0 && (dx != 0 || dy != 0)) direction_ = movement;
    if (dash && p.dashCooldown == 0) {
        p.dash = dashTime_;
        p.dashCooldown = dashPeriod;
        p.invulnerable = std::max(p.invulnerable, dashTime_);
        cue({Cue::Dash, p.x, p.y});
        if (active(2)) heal(.1f);
        dashSkill();
    }
    const auto dir = p.dash > 0 ? direction_ : movement;
    Vec step = terrainMotion(dir, ground, p.dash > 0);
    if (p.snare > 0 && p.dash <= 0) step = {step.x * .6f, step.y * .6f}; // Poison and ice of a boss.
    const Vec at = inside({p.x + step.x + p.pushX * dt, p.y + step.y + p.pushY * dt}, p.radius);
    p.x = at.x;
    p.y = at.y;
    p.pushX *= .86f;
    p.pushY *= .86f;
    p.calm += dt;
    if (p.calm >= shieldDelay_ && p.shield < p.maxShield) {
        p.shield = std::min(p.maxShield, p.shield + 1);
        p.calm = shieldDelay_ - shieldPeriod_;
    }
    const float recoveryPace = ground == Hazard::Ash ? .35f : 1.f;
    heal(regen_ * dt * recoveryPace);
    tickTreeRecovery(recoveryPace);
    tickTerrain();
    decoy_ = std::max(0.f, decoy_ - dt);
    heart_ = std::max(0.f, heart_ - dt);
    // The count bleeds by himself, but never below a third of his health.
    if (hero == 5 && !active(13) && p.hp - 1 >= p.maxHp * .33f) heal(-p.maxHp * traits_.drain * dt);
    if (p.dash > 0 && hero == 3) dashCut();
    if (dashing && p.dash == 0) dashEnd();
}

void Run::heal(float amount) {
    if (amount > 0 && law(Law::Wounds)) amount *= .5f;
    mend_ += amount;
    const float whole = mend_ > 0 ? std::floor(mend_ + 1e-4f) : std::ceil(mend_ - 1e-4f);
    mend_ -= whole;
    player.hp = std::min(player.maxHp, player.hp + whole);
    if (player.hp >= player.maxHp) mend_ = std::min(mend_, 0.f); // Nothing is saved up at full health.
}

void Run::hurt(float points, Vec push) {
    if (player.invulnerable > 0 || player.dash > 0) return;
    if (active(9) && decoy_ == 0) { // A guard steps in front of the assassin.
        decoy_ = 12;
        player.invulnerable = immune_;
        effects.push_back({player.x, player.y, 60, .4f, .4f, false});
        return;
    }
    if (count(10) && heart_ == 0) { // The stone heart takes one blow whole.
        heart_ = 25 / (1 + bonus(Refining));
        player.invulnerable = immune_;
        effects.push_back({player.x, player.y, 60, .4f, .4f, false});
        return;
    }
    // Percentages act over several blows: with 20% armor every fifth point is stopped.
    const float exposure = hazardAt(player.x, player.y) == Hazard::Rift ? 1.15f : 1.f;
    chip_ += points * menace_ * armor_ * exposure * (pressed() && !bossRoom() ? pressure_[hero] : 1);
    const float loss = std::floor(chip_ + 1e-4f);
    chip_ -= loss;
    player.pushX = push.x * push_;
    player.pushY = push.y * push_;
    player.invulnerable = loseHealth(loss) ? 2.f : immune_;
}

// Pools of a boss: no dash and no recent blow prevents it, and it grants no respite.
void Run::drain(float points) {
    if (player.hp <= 0) return;
    chip_ += points * menace_ * armor_;
    const float loss = std::floor(chip_ + 1e-4f);
    chip_ -= loss;
    if (loss > 0 && loseHealth(loss)) player.invulnerable = 2;
}

bool Run::loseHealth(float points) {
    const float stopped = std::min(player.shield, points);
    if (points > 0) cue({stopped < points ? Cue::Wounded : Cue::Block, player.x, player.y});
    player.calm = 0;
    player.shield -= stopped;
    player.hp = std::max(0.f, player.hp - (points - stopped));
    if (player.hp > 0 || fallen_) return false;
    if (revived_ || !evolved(8)) {
        fallen_ = true; // Final, whatever still heals during this tick.
        return false;
    }
    revived_ = true;
    player.hp = std::ceil(player.maxHp * .5f);
    player.shield = player.maxShield;
    cue({Cue::Heal, player.x, player.y});
    effects.push_back({player.x, player.y, 160, .5f, .5f, false});
    return true;
}

void Run::cue(const Cue &c) {
    if (cues.size() >= maxCues) return;
    cues.push_back(c);
    cues.back().style = voice_;
}

void Run::ignite(Enemy &e, int card) {
    scorch(e, player.damage * .4f, 3, card);
}

// The stronger of two fires wins. A weaker one neither cools a blaze nor keeps it alive.
void Run::scorch(Enemy &e, float power, float seconds, int card) {
    if (power < e.burnPower) return;
    e.burn = std::max(e.burn, seconds);
    e.burnPower = power;
    e.burnCard = card;
}

// Stunned enemies stand still and cannot hurt by touch. A pause between two stuns keeps the
// field from freezing for good, and bosses shake it off quickly.
void Run::stun(Enemy &e, float scale) {
    if (e.hp <= 0 || e.steady > 0 || e.hop > 0 || e.veil > 0) return;
    const bool big = e.kind == Kind::Boss;
    e.daze = std::min(2.f, traits_.stun * scale * (1 + knack_)) * (big ? traits_.bossStun : 1);
    e.steady = e.daze + (big ? traits_.bossRest : traits_.rest);
    e.charge = e.slash = 0;
}

void Run::wound(Enemy &e, float power, int card) {
    // Heroes who fight from afar thin out a pack faster. Bosses take the plain blow.
    if (e.kind != Kind::Boss && card >= 0 && card == heroCard(hero)) power *= foeFactor();
    strike(e, power, card);
    const float lift = kindred(card) ? elements_.kindred : 1;
    switch (element(card)) {
    case Element::None: break;
    case Element::Fire: scorch(e, power * elements_.burn * lift, elements_.burnTime, card); break;
    case Element::Ice:
        e.chill = elements_.slowTime;
        e.slow = std::max(e.slow, elements_.slow * lift * (e.kind == Kind::Boss ? elements_.bossSlow : 1));
        break;
    case Element::Storm: {
        // One jump per hit, and the jump itself never jumps again.
        Enemy *next = nullptr;
        float best = elements_.arcRange * elements_.arcRange;
        for (auto &other : enemies) {
            const float d = squared(other.x - e.x, other.y - e.y);
            if (other.hp > 0 && other.id != e.id && d <= best) {
                best = d;
                next = &other;
            }
        }
        if (!next) break;
        cue({Cue::Arc, e.x, e.y, next->x - e.x, next->y - e.y, next->radius, card});
        strike(*next, power * elements_.arc * lift, card);
        break;
    }
    }
}

// Many rays leave one point, so a boss at close range would take the whole ring at once.
float Run::share(Enemy &e, int card, int volley) {
    if (!volley) return 1;
    const std::size_t kind = std::size_t(std::max(0, kindOf(card)));
    if (e.volley[kind] != volley) {
        e.volley[kind] = volley;
        e.struck[kind] = 0;
    }
    const int before = e.struck[kind]++;
    return before == 0 ? 1.f : before == 1 ? .5f : 0.f;
}

int Run::explode(float x, float y, float radius, float power, bool hostile, int card,
                 bool burning, int volley) {
    int hit = 0;
    effects.push_back({x, y, radius, .32f, .32f, hostile, voice_});
    cue({Cue::Blast, x, y, 1, 0, radius, card, hostile, burning});
    if (hostile) {
        if (touches(x - player.x, y - player.y, radius + player.radius)) hurt(power);
    } else {
        for (auto &e : enemies)
            if (e.hp > 0 && touches(x - e.x, y - e.y, radius + e.radius)) {
                ++hit;
                if (e.bulwark > 0 && parry(e, {x, y}, power * share(e, card, volley), card)) continue;
                wound(e, power * share(e, card, volley), card);
                if (burning) ignite(e, card);
                if (ownerOf(card) == 4 || (hero == 4 && ((card == 6 && active(11)) || (card == 4 && active(12)))))
                    stun(e);
            }
    }
    return hit;
}

void Run::updateEnemies() {
    const Vec camera = cameraCenter();
    busy_ = int(std::count_if(enemies.begin(), enemies.end(), [](auto &e) {
        return e.kind != Kind::Boss && (e.cast > 0 || e.charge > 0 || e.hop > 0 || e.veil > 0 || e.slash > 0);
    }));
    for (Enemy &e : enemies) {
        voice_ = Style::None;
        if (e.hp <= 0) continue;
        voice_ = manner(e);
        const float power = menace(e);
        const Trait trait = e.breed < 0 || e.affix != Affix::None ? Trait::None : breeds[e.breed].trait;
        e.flash = std::max(0.f, e.flash - dt);
        e.steady = std::max(0.f, e.steady - dt);
        e.fervor = std::max(0.f, e.fervor - dt);
        if (e.burn > 0) {
            const float flash = e.flash; // Burning has its own flames instead of a hit flash.
            strike(e, e.burnPower * dt, e.burnCard);
            e.flash = flash;
            if ((e.burn -= dt) <= 0) e.burnPower = 0;
            if (e.hp <= 0) continue; // Burnt to death. It leaves the field at the end of the tick.
        }
        if (e.chill > 0 && (e.chill -= dt) <= 0) e.slow = 0;
        if (e.daze > 0) {
            e.daze -= dt;
            continue;
        }
        e.age += dt;
        if (e.ward) continue;
        if (e.role) {
            driveHelper(e);
            continue;
        }
        if (e.kind == Kind::Boss) runScript(e);
        if (e.hop > 0) { // In the air.
            e.hop = std::max(0.f, e.hop - dt);
            const float k = 1 - e.hop / e.hopSpan;
            e.x = e.from.x + (e.goal.x - e.from.x) * k;
            e.y = e.from.y + (e.goal.y - e.from.y) * k;
            if (std::abs(e.goal.x - e.from.x) > 4) e.faceLeft = e.goal.x < e.from.x;
            continue;
        }
        if (e.veil > 0) {
            if ((e.veil -= dt) <= 0) {
                e.x = e.goal.x;
                e.y = e.goal.y;
                e.faceLeft = player.x < e.x;
                if (e.kind != Kind::Boss) {
                    e.heading = unit(player.x - e.x, player.y - e.y);
                    e.slash = Enemy::slashTime;
                }
            }
            continue;
        }
        if (e.kind != Kind::Boss) {
            e.trail = std::max(0.f, e.trail - dt);
            if (e.slash > 0) {
                if ((e.slash -= dt) <= 0) lash(e, power);
                continue;
            }
            if (e.tired > 0) { // After its own blow, or after a great shield broke.
                e.tired -= dt;
                continue;
            }
        }
        e.cooldown -= raging(e) ? dt * escorts_.speed : dt;
        if (e.orbit >= 0) { // Circles its boss and shoots.
            const Enemy *lord = boss();
            if (!lord) continue;
            e.orbit += .9f * dt;
            const float far = std::min(190.f, 160 * e.age), aim = std::atan2(player.y - e.y, player.x - e.x);
            e.x = lord->x + far * std::cos(e.orbit);
            e.y = lord->y + far * std::sin(e.orbit);
            e.faceLeft = player.x < e.x;
            if (e.cooldown <= 0) {
                e.cooldown = 1.9f;
                cast({e.x, e.y}, aim, hostileSpeed_ * 1.2f, std::max(1.f, std::floor(bossOf(*lord).damage / 2)), 8);
            }
            continue;
        }
        // A marked rush keeps its length, or the lane would lie.
        const float stride = dt * (1 - e.slow) * (raging(e) && e.cast <= 0 && e.charge <= 0 ? escorts_.speed : 1);
        if (!e.sentinel && e.kind != Kind::Boss && !touches(camera.x - e.x, camera.y - e.y, recycleRange_))
            placeOutsideView(e);
        const float dx = player.x - e.x, dy = player.y - e.y;
        Vec d = unit(dx, dy);
        float forward = e.speed;
        float strafe = 0, look = dx; // Horizontal direction the body faces.
        if (e.kind == Kind::Boss) {
            forward = driveBoss(e, d, look);
            if (e.cast <= 0 && e.charge <= 0) strafe = std::sin(e.age * 1.7f) * 42;
        } else if (e.affix != Affix::None) {
            forward = driveElite(e, d);
            if (e.charge > 0) {
                d = e.heading;
                look = d.x * 100;
            }
        } else if (trait >= Trait::Herald) {
            driveEscort(e, power, d, forward, strafe, look);
        } else if (trait == Trait::Charge && driveCharge(e, d, forward, look)) {
            // Winding up or rushing.
        } else if (e.breed >= 0 && !e.sentinel) {
            if (e.cast > 0 || e.charge > 0)
                driveCharge(e, d, forward, look);
            else
                driveFoe(e, std::hypot(dx, dy), power, forward, strafe, look);
        }
        if (std::abs(look) > 4) e.faceLeft = look < 0; // Keeps its side while straight above or below.
        e.x = std::clamp(e.x + (forward * d.x - strafe * d.y) * stride, left + e.radius, right - e.radius);
        e.y = std::clamp(e.y + (forward * d.y + strafe * d.x) * stride, top + e.radius, bottom - e.radius);
        if (e.kind == Kind::Boss) {
            const Vec at = inside({e.x, e.y}, e.radius);
            e.x = at.x;
            e.y = at.y;
        }
        if (e.tired <= 0 && e.age > .4f && touches(player.x - e.x, player.y - e.y, player.radius + e.radius)) hurt(power);
    }
    voice_ = Style::None;
}

bool Run::fire(float x, float y, Shot shot, bool main) {
    const Vec camera = cameraCenter();
    const Enemy *target = nullptr;
    float best = 1e9f;
    for (const auto &e : enemies)
        if (e.hp > 0) {
            if (e.kind != Kind::Boss &&
                (std::abs(e.x - camera.x) > halfWidth || std::abs(e.y - camera.y) > halfHeight))
                continue;
            const float d = squared(x - e.x, y - e.y);
            if (d < best) {
                best = d;
                target = &e;
            }
        }
    if (!target) return false;
    const Vec dir = unit(target->x - x, target->y - y);
    auto launch = [&](float px, float py, float turn) {
        const float c = std::cos(turn), s = std::sin(turn);
        shot.x = px;
        shot.y = py;
        shot.vx = (dir.x * c - dir.y * s) * shotSpeed_;
        shot.vy = (dir.x * s + dir.y * c) * shotSpeed_;
        shot.life = shotLife_;
        shots.push_back(shot);
    };
    launch(x, y, 0);
    cue({Cue::Shot, x, y, dir.x, dir.y, shot.radius, shot.card, false, shot.burning, shot.minor});
    if (!main) return true;
    if (player.swing == 0) player.swing = .24f;
    player.aimX = dir.x;
    player.aimY = dir.y;
    if (hero == 0 && evolved(0)) {
        launch(x, y, .15f);
        launch(x, y, -.15f);
    }
    if (count(14)) {
        shot.card = 14;
        shot.damage *= 1 + bonus(Refining);
        launch(x - dir.y * 10, y + dir.x * 10, 0);
    }
    return true;
}

void Run::placeSquad(float x, float y) {
    post = {x - player.x, y - player.y};
    const float far = std::hypot(post.x, post.y);
    if (far < 45)
        post = {};
    else if (far > 260)
        post = {post.x * 260 / far, post.y * 260 / far};
}

// Up to six soldiers share one ring. A larger squad splits into two. The ring does not turn.
Vec Run::station(int i) const {
    const int total = static_cast<int>(allies.size()), inner = total > 6 ? 4 : total;
    const bool outer = i >= inner;
    const float a = outer ? circle * (i - inner + .5f) / (total - inner) : circle * (i + .5f) / inner;
    const float reach = outer ? 112 : 62;
    return {std::clamp(player.x + post.x + reach * std::cos(a), left + 10, right - 10),
            std::clamp(player.y + post.y + reach * std::sin(a), top + 10, bottom - 10)};
}

bool Run::march(Ally &ally, Vec to, float near) {
    const float gap = std::hypot(to.x - ally.x, to.y - ally.y);
    if (gap <= near) return true;
    // Always faster than the hero, and more so when left far behind.
    const float step = std::min(gap - near * .5f, dt * player.speed * (1.45f + gap / 400));
    const Vec dir = unit(to.x - ally.x, to.y - ally.y);
    ally.x = std::clamp(ally.x + dir.x * step, left + 10, right - 10);
    ally.y = std::clamp(ally.y + dir.y * step, top + 10, bottom - 10);
    if (std::abs(dir.x) > .2f) ally.faceLeft = dir.x < 0;
    return gap - step <= near; // Even while the goal itself moves on.
}

// Guards carry swords, so they leave their place for whatever comes near it.
void Run::guard(Ally &ally, Vec home) {
    constexpr float watch = 190;
    const Enemy *target = nullptr;
    float best = 1e9f;
    for (const auto &e : enemies) {
        if (e.hp <= 0 || !touches(e.x - home.x, e.y - home.y, watch + e.radius)) continue;
        // Nearest first, but rather one that nobody else runs at.
        float d = std::hypot(e.x - ally.x, e.y - ally.y) - (e.id == ally.prey ? 30.f : 0.f);
        for (const auto &other : allies)
            if (&other != &ally && other.prey == e.id) d += 90;
        if (d < best) {
            best = d;
            target = &e;
        }
    }
    ally.prey = target ? target->id : -1;
    if (target)
        ally.moving = !march(ally, {target->x, target->y}, target->radius + 34);
    else if (ally.moving || !touches(home.x - ally.x, home.y - ally.y, 30))
        ally.moving = !march(ally, home, 4);
}

void Run::updateSquad() {
    for (int i = 0; i < static_cast<int>(allies.size()); ++i) {
        auto &ally = allies[i];
        const Vec home = station(i);
        ally.guard = std::max(0.f, ally.guard - dt);
        ally.cooldown = std::max(0.f, ally.cooldown - dt);
        if (ally.card == 5)
            guard(ally, home);
        else {
            // Shooters hold their ground until the hero is well away, then run to their place.
            // The slack differs, so they do not all stop firing at once.
            const float slack = 80.f + 14.f * float(i % 5);
            if (ally.moving || !touches(home.x - ally.x, home.y - ally.y, slack)) ally.moving = !march(ally, home, 6);
            if (ally.moving) continue; // They fire only while standing.
        }
        if (ally.cooldown > 0) continue;
        const bool evo = ally.evolved();
        const Card &card = catalog[ally.card];
        const float unit = player.damage * (1 + bonus(Drill)) * card.amount * std::pow(worth[ally.star - 1], card.growth);
        const float haste = 1.08f - .08f * ally.star;
        float power, period;
        Shot shot;
        shot.radius = shotRadius_;
        shot.card = ally.card;
        if (ally.card == 3) {
            power = .46f;
            period = .44f;
            shot.pierce = ally.star / 2 + int(active(1));
        } else if (ally.card == 4) {
            power = 1.2f;
            period = 1.13f;
            shot.blast = std::array{36.f, 48.f, 72.f, 95.f}[ally.star - 1] * (active(5) ? 1.5f : 1.f);
        } else {
            if (const int cuts = slash(ally.x, ally.y, evo ? 78.f : 62.f, .8f * unit, 5, evo)) {
                ally.cooldown = .65f * haste;
                if (active(14)) heal(.01f * float(std::min(cuts, 3)));
            }
            continue;
        }
        shot.damage = power * unit;
        if (fire(ally.x, ally.y, shot, false)) {
            ally.cooldown = period * haste;
            if (std::abs(shots.back().vx) > 60) ally.faceLeft = shots.back().vx < 0;
        }
    }
}

void Run::castSpells() {
    const float quake = evolved(6) ? 330.f : 230.f;
    const float force = player.damage * might(6);
    if (aftershock_ > 0 && (aftershock_ -= dt) <= 0)
        explode(player.x, player.y, quake, force * .5f, false, 6, active(4));
    if ((spellClock_ -= dt) > 0) return;
    spellClock_ = spellPeriod_ / (1 + levelBonus(2));
    if (count(6)) {
        explode(player.x, player.y, quake, force, false, 6, active(4));
        if (active(7)) aftershock_ = .5f;
    }
    if (count(7)) {
        ++volleys_;
        const int rays = (evolved(7) ? 24 : 16) + (active(6) ? 8 : 0);
        for (int i = 0; i < rays; ++i) {
            const float a = circle * i / rays;
            Shot star{player.x, player.y, std::cos(a) * shotSpeed_, std::sin(a) * shotSpeed_,
                      shotRadius_, player.damage * might(7), shotLife_};
            star.card = 7;
            star.volley = volleys_;
            star.pierce = evolved(7) ? 2 : 0;
            star.burning = active(0);
            shots.push_back(star);
        }
    }
}

// Arrows spread evenly over an arc around the aim.
void Run::volley(int n, float arc, float power, int card) {
    const float aim = std::atan2(player.aimY, player.aimX);
    ++volleys_;
    for (int i = 0; i < n; ++i) {
        const float a = aim + arc * ((i + .5f) / n - .5f);
        Shot arrow{player.x, player.y, std::cos(a) * shotSpeed_, std::sin(a) * shotSpeed_,
                   shotRadius_, player.damage * power, shotLife_};
        arrow.card = card;
        arrow.volley = volleys_;
        arrow.pierce = int(active(1));
        arrow.burning = active(0);
        shots.push_back(arrow);
    }
}

// The timed skill of each hero, half a beat away from the spells.
void Run::heroSkill() {
    if ((skillClock_ -= dt) > 0) return;
    skillClock_ = spellPeriod_ / (1 + levelBonus(2));
    const int card = heroCard(hero, 1);
    if (!count(card)) return;
    const bool evo = evolved(card);
    const float power = might(card);
    auto &p = player;
    switch (hero) {
    case 0: volley(evo ? 15 : 9, 1.3f, power, card); break;
    case 2: {
        // Meteors fall on the nearest enemies in view.
        const Vec camera = cameraCenter();
        std::vector<std::pair<float, Vec>> near;
        for (const auto &e : enemies)
            if (e.hp > 0 && std::abs(e.x - camera.x) < halfWidth && std::abs(e.y - camera.y) < halfHeight)
                near.push_back({squared(e.x - p.x, e.y - p.y), {e.x, e.y}});
        std::sort(near.begin(), near.end(), [](auto &a, auto &b) { return a.first < b.first; });
        const std::size_t n = std::min<std::size_t>(evo ? 3 : 1, near.size());
        ++volleys_;
        for (std::size_t i = 0; i < n; ++i)
            explode(near[i].second.x, near[i].second.y, 110, p.damage * power, false, card, true, volleys_);
        break;
    }
    case 3:
        explode(p.x, p.y, evo ? 200.f : 150.f, p.damage * power, false, card);
        // Never more than half of the time, however fast the skill returns.
        p.invulnerable = std::max(p.invulnerable, std::min(evo ? 1.f : .6f, skillClock_ * .5f));
        break;
    case 5: {
        const float price = .04f * p.maxHp;
        if (p.hp > .25f * p.maxHp + 1) heal(-price);
        const int hit = explode(p.x, p.y, evo ? 250.f : 190.f, p.damage * power, false, card);
        heal((evo ? .1f : .05f) * float(std::min(hit, 10)));
        break;
    }
    case 6: {
        // Every turret launches. Without any, the engineer fires it himself.
        std::vector<Vec> from;
        for (const auto &t : turrets)
            from.push_back({t.x, t.y - 10});
        if (from.empty()) from.push_back({p.x, p.y});
        for (const Vec at : from)
            for (int i = 0; i < (evo ? 2 : 1); ++i) {
                Shot rocket;
                rocket.radius = 8;
                rocket.damage = p.damage * power;
                rocket.card = card;
                rocket.blast = evo ? 100.f : 80.f;
                rocket.minor = true;
                fire(at.x, at.y + 14.f * float(i), rocket, false);
            }
        break;
    }
    default: explode(p.x, p.y, evo ? 250.f : 190.f, p.damage * power, false, card); break;
    }
}

// The dash skill of each hero. The warlord acts where the dash ends and the assassin all along it.
void Run::dashSkill() {
    grazed_.clear();
    refunded_ = false;
    const int card = heroCard(hero, 2);
    if (!count(card) || hero == 3 || hero == 4) return;
    const bool evo = evolved(card);
    const float power = might(card);
    if (hero == 0)
        volley(evo ? 20 : 12, circle, power, card);
    else if (hero == 6) {
        constexpr std::size_t most = 15;
        for (int i = 0; i < (evo ? 3 : 1); ++i) {
            const float a = circle * float(i) / 3, r = evo ? 34.f : 0.f;
            if (mines.size() >= most) mines.erase(mines.begin());
            mines.push_back({std::clamp(player.x + r * std::cos(a), left + 10, right - 10),
                             std::clamp(player.y + r * std::sin(a), top + 10, bottom - 10), 25,
                             player.damage * power, 0});
        }
    } else {
        const int hit = explode(player.x, player.y, evo ? 210.f : 150.f, player.damage * power, false, card, hero == 2);
        if (hero == 5) heal((evo ? .1f : .05f) * float(std::min(hit, 10)));
    }
}

// Cuts each body the assassin dashes through once.
void Run::dashCut() {
    const int card = heroCard(3, 2);
    if (!count(card)) return;
    const bool evo = evolved(card);
    const float power = player.damage * might(card);
    for (auto &e : enemies) {
        if (e.hp <= 0 || !touches(e.x - player.x, e.y - player.y, (evo ? 72.f : 48.f) + e.radius) || owns(grazed_, e.id))
            continue;
        grazed_.push_back(e.id);
        wound(e, power, card);
        cue({Cue::Hit, e.x, e.y, direction_.x, direction_.y, e.radius, heroCard(3)});
        if (evo && e.hp <= 0 && !refunded_) {
            refunded_ = true;
            player.dashCooldown = std::max(player.dashCooldown * .5f, player.dash + shortestDash() - dashTime_);
        }
    }
}

// The warlord lands: everybody near is dragged in, struck and stunned.
void Run::dashEnd() {
    const int card = heroCard(4, 2);
    if (hero != 4 || !count(card)) return;
    const float reach = evolved(card) ? 320.f : 240.f;
    for (auto &e : enemies) {
        if (e.hp <= 0 || e.kind == Kind::Boss || !touches(e.x - player.x, e.y - player.y, reach)) continue;
        const float gap = std::hypot(e.x - player.x, e.y - player.y), rest = player.radius + e.radius + 24;
        if (gap <= rest) continue;
        const float k = std::max(rest, gap * .4f) / gap;
        e.x = player.x + (e.x - player.x) * k;
        e.y = player.y + (e.y - player.y) * k;
    }
    explode(player.x, player.y, reach, player.damage * might(card), false, card);
}

void Run::tickGadgets() {
    std::erase_if(mines, [this](Mine &m) {
        m.age += dt;
        if ((m.life -= dt) <= 0) return true;
        if (m.age < .35f || std::none_of(enemies.begin(), enemies.end(), [&](auto &e) {
                return e.hp > 0 && touches(e.x - m.x, e.y - m.y, 26 + e.radius);
            }))
            return false;
        explode(m.x, m.y, 110, m.power, false, heroCard(6, 2));
        return true;
    });
    std::erase_if(turrets, [](Turret &t) { return (t.life -= dt) <= 0; });
    if (hero != 6) return;
    if ((buildClock_ -= dt) <= 0) {
        buildClock_ = traits_.build;
        while (turrets.size() >= (evolved(heroCard(6)) ? 3u : 2u) + std::size_t(form() / 2))
            turrets.erase(turrets.begin());
        turrets.push_back({player.x, player.y, traits_.turretLife, .3f, 0, player.aimX < 0});
    }
    for (auto &t : turrets) {
        t.kick = std::max(0.f, t.kick - dt);
        if ((t.cooldown -= dt) > 0) continue;
        Shot shot;
        shot.radius = shotRadius_;
        shot.damage = player.damage * traits_.turret * (1 + knack_);
        shot.card = heroCard(6);
        shot.minor = true;
        shot.pierce = int(active(1));
        if (active(16)) shot.blast = 46;
        if (!fire(t.x, t.y - 10, shot, false)) continue;
        t.faceLeft = shots.back().vx < 0;
        t.kick = .1f;
        t.cooldown = traits_.turretPeriod * (active(15) ? .7f : 1.f);
    }
}

bool Run::faced(const Enemy &e, float reach, float half) const {
    const float dx = e.x - player.x, dy = e.y - player.y, gap = std::hypot(dx, dy);
    if (e.hp <= 0 || gap > reach + e.radius) return false;
    if (gap <= e.radius) return true; // He stands inside of it.
    const float off = std::remainder(std::atan2(dy, dx) - std::atan2(player.aimY, player.aimX), circle);
    return std::abs(off) <= half + std::asin(e.radius / gap); // A touched edge is enough.
}

// A cut starts once somebody comes within reach. The hero turns to the nearest one first. Without an arc
// the blade makes a full turn, with one it cuts only to the front.
int Run::slash(float x, float y, float reach, float power, int card, bool gold, float arc) {
    const Enemy *target = nullptr;
    float best = 1e9f;
    const int owner = ownerOf(card);
    for (const auto &e : enemies) {
        const float d = squared(e.x - x, e.y - y);
        // A guard stops at the edge of a body, so for him the edge of a large one is close enough.
        if (e.hp > 0 && d < best && touches(e.x - x, e.y - y, reach + (owner < 0 ? e.radius : 0))) {
            best = d;
            target = &e;
        }
    }
    if (!target) return 0;
    const Vec dir = unit(target->x - x, target->y - y);
    if (owner >= 0) {
        if (player.swing == 0) player.swing = .24f;
        if (dir.x != 0 || dir.y != 0) {
            player.aimX = dir.x;
            player.aimY = dir.y;
        }
    }
    int hit = 0;
    Cue shown{Cue::Slash, x, y, dir.x, dir.y, reach, card, false, gold};
    shown.arc = arc;
    cue(shown);
    for (auto &e : enemies)
        if (e.hp > 0 && (arc > 0 ? faced(e, reach, arc) : touches(e.x - x, e.y - y, reach + e.radius))) {
            ++hit;
            if (e.bulwark > 0 && parry(e, {x, y}, power, card, true)) {
                if (owner == 4) stun(e); // The hammer shakes the arm behind the shield.
                continue;
            }
            wound(e, power, card);
            if (owner == 4) stun(e);
            if (owner == 3 && gold && active(10)) ignite(e, card);
            const Vec away = unit(e.x - x, e.y - y);
            cue({Cue::Hit, e.x, e.y, away.x, away.y, e.radius, card});
        }
    return hit;
}

// The blow of a hero who only fights up close. It is held while nobody is near.
void Run::cut() {
    const int card = heroCard(hero);
    const bool evo = evolved(card);
    // The twin shot relic makes the blow twice as hard.
    float power = player.damage * blade_[hero] * (count(14) ? 2 + bonus(Refining) : 1);
    bool gold = hero == 1 && evo;
    if (hero == 3 && beat_ + 1 >= (evo ? 3 : 4)) {
        gold = true;
        power *= traits_.crit + knack_;
    }
    if (hero == 5) power *= 1 + traits_.rage * (1 - player.hp / player.maxHp);
    const float reach = heroes_[hero].radius * (evo && hero != 3 ? 1.3f : 1.f) * formReach();
    const int hit = slash(player.x, player.y, reach, power, card, gold, sweep_[hero]);
    if (!hit) return;
    const bool dragon = hero == 1 && shifted();
    if (dragon) dragonCut(reach);
    shotClock_ = player.firePeriod;
    formStrike();
    beat_ = gold ? 0 : beat_ + 1;
    if (hero == 5) heal((traits_.steal + knack_) * .01f * float(std::min(hit, 5)));
}

void Run::shoot() {
    shotClock_ = std::max(0.f, shotClock_ - dt);
    if (shotClock_ == 0 && melee(hero)) {
        cut();
    } else if (shotClock_ == 0) {
        Shot shot;
        shot.radius = shotRadius_;
        shot.damage = player.damage * blade_[hero];
        shot.card = heroCard(hero);
        if (hero == 0) {
            shot.pierce = int(evolved(0)) + int(active(1)) + form() / 2;
            shot.burning = active(0) || shifted();
            if (shifted()) shot.damage *= .7f;
        } else if (hero == 2) {
            shot.blast = heroes_[2].radius * (evolved(2) ? 1.5f : 1.f) * (active(5) ? 1.5f : 1.f) * formReach();
            shot.burning = evolved(2);
        }
        if (fire(player.x, player.y, shot, true)) {
            shotClock_ = player.firePeriod;
            if (hero == 0 && shifted()) foxfire(shot);
            formStrike();
        }
    }
    updateSquad();
    castSpells();
    heroSkill();
    tickGadgets();
}

void Run::updateShots() {
    std::vector<Shot> broken;
    std::erase_if(shots, [&](Shot &shot) {
        if (shot.style == Style::None || shot.wait > 0 || shot.vx * shot.vx + shot.vy * shot.vy < 900) { // One that hangs has no flight yet.
            shot.x += shot.vx * dt;
            shot.y += shot.vy * dt;
        } else {
            const Vec go = flight(shot.style, shot.age += dt), d = unit(shot.vx, shot.vy);
            const float side = go.y * shot.sway * dt;
            shot.x += shot.vx * go.x * dt - d.y * side;
            shot.y += shot.vy * go.x * dt + d.x * side;
        }
        shot.life -= dt;
        if (shot.hostile) {
            if (shot.wait > 0) {
                shot.vx -= shot.vx * 3.2f * dt;
                shot.vy -= shot.vy * 3.2f * dt;
                if ((shot.wait -= dt) <= 0 && shot.dart > 0) {
                    const Vec to = unit(player.x - shot.x, player.y - shot.y);
                    shot.vx = to.x * shot.dart;
                    shot.vy = to.y * shot.dart;
                }
            }
            if (shot.turn != 0) {
                const float c = std::cos(shot.turn * dt), s = std::sin(shot.turn * dt), vx = shot.vx;
                shot.vx = vx * c - shot.vy * s;
                shot.vy = vx * s + shot.vy * c;
            }
            if (arena.radius > 0) {
                const float ax = shot.x - arena.x, ay = shot.y - arena.y, far = std::hypot(ax, ay);
                const float out = far > 0 ? (shot.vx * ax + shot.vy * ay) / far : 0;
                if (far > arena.radius && out > 0) {
                    if (shot.bounce-- <= 0)
                        shot.life = 0;
                    else {
                        shot.vx -= 2 * out * ax / far;
                        shot.vy -= 2 * out * ay / far;
                    }
                }
            }
            if (shot.life <= 0 && shot.split > 0) broken.push_back(shot);
        }
        if (shot.life <= 0 || shot.x < left || shot.x > right || shot.y < top || shot.y > bottom)
            return true;
        if (shot.hostile) {
            if ((shot.chase -= dt) > 0) {
                const float speed = std::hypot(shot.vx, shot.vy), now = std::atan2(shot.vy, shot.vx);
                const float off = std::remainder(std::atan2(player.y - shot.y, player.x - shot.x) - now, circle);
                const float to = now + std::clamp(off, -1.5f * dt, 1.5f * dt);
                shot.vx = speed * std::cos(to);
                shot.vy = speed * std::sin(to);
            }
            for (auto &a : allies)
                if (a.card == 5 && a.evolved() && a.guard == 0 &&
                    touches(a.x - shot.x, a.y - shot.y, 18 + shot.radius)) {
                    a.guard = 1;
                    effects.push_back({shot.x, shot.y, 14, .18f, .18f, false});
                    return true;
                }
            if (!touches(player.x - shot.x, player.y - shot.y, player.radius + shot.radius))
                return false;
            hurt(shot.damage, unit(shot.vx, shot.vy));
            return true;
        }
        for (auto &e : enemies) { // A great shield covers more than its bearer, and nothing pierces it.
            if (e.bulwark <= 0 || e.hp <= 0 || shot.vx * std::cos(e.facing) + shot.vy * std::sin(e.facing) >= 0 ||
                !touches(e.x - shot.x, e.y - shot.y, e.radius + Enemy::shieldReach + 8 + shot.radius))
                continue;
            if (shot.blast > 0) {
                if (std::abs(std::remainder(std::atan2(shot.y - e.y, shot.x - e.x) - e.facing, circle)) > Enemy::shieldArc || e.daze > 0) continue;
                explode(shot.x, shot.y, shot.blast, shot.damage, false, shot.card, shot.burning);
                if (shot.card == 2 && shifted()) openWell(shot.x, shot.y, shot.blast * 2);
                return true;
            }
            if (parry(e, {shot.x, shot.y}, shot.damage, shot.card)) return true;
        }
        for (auto &e : enemies) {
            if (e.hp <= 0 || e.id == shot.hit ||
                !touches(e.x - shot.x, e.y - shot.y, e.radius + shot.radius))
                continue;
            if (shot.blast > 0) {
                explode(shot.x, shot.y, shot.blast, shot.damage, false, shot.card, shot.burning);
                if (shot.card == 2 && shifted()) openWell(shot.x, shot.y, shot.blast * 2);
                return true;
            }
            const float part = share(e, shot.card, shot.volley);
            if (part > 0) wound(e, shot.damage * part, shot.card);
            const Vec dir = unit(shot.vx, shot.vy);
            cue({Cue::Hit, shot.x, shot.y, dir.x, dir.y, e.radius, shot.card, false, shot.burning, shot.minor});
            if (shot.burning) ignite(e, shot.card);
            shot.hit = e.id;
            return shot.pierce-- <= 0;
        }
        return false;
    });
    for (const Shot &shot : broken) {
        voice_ = shot.style;
        ring(inside({shot.x, shot.y}, 12), shot.split, std::atan2(shot.vy, shot.vx), hostileSpeed_, shot.damage * .7f);
    }
    voice_ = Style::None;
}

bool Run::ended() {
    if (player.hp > 0 && !fallen_) return false;
    player.hp = 0;
    phase = Phase::Lost;
    return true;
}

void Run::tick(float dx, float dy, bool dash) {
    if (phase != Phase::Playing) return;
    if (ended()) return;
    elapsed = ++ticks_ / 60.f;
    move(dx, dy, dash);
    std::erase_if(effects, [](Effect &fx) { return (fx.remaining -= dt) <= 0; });
    std::erase_if(warnings, [this](Warning &w) {
        if ((w.remaining -= dt) > 0) return false;
        voice_ = w.style;
        explode(w.x, w.y, w.radius, w.damage, true);
        voice_ = Style::None;
        return true;
    });
    tickHazards();
    if (ended()) return; // Before gems, chests and doors that could save the hero.
    // A fresh pack converges from the margins. Allow a short lull before new singles.
    if (!bossRoom() && ticks_ % (surgePeriod * 60) == 0 && ticks_ < limit_) {
        const bool swarm = law(Law::Swarm);
        for (int i = 0; i < (swarm ? surgeSize * 8 / 5 : surgeSize); ++i)
            spawn(i % 4 == 0 ? Kind::Runner : swarm && i % 4 == 1 ? Kind::Shooter : Kind::Walker);
        spawnClock_ = spawnPeriod_ * 3;
    }
    if (!bossRoom() && ticks_ == limit_ / 2) { // The first room belongs to foes and elites. Chiefs come at night, in the trials.
        if (trial()) spawnChief();
        else spawnElite(Affix(std::uniform_int_distribution<int>(1, 3)(brawl_)));
    }
    if ((spawnClock_ -= dt) <= 0) {
        const float roll = random(0, 1);
        spawn(roll < .6f ? Kind::Walker : roll < .85f ? Kind::Runner : Kind::Shooter);
        const float scale = 1 + threat_ * float(depth());
        const float pace = 1 + waveGrowth_ * elapsed / duration;
        spawnClock_ =
            bossRoom() ? 3.f / scale : std::max(minSpawnPeriod_, spawnPeriod_ / (pace * scale));
    }
    if (player.hp > 0 && !bossRoom()) tickExploration();
    tickGems();
    tickEvolution();
    tickOmens();
    if (phase != Phase::Playing) return;
    tickLaws();
    updateEnemies();
    shoot();
    tickWeapon(player.dash == dashTime_);
    updateShots();
    secondLife();
    std::vector<Enemy> young;
    std::erase_if(enemies, [&](const Enemy &e) {
        if (e.hp > 0) return false;
        ++kills;
        defeated(e);
        lastBreath(e, young);
        effects.push_back({e.x, e.y, e.radius * 1.35f, .18f, .18f, false});
        if (e.kind == Kind::Boss) voice_ = manner(e);
        cue({Cue::Kill, e.x, e.y, e.faceLeft ? -1.f : 1.f, 0, e.radius, e.kind == Kind::Boss || e.ward ? -1 : e.breed >= 0 ? e.breed : -2 - int(e.kind)});
        voice_ = Style::None;
        return true;
    });
    calm();
    enemies.insert(enemies.end(), young.begin(), young.end());
    if (ended()) return;
    if (journal.rolls > 0) {
        nextDraft(); // The end of the room, if this was it, waits for one more tick.
    } else if (trial() && (bossRoom() ? !boss() : ticks_ >= limit_)) {
        nextWave();
    } else if (bossRoom() && !boss()) {
        sweep();
        if (!finalRoom()) { // The sub-boss opens the way to the main one.
            bank();
            return;
        }
        recordGoals();
        phase = Phase::Artifacts;
        earn(bossPay());
        progress.merits = std::min(maxPoints, progress.merits + 1);
        if (progress.stage == stageCount && shapeOf(shapeCard(hero)) >= 0) // The way here led past every other main boss.
            progress.stones[hero] = std::min(maxStones, progress.stones[hero] + 1);
        deal(true);
    } else if (ticks_ >= limit_) {
        if (bossRoom()) {
            phase = Phase::Lost;
            return;
        }
        bank();
        sweep();
    }
}


void Run::bank() {
    if (room > progress.bestRoom) {
        recordGoals();
        earn(roomCoins);
        progress.bestRoom = room;
    }
    phase = Phase::Chest;
}
} // namespace arena
