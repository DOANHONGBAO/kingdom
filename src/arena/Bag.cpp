// The bag: everything the player holds now. Hero, soldiers, spells, artifacts, blessings.
#include "Bag.hpp"
#include "Skin.hpp"
#include "Views.hpp"
#include <algorithm>
#include <cmath>
namespace arena {
namespace {
const Color gold = rgb(0xffcc67), paper = rgb(0xfff3d8), ink = rgb(0x181827), soft = rgb(0xc4c2d8),
            dim = rgb(0x4a465f), shadow = rgb(0x100f1f), mint = rgb(0x74ebce);
const std::array<Color, 4> accents{mint, rgb(0x97c8ff), rgb(0xf29eff), gold}; // By category.
std::string num(int n) { return std::to_string(n); }
struct Entry {
    int id{};     // Catalog index, or a blessing when boon is set.
    bool boon{};
    Rectangle box{};
};
std::string nameOf(const Run &r, int id) {
    const Card &card = r.catalog[id];
    if (id == Run::heroCard(r.hero) && (r.form() || r.shifted())) return r.title();
    return r.evolved(id) && !card.evolvedName.empty() ? card.evolvedName : card.name;
}
int spellsHeld(const Run &r, int card) {
    for (int i = 0; i < spellCount; ++i)
        if (Run::spellCard(Spell(i)) == card) return r.spells[std::size_t(i)];
    return 0;
}
} // namespace

// The element rules plug in here.
std::optional<ElementTag> elementOf(const Run &r, int card) {
    const Element e = r.element(card);
    if (e == Element::None || r.catalog[card].category == Category::Artifact) return std::nullopt;
    const ElementInfo &info = elementInfo[int(e)];
    return ElementTag{info.name, std::string(info.effect) + (r.kindred(card) ? ". Cùng hệ với anh hùng: mạnh hơn." : "."),
                      elementColor(e), e};
}

bool Views::bagAllowed() const {
    return !options && !skills && !choosing && !armoryOpen && !goalsOpen && !trialsOpen && !(r.phase == Phase::Menu && front) &&
           !(r.phase == Phase::Cards && rolling > 0);
}

void Views::bagButton(Rectangle b) {
    if (button(b, "")) bagOpen = true;
    const bool wide = b.width > 120;
    const float x = b.x + (wide ? 28 : b.width / 2 - 11), y = b.y + b.height / 2;
    art.draw("bagicon", {x, y}, 26);
    if (wide) text("Túi đồ", x + 20, y, 18, paper, 0);
    keycap("B", b.x + b.width - (wide ? 24 : 16), y);
}

void Views::bag() {
    // In the hall the deck lives in the save, so lend it to the run while this frame is drawn.
    const bool hall = r.phase == Phase::Menu;
    std::vector<Pick> deck = hall ? save.picks : std::vector<Pick>{};
    Spells magic = save.spells;
    if (hall) {
        std::swap(r.cards, deck);
        std::swap(r.spells, magic);
    }

    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .92f));
    panel({40, 20, 1200, 680}, gold, ink);
    const float half = measure("TÚI ĐỒ", 38) / 2;
    text("TÚI ĐỒ", 640, 62, 38, gold);
    art.draw("bagicon", {640 - half - 34, 60}, 36);
    const std::string purse = num(r.journal.shards), coins = num(r.progress.points);
    text(coins + " xu", 1196, 64, 19, paper, 2);
    const float left = 1196 - measure(coins + " xu", 19) - 18;
    art.coin({left, 64}, 2);
    text(purse + " vàng", left - 30, 64, 19, paper, 2);
    art.shard({left - 48 - measure(purse + " vàng", 19), 64}, 2);

    // Six columns, with a wider gap in the middle.
    static constexpr float cell = 92;
    auto slot = [&](int col, float y) {
        return Rectangle{72 + col * 104.f + (col > 2 ? 28 : 0), y, cell, cell};
    };
    std::vector<Entry> entries;
    auto heading = [&](const std::string &name, const std::string &count, int col, float y, Color c) {
        const float x = slot(col, y).x;
        skin::stud(x + 6, y - 15, 2, c);
        text(name, x + 20, y - 15, 17, c, 0);
        text(count, x + 300, y - 15, 16, soft, 2);
    };
    // Held cards come first, then empty sockets.
    auto row = [&](const std::vector<int> &all, int col, int sockets, float y) {
        int used = 0;
        for (int c : all)
            if (r.count(c)) entries.push_back({c, false, slot(col + used++, y)});
        for (; used < sockets; ++used) {
            const Rectangle b = slot(col + used, y);
            skin::frame(b, dim, rgb(0x1d1c2c), rgb(0x1d1c2c), false);
            skin::diamond(b.x + cell / 2, b.y + cell / 2, 2, dim);
        }
    };
    // Read the cards from the catalog, so new heroes and cards appear without changes here.
    const int self = Run::heroCard(r.hero);
    auto of = [&](Category kind) {
        std::vector<int> all;
        for (int c = 0; c < int(r.catalog.size()); ++c)
            if (r.catalog[c].category == kind && r.shapeOf(c) < 0) all.push_back(c); // Special items belong to the hero.
        return all;
    };
    const auto troops = of(Category::Troop), relics = of(Category::Artifact);
    auto copies = [&](int c) {
        const Stock held = r.stock(c);
        return held[0] + held[1] + held[2] + held[3];
    };
    int owned = 0;
    for (int c : troops)
        owned += copies(c);
    constexpr std::array<float, 3> rows{146, 306, 466};
    heading("ANH HÙNG", "", 0, rows[0], mint);
    entries.push_back({self, false, {72, rows[0], 300, cell}});
    heading("LÍNH", num(std::min(owned, r.maxSoldiers)) + "/" + num(r.maxSoldiers) + " ra trận", 0, rows[1], accents[1]);
    int index = 0;
    for (int id : troops)
        if (r.count(id)) {
            entries.push_back({id,false,{72.f+61*(index%5),rows[1]+61*(index/5),57,57}});
            ++index;
        }
    heading("PHÉP", "Phím 1 đến 4", 3, rows[1], accents[2]);
    for (int i = 0; i < spellCount; ++i)
        entries.push_back({Run::spellCard(Spell(i)), false, {slot(3, 0).x + 76 * float(i), rows[1], 70, cell}});
    heading("CỔ VẬT", "", 0, rows[2], gold);
    text(num(int(r.progress.artifacts.size())) + "/" + num(int(relics.size())), slot(5, 0).x + cell, rows[2] - 15, 16, soft, 2);
    row(relics, 0, 6, rows[2]);
    heading("PHƯỚC LÀNH", "", 3, rows[0], rgb(0xb48cff));
    const float start = slot(3, 0).x;
    float at = start;
    for (int i = 0; i < boonCount; ++i)
        if (r.journal.boons[i]) {
            entries.push_back({i, true, {at, rows[0], 56, 60}});
            at += 61;
        }
    if (at == start) text("Nhặt rương vàng để nhận phước lành.", start, rows[0] + 24, 17, soft, 0);

    // Choose with the mouse or the arrows. The nearest entry in that direction wins.
    auto same = [](const Entry &a, const Entry &b) { return a.id == b.id && a.boon == b.boon; };
    int now = 0;
    for (int i = 0; i < int(entries.size()); ++i)
        if (same(entries[i], {bagCard, bagBoon, {}})) now = i;
    const int dx = IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT), dy = IsKeyPressed(KEY_DOWN) - IsKeyPressed(KEY_UP);
    if (dx || dy) {
        auto mid = [](const Rectangle &b) { return Vector2{b.x + std::min(b.width, cell) / 2, b.y + b.height / 2}; };
        const Vector2 from = mid(entries[now].box);
        int best = now;
        float least = 1e9f;
        for (int i = 0; i < int(entries.size()); ++i) {
            const Vector2 to = mid(entries[i].box);
            const float x = to.x - from.x, y = to.y - from.y, ahead = dx ? x * dx : y * dy,
                        aside = std::abs(dx ? y : x);
            if (ahead < 20 || (dx && aside > 40)) continue;
            const float cost = dx ? ahead : ahead * 8 + aside;
            if (cost < least) least = cost, best = i;
        }
        now = best;
    }
    for (int i = 0; i < int(entries.size()); ++i)
        if (CheckCollisionPointRec(mouse, entries[i].box)) now = i;
    bagCard = entries[now].id;
    bagBoon = entries[now].boon;

    for (const Entry &e : entries) {
        const Rectangle b = e.box;
        const bool on = same(e, entries[now]);
        if (on) DrawRectangleRec({b.x - 5, b.y - 5, b.width + 10, b.height + 10}, Fade(gold, .5f));
        if (e.boon) {
            skin::frame(b, on ? paper : rgb(0xb48cff), rgb(0x34304a), rgb(0x34304a), false);
            art.boon(e.id, {b.x + 28, b.y + 28}, 5);
            text("×" + num(r.journal.boons[e.id]), b.x + 52, b.y + 49, 16, paper, 2);
            continue;
        }
        const Card &card = r.catalog[e.id];
        const int star = r.star(e.id);
        const Color rank = card.category == Category::Artifact ? gold : card.category == Category::Spell ? accents[2] : star && e.id != self ? starColors[star - 1] : mint;
        skin::frame(b, on ? paper : rank, star >= 3 ? rgb(0x57421f) : rgb(0x37334f), rgb(0x232136), false);
        const auto tag = elementOf(r, e.id);
        if (e.id == self) {
            skin::glow(b.x + 48, b.y + 46, 40, Fade(gold, .4f));
            art.figureIn(r.hero, art.look(r), r.evolved(e.id), {b.x + 6, b.y + 6, 86, 82}, 2, int(time * 6) % 6);
            text(nameOf(r, e.id), b.x + 98, b.y + 32, 19, paper, 0);
            if (tag) {
                art.emblem(tag->element, {b.x + 106, b.y + 60}, 2);
                text("Hệ " + tag->name + "   ·   Cấp " + num(r.journal.level), b.x + 122, b.y + 60, 16, tag->color, 0);
            } else
                text("Cấp " + num(r.journal.level), b.x + 98, b.y + 60, 16, soft, 0);
            continue;
        }
        if (card.category == Category::Spell) {
            const int held = spellsHeld(r, e.id);
            portrait(e.id, {b.x + b.width / 2, b.y + 36}, 64, false);
            if (!held) DrawRectangleRec({b.x + 4, b.y + 4, b.width - 8, b.height - 8}, Fade(ink, .62f));
            text("×" + num(held), b.x + b.width / 2, b.y + 78, 17, held ? paper : soft);
            continue;
        }
        if (b.width<cell) {
            portrait(e.id,{b.x+b.width/2,b.y+b.height/2-2},b.width-6,on,star);
            if (star) medals(star,b.x+b.width/2,b.y+b.height-6);
            if (copies(e.id)>1) text("×"+num(copies(e.id)),b.x+b.width-4,b.y+9,14,paper,2);
            continue;
        }
        portrait(e.id, {b.x + cell / 2, b.y + 42}, 66, on, star);
        medals(star, b.x + cell / 2, b.y + cell - 11);
        if (card.category == Category::Troop)
            text("×" + num(copies(e.id)), b.x + cell - 8, b.y + 15, 17, paper, 2);
        if (tag) art.emblem(tag->element, {b.x + 15, b.y + 15}, 2);
    }

    // Detail of the chosen entry.
    const Entry &e = entries[now];
    constexpr float x = 984, wide = 424;
    skin::frame({x - wide / 2, 104, wide, 526}, dim, rgb(0x242238), rgb(0x1e1d2f), false);
    const Card *card = e.boon ? nullptr : &r.catalog[e.id];
    const int star = e.boon ? 0 : r.star(e.id);
    const bool grown = card && r.evolved(e.id);
    const Color accent = e.boon ? rgb(0xb48cff) : accents[int(card->category)];
    const Rectangle scene{x - 196, 120, 392, 142};
    skin::frame(scene, ColorLerp(ink, accent, .55f), rgb(0x1a1929), ColorLerp(ink, accent, .3f), false);
    skin::glow(x, 190, 64, Fade(accent, .42f));
    if (e.boon)
        art.boon(e.id, {x, 190}, 12);
    else if (e.id == self)
        art.figureIn(r.hero, art.look(r), grown, {scene.x + 4, scene.y + 4, scene.width - 8, scene.height - 8}, 3, int(time * 7) % 6);
    else
        portrait(e.id, {x, 190}, 120, true, star);
    static constexpr std::array<const char *, 4> names{"Anh hùng", "Lính", "Phép", "Cổ vật"};
    text(e.boon ? "Phước lành" : names[int(card->category)], scene.x + 14, 138, 17, accent, 0);
    const auto tag = e.boon ? std::nullopt : elementOf(r, e.id);
    if (tag) {
        const std::string label = "Hệ " + tag->name;
        const float w = measure(label, 17);
        text(label, scene.x + scene.width - 14, 138, 17, tag->color, 2);
        art.emblem(tag->element, {scene.x + scene.width - 28 - w, 138}, 2);
    }
    text(e.boon ? boonInfo[e.id].name : nameOf(r, e.id), x, 290, 28, paper);

    float y = 322;
    auto line = [&](const std::string &label, const std::string &value, Color c) {
        text(label, x - 190, y, 17, soft, 0);
        text(value, x + 190, y, 17, c, 2);
        y += 25;
    };
    if (e.boon) {
        describe(boonInfo[e.id].effect, x, y, 380, 18);
        y += 40;
        line("Đang có", "×" + num(r.journal.boons[e.id]), paper);
        line("Thời hạn", "Hết lượt chơi", paper);
    } else {
        const bool troop = card->category == Category::Troop;
        describe(r.holding(e.id), x, y, 380, 18);
        y += 78;
        if (e.id != self && star) {
            // Copies that wait to be merged, best star first.
            text(troop ? "Đang giữ" : "Số bản", x - 190, y, 17, soft, 0);
            const Stock held = r.stock(e.id);
            float right = x + 190;
            for (int i = 0; i < 4; ++i)
                if (held[i]) {
                    const std::string label = num(held[i]) + " " + starNames[i];
                    text(label, right, y, 17, starColors[i], 2);
                    right -= measure(label, 17) + 12;
                    skin::stud(right, y, 2, starColors[i]);
                    right -= 20;
                }
            y += 25;
            if (troop && !hall)
                line("Ra trận", num(int(std::count_if(r.allies.begin(), r.allies.end(), [&](auto &a) { return a.card == e.id; }))) + " lính", paper);
        }
        if (card->category == Category::Spell) {
            line("Đang có", "×" + num(spellsHeld(r, e.id)), paper);
            line("Cách dùng", "Mỗi phép dùng một lần", paper);
            line("Nhặt ở", "Hố tím trong phòng 1", paper);
        }
        if (card->category == Category::Artifact) line("Thời hạn", "Đến khi bỏ cuộc", paper);
        if (e.id == self) {
            line("Cấp", num(r.journal.level) + "/" + num(r.maxLevel), paper);
            const int form = r.form(), last = int(r.evolveAt.size());
            line("Tiến hóa", form < last ? "Dạng tiếp theo ở cấp " + num(r.evolveAt[form]) : "Đã đạt dạng cuối", form < last ? paper : mint);
            if (r.shapeOf(r.shapeCard(r.hero)) >= 0)
                line("Đá tiến hóa", r.shifted() ? "Đang hóa hình" : r.ownsShape(r.hero) ? num(r.progress.stones[r.hero]) + " viên, nhấn E trong trận" : "Chưa có, thắng boss cả sáu ải",
                     r.shifted() ? mint : soft);
        }
        if (tag && !tag->effect.empty()) line("", tag->effect, tag->color); // The scene above names it.
        bool first = true;
        for (int i = 0; i < int(r.pairs.size()); ++i) {
            const auto &pair = r.pairs[i];
            if (pair.cards[0] != e.id && pair.cards[1] != e.id) continue;
            const int other = pair.cards[pair.cards[0] == e.id];
            // Other heroes cannot join this campaign.
            if (r.catalog[other].category == Category::Hero && other != self) continue;
            if (first) {
                DrawRectangleRec({x - 190, y - 6, 380, 2}, dim);
                y += 16;
                text("Cộng hưởng", x - 190, y, 17, gold, 0);
                y += 26;
                first = false;
            }
            const bool open = r.active(i);
            text(pair.name, x - 190, y, 17, open ? paper : soft, 0);
            text(open ? "Đang có hiệu lực" : "Cần " + r.catalog[other].name, x + 190, y, 16, open ? mint : rgb(0x8d88a3), 2);
            y += 25;
        }
    }

    if (button({522, 642, 236, 44}, "Đóng   ·   B", true) || IsKeyPressed(KEY_ESCAPE)) bagOpen = false;
    text("Rê chuột hoặc dùng phím mũi tên để xem", 72, 664, 16, soft, 0);
    if (hall) {
        std::swap(r.cards, deck);
        std::swap(r.spells, magic);
    }
}
} // namespace arena
