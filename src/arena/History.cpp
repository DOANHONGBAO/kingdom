#include "arena/History.hpp"
#include "arena/Records.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <numeric>
#include <nlohmann/json.hpp>

namespace arena {
using Json = nlohmann::json;

bool History::read() {
    if (parse()) return true;
    keepCopy(file);
    return false;
}

bool History::parse() try {
    if (file.empty() || !std::filesystem::exists(file)) return true;
    std::ifstream in(file);
    const auto j = Json::parse(in);
    std::vector<Session> list;
    for (const auto &row : j.at("runs")) {
        Session s;
        row.at("begun").get_to(s.begun);
        s.clock = row.value("clock", -1.);
        s.mark = row.value("mark", 0.);
        s.cleared = row.value("cleared", 0);
        const int mode = row.at("mode"), outcome = row.at("outcome");
        for (auto [key, value] : {std::pair{"hero", &s.hero}, {"eclipse", &s.eclipse}, {"stage", &s.stage}, {"room", &s.room},
                                  {"level", &s.level}, {"kills", &s.kills}, {"elites", &s.elites}, {"falls", &s.falls}, {"score", &s.score}}) {
            row.at(key).get_to(*value);
            if (*value < 0) return false;
        }
        row.at("boss").get_to(s.boss);
        row.at("time").get_to(s.time);
        row.at("damage").get_to(s.damage);
        if (mode < 0 || mode > int(Mode::Daily) || outcome < 0 || outcome > int(Outcome::Left) || s.begun < 0 ||
            s.hero >= Run::heroCount || !(s.time >= 0 && s.time < 1e9) || !(s.damage >= 0) || !(s.clock >= -1 && s.clock < 1e9) ||
            !(s.mark >= 0 && s.mark < 1e9) || s.cleared < 0 || s.cleared > stageCount * Run::lastRoom)
            return false;
        s.mode = Mode(mode);
        s.outcome = Outcome(outcome);
        // The game closed during a trial, which cannot be resumed.
        if (s.mode != Mode::Campaign && s.outcome == Outcome::Open) s.outcome = Outcome::Left;
        list.push_back(s);
    }
    if (list.size() > kept) list.resize(kept);
    runs = std::move(list);
    return true;
} catch (const std::exception &) {
    return false;
}

bool History::write() const try {
    if (file.empty()) return true;
    std::filesystem::create_directories(file.parent_path());
    Json list = Json::array();
    for (const Session &s : runs)
        list.push_back({{"begun", s.begun}, {"mode", int(s.mode)}, {"outcome", int(s.outcome)}, {"hero", s.hero},
                        {"eclipse", s.eclipse}, {"stage", s.stage}, {"room", s.room}, {"boss", s.boss}, {"level", s.level},
                        {"kills", s.kills}, {"elites", s.elites}, {"falls", s.falls}, {"score", s.score},
                        {"time", std::round(s.time)}, {"damage", std::round(s.damage)},
                        {"clock", std::round(s.clock * 10) / 10}, {"mark", std::round(s.mark * 10) / 10}, {"cleared", s.cleared}});
    auto temp = file;
    temp += ".tmp";
    std::ofstream out(temp);
    out << Json{{"runs", list}}.dump();
    out.close();
    if (!out) return false;
    return replaceFile(temp, file);
} catch (const std::exception &) {
    return false;
}

Session *History::open(bool trial) {
    const auto at = std::find_if(runs.begin(), runs.end(), [&](const Session &s) {
        return s.outcome == Outcome::Open && (s.mode != Mode::Campaign) == trial;
    });
    return at == runs.end() ? nullptr : &*at;
}

const Session *History::campaign() const { return const_cast<History *>(this)->open(false); }
bool History::going() const { return campaign(); }

void History::abandon(Outcome how) {
    if (Session *s = open(false)) s->outcome = how;
}

bool History::follow(const Run &run, double played, std::int64_t now, double pace) {
    advanced = false;
    const Phase before = Phase(last_);
    const bool turned = run.phase != before;
    last_ = int(run.phase);
    if (run.phase == Phase::Menu) {
        if (Session *s = open(true)) { // Back in the hall before the trial was over.
            s->outcome = Outcome::Left;
            return true;
        }
        return turned;
    }
    Session *s = open(run.trial());
    if (!s) {
        if (run.phase != Phase::Playing) return false; // An old reward, or a trial that is already entered.
        Session fresh;
        fresh.begun = now;
        fresh.mode = run.mode;
        runs.insert(runs.begin(), fresh);
        // The campaign under way stays, however many trials were played since.
        while (runs.size() > kept) {
            auto old = std::find_if(runs.rbegin(), runs.rend(), [](const Session &r) { return r.outcome != Outcome::Open; });
            if (old == runs.rend()) break;
            runs.erase(std::next(old).base());
        }
        s = &runs.front();
    }
    const Journal &log = run.journal;
    s->hero = run.hero;
    s->eclipse = run.trial() ? 0 : run.progress.eclipse;
    if (std::pair(run.progress.stage, run.room) >= std::pair(s->stage, s->room)) {
        s->stage = run.progress.stage;
        s->room = run.room;
        s->boss = run.bossRoom();
    }
    // A failed room is played again from its entrance, with a smaller journal. The history keeps the furthest.
    s->level = std::max(s->level, log.level);
    s->kills = std::max(s->kills, log.kills);
    s->elites = std::max(s->elites, log.elites);
    s->damage = std::max(s->damage, std::accumulate(log.damage.begin(), log.damage.end(), 0.));
    if (run.mode == Mode::Daily) s->score = std::max(s->score, run.score());
    s->time += played;
    s->clock = std::max(0., s->clock) + played * pace;
    unsaved_ += played;
    if (!run.trial() && (run.phase == Phase::Chest || run.phase == Phase::Artifacts || run.phase == Phase::Victory))
        if (const int n = (run.progress.stage - 1) * Run::lastRoom + run.room; n > s->cleared && n <= stageCount * Run::lastRoom) {
            s->cleared = n;
            s->mark = s->clock;
            advanced = true;
        }
    if (turned && run.phase == Phase::Lost) {
        ++s->falls;
        if (run.trial()) s->outcome = Outcome::Lost;
    }
    if (run.phase == Phase::Victory) s->outcome = Outcome::Won;
    if (!turned && !advanced && unsaved_ < pause) return false;
    unsaved_ = 0;
    return true;
}
} // namespace arena
