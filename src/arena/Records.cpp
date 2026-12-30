#include "arena/Records.hpp"
#include "arena/Web.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <numeric>
#include <stdexcept>
#include <thread>
#include <nlohmann/json.hpp>

namespace arena {
using Json = nlohmann::json;
namespace {
// Files from the days of three stages hold three times. The later bosses start unbeaten.
std::array<float, stageCount> bossTimes(const Json &list) {
    const auto saved = list.get<std::vector<float>>();
    std::array<float, stageCount> times{};
    if (saved.size() > times.size()) throw std::runtime_error("Too many boss times");
    std::copy(saved.begin(), saved.end(), times.begin());
    return times;
}
} // namespace

void keepCopy(const std::filesystem::path &file) {
    auto copy = file;
    copy += ".bak";
    std::error_code failed;
    std::filesystem::copy_file(file, copy, std::filesystem::copy_options::overwrite_existing, failed);
    if (!failed) web::keep(copy);
}

bool replaceFile(const std::filesystem::path &temp, const std::filesystem::path &file) {
    std::error_code failed;
    for (int i = 0; i < 12; ++i) { // A quarter of a second at most, and only when it fails.
        if (i) std::this_thread::sleep_for(std::chrono::milliseconds(20));
        std::filesystem::rename(temp, file, failed);
        if (!failed) return web::keep(file);
    }
    return false;
}

bool Records::read(Run &run, std::size_t deck, Phase waiting) {
    if (parse(run, deck, waiting)) return true;
    keepCopy(file);
    return false;
}

bool Records::parse(Run &run, std::size_t deck, Phase waiting) try {
    if (file.empty() || !std::filesystem::exists(file)) return true;
    std::ifstream in(file);
    const auto j = Json::parse(in);
    Records next;
    next.file = file;
    j.at("kills").get_to(next.kills);
    j.at("elites").get_to(next.elites);
    j.at("damage").get_to(next.damage);
    next.bossTime = bossTimes(j.at("bossTime"));
    const auto &r = j.at("run");
    Journal log;
    r.at("shards").get_to(log.shards);
    r.at("kills").get_to(log.kills);
    r.at("elites").get_to(log.elites);
    r.at("secrets").get_to(log.secrets);
    r.at("boons").get_to(log.boons);
    log.bossTime = bossTimes(r.at("bossTime"));
    r.at("dealt").get_to(log.damage);
    log.level = r.value("level", 1); // Absent in files from before levels existed.
    log.xp = r.value("xp", 0);
    log.rolls = r.value("rolls", 0);
    if (log.rolls < 0 || log.rolls > run.maxLevel || log.level < 1 || log.level > run.maxLevel || log.xp < 0) return false;
    auto bad = [](auto n) { return n < 0; };
    if (log.shards < 0 || log.kills < 0 || log.elites < 0 || log.secrets < 0 || next.kills < 0 || next.elites < 0 || std::any_of(log.boons.begin(), log.boons.end(), [](int n) {
            return n < 0 || n > 99;
        }) || std::any_of(log.damage.begin(), log.damage.end(), bad))
        return false;
    const bool same = r.at("stage") == run.progress.stage && r.at("deck") == deck &&
                      r.at("phase") == int(waiting);
    *this = std::move(next);
    if (same) {
        log.shards = std::min(log.shards, maxShards);
        run.journal = std::move(log);
        // Below the next level, also when arena.json has changed since.
        run.journal.xp = run.journal.level < run.maxLevel ? std::min(run.journal.xp, run.xpNeeded() - 1) : 0;
        run.entry = run.journal;
    }
    return true;
} catch (const std::exception &) {
    return false;
}

bool Records::write(const Run &run, std::size_t deck, Phase waiting) const try {
    if (file.empty()) return true;
    // An unfinished room restarts from its entrance, so its gains are not kept.
    const Journal &log = run.midRoom() ? run.entry : run.journal;
    std::filesystem::create_directories(file.parent_path());
    const Json state = {{"kills", kills},
                        {"elites", elites},
                        {"damage", damage},
                        {"bossTime", bossTime},
                        {"run",
                         {{"stage", run.progress.stage},
                          {"deck", deck},
                          {"phase", int(waiting)},
                          {"shards", log.shards},
                          {"kills", log.kills},
                          {"elites", log.elites},
                          {"secrets", log.secrets},
                          {"level", log.level},
                          {"xp", log.xp},
                          {"rolls", log.rolls},
                          {"boons", log.boons},
                          {"bossTime", log.bossTime},
                          {"dealt", log.damage}}}};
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

void Records::submit(const Run &run) {
    const auto &log = run.journal;
    const double total = std::round(std::accumulate(log.damage.begin(), log.damage.end(), 0.));
    beaten = 0;
    if (log.kills > kills) {
        kills = log.kills;
        beaten |= Kills;
    }
    if (log.elites > elites) {
        elites = log.elites;
        beaten |= Elites;
    }
    if (total > damage) {
        damage = total;
        beaten |= Damage;
    }
    const int s = run.progress.stage - 1;
    if (run.phase == Phase::Artifacts && log.bossTime[s] > 0 &&
        (bossTime[s] == 0 || log.bossTime[s] < bossTime[s])) {
        bossTime[s] = log.bossTime[s];
        beaten |= Boss;
    }
}
} // namespace arena
