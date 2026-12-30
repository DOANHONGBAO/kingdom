// Hero choice, squad column, stars and merging, synergies, and the lock and banish tools.
#include "Views.hpp"
#include "Skin.hpp"
#include <algorithm>
#include <cmath>
namespace arena {
namespace {
const Color gold = rgb(0xffcc67), paper = rgb(0xfff3d8), ink = rgb(0x181827), soft = rgb(0xc4c2d8),
            dim = rgb(0x4a465f), shadow = rgb(0x100f1f), blood = rgb(0xf0475a), sky = rgb(0x6fd9ff);
const Color mint = rgb(0x74ebce);
std::string num(int n) { return std::to_string(n); }
void tile(Rectangle b, Color line, Color fill) { skin::frame(b, line, fill, fill, false); }
} // namespace

void Views::medals(int star, float x, float y, int size) const {
    for (int i = 0; i < star; ++i)
        skin::stud(x + (i - (star - 1) * .5f) * (5 * size + 3), y, size, starColors[star - 1]);
}

void Views::ribbon(const std::string &s, float x, float y, Color c) {
    const float w = MeasureTextEx(art.font, s.c_str(), 16, .35f).x + 26;
    skin::frame({std::round(x - w / 2), y - 13, w, 26}, c, c, c, false);
    text(s, x, y, 16, ink);
}

float Views::squadTop() const {
    const auto &boons = r.journal.boons;
    return std::any_of(boons.begin(), boons.end(), [](int n) { return n > 0; }) ? 150.f : 104.f;
}

void Views::squad(float x, float y, float size, int focus) {
    std::vector<int> owned{r.hero};
    for (int c = 3; c < int(r.catalog.size()); ++c)
        if (r.catalog[c].category != Category::Artifact && r.count(c)) owned.push_back(c);
    // A long list shrinks so that it never leaves the screen.
    const float gap = std::min(size + 10, (660 - y) / std::max(1, int(owned.size())));
    size = std::min(size, gap - 5);
    for (int c : owned) {
        const int star = r.star(c);
        const auto held = r.stock(c);
        Rectangle b{x, y, size, size};
        const Color accent = star ? starColors[star - 1] : mint;
        if (c == focus)
            DrawRectangleRec({b.x - 4, b.y - 4, size + 8, size + 8},
                             Fade(gold, .35f + .25f * std::sin(time * 6)));
        tile(b, accent, Fade(star >= 3 ? rgb(0x57421f) : rgb(0x2c2941), .94f));
        portrait(c, {x + size / 2, y + size / 2 - 3}, size - 12, false, r.evolved(c) ? 3 : star);
        medals(star, x + size / 2, y + size - 5);
        Art::emblem(r.element(c), {x + 7, y + 7}, 2);
        // Copies waiting to be merged, best star first.
        int row = 0;
        for (int i = 3; i >= 0; --i)
            if (held[i]) {
                const float at = y + 7 + 13 * row++;
                DrawRectangleRec({x + size + 3, at - 7, 25, 13}, Fade(shadow, .75f));
                skin::stud(x + size + 9, at, 1, starColors[i]);
                text(num(held[i]), x + size + 16, at, 14, starColors[i], 0);
            }
        y += gap;
    }
}

void Views::synergies(float x, float y) {
    int n = 0;
    for (int i = 0; i < int(r.pairs.size()); ++i)
        if (r.active(i)) {
            text(r.pairs[i].name, x - 12, y + 23 * n, 18, gold, 2);
            text(r.pairs[i].description, x + 4, y + 23 * n++, 17, soft, 0);
        }
    if (!n) text("Ghép đúng cặp thẻ để mở cộng hưởng.", x, y, 18, soft);
}

unsigned Views::activePairs() const {
    unsigned bits = 0;
    for (int i = 0; i < int(r.pairs.size()); ++i)
        bits |= unsigned(r.active(i)) << i;
    return bits;
}

void Views::announce(int card, int forged, unsigned before) {
    toasts.clear();
    if (forged)
        toasts.push_back("Ghép sao " + std::string(starNames[forged - 1]) + "   ·   " +
                         (forged >= 3 ? r.catalog[card].evolvedName : r.catalog[card].name));
    // One card can open two pairs at once.
    for (int i = 0; i < int(r.pairs.size()); ++i)
        if ((activePairs() & ~before) >> i & 1) toasts.push_back("Cộng hưởng   ·   " + r.pairs[i].name);
    toast = toasts.empty() ? 0.f : 4.f;
}

void Views::cardTools(int slot, Rectangle b) {
    const int c = r.choices[slot];
    if (!r.canTake(c)) return;
    const bool held = r.locked == c, spare = int(r.banned.size()) < r.maxBanned && c >= 3 && c < 9;
    Rectangle keep{b.x + 11, b.y + 12, 30, 30}, drop{b.x + b.width - 41, b.y + 12, 30, 30};
    const bool overKeep = CheckCollisionPointRec(mouse, keep), overDrop = CheckCollisionPointRec(mouse, drop);
    tile(keep, held ? gold : overKeep ? paper : dim, held ? rgb(0x7a5620) : ink);
    const int kx = int(keep.x) + 15, ky = int(keep.y) + 16;
    const Color metal = held ? paper : overKeep ? gold : soft;
    DrawRing({float(kx + (held ? 0 : 4)), float(ky - 3)}, 4, 6.5f, 180, 360, 16, metal);
    DrawRectangle(kx - 7, ky - 2, 14, 11, metal);
    DrawRectangle(kx - 1, ky + 1, 2, 5, ink);
    if (c >= 3 && c < 9) {
        tile(drop, overDrop && spare ? blood : dim, ink);
        const Color cross = !spare ? dim : overDrop ? paper : blood;
        DrawLineEx({drop.x + 9, drop.y + 9}, {drop.x + 21, drop.y + 21}, 4, cross);
        DrawLineEx({drop.x + 21, drop.y + 9}, {drop.x + 9, drop.y + 21}, 4, cross);
    }
    const std::string name = r.catalog[c].name;
    if (overKeep)
        hint = held ? "Bỏ giữ thẻ " + name : "Giữ " + name + ": thẻ này sẽ có mặt trong lượt sau.";
    else if (overDrop && c >= 3 && c < 9)
        hint = spare ? "Loại " + name + " khỏi rương đến hết chiến dịch. Còn " +
                           num(r.maxBanned - int(r.banned.size())) + " lượt."
                     : "Đã dùng hết lượt loại thẻ.";
}

// Returns true when the input belonged to a tool, so the card itself is not picked.
bool Views::useTools(int slot, Rectangle b) {
    const Rectangle keep{b.x + 11, b.y + 12, 30, 30}, drop{b.x + b.width - 41, b.y + 12, 30, 30};
    const bool key = IsKeyPressed(KEY_ONE + slot);
    const bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    const bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    const bool onKeep = click && CheckCollisionPointRec(mouse, keep);
    const bool onDrop = click && CheckCollisionPointRec(mouse, drop);
    const bool dropping = onDrop || (key && ctrl), keeping = onKeep || (key && shift && !ctrl);
    if (!keeping && !dropping) return false;
    if (dropping ? r.banish(slot) : r.lock(slot)) saveNow();
    return true;
}

void Views::elementTag(int card, float x, float y) {
    const Element e = r.element(card);
    if (e == Element::None) return;
    // Beside a skill picture there is only room for the name.
    const std::string label = std::string(card < 6 ? "Hệ " : "") + elementInfo[int(e)].name;
    const float w = MeasureTextEx(art.font, label.c_str(), 16, .35f).x + 34;
    DrawRectangleRec({x, y - 12, std::round(w), 24}, Fade(shadow, .82f));
    Art::emblem(e, {x + 14, y}, 2);
    text(label, x + 27, y, 16, elementColor(e), 0);
}

std::string Views::elementHint(int card) const {
    const Element e = r.element(card);
    if (e == Element::None) return {};
    return std::string("Hệ ") + elementInfo[int(e)].name + ":  " + elementInfo[int(e)].effect +
           (card >= 3 && card < 6 && r.kindred(card) ? ". Cùng hệ với anh hùng nên hiệu ứng mạnh hơn." : ".");
}

void Views::cardExtras(Pick pick, Rectangle scene) {
    const int forged = r.merges(pick), pair = r.completes(pick.card);
    const float x = scene.x + scene.width / 2;
    if (forged)
        ribbon("Ghép lên sao " + std::string(starNames[forged - 1]) + "!", x, scene.y + 16, starColors[forged - 1]);
    else if (pair >= 0)
        ribbon("Cộng hưởng: " + r.pairs[pair].name, x, scene.y + 16, sky);
    // Progress towards the next star, for copies equal to this one.
    if (pick.star < 4 && !forged) {
        const int have = r.stock(pick.card)[pick.star - 1], gain = r.catalog[pick.card].category == Category::Troop ? 2 : 1;
        DrawRectangleRec({x - 28, scene.y + scene.height - 19, 56, 17}, Fade(shadow, .85f));
        for (int i = 0; i < 3; ++i)
            skin::stud(x + (i - 1) * 14, scene.y + scene.height - 11, 2,
                       i < have          ? starColors[pick.star - 1]
                       : i < have + gain ? ColorLerp(dim, starColors[pick.star - 1], .45f + .3f * std::sin(time * 5))
                                         : dim);
    }
}

void Views::heroes() {
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .9f));
    text("CHỌN ANH HÙNG", 640, 52, 38, gold);
    text("Bạn điều khiển một anh hùng. Lính nhận khi lên cấp sẽ đi theo, tối đa " + num(r.maxSoldiers) + ". Phím T: dùng hoặc cất vật phẩm đặc biệt.",
         640, 94, 20, soft);
    static constexpr std::array<const char *, 3> style{"Bắn tên rất nhanh, chạy nhanh, máu mỏng.",
                                                       "Chém xoay cận chiến, máu dày.",
                                                       "Cầu lửa chậm nhưng nổ lan cả bầy."};
    static constexpr std::array<const char *, 3> traits{"Máu", "Sát thương", "Tốc đánh"};
    static constexpr int rating[3][3]{{2, 2, 5}, {5, 3, 4}, {3, 5, 2}};
    for (int i = 0; i < 3; ++i) {
        const float x = 290 + 350 * i;
        Rectangle b{x - 155, 128, 310, 486};
        const bool on = r.hero == i, over = CheckCollisionPointRec(mouse, b);
        const Card &card = r.catalog[i];
        panel(b, on ? gold : over ? paper : dim, on ? rgb(0x34304a) : ink);
        const Color glow = std::array{rgb(0x8fdc74), rgb(0xff7a5c), rgb(0xff9a45)}[i];
        skin::frame({b.x + 14, 142, 282, 148}, ColorLerp(ink, glow, .5f), ink, ColorLerp(ink, glow, .28f), false);
        skin::glow(x, 214, 72, Fade(glow, .5f));
        skin::disc(x, 270, 72, 10, Fade(shadow, .8f), 2);
        const bool shaped = r.wears(i);
        if (shaped)
            art.figure(i, Art::shapeLook, false, {x, 226}, 3, on ? 1 : 0, int(time * (on ? 10 : 6)) % (on ? 8 : 6), false);
        else
            art.hero(i, false, {x, 226}, 4, on ? 1 : 0, int(time * (on ? 10 : 6)) % (on ? 8 : 6), false);
        if (on) ribbon("Đang chọn", x, 144, gold);
        elementTag(i, b.x + 20, 276);
        text(card.name, x, 316, 27, paper);
        describe(style[i], x, 347, 280, 18);
        text(elementInfo[int(r.element(i))].effect, x, 393, 16, elementColor(r.element(i)));
        for (int k = 0; k < 3; ++k) {
            const float y = 416.f + 21 * k;
            text(traits[k], x - 130, y, 17, soft, 0);
            for (int j = 0; j < 5; ++j)
                DrawRectangleRec({x - 18 + j * 30, y - 5, 26, 10}, j < rating[i][k] ? glow : dim);
        }
        DrawRectangle(int(x) - 130, 474, 260, 2, dim);
        // The forms to come, with the level of each. An owned item can be put on or away here.
        const int forms = int(r.evolveAt.size());
        for (int k = 0; k < forms; ++k) {
            const float at = x + (float(k) - float(forms - 1) / 2) * 66;
            art.figureIn(i, k + 1, false, {at - 36, 478, 72, 52}, 1, int(time * 6) % 6);
            text("Cấp " + num(r.evolveAt[k]), at, 537, 15, soft);
        }
        const int item = r.shapeCard(i);
        const bool can = r.shapeOf(item) >= 0, owns = can && r.ownsShape(i);
        const Rectangle tag{x - 130, 581, 260, 26};
        const bool overTag = owns && CheckCollisionPointRec(mouse, tag);
        if (can) {
            tile(tag, !owns ? dim : overTag ? paper : shaped ? sky : soft, shaped ? rgb(0x24405c) : ink);
            text(!owns ? r.catalog[item].name + ": tìm ở rương boss" : r.catalog[item].name + (shaped ? ": đang dùng" : ": đang cất"), x, 594, 15,
                 !owns ? soft : shaped ? sky : paper);
        }
        if ((overTag && click) || (on && owns && IsKeyPressed(KEY_T))) {
            r.wear(i, !shaped);
            if (overTag) continue; // The click was for the item, not for the hero.
        }
        int row = 0;
        for (auto &pair : r.pairs)
            if (pair.cards[0] == i) {
                text(r.catalog[pair.cards[1]].name, x - 130, 555 + 17 * row, 14, soft, 0);
                text(pair.name, x + 130, 555 + 17 * row++, 14, sky, 2);
            }
        if ((over && click) || IsKeyPressed(KEY_ONE + i)) save.setHero(r, i);
    }
    if (IsKeyPressed(KEY_LEFT)) save.setHero(r, (r.hero + 2) % 3);
    if (IsKeyPressed(KEY_RIGHT)) save.setHero(r, (r.hero + 1) % 3);
    if (button({494, 640, 292, 54}, launching ? "Vào trận   ·   Enter" : "Xong   ·   Enter", true) ||
        IsKeyPressed(KEY_ENTER)) {
        choosing = false;
        if (launching)
            enterRun();
        else
            saveNow();
    } else if (IsKeyPressed(KEY_ESCAPE)) {
        choosing = false;
        if (renewing) save.setHero(r, priorHero);
        renewing = false;
        saveNow();
    }
}
} // namespace arena
