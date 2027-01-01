#include "Save.hpp"
#include "Records.hpp"
#include <fstream>
#include <algorithm>
#include <nlohmann/json.hpp>
namespace arena {
namespace {
bool real(int card, int star = 1) {
    return (troop(card) || (card >= 0 && card < 33 && (card < 9 || card > 14))) && star >= 1 && star <= 4;
}
constexpr int shapeCode = 1000;
using Json = nlohmann::json;
int handBack(int steps, int more) { return std::min(Run::maxPoints, steps + more); }

// A tree with other nodes than today's is not carried over: every step taken in it can be taken again.
bool readTree(const Json &j, int layout, Progress &p) {
    if (j.contains("tree")) {
        const auto &saved = j.at("tree");
        const auto &rows = saved.at("nodes");
        if (!rows.is_array() || rows.size() != arenaHeroCount) return false;
        for (const auto &row : rows) {
            if (!row.is_array() || row.size() > 1000) return false;
            for (const auto &node : row)
                if (!node.is_number_integer()) return false;
        }
        p.trees = rows.get<HeroTrees>(); // Run::restore checks the nodes.
        if (saved.at("layout") == layout) return true;
        for (auto &mine : p.trees) {
            p.merits = handBack(p.merits, int(mine.size()));
            mine.clear();
        }
        return true;
    }
    // Before that came ranks: three skills and nine perks for every hero, then one list of ranks per hero that
    // began as a copy of those. The copies were never paid for.
    auto sum = [](const Json &ranks, std::size_t size, int &total) {
        if (!ranks.is_array() || ranks.size() > size) return false;
        for (const auto &rank : ranks) {
            if (!rank.is_number_integer() || rank < 0 || rank > 10) return false;
            total += rank.get<int>();
        }
        return true;
    };
    int shared = 0;
    if (!sum(j.at("skills"), 3, shared) || (j.contains("perks") && !sum(j.at("perks"), 9, shared))) return false;
    int paid = shared;
    if (j.contains("trees")) {
        if (!j.at("trees").is_array() || j.at("trees").size() != arenaHeroCount) return false;
        for (const auto &row : j.at("trees")) {
            int own = 0;
            if (row.size() != 18 || !sum(row, 18, own)) return false;
            paid += std::max(0, own - shared);
        }
    }
    p.merits = handBack(p.merits, paid);
    return true;
}
} // namespace
bool Save::read(Run &r) {
    if (parse(r)) return true;
    keepCopy(file);
    return false;
}
bool Save::parse(Run &r) try {
    if (file.empty() || !std::filesystem::exists(file)) return true;
    std::ifstream in(file);
    const auto j = Json::parse(in);
    const int version = j.at("version");
    if (version < 1 || version > 4) return false;
    Progress p;
    j.at("stage").get_to(p.stage);
    j.at("bestRoom").get_to(p.bestRoom);
    j.at("points").get_to(p.points);
    j.at("artifacts").get_to(p.artifacts);
    p.merits = j.value("merits", 0);
    if (j.contains("stones"))
        j.at("stones").get_to(p.stones);
    else // An item from before stones were spent becomes one stone.
        for (int i = 0, owned = j.value("shapes", 0); i < arenaHeroCount; ++i) p.stones[i] = owned >> i & 1;
    if (!readTree(j, r.layout, p)) return false;
    if (j.contains("curses")) {
        const auto &mask = j.at("curses");
        if (!mask.is_number_integer() || mask < 0 || mask > 7) return false;
        p.curses = mask.get<int>();
    }
    if (j.contains("goals")) {
        const auto &goalsData = j.at("goals");
        if (!goalsData.is_array() || goalsData.size() > goals.size()) return false;
        for (std::size_t i = 0; i < goalsData.size(); ++i) {
            const auto &n = goalsData.at(i);
            if (!n.is_number_integer() || n < 0 || n > goals[i].target) return false;
            p.milestones[i] = n.get<int>();
        }
    }
    for (auto key : {"claimed", "style"})
        if (j.contains(key) && (!j.at(key).is_number_integer() || j.at(key) < 0 || j.at(key) > 255)) return false;
    p.claimed = j.value("claimed", 0);
    p.style = j.value("style", 0);
    p.eclipse = j.value("eclipse", 0); // Added later, as is the next one.
    p.eclipseOpen = j.value("eclipseOpen", 0);
    const bool priced = j.contains("heroes"); // Added with the locked heroes.
    if (priced) j.at("heroes").get_to(p.heroes);
    Save tmp;
    tmp.file = file;
    const auto ids = j.at("picks").get<std::vector<int>>();
    j.at("offers").get_to(tmp.offers);
    for (int &c : tmp.offers) // Special items are stored by hero, because their place may move.
        if (c >= shapeCode) c = r.shapeCard(std::min(c - shapeCode, 99));
    tmp.reroll = j.at("reroll");
    tmp.waiting = static_cast<Phase>(j.at("phase").get<int>());
    if (ids.size() > Run::maxPicks) return false;
    // Older cards had no star. Silver keeps their old strength: three copies still evolve.
    const auto stars = version < 3 ? std::vector<int>(ids.size(), 2) : j.at("stars").get<std::vector<int>>();
    if (stars.size() != ids.size()) return false;
    for (std::size_t i = 0; i < ids.size(); ++i) {
        if (!real(ids[i], stars[i]) || (version < 3 && ids[i] >= 9)) return false;
        tmp.picks.emplace_back(ids[i], stars[i]);
    }
    // An old offer came from a single die, so open that chest again.
    if (version < 3 && tmp.waiting == Phase::Cards) tmp.waiting = Phase::Chest;
    if (version == 1) {
        // One pick per cleared room, and several heroes could follow at once.
        // The first of them becomes the only hero and keeps every copy.
        if (tmp.picks.size() > 3) return false;
        tmp.room = int(tmp.picks.size()) + 1;
        const auto first = std::find_if(tmp.picks.begin(), tmp.picks.end(), [](auto &p) { return p.card < 3; });
        if (first != tmp.picks.end()) {
            tmp.hero = first->card;
            tmp.picks.erase(first); // The hero itself now counts as the first copy.
        }
    } else {
        j.at("hero").get_to(tmp.hero);
        j.at("room").get_to(tmp.room);
        j.at("locked").get_to(tmp.locked);
        if (tmp.hero < 0 || tmp.hero >= Run::heroCount || (tmp.locked != -1 && !real(tmp.locked)))
            return false;
    }
    if (version >= 3) {
        // Two dice until the rule of three. Such an offer keeps its cards and stars, and a reroll throws three.
        const auto dice = j.at("dice").get<std::vector<int>>();
        if (dice.size() != 2 && dice.size() != 3) return false;
        std::copy(dice.begin(), dice.end(), tmp.dice.begin());
        // The first v3 builds had no such field. Their open offer goes back to the chest.
        if (j.contains("rolled"))
            j.at("rolled").get_to(tmp.rolled);
        else if (tmp.waiting == Phase::Cards)
            tmp.waiting = Phase::Chest;
        j.at("offerStars").get_to(tmp.stars);
        j.at("lockedStar").get_to(tmp.lockedStar);
        if (tmp.lockedStar < 1 || tmp.lockedStar > 4) return false;
    }
    if (j.contains("spells")) j.at("spells").get_to(tmp.spells);
    for (int n : tmp.spells)
        if (n < 0 || n > Run::maxSpells) return false;
    tmp.written = tmp.picks.size();
    Run::modernize(tmp.picks, tmp.spells);
    if (!r.canTake(tmp.locked)) tmp.locked = -1;
    // Stages had three survival rooms once. The third is now the second, and the boss follows it.
    if (!j.contains("rooms")) {
        if (tmp.room > 4 || p.bestRoom > 3) return false;
        if (tmp.room > 2) --tmp.room;
        // The sub-boss counts as beaten only where that room was cleared, or its reward still waits.
        const bool waits = tmp.waiting == Phase::Cards || tmp.waiting == Phase::Chest;
        if (p.bestRoom > 2 || (p.bestRoom == 2 && !waits)) --p.bestRoom;
    }
    if (tmp.room < 1 || tmp.room > p.bestRoom + 1) return false;
    bool artifacts = tmp.waiting == Phase::Artifacts;
    if (tmp.waiting != Phase::Menu && tmp.waiting != Phase::Cards && !artifacts &&
        tmp.waiting != Phase::Chest)
        return false;
    if (artifacts && tmp.room != Run::lastRoom) return false;
    if ((tmp.waiting == Phase::Cards || tmp.waiting == Phase::Chest) && tmp.room >= Run::lastRoom)
        return false;
    // Only a cleared room pays, and clearing it is what raises bestRoom.
    if ((tmp.waiting == Phase::Cards || tmp.waiting == Phase::Chest) && tmp.room > p.bestRoom) return false;
    if (tmp.waiting == Phase::Cards && tmp.rolled &&
        (std::min(tmp.dice[0], tmp.dice[1]) < 1 || tmp.dice[2] < 0 || std::ranges::max(tmp.dice) > 6)) return false;
    if (artifacts || tmp.waiting == Phase::Cards)
        for (int i = 0; i < 3; ++i) {
            const int c = tmp.offers[i];
            if (artifacts ? (c < 9 || c > 14) && r.shapeOf(c) < 0
                          : !real(c, tmp.stars[i]))
                return false;
        }
    if (tmp.waiting == Phase::Cards && !std::all_of(tmp.offers.begin(),tmp.offers.end(),troop)) tmp.offers = {3, 4, 5}; // An older offer had spells and skills. Its stars stay.
    // Checked only when the fight goes on. A bad one costs the fight, not the save.
    if (j.contains("field") && tmp.waiting == Phase::Menu && tmp.room == 1) tmp.field = j.at("field").dump();
    // A campaign won before the eclipse levels existed opens the first one.
    if (!j.contains("eclipseOpen") && tmp.finished(p)) p.eclipseOpen = 1;
    // Picks still represent cards, including troops. Their new recruitment rate applies on resume.
    const int weapon = version >= 4 ? j.at("weapon").get<int>() : 0;
    if (weapon < 0 || weapon > int(Weapon::Frost)) return false;
    // Every hero was free before, so an old campaign keeps the one it is played with.
    if (!priced && r.heroCost[tmp.hero]) p.heroes.push_back(tmp.hero);
    const Progress before = r.progress;
    if (!r.restore(p)) return false;
    if (!r.setHero(tmp.hero, true)) {
        r.progress = before;
        return false;
    }
    if (!r.heroOpen(tmp.hero) && !tmp.underway(p)) r.setHero(tmp.hero = Save{}.hero); // Shut, and not needed to go on.
    r.weapon = Weapon(weapon);
    *this = std::move(tmp);
    return true;
} catch (const std::exception &) {
    return false;
}

void Save::enter(Run &r) {
    r.setHero(hero, true);
    r.spells = spells; // Before resume(), which notes what the hero carries into the room.
    r.locked = locked;
    r.lockedStar = lockedStar;
    if (!r.resume(picks, room)) return;
    if (waiting == Phase::Menu && !field.empty() && !r.thaw(field)) field.clear();
    if (waiting != Phase::Menu) {
        r.await(waiting);
        r.rolled = rolled;
        r.choices = offers;
        r.stars = stars;
        r.dice = dice;
        r.canReroll = reroll && rolled;
    }
}
bool Save::untouched(const Progress &p) const {
    return p.stage == 1 && p.bestRoom == 0 && room == 1 && picks.empty() && waiting == Phase::Menu && field.empty();
}
bool Save::finished(const Progress &p) const {
    // Stage 3 was the last one once, and a campaign won back then is still over.
    return p.stage >= 3 && p.bestRoom == Run::lastRoom - 1 && room == 1 && picks.empty() && waiting == Phase::Menu;
}
void Save::restart(Run &r, int eclipse, bool forfeit) {
    if (!r.newCampaign(eclipse, (forfeit || underway(r.progress)) && !r.stageShut())) return;
    // Everything but the hero and the file belongs to the old campaign, later fields included.
    Save next;
    if (r.heroOpen(hero)) next.hero = hero;
    else r.setHero(next.hero); // Shut for now.
    next.file = file;
    *this = std::move(next);
}
bool Save::setHero(Run &r, int id, bool anew) {
    if (!anew && id != hero && underway(r.progress)) return false;
    if (!r.setHero(id)) return false;
    hero = id;
    return true;
}
bool Save::write(const Run &r) try {
    if (r.trial()) return true; // The campaign waits untouched.
    if (r.phase != Phase::Menu) {
        const bool over = r.phase == Phase::Victory;
        hero = r.hero;
        room = over ? 1 : r.room;
        Deck deck = over ? Deck{} : r.kept();
        picks = std::move(deck.cards);
        written = picks.size();
        spells = deck.spells;
        locked = deck.locked;
        lockedStar = deck.lockedStar;
        waiting = (r.phase == Phase::Chest || (r.phase == Phase::Cards && !r.midRoom()) || r.phase == Phase::Artifacts)
                      ? r.phase
                      : Phase::Menu;
        field = r.freeze();
        offers = r.choices;
        stars = r.stars;
        dice = r.dice;
        rolled = r.rolled;
        reroll = r.canReroll;
    } else if (waiting == Phase::Artifacts && r.progress.bestRoom == 0) {
        room = 1; // The deck marches on to the next stage.
        waiting = Phase::Menu;
    }
    if (file.empty()) return true;
    std::filesystem::create_directories(file.parent_path());
    const auto &p = r.progress;
    std::vector<int> ids, levels;
    auto shown = offers;
    for (int &c : shown)
        if (r.shapeOf(c) >= 0) c = shapeCode + r.shapeOf(c);
    for (const Pick &pick : picks) {
        ids.push_back(pick.card);
        levels.push_back(pick.star);
    }
    Json state = {
        {"version", 4}, {"weapon", int(r.weapon)},       {"hero", hero},       {"room", room}, {"rooms", Run::lastRoom},            {"spells", spells},
        {"locked", locked},   {"picks", ids},     {"phase", int(waiting)},   {"offers", shown},
        {"dice", dice}, {"rolled", rolled}, {"stars", levels}, {"offerStars", stars}, {"lockedStar", lockedStar},
                {"reroll", reroll},   {"stage", p.stage},        {"bestRoom", p.bestRoom},
        {"points", p.points}, {"tree", {{"layout", r.layout}, {"nodes", p.trees}}}, {"artifacts", p.artifacts},
        {"goals", p.milestones}, {"claimed", p.claimed}, {"style", p.style}, {"curses", p.curses},
        {"heroes", p.heroes},      {"stones", p.stones},   {"merits", p.merits},
        {"eclipse", p.eclipse}, {"eclipseOpen", p.eclipseOpen}};
    if (!field.empty()) state["field"] = Json::parse(field);
    auto temp = file;
    temp += ".tmp";
    std::ofstream out(temp);
    out << state.dump(2);
    out.close();
    if (!out) return false;
    return replaceFile(temp, file);
} catch (const std::exception &) {
    return false;
}
} // namespace arena
