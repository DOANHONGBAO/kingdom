// The fight inside the first room of a stage, kept so that a closed game goes on where it stopped.
// Shots, blasts and pools are left out: the hero comes back with a moment of grace instead.
// The two boss rooms are never kept. Leaving must not be a way out of a boss fight.
#include "arena/Run.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace arena {
namespace {
using Json = nlohmann::json;
constexpr float grace = 3;
void need(bool ok) {
    if (!ok) throw std::runtime_error("The kept fight does not fit this game");
}
float number(const Json &j, float low, float high) {
    const float n = j.get<float>();
    need(std::isfinite(n));
    return std::clamp(n, low, high);
}
int whole(const Json &j, int low, int high) {
    const int n = j.get<int>();
    need(n >= low && n <= high);
    return n;
}
double tenth(float n) { return std::round(double(n) * 10) / 10; }
Json write(const std::vector<Pick> &picks) {
    Json list = Json::array();
    for (const Pick &p : picks)
        list.push_back({p.card, p.star});
    return list;
}
} // namespace

std::string Run::freeze() const {
    if (trial() || bossRoom() || !midRoom() || phase == Phase::Lost || player.hp <= 0) return {};
    Json foes = Json::array(), loot = Json::array(), stones = Json::array(), chests = Json::array();
    for (const Enemy &e : enemies) {
        if (e.hp <= 0 || e.kind == Kind::Boss || e.role != Enemy::Plain) continue;
        // By the name of its sprite, because the order of the breeds may change.
        foes.push_back({e.breed < 0 ? "" : breeds[e.breed].sprite, int(e.kind), int(e.affix), tenth(e.x), tenth(e.y), e.hp, e.maxHp,
                        e.speed, e.radius, e.power, e.wrath, e.small, e.sentinel, e.bulwark, e.bleed, e.bleedTime});
    }
    for (const Drop &d : drops)
        loot.push_back({tenth(d.x), tenth(d.y), tenth(d.age), d.chest});
    for (const Gem &g : gems)
        stones.push_back({tenth(g.x), tenth(g.y), g.value});
    for (const Supply &s : supplies)
        chests.push_back({tenth(s.x), tenth(s.y), s.magnet});
    const Journal &log = journal;
    Json j = {{"stage", progress.stage}, {"hero", hero}, {"phase", int(phase)}, {"ticks", ticks_}, {"kills", kills},
              {"cards", write(cards)}, {"spells", spells}, {"locked", {locked, lockedStar}},
              {"player", {tenth(player.x), tenth(player.y), player.hp, player.shield}},
              {"rest", {mend_, chip_, 0, shapeTime}},
              {"foes", foes}, {"drops", loot}, {"gems", stones}, {"supplies", chests},
              {"supply", {supplyTick_, supplyMagnet_}},
              {"fort", {int(fort.state), tenth(fort.x), tenth(fort.y)}},
              {"portal", {portalTick_, portal.open, tenth(portal.x), tenth(portal.y), portal.remaining}},
              {"journal", {{"shards", log.shards}, {"kills", log.kills}, {"elites", log.elites}, {"secrets", log.secrets},
                           {"level", log.level}, {"xp", log.xp}, {"rolls", log.rolls}, {"boons", log.boons}, {"damage", log.damage}}}};
    if (phase == Phase::Cards) j["offer"] = {{"cards", choices}, {"stars", stars}, {"dice", dice}, {"reroll", canReroll}};
    if (phase == Phase::Event) j["event"] = int(spellOffer);
    return j.dump();
}

