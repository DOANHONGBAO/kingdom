#include "Save.hpp"
#include <fstream>
#include <algorithm>
#include <nlohmann/json.hpp>
namespace arena {
using Json = nlohmann::json;
bool Save::read(Run &r) try {
    if (file.empty() || !std::filesystem::exists(file)) return true;
    std::ifstream in(file);
    const auto j = Json::parse(in);
    const int version = j.at("version");
    if (version != 1 && version != 2) return false;
    Progress p;
    j.at("stage").get_to(p.stage);
    j.at("bestRoom").get_to(p.bestRoom);
    j.at("points").get_to(p.points);
    j.at("skills").get_to(p.skills);
    j.at("artifacts").get_to(p.artifacts);
    if (j.contains("perks")) { // Added later. A shorter list leaves new upgrades at zero.
        const auto perks = j.at("perks").get<std::vector<int>>();
        if (perks.size() > p.perks.size()) return false;
        std::copy(perks.begin(), perks.end(), p.perks.begin());
    }
    Save tmp;
    tmp.file = file;
    j.at("picks").get_to(tmp.picks);
    j.at("offers").get_to(tmp.offers);
    tmp.die = j.at("die");
    tmp.reroll = j.at("reroll");
    tmp.waiting = static_cast<Phase>(j.at("phase").get<int>());
    if (tmp.picks.size() > 60) return false;
    for (int c : tmp.picks)
        if (c < 0 || c >= 9) return false;
    if (version == 1) {
        // One pick per cleared room, and several heroes could follow at once.
        // The first of them becomes the only hero and keeps every copy.
        if (tmp.picks.size() > 3) return false;
        tmp.room = int(tmp.picks.size()) + 1;
        const auto first = std::find_if(tmp.picks.begin(), tmp.picks.end(), [](int c) { return c < 3; });
        if (first != tmp.picks.end()) {
            tmp.hero = *first;
            tmp.picks.erase(first); // The hero itself now counts as the first copy.
        }
        // An old offer may hold other heroes, so open that chest again.
        if (tmp.waiting == Phase::Cards) tmp.waiting = Phase::Chest;
    } else {
        j.at("hero").get_to(tmp.hero);
        j.at("room").get_to(tmp.room);
        j.at("banned").get_to(tmp.banned);
        j.at("locked").get_to(tmp.locked);
        if (tmp.hero < 0 || tmp.hero > 2 || tmp.locked < -1 || tmp.locked >= 9 ||
            int(tmp.banned.size()) > r.maxBanned)
            return false;
        for (int c : tmp.banned)
            if (c < 3 || c >= 9 || std::count(tmp.banned.begin(), tmp.banned.end(), c) != 1) return false;
    }
    for (int &c : tmp.picks)
        if (c < 3) c = tmp.hero;
    if (tmp.room < 1 || tmp.room > p.bestRoom + 1) return false;
    bool artifacts = tmp.waiting == Phase::Artifacts;
    if (tmp.waiting != Phase::Menu && tmp.waiting != Phase::Cards && !artifacts &&
        tmp.waiting != Phase::Chest)
        return false;
    if (artifacts && tmp.room != 4) return false;
    if ((tmp.waiting == Phase::Cards || tmp.waiting == Phase::Chest) && tmp.room > 3)
        return false;
    if (tmp.waiting == Phase::Cards && (tmp.die < 1 || tmp.die > 6)) return false;
    if (artifacts || tmp.waiting == Phase::Cards)
        for (int c : tmp.offers)
            if (c < (artifacts ? 9 : 0) || c >= (artifacts ? 15 : 9) || (c < 3 && c != tmp.hero))
                return false;
    if (!r.restore(p)) return false;
    r.setHero(tmp.hero);
    *this = std::move(tmp);
    return true;
} catch (const std::exception &) {
    return false;
}

void Save::enter(Run &r) const {
    r.setHero(hero);
    if (!r.resume(picks, room)) return;
    r.banned = banned;
    r.locked = locked;
    if (waiting != Phase::Menu) {
        r.phase = waiting;
        r.choices = offers;
        r.die = die;
        r.canReroll = reroll;
    }
}
bool Save::untouched(const Progress &p) const {
    return p.stage == 1 && p.bestRoom == 0 && room == 1 && picks.empty() && waiting == Phase::Menu;
}
bool Save::finished(const Progress &p) const {
    return p.stage == 3 && p.bestRoom == 3 && room == 1 && picks.empty() && waiting == Phase::Menu;
}
void Save::restart(Run &r) {
    if (!r.newCampaign()) return;
    room = 1;
    picks.clear();
    banned.clear();
    locked = -1;
    waiting = Phase::Menu;
}
void Save::setHero(Run &r, int id) {
    if (!r.setHero(id)) return;
    hero = id;
    for (int &c : picks)
        if (c < 3) c = id;
    for (int &c : offers)
        if (c < 3) c = id;
    if (locked >= 0 && locked < 3) locked = id;
}
bool Save::write(const Run &r) try {
    if (r.phase != Phase::Menu) {
        const bool over = r.phase == Phase::Victory;
        hero = r.hero;
        room = over ? 1 : r.room;
        picks = over ? std::vector<int>{} : r.cards;
        banned = over ? std::vector<int>{} : r.banned;
        locked = over ? -1 : r.locked;
        waiting = (r.phase == Phase::Chest || r.phase == Phase::Cards || r.phase == Phase::Artifacts)
                      ? r.phase
                      : Phase::Menu;
        offers = r.choices;
        die = r.die;
        reroll = r.canReroll;
    } else if (waiting == Phase::Artifacts && r.progress.bestRoom == 0) {
        room = 1; // The deck marches on to the next stage.
        waiting = Phase::Menu;
    }
    if (file.empty()) return true;
    std::filesystem::create_directories(file.parent_path());
    const auto &p = r.progress;
    Json state = {
        {"version", 2},       {"hero", hero},       {"room", room},            {"banned", banned},
        {"locked", locked},   {"picks", picks},     {"phase", int(waiting)},   {"offers", offers},
        {"die", die},         {"reroll", reroll},   {"stage", p.stage},        {"bestRoom", p.bestRoom},
        {"points", p.points}, {"skills", p.skills}, {"artifacts", p.artifacts},
        {"perks", p.perks}};
    auto temp = file;
    temp += ".tmp";
    std::ofstream out(temp);
    out << state.dump(2);
    out.close();
    if (!out) return false;
    std::filesystem::rename(temp, file);
    return true;
} catch (const std::exception &) {
    return false;
}
} // namespace arena
