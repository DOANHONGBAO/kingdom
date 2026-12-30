#include "Views.hpp"
#include <algorithm>
#include <cmath>
#include <rlgl.h>
#include <sstream>
namespace arena {
namespace {
const Color gold = rgb(0xffcc67), paper = rgb(0xfff3d8), ink = rgb(0x181827), soft = rgb(0xc4c2d8),
            rim = rgb(0x676079), mint = rgb(0x74ebce), panelBg = rgb(0x242438), shadow = rgb(0x100f1f);
const std::array<const char *, 3> areas{"Đồng Cỏ Gió", "Nghĩa Địa Sương", "Khe Nứt Hư Không"};
const std::array<Color, 3> colors{mint, rgb(0x97c8ff), rgb(0xf29eff)};
std::string num(int n) { return std::to_string(n); }
// Text icons drawn by the game itself, so they show even without the local art set.
// '#' main tint, 'o' highlight, 'x' shade, 'k' outline.
using Icon = std::initializer_list<const char *>;
const Icon heartIcon{".kkk.kkk.", "k###k###k", "k#oo####k", "k#o####xk", "k######xk",
                     ".k####xk.", "..k##xk..", "...kxk...", "....k...."},
    skullIcon{".kkkkkkk.", "k#######k", "k#######k", "k#kk#kk#k", "k#kk#kk#k",
              "kx##k##xk", ".k#####k.", ".kxkxkxk.", "..kkkkk.."},
    crownIcon{"....o....", "o...#...o", "#..###..#", "##.###.##", "#########", "#########", "xxxxxxxxx"},
    swordIcon{"......###", ".....##o#", "....##o#.", "x..##o#..", "xx##o#...", ".xx##....", "..xxx....",
              ".xx.xx...", "xx......."},
    starIcon{"....#....", "....#....", "...#o#...", ".##ooo##.", "...#o#...", "....#....", "....#...."},
    gemIcon{"..#####..", ".#oo###x.", "#oo####xx", ".#o###xx.", "..###xx..", "...#xx...", "....x...."};
void icon(const Icon &rows, float cx, float cy, int s, Color main) {
    int w = 0;
    for (const char *line : rows)
        w = std::max(w, int(std::char_traits<char>::length(line)));
    int y = int(std::round(cy)) - int(rows.size()) * s / 2;
    for (const char *line : rows) {
        int x = int(std::round(cx)) - w * s / 2;
        for (const char *p = line; *p; ++p, x += s)
            if (*p != '.')
                DrawRectangle(x, y, s, s,
                              *p == 'k'   ? shadow
                              : *p == 'o' ? ColorBrightness(main, .55f)
                              : *p == 'x' ? ColorBrightness(main, -.32f)
                                          : main);
        y += s;
    }
}
const std::array<const Icon *, 4> emblems{&crownIcon, &swordIcon, &starIcon, &gemIcon};
const std::array<const char *, 4> kinds{"ANH HÙNG", "LÍNH", "PHÉP THUẬT", "CỔ VẬT"};
Color accentOf(Category c) { return c == Category::Artifact ? gold : colors[int(c)]; }

// Stepped pixel corners with a gradient fill.
void frameBox(Rectangle b, Color line, Color top, Color bottom, int border = 3) {
    int x = int(b.x), y = int(b.y), w = int(b.width), h = int(b.height);
    DrawRectangle(x - 1, y + 3, w + 2, h - 6, shadow);
    DrawRectangle(x + 3, y - 1, w - 6, h + 2, shadow);
    DrawRectangle(x, y + 4, w, h - 8, line);
    DrawRectangle(x + 4, y, w - 8, h, line);
    DrawRectangle(x + 2, y + 2, w - 4, h - 4, line);
    DrawRectangleGradientV(x + border, y + border, w - 2 * border, h - 2 * border, top, bottom);
    for (int i : {x + border, x + w - border - 3})
        for (int j : {y + border, y + h - border - 3})
            DrawRectangle(i, j, 3, 3, line);
}
// The pale segment behind the fill shows how much was just lost.
void gauge(Rectangle v, float f, float trail, Color c, float tick = 0) {
    int x = int(v.x), y = int(v.y), w = int(v.width), h = int(v.height);
    DrawRectangle(x + 2, y, w - 4, h, shadow);
    DrawRectangle(x, y + 2, w, h - 4, shadow);
    x += 3, y += 3, w -= 6, h -= 6;
    DrawRectangle(x, y, w, h, rgb(0x36324a));
    int lost = int(w * std::clamp(trail, 0.f, 1.f)), fill = int(std::ceil(w * std::clamp(f, 0.f, 1.f)));
    DrawRectangle(x, y, lost, h, rgb(0xd98a4e));
    DrawRectangleGradientV(x, y, fill, h, c, ColorBrightness(c, -.38f));
    DrawRectangle(x, y, fill, std::max(2, h / 5), Fade(WHITE, .34f));
    if (tick > 0)
        for (float t = tick; t < .999f; t += tick)
            DrawRectangle(x + int(w * t), y + h / 2, 2, h - h / 2, Fade(shadow, .5f));
}
} // namespace
float Views::keycap(const std::string &key, float x, float y, bool active) {
    float w = std::max(24.f, std::round(MeasureTextEx(art.font, key.c_str(), 15, .35f).x) + 14);
    int l = int(x - w / 2), t = int(y) - 11;
    DrawRectangle(l, t + 1, int(w), 21, shadow);
    DrawRectangle(l + 1, t, int(w) - 2, 23, shadow);
    DrawRectangle(l + 2, t + 2, int(w) - 4, 19, active ? rgb(0xa79c93) : rgb(0x46435a));
    DrawRectangle(l + 2, t + 2, int(w) - 4, 16, active ? paper : rgb(0x68647e));
    text(key, x, y - 1, 15, active ? ink : soft);
    return w;
}
void Views::portrait(int c, Vector2 at, float box, bool moving, bool evolved) {
    int step = moving ? int(time * 7) : 0;
    if (c < 3) {
        art.hero(c, evolved, {at.x, at.y + box * .06f}, std::max(1.f, std::floor(box / 22)), 0, step % 6,
                 false);
        return;
    }
    auto key = (c >= 6 ? "card" : evolved ? "evo" : "ally") + num(c);
    if (!art.has(key) && c >= 6) {
        icon(*emblems[int(r.catalog[c].category)], at.x, at.y, std::max(2, int(box / 14)),
             accentOf(r.catalog[c].category));
        return;
    }
    auto size = art.size(key);
    // Half steps keep the pixels even while wide sprites still fill the slot.
    float scale = std::max(1.f, std::floor(2 * box / std::max(size.x, size.y)) / 2);
    art.draw(key, at, size.y * scale, step);
}
void Views::slots(const std::vector<int> &owned, float x, float y, float size, bool next) {
    for (int i = 0; i < 3; ++i) {
        Rectangle b{x + i * (size + 8), y, size, size};
        bool filled = i < int(owned.size()), open = next && i == int(owned.size());
        auto line = filled ? accentOf(r.catalog[owned[i]].category)
                    : open ? Fade(gold, .55f + .45f * std::sin(time * 5))
                           : rgb(0x4a465f);
        frameBox(b, line, filled ? rgb(0x37334f) : ink, ink, 2);
        Vector2 mid{b.x + size / 2, b.y + size / 2};
        if (filled)
            portrait(owned[i], mid, size - 10, false);
        else if (open)
            text("+", mid.x, mid.y, 24, gold);
        else
            DrawPoly(mid, 4, 5, 0, rgb(0x4a465f));
    }
}
void Views::text(const std::string &s, float x, float y, float size, Color tint, int align,
                 bool heading) {
    auto face = heading ? art.title : art.font;
    float spacing = heading ? 1.3f : .35f;
    float w = MeasureTextEx(face, s.c_str(), size, spacing).x;
    DrawTextEx(face, s.c_str(), {std::round(x - w * align * .5f), std::round(y - size * .53f)}, size,
               spacing, tint);
}
void Views::panel(Rectangle b, Color line, Color fill) {
    int x = int(b.x), y = int(b.y), w = int(b.width), h = int(b.height);
    DrawRectangle(x + 4, y + 6, w - 8, h, Fade(shadow, .9f));
    DrawRectangle(x + 4, y, w - 8, h, shadow);
    DrawRectangle(x, y + 4, w, h - 8, shadow);
    DrawRectangle(x + 3, y + 3, w - 6, h - 6, line);
    DrawRectangle(x + 5, y + 5, w - 10, h - 10, fill);
    for (int i : {x + 6, x + w - 6})
        for (int j : {y + 6, y + h - 6})
            DrawPoly({float(i), float(j)}, 4, 4, 0, line);
}
bool Views::button(Rectangle b, const std::string &label, bool primary, bool enabled) {
    bool hover = enabled && CheckCollisionPointRec(mouse, b);
    auto c = enabled ? (primary ? (hover ? paper : gold) : hover ? gold : rim) : rim;
    panel(b, c,
          primary && enabled ? (hover ? rgb(0xffdc8a) : rgb(0xefad4e))
          : hover            ? rgb(0x41425b)
                             : panelBg);
    text(label, b.x + b.width * .5f, b.y + b.height * .5f, 22, enabled ? (primary ? ink : paper) : soft);
    return hover && click;
}
void Views::saveNow() { saveError = !save.write(r); }
void Views::enterRun() {
    save.enter(r);
    intro = 3;
    toast = 0;
    saveNow();
}
void Views::menu() {
    const auto &p = r.progress;
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .86f));
    art.draw("relic33", {640, 45}, 57);
    text("KINGDOM", 640, 106, 65, gold, 1, true);
    text("CỔNG NHẬT THỰC", 640, 158, 22, paper);
    for (int i = 0; i < 3; ++i) {
        float x = 282 + 358 * i;
        bool current = p.stage == i + 1, done = int(p.artifacts.size()) > i;
        auto accent = current ? gold : done ? mint : rim;
        float y = current ? 194 : 206;
        panel({x - 164, y, 328, 308}, accent, current ? rgb(0x2c2a40) : ink);
        text("ẢI  0" + num(i + 1), x, y + 28, 20, accent);
        DrawRectangleGradientV(int(x - 156), int(y + 50), 312, 146, shadow, Fade(colors[i], .26f));
        DrawCircleGradient(int(x), int(y + 125), 82, Fade(colors[i], .44f), BLANK);
        for (int k = 0; k < 19; ++k) {
            int a = int(x) + ((k * 29) % 289) - 144;
            int b = int(y + 181) - int(std::fmod(k * 19 + time * 12, 122.f));
            DrawRectangle(a, b, 2, 2, Fade(colors[i], .7f));
        }
        DrawEllipse(int(x), int(y + 182), 73, 9, Fade(shadow, .65f));
        art.draw("boss" + num(i), {x, y + 123}, 128, int(time * 7), false,
                 current || done ? WHITE : rgb(0xaba5b8));
        text(areas[i], x, y + 223, 28, paper);
        text(r.bossNames[i], x, y + 252, 19, soft);
        text(current ? (done ? "CHƠI LẠI" : "ĐANG MỞ")
             : done  ? "ĐÃ QUA"
                     : "CHƯA MỞ",
             x, y + 281, 16, accent);
    }
    std::string label = save.waiting != Phase::Menu ? "Nhận thưởng"
                        : save.room == 1     ? "Vào ải  " + num(p.stage)
                                             : "Tiếp tục   /   Phòng " + num(save.room);
    const bool fresh = save.waiting == Phase::Menu && save.picks.empty() && save.room == 1;
    const bool swap = button({211, 551, 252, 59}, "") || IsKeyPressed(KEY_H);
    art.hero(r.hero, false, {246, 578}, 2, 0, int(time * 6) % 6, false);
    text(r.catalog[r.hero].name, 278, 571, 18, paper, 0);
    text("Đổi anh hùng   ·   H", 278, 594, 14, soft, 0);
    if (button({476, 551, 304, 59}, label, true) || IsKeyPressed(KEY_ENTER)) {
        choosing = launching = fresh;
        if (!fresh) enterRun();
    } else if (swap) {
        choosing = true;
        launching = false;
    } else if (button({793, 551, 276, 59}, "Kỹ năng   ·   " + num(p.points) + " điểm") ||
               IsKeyPressed(KEY_K))
        skills = true;
    text("3 phòng sinh tồn   ·   5 phút mỗi phòng   ·   1 trận boss", 640, 649, 21, paper);
    text("WASD hoặc phím mũi tên để di chuyển     /     Space để lướt     /     Tự động tấn công", 640,
         683, 18, soft);
}
void Views::abilities() {
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .87f));
    panel({132, 52, 1016, 615}, gold, ink);
    text("CÂY KỸ NĂNG", 640, 109, 36, paper);
    text(num(r.progress.points) + " điểm còn lại   ·   Mỗi bậc tốn 1 điểm", 640, 153, 22, gold);
    DrawLineEx({640, 185}, {640, 204}, 3, rim);
    DrawLineEx({335, 204}, {945, 204}, 3, rim);
    for (int i = 0; i < 3; ++i) {
        float x = 335 + 305 * i;
        int n = r.progress.skills[i];
        DrawLineEx({x, 204}, {x, 243}, 3, colors[i]);
        DrawCircle(int(x), 257, 40, shadow);
        DrawRing({x, 257}, 37, 40, 0, 360, 40, colors[i]);
        art.draw(std::array{"relic40", "relic19", "relic35"}[i], {x, 256}, 52);
        text(std::array{"Sức mạnh", "Sinh lực", "Nhanh nhẹn"}[i], x, 332, 27, paper);
        text(std::array{"+15% sát thương", "+20 máu tối đa", "+8% tốc chạy"}[i], x, 365, 20, soft);
        for (int j = 0; j < r.maxSkill; ++j) {
            float step = 196.f / r.maxSkill;
            DrawRectangleRec({x - 98 + j * step, 402, step - 5, 12}, j < n ? colors[i] : rim);
        }
        const bool can = n < r.maxSkill && r.progress.points > 0;
        if (button({x - 108, 440, 216, 48},
                   n == r.maxSkill ? "Tối đa" : "Nâng bậc   " + num(n) + " / " + num(r.maxSkill), can,
                   can) &&
            r.upgrade(i))
            saveNow();
    }
    text("Cổ vật", 228, 539, 21, gold, 0);
    if (r.progress.artifacts.empty()) text("Hạ boss để nhận cổ vật vĩnh viễn.", 325, 539, 20, soft, 0);
    int shown = -1;
    for (size_t i = 0; i < r.progress.artifacts.size(); i++) {
        int c = r.progress.artifacts[i];
        float x = 336 + 60 * i;
        art.draw("card" + num(c), {x, 538}, 44);
        if (CheckCollisionPointCircle(mouse, {x, 538}, 25)) shown = c;
    }
    if (shown >= 0)
        text(r.catalog[shown].name + "   ·   " + r.catalog[shown].description, 640, 574, 18, paper);
    if (button({522, 596, 236, 48}, "Trở lại") || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_K))
        skills = false;
}
void Views::hud() {
    auto &p = r.player;
    const float hp = std::clamp(p.hp / p.maxHp, 0.f, 1.f), pulse = .5f + .5f * std::sin(time * 7);
    const bool danger = hp < .3f;
    const Color blood = rgb(0xf0475a);
    hpTrail = r.elapsed < .1f ? hp : std::max(hp, hpTrail - delta * .4f);
    if (danger) {
        Color edge = Fade(blood, .16f + .2f * pulse), clear = Fade(blood, 0);
        DrawRectangleGradientH(0, 70, 120, 650, edge, clear);
        DrawRectangleGradientH(1160, 70, 120, 650, clear, edge);
        DrawRectangleGradientV(0, 630, 1280, 90, clear, edge);
    }
    DrawRectangleGradientV(0, 0, 1280, 65, rgb(0x2b2842), rgb(0x171624));
    DrawRectangle(0, 65, 1280, 5, shadow);
    DrawRectangle(0, 66, 1280, 2, rgb(0xb98645));

    // Hero and health
    frameBox({10, 5, 86, 86}, danger ? ColorLerp(gold, blood, pulse) : gold, rgb(0x4d4668), ink);
    DrawCircleGradient(53, 50, 38, Fade(gold, .3f), Fade(gold, 0));
    art.hero(r.hero, false, {53, 50}, 3, 0, int(time * 6) % 6, false);
    icon(heartIcon, 124, 24, danger && pulse > .5f ? 4 : 3, blood);
    gauge({146, 9, 276, 30}, hp, hpTrail, blood, 25 / p.maxHp);
    auto life = num(int(std::ceil(p.hp))) + " / " + num(int(std::ceil(p.maxHp)));
    for (auto [x, y] : {std::pair{-1, 0}, {1, 0}, {0, -1}, {1, 2}})
        text(life, 284.f + x, 24.f + y, 20, shadow);
    text(life, 284, 24, 20, WHITE);

    // Dash
    const bool ready = p.dashCooldown <= 0;
    const Color wind = rgb(0x6fd9ff);
    keycap("Space", 134, 52, ready);
    gauge({170, 45, 160, 14}, 1 - p.dashCooldown / r.dashPeriod, 0,
          ready ? wind : ColorBrightness(wind, -.35f));
    text(ready ? "Lướt" : TextFormat("Lướt  %.1f", p.dashCooldown), 342, 52, 17, ready ? wind : soft, 0);

    // Stage plaque
    for (int k : {0, 1}) {
        int q = 3 * k;
        Color c = k ? rgb(0x201e31) : rgb(0xb98645);
        DrawRectangle(532 + q, 0, 216 - 2 * q, 80 - q, c);
        DrawRectangle(540 + q, 80 - q, 200 - 2 * q, 7, c);
        DrawRectangle(548 + q, 87 - q, 184 - 2 * q, 6, c);
    }
    text("ẢI " + num(r.progress.stage) + (r.bossRoom() ? "  ·  BOSS" : "  ·  PHÒNG " + num(r.room)), 640,
         14, 17, soft);
    int left = int(std::ceil(r.duration - r.elapsed));
    Color clock = left >= 30 ? gold : r.bossRoom() ? ColorLerp(ORANGE, blood, pulse) : mint;
    text(TextFormat("%02d:%02d", left / 60, left % 60), 640, 43, 38, clock);
    DrawRectangle(586, 73, 100, 2, rgb(0x5a546f));
    for (int i = 1; i <= 4; ++i) {
        float x = 550.f + 36 * i;
        Color c = i < r.room ? rgb(0xb98645) : i == r.room ? paper : rgb(0x5a546f);
        if (i == r.room) DrawCircleGradient(int(x), 74, 15, Fade(gold, .7f), Fade(gold, 0));
        if (i == 4)
            icon(skullIcon, x, 74, 2, c);
        else {
            DrawPoly({x, 74}, 4, 9, 0, shadow);
            DrawPoly({x, 74}, 4, i == r.room ? 7.f : 6.f, 0, c);
        }
    }

    // Kills, deck, pause
    icon(skullIcon, 802, 33, 3, paper);
    text(num(r.kills), 827, 25, 25, paper, 0);
    text("hạ gục", 827, 47, 15, soft, 0);
    int pairs = 0;
    for (int i = 0; i < int(r.pairs.size()); ++i)
        pairs += r.active(i);
    icon(swordIcon, 936, 33, 3, colors[1]);
    text(num(int(r.allies.size())) + " / " + num(r.maxSoldiers), 960, 25, 22, paper, 0);
    text("lính", 960, 47, 15, soft, 0);
    icon(starIcon, 1066, 33, 3, pairs ? gold : rim);
    text(num(pairs), 1090, 25, 22, paper, 0);
    text("cộng hưởng", 1090, 47, 15, soft, 0);
    squad(12, 104, 46);
    if (toast > 0)
        for (size_t i = 0; i < toasts.size(); ++i)
            ribbon(toasts[i], 640, 164 + 32 * float(i), Fade(gold, std::min(1.f, toast)));
    if (button({1206, 9, 60, 46}, "")) paused = true;
    for (int x : {1227, 1239})
        DrawRectangle(x, 22, 7, 20, paper);

    if (auto boss = r.boss()) {
        const float life = boss->hp / boss->maxHp;
        bossTrail = r.elapsed < .1f ? life : std::max(life, bossTrail - delta * .25f);
        // Bosses close in from above, so their bar stays clear of them at the bottom edge.
        frameBox({340, 655, 600, 53}, rgb(0x8d4152), Fade(rgb(0x33203a), .96f), Fade(ink, .96f), 2);
        icon(skullIcon, 366, 681, 4, rgb(0xffb29a));
        text(r.bossNames[r.progress.stage - 1], 394, 669, 19, paper, 0);
        text(num(int(std::ceil(life * 100))) + "%", 926, 669, 17, soft, 2);
        gauge({392, 681, 536, 19}, life, bossTrail, rgb(0xff7a45));
        return;
    }
    const bool surge = std::fmod(r.elapsed, float(r.surgePeriod)) > r.surgePeriod - 3 &&
                       r.elapsed + 3 < r.duration;
    if (surge || intro > 0) {
        frameBox({430, 101, 420, 42}, surge ? ColorLerp(gold, blood, pulse) : rim, Fade(ink, .92f),
                 Fade(ink, .92f), 2);
        text(surge ? "Bầy quái đang áp sát!" : "Sống sót 5 phút   ·   Né đòn bằng Space", 640, 122,
             surge ? 22 : 19, surge ? gold : paper);
    }
}
void Views::describe(const std::string &s, float x, float y, float width, float size) {
    struct Word {
        std::string s;
        float w;
    };
    const float gap = MeasureTextEx(art.font, " ", size, .35f).x + .7f;
    // Even out the lines so a single word is not left alone on the last one.
    const float total = MeasureTextEx(art.font, s.c_str(), size, .35f).x;
    if (total > width) width = std::min(width, total / std::ceil(total / width) * 1.15f);
    std::vector<Word> row;
    float used = 0;
    // Numbers stand out so the three offers can be compared at a glance.
    auto flush = [&] {
        float at = x - used / 2;
        for (auto &word : row) {
            bool number = word.s.find_first_of("0123456789") != std::string::npos;
            text(word.s, at, y, size, number ? gold : soft, 0);
            at += word.w + gap;
        }
        row.clear();
        used = 0;
        y += size * 1.3f;
    };
    std::istringstream parts(s);
    for (std::string word; parts >> word;) {
        float w = MeasureTextEx(art.font, word.c_str(), size, .35f).x;
        if (!row.empty() && used + gap + w > width) flush();
        used += w + (row.empty() ? 0 : gap);
        row.push_back({word, w});
    }
    flush();
}
void Views::cardBack(Rectangle b) {
    frameBox(b, rgb(0xb98645), rgb(0x37325a), rgb(0x1b1a2b));
    DrawRectangleLinesEx({b.x + 14, b.y + 14, b.width - 28, b.height - 28}, 2, rgb(0x5a5078));
    float x = b.x + b.width / 2, y = b.y + b.height / 2;
    DrawCircleGradient(int(x), int(y), 96, Fade(gold, .3f), Fade(gold, 0));
    // The eclipse: a ring of light behind a dark disc.
    DrawCircleV({x, y}, 52, gold);
    DrawCircleV({x + 5, y - 3}, 48, ink);
}
void Views::cardFace(int slot, Rectangle b, bool over) {
    const int c = r.choices[slot];
    const Card &card = r.catalog[c];
    const Color accent = accentOf(card.category), deep = ColorLerp(ink, accent, .3f);
    const float x = b.x + b.width / 2, y = b.y;
    const bool relic = card.category == Category::Artifact, evo = !relic && r.count(c) >= 2;
    if (over)
        for (int i = 1; i <= 4; ++i)
            DrawRectangleRec({b.x - 4 * i, b.y - 4 * i, b.width + 8 * i, b.height + 8 * i},
                             Fade(accent, .07f));
    frameBox(b, over ? paper : accent, over ? rgb(0x3b3754) : rgb(0x302d47), rgb(0x1d1c2d));
    // Header corners stay empty: 32 px at each side is reserved for per-card controls.
    const float label = MeasureTextEx(art.font, kinds[int(card.category)], 17, .35f).x;
    icon(*emblems[int(card.category)], x - label / 2 - 6, y + 27, 2, accent);
    text(kinds[int(card.category)], x + 14, y + 27, 17, accent);

    const Rectangle scene{b.x + 16, y + 48, b.width - 32, 148};
    frameBox(scene, ColorLerp(ink, accent, .55f), rgb(0x1a1929), deep, 2);
    BeginBlendMode(BLEND_ADDITIVE);
    DrawCircleGradient(int(x), int(scene.y + 78), 72, Fade(accent, .38f), Fade(accent, 0));
    EndBlendMode();
    for (int k = 0; k < 16; ++k) {
        float px = scene.x + 10 + (k * 97 + slot * 29) % int(scene.width - 20);
        float py = scene.y + scene.height - 10 - std::fmod(k * k * 23 + time * (9 + k % 5), 128.f);
        DrawRectangle(int(px), int(py), 3, 3, Fade(accent, .55f));
    }
    const float floor = scene.y + 126;
    if (c < 6) {
        DrawEllipse(int(x), int(floor), 104, 13, Fade(shadow, .6f));
        DrawEllipse(int(x), int(floor - 2), 96, 9, ColorLerp(ink, accent, .42f));
        const int step = int(time * 7);
        if (c < 3)
            art.hero(c, evo, {x, floor - 40}, 4, 0, step % 6, false);
        else {
            auto key = (evo ? "evo" : "ally") + num(c);
            auto size = art.size(key);
            const float scale = evo ? (c == 4 ? 3 : 4) : c == 4 ? 4 : c == 5 ? 5 : 6;
            for (int j : {-1, 1})
                art.draw(key, {x + j * 50, floor - size.y * scale / 2 + j * 3}, size.y * scale,
                         step + j + 1, j > 0);
        }
    } else {
        DrawRectangle(int(x) - 66, int(scene.y) + 8, 132, 132, shadow);
        DrawRectangle(int(x) - 64, int(scene.y) + 10, 128, 128, deep);
        portrait(c, {x, scene.y + 74}, 128, false);
    }
    if (!relic) {
        cardExtras(c, scene);
        cardTools(slot, b);
    }
    text(evo ? card.evolvedName : card.name, x, y + 224, 28, paper);
    DrawRectangle(int(x) - 60, int(y) + 245, 120, 2, ColorLerp(ink, accent, .5f));
    DrawPoly({x, y + 246}, 4, 5, 0, accent);
    describe(evo ? card.evolvedDescription : card.description, x, y + 271, b.width - 40, 18);
    const Rectangle foot{b.x + 16, y + b.height - 54, b.width - 32, 38};
    frameBox(foot, accent, over ? accent : rgb(0x29273d), over ? ColorBrightness(accent, -.2f) : ink, 2);
    keycap(num(slot + 1), x - 32, foot.y + 19);
    text("Chọn", x + 18, foot.y + 19, 20, over ? ink : accent);

    if (!relic && slot == 0) { // Run::deal puts the card promised by the die first.
        DrawRectangle(int(x) - 83, int(y) - 18, 166, 27, shadow);
        DrawRectangle(int(x) - 81, int(y) - 16, 162, 23, accent);
        text("Xúc xắc bảo đảm", x, y - 4, 17, ink);
    }
}
void Views::choices() {
    const bool relic = r.phase == Phase::Artifacts, ready = relic || rolling <= 0;
    int focus = -1;
    hint.clear();
    DrawRectangleGradientV(0, 0, 1280, 720, Fade(shadow, .95f), Fade(rgb(0x1a1730), .86f));
    const std::string heading = relic ? "CỔ VẬT CỦA BOSS" : "RƯƠNG CHIẾN LỢI PHẨM";
    text(heading, 640, 43, 38, gold);
    const float half = MeasureTextEx(art.font, heading.c_str(), 38, .35f).x / 2 + 26;
    DrawRectangleGradientH(int(640 - half - 150), 42, 150, 2, Fade(gold, 0), gold);
    DrawRectangleGradientH(int(640 + half), 42, 150, 2, gold, Fade(gold, 0));
    for (float x : {640 - half, 640 + half})
        DrawPoly({x, 43}, 4, 7, 0, gold);

    if (relic)
        text("Chọn một cổ vật để giữ cho các ải sau.", 640, 118, 23, paper);
    else {
        const int face = ready ? r.die : 1 + int(time * 22) % 6;
        const float hop = ready ? 0 : 7 * std::abs(std::sin(time * 19));
        frameBox({250, 77, 780, 74}, rim, rgb(0x2b2940), ink, 2);
        DrawEllipse(300, 144, 28, 5, Fade(shadow, .7f));
        art.draw("die" + num(face), {300, 113 - hop}, 64);
        if (!art.has("die1")) text(num(face), 300, 113, 42, gold);
        for (int i = 0; i < 3; ++i) {
            const int kind = std::array{1, 2, 0}[i];
            const bool on = (face - 1) / 2 == i;
            const Color accent = colors[kind];
            Rectangle b{350.f + 224 * i, 88, 214, 52};
            frameBox(b, on ? accent : rgb(0x45415a), on ? ColorLerp(ink, accent, .42f) : ink,
                     on ? ColorLerp(ink, accent, .2f) : ink, 2);
            icon(*emblems[kind], b.x + 28, b.y + 26, 3, on ? accent : rgb(0x77728c));
            text(std::array{"Lính", "Phép thuật", "Anh hùng"}[i], b.x + 54, b.y + (on ? 18 : 26), 20,
                 on ? paper : soft, 0);
            if (on) text(ready ? "Bảo đảm một thẻ" : "Đang tung", b.x + 54, b.y + 38, 15, accent, 0);
            text(std::array{"1–2", "3–4", "5–6"}[i], b.x + 202, b.y + (on ? 18 : 26), 18,
                 on ? paper : rgb(0x8d88a3), 2);
        }
    }

    for (int i = 0; i < 3; ++i) {
        Rectangle b{140.f + 350 * i, 182, 300, 376};
        // Cards turn over one after another once the die has settled.
        const float turn = relic ? 1 : ready ? std::clamp((dealt - i * .11f) / .26f, 0.f, 1.f) : 0;
        const bool open = turn >= 1, over = open && CheckCollisionPointRec(mouse, b);
        if (over) {
            b.y -= 8;
            focus = r.choices[i];
        }
        const float squeeze = std::max(.02f, std::abs(1 - 2 * turn)), x = b.x + b.width / 2;
        DrawEllipse(int(x), 566, 138 * squeeze, 8, Fade(shadow, .7f));
        rlPushMatrix();
        rlTranslatef(x, 0, 0);
        rlScalef(squeeze, 1, 1);
        rlTranslatef(-x, 0, 0);
        if (turn < .5f)
            cardBack(b);
        else
            cardFace(i, b, over);
        rlPopMatrix();
        if (open && !relic && useTools(i, b)) return;
        if (open && ((over && click) || IsKeyPressed(KEY_ONE + i))) {
            const int c = r.choices[i], copies = r.count(c);
            const unsigned before = activePairs();
            if (r.choose(i)) {
                if (!relic) announce(c, copies, before);
                intro = 2;
                saveNow();
            }
            return;
        }
    }

    const float left = relic ? 490 : 140;
    frameBox({left, 584, 300, 54}, rgb(0x4a465f), rgb(0x242237), ink, 2);
    if (relic) {
        text("Đang có", left + 20, 611, 20, paper, 0);
        slots(r.progress.artifacts, left + 132, 589, 44, true);
    } else {
        text("Giữ:  " + (r.locked < 0 ? "chưa có" : r.catalog[r.locked].name), left + 16, 601, 17,
             r.locked < 0 ? soft : gold, 0);
        text("Loại thẻ:  còn " + num(r.maxBanned - int(r.banned.size())) + " lượt", left + 16, 623, 17,
             soft, 0);
        text("Đội hình", 70, 196, 17, soft);
        squad(43, 212, 54, focus);
        if (hint.empty() && focus >= 0 && r.completes(focus) >= 0) {
            const auto &pair = r.pairs[r.completes(focus)];
            hint = pair.name + ":  " + pair.description;
        }
    }
    if (!relic) {
        const bool can = ready && r.canReroll;
        const bool pressed = button({490, 584, 300, 54}, r.canReroll ? "Tung lại" : "Đã tung lại", false, can);
        keycap("R", 758, 611, can);
        if ((pressed || (can && IsKeyPressed(KEY_R))) && r.reroll()) {
            rolling = .47f;
            saveNow();
        }
        const bool tree = button({840, 584, 300, 54}, "Kỹ năng   ·   " + num(r.progress.points) + " điểm");
        keycap("K", 1108, 611);
        if (ready && (tree || IsKeyPressed(KEY_K))) skills = true;
    }
    text(relic ? "Cổ vật có hiệu lực vĩnh viễn." : !hint.empty() ? hint
                 : "Thẻ theo bạn đến hết chiến dịch. Đủ ba thẻ giống nhau sẽ tiến hóa.",
         640, 682, 19, hint.empty() ? soft : gold);
}
void Views::reward() {
    if (r.phase == Phase::Cards || r.phase == Phase::Artifacts) {
        choices();
        return;
    }
    const bool chest = r.phase == Phase::Chest, lost = r.phase == Phase::Lost;
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .78f));
    panel({307, 113, 666, 484}, gold, ink);
    text(chest ? "VƯỢT PHÒNG " + num(r.room) : lost ? "THẤT BẠI" : "KHẢI HOÀN", 640, 174, 38, gold);
    art.draw(chest ? "relic31" : lost ? "relic15" : "relic33", {640, 289 + 4 * std::sin(time * 3)}, 146);
    text(chest  ? "Mở rương để tung xúc xắc và nhận thẻ."
         : lost ? "Thử lại phòng này với đội hình hiện tại."
                : "Bạn đã hạ cả ba boss và giữ được cổ vật.",
         640, 395, 22, paper);
    if (button({430, 435, 420, 62},
               chest  ? "Mở rương   ·   Enter"
               : lost ? "Thử lại   ·   Enter"
                      : "Về đại sảnh",
               true) ||
        IsKeyPressed(KEY_ENTER)) {
        if (chest) {
            r.openChest();
            rolling = .58f;
        } else if (lost) {
            r.start();
            intro = 2;
        } else
            r.menu();
        saveNow();
        return;
    }
    if (r.phase != Phase::Victory &&
        button({480, 518, 320, 47}, "Kỹ năng   ·   " + num(r.progress.points) + " điểm"))
        skills = true;
}
void Views::frame(float dt, float scale, Vector2 offset, bool interactive) {
    mouse = interactive ? Vector2{(GetMouseX() - offset.x) / scale, (GetMouseY() - offset.y) / scale}
                        : Vector2{-1, -1};
    click = interactive && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
    time += dt;
    delta = dt;
    dealt = rolling > 0 ? 0 : dealt + dt;
    rolling = std::max(0.f, rolling - dt);
    if (!paused) toast = std::max(0.f, toast - dt);
    if (interactive && IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();
#ifdef KINGDOM_DEV
    if (IsKeyPressed(KEY_F1)) debug = !debug;
#endif
    if (r.phase == Phase::Playing && interactive) {
        if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) paused = !paused;
        if (!IsWindowFocused()) paused = true;
        if (!paused) {
            intro = std::max(0.f, intro - dt);
            float dx =
                (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) - (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A));
            float dy =
                (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) - (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W));
            dash |= IsKeyPressed(KEY_SPACE);
            accumulator += std::min(dt, .20f);
            while (accumulator >= 1.f / 60 && r.phase == Phase::Playing) {
                r.tick(dx, dy, dash);
                dash = false;
                accumulator -= 1.f / 60;
            }
            if (r.phase != Phase::Playing) {
                accumulator = 0;
                saveNow();
            }
        }
    }
    auto c = r.cameraCenter();
    BeginScissorMode(int(offset.x), int(offset.y), int(1280 * scale), int(720 * scale));
    BeginMode2D({{offset.x + 640 * scale, offset.y + 395 * scale},
                 {std::round(c.x), std::round(c.y)},
                 0,
                 scale});
    art.field(r, time);
    if (r.phase == Phase::Playing) art.actors(r, r.elapsed);
    EndMode2D();
    BeginMode2D({offset, {}, 0, scale});
    if (skills)
        abilities();
    else if (choosing && r.phase == Phase::Menu)
        heroes();
    else if (r.phase == Phase::Menu)
        menu();
    else if (r.phase != Phase::Playing)
        reward();
    else if (!paused)
        hud();
    else {
        DrawRectangle(0, 0, 1280, 720, Fade(shadow, .82f));
        panel({331, 127, 618, 400}, gold, ink);
        squad(12, 104, 46);
        text("CỘNG HƯỞNG", 640, 556, 19, gold);
        synergies(560, 588);
        text("TẠM DỪNG", 640, 196, 34, gold);
        text("WASD / mũi tên   ·   Space lướt   ·   F11 toàn màn hình", 640, 257, 20, paper);
        text("Về sảnh sẽ lưu đội hình và bắt đầu lại phòng này.", 640, 300, 19, soft);
        if (button({466, 349, 348, 60}, "Tiếp tục   ·   P", true)) paused = false;
        if (button({466, 435, 348, 60}, "Về đại sảnh")) {
            saveNow();
            r.menu();
            paused = false;
            accumulator = 0;
        }
    }
    if (debug)
        text(TextFormat("%d FPS    %d enemies   %d shots   %.0f, %.0f", GetFPS(), int(r.enemies.size()),
                        int(r.shots.size()), r.player.x, r.player.y),
             15, 690, 20, WHITE, 0);
    if (saveError)
        text("Không thể đọc hoặc ghi tiến trình", 640, 22, 17, ORANGE);
    else if (!art.has("soldier") || !art.has("relic31"))
        text("Thiếu ảnh cục bộ", 1140, 692, 18, ORANGE);
    EndMode2D();
    EndScissorMode();
}
} // namespace arena