bool Run::thaw(const std::string &kept) try {
    if (phase != Phase::Playing || trial() || bossRoom()) return false;
    // Everything is read and checked first, so a bad file leaves the room as it is: at its entrance.
    const Json j = Json::parse(kept);
    need(j.at("stage") == progress.stage && j.at("hero") == hero);
    const Phase was = Phase(j.at("phase").get<int>());
    need(was == Phase::Playing || was == Phase::Cards || was == Phase::Event);
    const int ticks = whole(j.at("ticks"), 0, limit_), fallen = whole(j.at("kills"), 0, 1 << 30);
    std::vector<Pick> deck;
    for (const auto &p : j.at("cards")) {
        deck.emplace_back(p.at(0).get<int>(), whole(p.at(1), 1, 4));
        need(troop(deck.back().card) || ownerOf(deck.back().card) >= 0 || (deck.back().card >= 3 && deck.back().card < 9));
    }
    need(deck.size() <= maxPicks);
    Spells held{};
    if (j.contains("spells")) j.at("spells").get_to(held);
    for (int n : held)
        need(n >= 0 && n <= maxSpells);
    modernize(deck, held); // Fights kept before the spells were spent.
    int saved = j.at("locked").at(0);
    const int savedStar = whole(j.at("locked").at(1), 1, 4);
    if (!canTake(saved)) saved = -1;

    const auto &log = j.at("journal");
    Journal now = journal;
    now.shards = whole(log.at("shards"), 0, 99999);
    now.kills = whole(log.at("kills"), 0, 1 << 30);
    now.elites = whole(log.at("elites"), 0, 1 << 30);
    now.secrets = whole(log.at("secrets"), 0, 1 << 30);
    now.level = whole(log.at("level"), 1, maxLevel);
    now.xp = whole(log.at("xp"), 0, 1 << 30);
    now.rolls = whole(log.at("rolls"), 0, maxLevel);
    log.at("boons").get_to(now.boons);
    for (int n : now.boons)
        need(n >= 0 && n <= 99);
    log.at("damage").get_to(now.damage);
    now.damage.resize(catalog.size()+1);
    for (double n : now.damage)
        need(n >= 0);

    std::vector<Enemy> foes;
    for (const auto &f : j.at("foes")) {
        Enemy e;
        const std::string sprite = f.at(0);
        if (!sprite.empty()) {
            const auto at = std::find_if(breeds.begin(), breeds.end(), [&](const Breed &b) { return b.sprite == sprite; });
            if (at == breeds.end()) continue; // A later version has dropped this one.
            e.breed = int(at - breeds.begin());
        }
        e.kind = Kind(whole(f.at(1), 0, int(Kind::Shooter)));
        e.affix = Affix(whole(f.at(2), 0, int(Affix::Caller)));
        e.id = int(foes.size()) + 1;
        e.radius = number(f.at(8), 4, 80);
        e.x = number(f.at(3), left + e.radius, right - e.radius);
        e.y = number(f.at(4), top + e.radius, bottom - e.radius);
        e.maxHp = number(f.at(6), .01f, 1e9f);
        e.hp = number(f.at(5), .01f, e.maxHp);
        e.speed = number(f.at(7), 1, 2000);
        e.power = number(f.at(9), 0, 100);
        e.wrath = whole(f.at(10), 0, 1 << 30);
        e.small = f.at(11);
        e.sentinel = f.at(12);
        if (escort(e) == Trait::Guard) {
            e.maxBulwark = e.maxHp * escorts_.shield;
            e.bulwark = f.size() > 13 ? number(f.at(13), 0, e.maxBulwark) : e.maxBulwark; // Absent in older saves.
        }
        e.bleed = f.size() > 14 ? whole(f.at(14), 0, traits_.bleedMax) : 0;
        e.bleedTime = f.size() > 15 ? number(f.at(15), 0, traits_.bleedSeconds) : 0;
        if (e.bleed <= 0 || e.bleedTime <= 0) {
            e.bleed = 0;
            e.bleedTime = 0;
        }
        e.cooldown = 1 + .3f * float(foes.size() % 8); // Not all at once.
        foes.push_back(e);
    }
    need(foes.size() <= 1000);
    std::vector<Drop> loot;
    for (const auto &d : j.at("drops"))
        loot.push_back({number(d.at(0), left, right), number(d.at(1), top, bottom), number(d.at(2), 0, 60), d.at(3)});
    std::vector<Gem> stones;
    for (const auto &g : j.at("gems"))
        stones.push_back({number(g.at(0), left, right), number(g.at(1), top, bottom), whole(g.at(2), 0, 1 << 24)});
    std::vector<Supply> chests;
    for (const auto &s : j.at("supplies"))
        chests.push_back({number(s.at(0), left, right), number(s.at(1), top, bottom), s.at(2)});
    need(loot.size() <= 1000 && stones.size() <= 1000 && chests.size() <= 10);
    Fort keep;
    keep.state = FortState(whole(j.at("fort").at(0), 0, int(FortState::Cleared)));
    keep.x = number(j.at("fort").at(1), left, right);
    keep.y = number(j.at("fort").at(2), top, bottom);
    keep.guards = int(std::count_if(foes.begin(), foes.end(), [](const Enemy &e) { return e.sentinel; }));
    if (keep.state == FortState::Fighting && !keep.guards) keep.state = FortState::Sealed;
    const auto &gate = j.at("portal");
    const int gateTick = gate.at(0);
    const Portal door{number(gate.at(2), left, right), number(gate.at(3), top, bottom), number(gate.at(4), 0, 600), gate.at(1)};
    const int supply = j.at("supply").at(0);
    const bool magnet = j.at("supply").at(1);
    const float x = number(j.at("player").at(0), left + 20, right - 20), y = number(j.at("player").at(1), top + 20, bottom - 20),
                hp = number(j.at("player").at(2), .01f, 1e6f), shield = number(j.at("player").at(3), 0, 1e6f);
    std::array<float, 4> rest{};
    for (int i = 0; i < 4; ++i)
        rest[i] = number(j.at("rest").at(i), 0, 1000);
    std::array<int, 3> cardsShown{}, starsShown{1, 1, 1}, thrown{};
    bool again = false;
    if (was == Phase::Cards) {
        const auto &offer = j.at("offer");
        offer.at("cards").get_to(cardsShown);
        offer.at("stars").get_to(starsShown);
        offer.at("dice").get_to(thrown);
        again = offer.at("reroll");
        for (int i = 0; i < 3; ++i)
            need(starsShown[i] >= 1 && starsShown[i] <= 4 && thrown[i] >= 1 && thrown[i] <= 6);
        if (!std::all_of(cardsShown.begin(),cardsShown.end(),troop)) cardsShown = {3, 4, 5}; // An older offer had a spell and a skill in it. The stars stay.
    }
    Spell gift{};
    if (was == Phase::Event) { // It was one of four secret rooms once, with a blessing in it.
        const auto &event = j.at("event");
        gift = Spell(event.is_array() ? event.at(1).get<int>() & 3 : whole(event, 0, spellCount - 1));
    }

    // The room is built once more with the present deck and level, and still remembers its entrance.
    const Journal door0 = entry;
    const Deck deck0 = entryDeck_;
    cards = std::move(deck);
    spells = held;
    locked = saved;
    lockedStar = savedStar;
    journal = std::move(now);
    if (journal.level >= maxLevel) journal.xp = 0;
    else journal.xp = std::min(journal.xp, xpNeeded() - 1);
    beginRoom();
    entry = door0;
    entryDeck_ = deck0;
    ticks_ = ticks;
    elapsed = float(ticks_) / 60.f;
    kills = fallen;
    player.x = x;
    player.y = y;
    player.hp = std::min(hp, player.maxHp);
    player.shield = std::min(shield, player.maxShield);
    player.invulnerable = grace;
    mend_ = rest[0];
    chip_ = rest[1];
    shapeTime = std::min(rest[3], shapeSpan); // The third number was the bar of the item, now unused.
    for (std::size_t i = 0; i < allies.size(); ++i) {
        const Vec at = station(int(i));
        allies[i].x = at.x;
        allies[i].y = at.y;
    }
    nextId_ = int(foes.size()) + 1;
    enemies = std::move(foes);
    for (auto &e : enemies)
        e.facing = std::atan2(player.y - e.y, player.x - e.x);
    drops = std::move(loot);
    gems = std::move(stones);
    supplies = std::move(chests);
    supplyTick_ = supply;
    supplyMagnet_ = magnet;
    fort = keep;
    portal = door;
    portalTick_ = gateTick;
    if (was == Phase::Cards) {
        rolled = true; // Only a level brings cards in the middle of a room.
        choices = cardsShown;
        stars = starsShown;
        dice = thrown;
        canReroll = again;
    }
    spellOffer = gift;
    phase = was;
    return true;
} catch (const std::exception &) {
    return false;
}
} // namespace arena
