#include "arena/Records.hpp"
#include <tuple>
#include "arena/Run.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <numbers>
#include <nlohmann/json.hpp>

namespace arena {
namespace {
constexpr float dt = 1.f / 60.f;
constexpr float circle = 2 * std::numbers::pi_v<float>;
constexpr std::size_t maxCorpses = 30; // Warnings on the field before corpses stop adding theirs.

// Spelled out, because the standard distributions may differ between compilers.
struct Dealer {
    std::mt19937 rng;
    int below(int n) { return int(rng() % unsigned(n)); }
};
} // namespace

void Run::readModes(const nlohmann::json &cfg) {
    const auto &m = cfg.at("modes");
    auto number = [&](const char *group, const char *field) {
        const float value = m.at(group).at(field).get<float>();
        if (!(value > 0 && std::isfinite(value) && value <= 1000))
            throw std::runtime_error(std::string("Invalid mode value: ") + field);
        return value;
    };
    trial_ = {number("eclipse", "enemy_hp"),  number("eclipse", "enemy_damage"),
              number("rush", "heal"),         number("endless", "heal"),
              number("endless", "wave_hp"),    number("endless", "wave_damage"),
              int(number("rush", "level")),   int(number("rush", "level_step")),
              int(number("rush", "rolls")),   int(number("rush", "rolls_next")),
              int(number("endless", "seconds")), int(number("endless", "rolls")),
              int(number("endless", "boss_rolls")), int(number("endless", "start_rolls")),
              number("endless", "boss_hp"),   number("endless", "boss_damage"),
              number("rush", "boss_hp"),      number("rush", "boss_damage")};
    roomTicks_ = limit_;
}

DailyPlan Run::daily(int date) const {
    Dealer deal{std::mt19937(unsigned(date) * 2654435761u)};
    DailyPlan p;
    p.date = date;
    p.hero = deal.below(heroCount);
    // One soldier, then a spell or a skill of the day's hero.
    p.cards = {3 + deal.below(3), 6 + deal.below(5)};
    if (p.cards[1] > 8) p.cards[1] = heroCard(p.hero, p.cards[1] - 8);
    p.artifact = 9 + deal.below(6);
    while (std::popcount(p.laws) < 2)
        p.laws |= 1u << deal.below(lawCount);
    p.weapon = 1 + deal.below(int(Weapon::Frost));
    return p;
}

bool Run::enter(Mode next, int who, int date) {
    if (phase != Phase::Menu || mode != Mode::Campaign || next == Mode::Campaign || (next != Mode::Daily && !heroOpen(who)))
        return false;
    parked_ = {progress, journal, entry, deck(), hero, weapon};
    mode = next;
    plan = next == Mode::Daily ? daily(date) : DailyPlan{};
    hero = next == Mode::Daily ? plan.hero : who;
    if (next == Mode::Daily) { // Nobody brings upgrades, so scores compare.
        progress = {};
        progress.style = parked_.progress.style;
        progress.artifacts = {plan.artifact};
        weapon = Weapon(plan.weapon);
    }
    progress.eclipse = progress.curses = 0; // Pacts bind the campaign only.
    beginTrial();
    return true;
}

void Run::beginTrial() {
    phase = Phase::Menu;
    journal = entry = {};
    cards.clear();
    banned.clear();
    locked = -1;
    kills = wave = lap = drafts_ = 0;
    clock = 0;
    progress.stage = 1;
    progress.bestRoom = 0;
    room = mode == Mode::Rush ? lastRoom : 1;
    if (mode == Mode::Rush) {
        journal.level = std::min(maxLevel, trial_.level);
        journal.rolls = trial_.rolls;
    } else
        journal.rolls = trial_.startRolls;
    if (mode == Mode::Daily) {
        cards.assign(plan.cards.begin(), plan.cards.end());
        rng_.seed(unsigned(plan.date));
        fate_.seed(unsigned(plan.date) ^ 0x9e3779b9u);
        mapRng_.seed(unsigned(plan.date) ^ 0x51f15eedu);
        herd_.seed(unsigned(plan.date) ^ 0xbcb1cd5du);
        brawl_.seed(unsigned(plan.date) ^ 0x2545f491u);
    }
    beginRoom();
}

// The campaign comes back exactly as it was before the trial.
void Run::unpark() {
    if (mode == Mode::Campaign) return;
    mode = Mode::Campaign;
    laws = 0;
    progress = parked_.progress;
    journal = parked_.journal;
    entry = parked_.entry;
    cards = parked_.deck.cards;
    banned = parked_.deck.banned;
    locked = parked_.deck.locked;
    lockedStar = parked_.deck.lockedStar;
    hero = parked_.hero;
    weapon = parked_.weapon;
}

// A trial has no chests between its rooms. Health and cards go straight on.
void Run::nextWave() {
    sweep();
    const bool fell = finalRoom();
    if (mode == Mode::Rush && progress.stage == stages()) {
        ++wave;
        phase = Phase::Victory;
        return;
    }
    clock += elapsed;
    ++wave;
    const float left = player.hp / player.maxHp;
    if (fell && progress.stage == stages())
        ++lap; // The last stage repeats, stronger each time.
    else if (fell)
        ++progress.stage;
    if (mode == Mode::Rush) {
        const int level = std::min(maxLevel, trial_.level + trial_.levelStep * (progress.stage - 1));
        journal.level = std::max(journal.level, level);
        if (journal.level == maxLevel) journal.xp = 0;
        journal.rolls += trial_.rollsNext;
    } else {
        room = fell ? 1 : room + 1;
        journal.rolls += fell ? trial_.bossRolls : trial_.nightRolls;
    }
    const unsigned before = laws;
    beginRoom();
    player.hp = player.maxHp * std::min(1.f, left + (mode == Mode::Rush ? trial_.rushHeal : trial_.nightHeal));
    if (const unsigned added = laws & ~before) {
        const auto &law = lawInfo[std::countr_zero(added)];
        announce(std::string("Luật mới, ") + law.name + ": " + law.text);
    } else if (mode != Mode::Rush)
        announce("Đêm " + std::to_string(wave + 1));
}

// Called by beginRoom before anything is spawned.
void Run::beginLaws() {
    const bool night = mode == Mode::Endless || mode == Mode::Daily;
    limit_ = night && !bossRoom() ? trial_.seconds * 60 : roomTicks_;
    duration = limit_ / 60.f;
    const int known = night ? std::min(lawCount, wave / lastRoom) : mode == Mode::Campaign ? progress.eclipse : 0;
    laws = ((1u << known) - 1) | (mode == Mode::Daily ? plan.laws : 0);
    // Nights compound, so every deck meets its match in the end.
    toughness_ = night ? std::pow(1 + trial_.waveHp, float(wave)) : 1 + trial_.hp * float(progress.eclipse);
    menace_ = 1 + (night ? trial_.waveDamage * float(wave) : trial_.damage * float(progress.eclipse));
    if (trial() && bossRoom()) { // Decks are smaller here than in a campaign, so its bosses are scaled to them.
        toughness_ *= night ? trial_.bossHp : trial_.rushHp;
        menace_ *= night ? trial_.bossDamage : trial_.rushDamage;
    }
    meteorClock_ = 5;
    raged_ = risen_ = false;
}

void Run::tickLaws() {
    if (law(Law::Meteors) && (meteorClock_ -= dt) <= 0) {
        meteorClock_ = 5;
        // Aimed at where the hero is heading, so standing still or turning back is the way out.
        const float ahead = player.moving ? player.speed * warningTime_ * .8f : 0, turn = chance(0, circle);
        const Vec at{player.x + direction_.x * ahead, player.y + direction_.y * ahead};
        const float power = stats_[0].damage * 1.5f * (1 + stageDamage_ * float(progress.stage - 1));
        for (int i = 0; i < 4; ++i) {
            const float r = i ? 125.f : 0.f, a = turn + circle * float(i) / 3, time = warningTime_ + .1f * float(i);
            warnings.push_back({at.x + r * std::cos(a), at.y + r * std::sin(a), 66, time, time, power});
        }
    }
    const Enemy *big = law(Law::Fury) && bossRoom() ? boss() : nullptr;
    if (!big || big->hp <= 0) return;
    if (big->daze <= 0) bossClock_ -= .4f * dt;
    if (!raged_ && big->hp < big->maxHp * .5f) {
        raged_ = true;
        const auto affix = Affix(1 + pick(3)); // spawnElite may move the enemies, so big ends here.
        spawnElite(affix);
        announce(std::string("Boss gọi ") + affixNames[int(affix)] + " tới trợ chiến!");
    }
}

// Before the dead leave the field.
void Run::secondLife() {
    if (!law(Law::SecondLife) || !bossRoom() || risen_) return;
    for (auto &e : enemies)
        if (e.kind == Kind::Boss && e.hp <= 0) {
            risen_ = true;
            e.hp = e.maxHp * .4f;
            e.burn = e.burnPower = e.chill = e.slow = 0;
            e.speed *= 1.15f;
            bossClock_ = 1;
            effects.push_back({e.x, e.y, 190, .6f, .6f, true});
            cue({Cue::Cast, e.x, e.y, 1, 0, e.radius, -1, true});
            announce("Boss đứng dậy lần nữa!");
            return;
        }
}

void Run::leaveCorpse(const Enemy &e) {
    if (!law(Law::Corpses) || e.kind == Kind::Boss || e.ward || warnings.size() >= maxCorpses || pick(3)) return;
    const float power = stats_[0].damage * (1 + stageDamage_ * float(progress.stage - 1));
    warnings.push_back({e.x, e.y, 60, .9f, .9f, power});
}

int Run::score() const {
    const int bosses = mode == Mode::Rush ? wave : wave / lastRoom;
    return journal.kills * 10 + journal.elites * 150 + bosses * 2000 + int(survived()) * 5;
}

using Json = nlohmann::json;

bool Board::read() {
    if (parse()) return true;
    keepCopy(file);
    return false;
}

bool Board::parse() try {
    if (file.empty() || !std::filesystem::exists(file)) return true;
    std::ifstream in(file);
    const auto j = Json::parse(in);
    Board next;
    next.file = file;
    for (auto [key, list, most] : {std::tuple{"rush", &next.rush, kept}, {"endless", &next.endless, kept}, {"daily", &next.daily, days}}) {
        for (const auto &row : j.at(key)) {
            Result r{row.at("hero"), row.at("date"), row.at("kills"), row.at("waves"), row.at("score"), row.at("tries"), row.at("time")};
            if (r.hero < 0 || r.hero >= Run::heroCount || r.date < 0 || r.kills < 0 || r.waves < 0 || r.score < 0 || r.tries < 0 ||
                !(r.time >= 0 && r.time < 1e7f))
                return false;
            list->push_back(r);
        }
        if (list->size() > most) list->resize(most);
    }
    *this = std::move(next);
    return true;
} catch (const std::exception &) {
    return false;
}

bool Board::write() const try {
    if (file.empty()) return true;
    std::filesystem::create_directories(file.parent_path());
    Json state;
    for (auto [key, list] : {std::pair{"rush", &rush}, {"endless", &endless}, {"daily", &daily}}) {
        state[key] = Json::array();
        for (const Result &r : *list)
            state[key].push_back({{"hero", r.hero}, {"date", r.date}, {"kills", r.kills}, {"waves", r.waves},
                                  {"score", r.score}, {"tries", r.tries}, {"time", r.time}});
    }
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

const Result *Board::day(int date) const {
    const auto at = std::find_if(daily.begin(), daily.end(), [&](auto &r) { return r.date == date; });
    return at == daily.end() ? nullptr : &*at;
}

void Board::submit(const Run &run, int date) {
    rank = -1;
    if (run.mode == Mode::Campaign) return;
    Result now{run.hero, date, run.journal.kills, run.wave, run.score(), 1, run.survived()};
    if (run.mode == Mode::Daily) {
        now.date = run.plan.date; // The day it was started on, also past midnight.
        auto at = std::find_if(daily.begin(), daily.end(), [&](auto &r) { return r.date <= now.date; });
        if (at != daily.end() && at->date == now.date) {
            now.tries = at->tries + 1;
            if (now.score > at->score) {
                rank = 0;
                *at = now;
            } else
                at->tries = now.tries;
        } else {
            rank = 0;
            daily.insert(at, now);
            if (daily.size() > days) daily.pop_back();
        }
        return;
    }
    const bool fast = run.mode == Mode::Rush;
    if (fast && run.phase != Phase::Victory) return; // Only a full rush has a time.
    auto &list = fast ? rush : endless;
    const auto at = std::find_if(list.begin(), list.end(), [&](auto &r) { return fast ? now.time < r.time : now.time > r.time; });
    const int place = int(at - list.begin());
    if (place >= int(kept)) return;
    list.insert(at, now);
    if (list.size() > kept) list.pop_back();
    rank = place;
}
} // namespace arena
