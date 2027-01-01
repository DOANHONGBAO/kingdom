// Which music plays when, and that every named file is there. Needs no sound device.
#include "arena/Run.hpp"
#include "arena/Score.hpp"
#include "arena/Signature.hpp"
#include "arena/Settings.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
#include <stdexcept>
using namespace arena;
namespace fs = std::filesystem;
namespace {
int checks = 0;
void check(bool ok, const std::string &what) {
    ++checks;
    if (!ok) throw std::runtime_error(what);
}
std::string slurp(const fs::path &p) {
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}
bool rejects(const fs::path &file, const std::string &content) {
    std::ofstream(file) << content;
    try {
        Score broken(file);
    } catch (const std::exception &) {
        return true;
    }
    return false;
}
} // namespace
int main(int argc, char **argv) try {
    const fs::path root = argc > 1 ? argv[1] : ".";
    for (int h = 0; h < Run::heroCount; ++h) {
        Cue event{h == 3 ? Cue::Stab : Run::melee(h) ? Cue::Slash : Cue::Shot};
        event.card = Run::heroCard(h);
        check(heroStrike(event,h) && soldierStrike(event) == -1, "Missing signature");
        check(!heroStrike(event,(h+1)%Run::heroCount), "Wrong hero");
        event.minor = true;
        check(heroStrike(event,h) == (h==6), "Only turret fire gets a minor signature");
        event.hostile = true;
        check(!heroStrike(event,h), "Enemy signature");
    }
    for (int card : {3,4,5}) {
        Cue ally{card == 5 ? Cue::Slash : Cue::Shot};
        ally.card = card;
        check(soldierStrike(ally)==card-3, "Wrong ally");
        ally.type = Cue::Hit;
        check(soldierStrike(ally)==-1, "Duplicate on impact");
    }
    for (const auto name : {"bow","dawn","inferno","twin","thunder","siphon","cannon",
                            "forest-step","charge","flame-step","vanish","storm-step","swarm","jet",
                            "scout","mortar","guard"}) {
        const auto wav = slurp(root / "assets_custom/sfx" / (std::string(name)+".wav"));
        check(wav.size()>1024 && wav.starts_with("RIFF") && wav.substr(8,4)=="WAVE", name);
    }
    const Score score(root / "data/music.json");
    const auto credits = slurp(root / "assets_cc0/music/README.md");
    std::set<std::string> listed;
    for (const auto &[key, track] : score.tracks()) {
        check(slurp(root / "assets_cc0/music" / track.file).starts_with("OggS"), "Not an Ogg file: " + track.file);
        check(credits.find(track.file) != std::string::npos, "No credit for " + track.file);
        check(track.gain > 0 && track.gain <= 1.5f, "Odd gain for " + key);
        listed.insert(track.file);
    }
    for (const auto &entry : fs::directory_iterator(root / "assets_cc0/music"))
        if (entry.path().extension() == ".ogg")
            check(listed.contains(entry.path().filename().string()), "Unused music: " + entry.path().filename().string());

    Run r(root / "data", 7);
    check(score.pick(r, true) != score.pick(r, false), "The hall has music of its own");
    std::set<std::string> bosses;
    for (int stage = 1; stage <= 3; ++stage) {
        std::string room;
        for (int number = 1; number <= Run::lastRoom; ++number) {
            r.menu();
            r.progress.stage = stage;
            r.progress.bestRoom = number - 1;
            check(r.resume({}, number), "Cannot enter the room");
            const auto playing = score.pick(r, false);
            if (number < Run::lastRoom) {
                room = playing;
                r.phase = Phase::Cards;
                check(score.pick(r, false) == playing, "A level-up keeps the music");
                r.phase = Phase::Event;
                check(score.pick(r, false) != playing, "A secret room has its own");
            } else {
                check(playing != room, "The main boss has its own");
                bosses.insert(playing);
                r.phase = Phase::Lost;
                check(score.pick(r, false) != playing, "Defeat ends the boss music");
                r.phase = Phase::Artifacts;
                check(score.pick(r, false) != playing, "So does victory");
            }
        }
    }
    check(bosses.size() == 3, "Three bosses, three themes");
    r.phase = Phase::Playing;
    r.progress.stage = 9; // A stage added without music.
    check(score.tracks().contains(score.pick(r, false)), "Later stages borrow music");

    const auto scratch = fs::temp_directory_path() / ("kingdom-music-" + std::to_string(std::random_device{}()));
    fs::create_directories(scratch);
    check(rejects(scratch / "a.json", "{"), "Malformed list");
    check(rejects(scratch / "b.json", R"({"tracks":{},"title":"none"})"), "Unknown track");
    Settings s;
    s.file = scratch / "settings.json";
    const int usual = s.music;
    const int usualEffects = s.effects;
    std::ofstream(s.file) << R"({"fullscreen":true,"rate":2})"; // Written before there was music.
    s.read();
    check(s.fullscreen && s.rate == 2 && s.music == usual && s.effects == usualEffects, "Old settings");
    s.music = 0;
    s.effects = 3;
    check(s.write(), "Write settings");
    Settings again;
    again.file = s.file;
    again.read();
    check(again.music == 0 && again.effects == 3 && again.rate == 2, "Independent volume is kept");
    std::ofstream(s.file) << R"({"music":11,"effects":-1})";
    Settings odd;
    odd.file = s.file;
    odd.read();
    check(odd.music == usual && odd.effects == usualEffects, "Volume out of range");
    fs::remove_all(scratch);
    std::cout << "Passed " << checks << " music checks\n";
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
