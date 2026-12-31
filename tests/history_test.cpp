// The list of past runs: what is written, when, and what a closed game leaves behind.
#include "arena/History.hpp"
#include "arena/Run.hpp"

#include <fstream>
#include <iostream>
#include <random>

namespace {
using namespace arena;
namespace fs = std::filesystem;
int failures = 0;
void rule(bool ok, const char *text) {
    if (!ok) ++failures;
    std::cout << (ok ? "ok    " : "FAIL  ") << text << '\n';
}
void die(Run &run) {
    for (int i = 0; i < 600 && run.phase == Phase::Playing; ++i) {
        run.player.hp = 0;
        run.tick();
    }
}
} // namespace

int main(int, char **argv) {
    const fs::path folder = fs::temp_directory_path() / ("kingdom-history-" + std::to_string(std::random_device{}()));
    fs::create_directories(folder);
    const fs::path file = folder / "arena-history.json";
    const auto load = [&] {
        History h;
        h.file = file;
        rule(h.read(), "The file reads back");
        return h;
    };
    Run run(argv[1], 7);
    History h;
    h.file = file;
    rule(!h.follow(run, 0, 100) && h.runs.empty() && !h.going(), "The hall is not a run");
    run.start();
    rule(h.follow(run, 0, 1000) && h.runs.size() == 1 && h.going() && h.write(), "A run is written as soon as it begins");
    rule(!h.follow(run, 4, 1004) && h.follow(run, 7, 1011), "A fight is written every ten seconds");
    run.journal.kills = 25;
    run.journal.level = 6;
    h.follow(run, 10, 1021);
    h.write();

    // The page closes in the middle of the first room and opens again.
    History again = load();
    rule(again.going() && again.runs[0].kills == 25 && again.runs[0].time == 21 && again.runs[0].begun == 1000, "A closed game keeps the run so far");
    run.menu();
    again.follow(run, 0, 2000);
    run.start();
    again.follow(run, 5, 2005);
    rule(again.runs.size() == 1 && again.runs[0].kills == 25 && again.runs[0].level == 6 && again.runs[0].time == 26,
         "Going on keeps the same entry and the furthest totals");
    die(run);
    rule(run.phase == Phase::Lost && again.follow(run, 0, 2010) && again.runs[0].falls == 1 && again.going(), "A fall counts and the campaign stays open");
    again.follow(run, 0, 2011);
    rule(again.runs[0].falls == 1, "A fall counts once");

    // A trial beside the campaign.
    run.menu();
    again.follow(run, 0, 2012);
    rule(run.enter(Mode::Endless, 0, 0), "A trial begins");
    while (run.phase == Phase::Cards) run.choose(0);
    again.follow(run, 3, 3000);
    rule(again.runs.size() == 2 && again.runs[0].mode == Mode::Endless && again.going(), "A trial has its own entry");
    again.write();
    History closed = load();
    rule(closed.runs[0].outcome == Outcome::Left && closed.runs[1].outcome == Outcome::Open, "A closed game ends the trial, not the campaign");
    die(run);
    again.follow(run, 0, 3010);
    rule(run.phase == Phase::Lost && again.runs[0].outcome == Outcome::Lost, "A lost trial is over");
    run.start();
    while (run.phase == Phase::Cards) run.choose(0);
    again.follow(run, 1, 3020);
    rule(again.runs.size() == 3, "Playing a trial again is a new entry");
    run.menu();
    rule(again.follow(run, 0, 3030) && again.runs[0].outcome == Outcome::Left, "Leaving a trial ends it");

    again.abandon();
    rule(!again.going() && again.runs[2].outcome == Outcome::Left, "A new campaign closes the old one");
    run.start();
    again.follow(run, 1, 4000);
    run.phase = Phase::Victory;
    rule(again.follow(run, 0, 4001) && again.runs[0].outcome == Outcome::Won && !again.going(), "Victory closes the campaign");
    rule(!again.follow(run, 0, 4002) && again.runs.size() == 4, "The victory screen adds nothing");

    // Giving up after a defeat.
    run.menu();
    run.newCampaign();
    run.start();
    again.follow(run, 1, 4100);
    die(run);
    again.follow(run, 0, 4101);
    rule(run.phase == Phase::Lost && again.going(), "A defeat alone leaves the campaign open");
    again.abandon(Outcome::Lost);
    run.menu();
    run.newCampaign();
    rule(again.follow(run, 0, 4102) && !again.going() && again.runs[0].outcome == Outcome::Lost && again.runs[0].falls == 1, "Giving up closes the campaign as lost");

    // The oldest finished runs make room, never the campaign under way.
    History full;
    full.file = file;
    full.runs.assign(History::kept, Session{});
    for (std::size_t i = 0; i + 1 < full.runs.size(); ++i) full.runs[i].outcome = Outcome::Lost;
    full.runs[0].mode = Mode::Rush;
    run.phase = Phase::Menu;
    run.enter(Mode::Endless, 0, 0);
    while (run.phase == Phase::Cards) run.choose(0);
    full.follow(run, 1, 5000);
    rule(full.runs.size() == History::kept && full.going() && full.runs[0].mode == Mode::Endless, "The list stays short and keeps the open campaign");

    std::ofstream(file) << "{\"runs\": [{\"hero\": 99}]}";
    History broken;
    broken.file = file;
    rule(!broken.read() && broken.runs.empty() && fs::exists(fs::path(file) += ".bak"), "A damaged file is set aside");
    fs::remove_all(folder);
    std::cout << failures << " failures\n";
    return failures != 0;
}
