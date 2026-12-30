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
    if (j.at("version") != 1) return false;
    Progress p;
    j.at("stage").get_to(p.stage);
    j.at("bestRoom").get_to(p.bestRoom);
    j.at("points").get_to(p.points);
    j.at("skills").get_to(p.skills);
    j.at("artifacts").get_to(p.artifacts);
    Save tmp;
    tmp.file = file;
    j.at("picks").get_to(tmp.picks);
    j.at("offers").get_to(tmp.offers);
    tmp.die = j.at("die");
    tmp.reroll = j.at("reroll");
    tmp.waiting = static_cast<Phase>(j.at("phase").get<int>());
    if (tmp.picks.size() > 3 || int(tmp.picks.size()) > p.bestRoom) return false;
    for (int c : tmp.picks)
        if (c < 0 || c >= 9) return false;
    bool artifacts = tmp.waiting == Phase::Artifacts;
    if (tmp.waiting != Phase::Menu && tmp.waiting != Phase::Cards && !artifacts &&
        tmp.waiting != Phase::Chest)
        return false;
    if (artifacts && tmp.picks.size() != 3) return false;
    if ((tmp.waiting == Phase::Cards || tmp.waiting == Phase::Chest) && tmp.picks.size() > 2)
        return false;
    if (tmp.waiting == Phase::Cards && (tmp.die < 1 || tmp.die > 6)) return false;
    if (artifacts || tmp.waiting == Phase::Cards)
        for (int c : tmp.offers)
            if (c < (artifacts ? 9 : 0) || c >= (artifacts ? 15 : 9)) return false;
    if (!r.restore(p)) return false;
    *this = std::move(tmp);
    return true;
} catch (const std::exception &) {
    return false;
}

void Save::enter(Run &r) const {
    if (!r.resume(picks)) return;
    if (waiting != Phase::Menu) {
        r.phase = waiting;
        r.choices = offers;
        r.die = die;
        r.canReroll = reroll;
    }
}
bool Save::write(const Run &r) try {
    if (r.phase != Phase::Menu) {
        picks = r.phase == Phase::Victory ? std::vector<int>{} : r.cards;
        waiting = (r.phase == Phase::Chest || r.phase == Phase::Cards || r.phase == Phase::Artifacts)
                      ? r.phase
                      : Phase::Menu;
        offers = r.choices;
        die = r.die;
        reroll = r.canReroll;
    } else if (waiting == Phase::Artifacts && r.progress.bestRoom == 0) {
        picks.clear();
        waiting = Phase::Menu;
    }
    if (file.empty()) return true;
    std::filesystem::create_directories(file.parent_path());
    const auto &p = r.progress;
    Json state = {
        {"version", 1},       {"picks", picks},     {"phase", int(waiting)},   {"offers", offers},
        {"die", die},         {"reroll", reroll},   {"stage", p.stage},        {"bestRoom", p.bestRoom},
        {"points", p.points}, {"skills", p.skills}, {"artifacts", p.artifacts}};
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
