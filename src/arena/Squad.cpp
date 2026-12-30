// Hero choice, squad column, evolution progress, synergies, and the lock and banish tools.
#include "Views.hpp"
#include <algorithm>
#include <cmath>
namespace arena {
namespace {
const Color gold = rgb(0xffcc67), paper = rgb(0xfff3d8), ink = rgb(0x181827), soft = rgb(0xc4c2d8),
            dim = rgb(0x4a465f), shadow = rgb(0x100f1f), blood = rgb(0xf0475a), sky = rgb(0x6fd9ff);
const std::array<Color, 3> colors{rgb(0x74ebce), rgb(0x97c8ff), rgb(0xf29eff)};
std::string num(int n) { return std::to_string(n); }
void tile(Rectangle b, Color line, Color fill) {
    int x = int(b.x), y = int(b.y), w = int(b.width), h = int(b.height);
    DrawRectangle(x - 1, y + 1, w + 2, h - 2, shadow);
    DrawRectangle(x + 1, y - 1, w - 2, h + 2, shadow);
    DrawRectangle(x, y + 2, w, h - 4, line);
    DrawRectangle(x + 2, y, w - 4, h, line);
    DrawRectangle(x + 2, y + 2, w - 4, h - 4, fill);
}
// Three gems, one per copy. The third one lights up when this card would evolve.
void gems(float x, float y, int have, bool next, float time) {
    for (int i = 0; i < 3; ++i) {
        const Vector2 at{x + (i - 1) * 14, y};
        const bool on = i < have, soon = next && i == have;
        DrawPoly(at, 4, 7, 0, shadow);
        DrawPoly(at, 4, 5, 0, on ? gold : soon ? Fade(gold, .35f + .35f * std::sin(time * 5)) : dim);
        if (on) DrawPoly({at.x - 1, at.y - 1}, 4, 2, 0, paper);
    }
}
} // namespace

void Views::ribbon(const std::string &s, float x, float y, Color c) {
    const float w = MeasureTextEx(art.font, s.c_str(), 16, .35f).x + 26;
    DrawRectangleRec({x - w / 2 - 2, y - 13, w + 4, 26}, shadow);
    DrawRectangleRec({x - w / 2, y - 11, w, 22}, c);
    text(s, x, y, 16, ink);
}

float Views::squadTop() const {
    const auto &boons = r.journal.boons;
    return std::any_of(boons.begin(), boons.end(), [](int n) { return n > 0; }) ? 150.f : 104.f;
}

void Views::squad(float x, float y, float size, int focus) {
    std::vector<int> owned{r.hero};
    for (int c = 3; c < 9; ++c)
        if (r.count(c)) owned.push_back(c);
    for (int c : owned) {
        const bool evo = r.evolved(c);
        Rectangle b{x, y, size, size};
        const Color accent = evo ? gold : colors[c / 3];
        if (c == focus)
            DrawRectangleRec({b.x - 4, b.y - 4, size + 8, size + 8},
                             Fade(gold, .35f + .25f * std::sin(time * 6)));
        tile(b, accent, Fade(evo ? rgb(0x57421f) : rgb(0x2c2941), .94f));
        portrait(c, {x + size / 2, y + size / 2 - 5}, size - 14, false, evo);
        gems(x + size / 2, y + size - 5, std::min(3, r.count(c)), c == focus, time);
        y += size + 10;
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

void Views::announce(int card, int copies, unsigned before) {
    toasts.clear();
    if (card < 9 && copies < 3 && r.evolved(card))
        toasts.push_back("Tiến hóa   ·   " + r.catalog[card].evolvedName);
    // One card can open two pairs at once.
    for (int i = 0; i < int(r.pairs.size()); ++i)
        if ((activePairs() & ~before) >> i & 1) toasts.push_back("Cộng hưởng   ·   " + r.pairs[i].name);
    toast = toasts.empty() ? 0.f : 4.f;
}

void Views::cardTools(int slot, Rectangle b) {
    const int c = r.choices[slot];
    if (!r.canTake(c)) return;
    const bool held = r.locked == c, spare = int(r.banned.size()) < r.maxBanned && c >= 3;
    Rectangle keep{b.x + 11, b.y + 12, 30, 30}, drop{b.x + b.width - 41, b.y + 12, 30, 30};
    const bool overKeep = CheckCollisionPointRec(mouse, keep), overDrop = CheckCollisionPointRec(mouse, drop);
    tile(keep, held ? gold : overKeep ? paper : dim, held ? rgb(0x7a5620) : ink);
    const int kx = int(keep.x) + 15, ky = int(keep.y) + 16;
    const Color metal = held ? paper : overKeep ? gold : soft;
    DrawRing({float(kx + (held ? 0 : 4)), float(ky - 3)}, 4, 6.5f, 180, 360, 16, metal);
    DrawRectangle(kx - 7, ky - 2, 14, 11, metal);
    DrawRectangle(kx - 1, ky + 1, 2, 5, ink);
    if (c >= 3) {
        tile(drop, overDrop && spare ? blood : dim, ink);
        const Color cross = !spare ? dim : overDrop ? paper : blood;
        DrawLineEx({drop.x + 9, drop.y + 9}, {drop.x + 21, drop.y + 21}, 4, cross);
        DrawLineEx({drop.x + 21, drop.y + 9}, {drop.x + 9, drop.y + 21}, 4, cross);
    }
    const std::string name = r.catalog[c].name;
    if (overKeep)
        hint = held ? "Bỏ giữ thẻ " + name : "Giữ " + name + ": thẻ này sẽ có mặt trong lượt sau.";
    else if (overDrop && c >= 3)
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

void Views::cardExtras(int c, Rectangle scene) {
    const int have = r.count(c), pair = r.completes(c);
    const float x = scene.x + scene.width / 2;
    if (r.evolved(c)) {
        ribbon("Đã tiến hóa", x, scene.y + 16, soft);
        return;
    }
    DrawRectangleRec({x - 28, scene.y + scene.height - 19, 56, 17}, Fade(shadow, .85f));
    gems(x, scene.y + scene.height - 11, have, true, time);
    if (have == 2)
        ribbon("Tiến hóa!", x, scene.y + 16, gold);
    else if (pair >= 0)
        ribbon("Cộng hưởng: " + r.pairs[pair].name, x, scene.y + 16, sky);
}

void Views::heroes() {
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .9f));
    text("CHỌN ANH HÙNG", 640, 52, 38, gold);
    text("Bạn điều khiển một anh hùng. Lính trong rương sẽ đi theo, tối đa " + num(r.maxSoldiers) + ".",
         640, 94, 20, soft);
    static constexpr std::array<const char *, 3> style{"Bắn tên rất nhanh, chạy nhanh, máu mỏng.",
                                                       "Chém kiếm khí, máu dày, dễ làm quen.",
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
        DrawRectangleGradientV(int(b.x) + 12, 140, 286, 150, shadow, Fade(glow, .3f));
        DrawCircleGradient(int(x), 218, 80, Fade(glow, .4f), Fade(glow, 0));
        DrawEllipse(int(x), 272, 70, 9, Fade(shadow, .7f));
        art.hero(i, false, {x, 226}, 4, on ? 1 : 0, int(time * (on ? 10 : 6)) % (on ? 8 : 6), false);
        if (on) ribbon("Đang chọn", x, 144, gold);
        text(card.name, x, 316, 27, paper);
        describe(style[i], x, 347, 280, 18);
        for (int k = 0; k < 3; ++k) {
            const float y = 402.f + 24 * k;
            text(traits[k], x - 130, y, 17, soft, 0);
            for (int j = 0; j < 5; ++j)
                DrawRectangleRec({x - 18 + j * 30, y - 5, 26, 10}, j < rating[i][k] ? glow : dim);
        }
        DrawRectangle(int(x) - 130, 474, 260, 2, dim);
        art.hero(i, true, {x - 104, 506}, 1.5f, 0, 0, false);
        text("Ghép ba thẻ", x - 62, 495, 15, soft, 0);
        text(card.evolvedName, x - 62, 516, 17, gold, 0);
        int row = 0;
        for (auto &pair : r.pairs)
            if (pair.cards[0] == i) {
                text(r.catalog[pair.cards[1]].name, x - 130, 556 + 24 * row, 16, soft, 0);
                text(pair.name, x + 130, 556 + 24 * row++, 16, sky, 2);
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
        saveNow();
    }
}
} // namespace arena
