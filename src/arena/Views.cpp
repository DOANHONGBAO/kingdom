#include "Views.hpp"
#include "Sounds.hpp"
#include "Dice.hpp"
#include "Skin.hpp"
#include <algorithm>
#include <cmath>
#include <rlgl.h>
#include <sstream>
namespace arena {
namespace {
const Color gold = rgb(0xffcc67), paper = rgb(0xfff3d8), ink = rgb(0x181827), soft = rgb(0xc4c2d8),
            rim = rgb(0x676079), mint = rgb(0x74ebce), panelBg = rgb(0x242438), shadow = rgb(0x100f1f);
const std::array<const char *, stageCount> areas{"Đồng Cỏ Gió",      "Nghĩa Địa Sương",      "Khe Nứt Hư Không",
                                                "Sa Mạc Hoàng Kim", "Băng Nguyên Vĩnh Cửu", "Cung Nhật Thực"};
const std::array<Color, 3> colors{mint, rgb(0x97c8ff), rgb(0xf29eff)};
std::string num(int n) { return std::to_string(n); }
// Text icons drawn by the game itself, so they show even without the local art set.
// '#' main tint, 'o' highlight, 'x' shade, 'k' outline.
using Icon = std::initializer_list<const char *>;
const Icon shieldIcon{"kkkkkkkkk", "k#oo####k", "k#o####xk", "k######xk", ".k####xk.", "..k##xk..", "...kkk..."};
const Icon skullIcon{".kkkkkkk.", "k#######k", "k#######k", "k#kk#kk#k", "k#kk#kk#k",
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

// A border of 3 is the ornate frame, 2 the plain one used for small boxes.
void frameBox(Rectangle b, Color line, Color top, Color bottom, int border = 3) {
    skin::frame(b, line, top, bottom, border > 2);
}
// The pale segment behind the fill shows how much was just lost.
void gauge(Rectangle v, float f, float trail, Color c, float tick = 0) {
    skin::gauge(v, f, trail, c, tick);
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
void Views::portrait(int c, Vector2 at, float box, bool moving, int star) {
    const bool evolved = star >= 3;
    int step = moving ? int(time * 7) : 0;
    if (const int owner = r.shapeOf(c); owner >= 0 && art.has("item" + num(owner))) {
        art.draw("item" + num(owner), at, 24 * std::max(1.f, std::floor(box / 24)));
        return;
    }
    if (c == Run::heroCard(r.hero) && !art.sheet(r.hero, art.look(r)).empty()) {
        art.figureIn(r.hero, art.look(r), evolved, {at.x - box / 2, at.y - box / 2, box, box}, std::max(1.f, std::floor(box / 40)), step % 6);
        return;
    }
    for (int i = 0; i < spellCount; ++i)
        if (c == Run::spellCard(Spell(i)) && art.fx.spells.icon(Spell(i), at, box)) return;
    if (Run::kindOf(c) == 0) {
        const float inner = box - 6;
        art.heroIn(Run::ownerOf(c), evolved, {at.x - inner / 2, at.y - inner / 2, inner, inner},
                   std::max(1.f, std::floor(box / 32)), step % 6);
        return;
    }
    auto key = (!troop(c) ? "card" : evolved ? "evo" : "ally") + num(c);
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
    const int shown = std::clamp(int(owned.size()) + int(next), 3, 6);
    for (int i = 0; i < shown; ++i) {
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
            skin::diamond(mid.x, mid.y, 2, rgb(0x4a465f));
    }
}
// Large text uses the pixel face, snapped to steps of its 16 px grid. Small text keeps the system
// face because stacked Vietnamese marks blur together there.
Views::Type Views::type(float size, bool heading) const {
    if (art.pixel.texture.id && size >= 22)
        return {art.pixel, size < 27 ? 24.f : size < 36 ? 32.f : size < 50 ? 48.f : 96.f, 0};
    return heading ? Type{art.title, size, 1.3f} : Type{art.font, size, .35f};
}
float Views::measure(const std::string &s, float size) const {
    auto [face, px, spacing] = type(size);
    return MeasureTextEx(face, s.c_str(), px, spacing).x;
}
void Views::text(const std::string &s, float x, float y, float size, Color tint, int align,
                 bool heading) {
    auto [face, px, spacing] = type(size, heading);
    std::string line = s;
    if (face.texture.id == art.pixel.texture.id) { // Its spaces are as wide as letters.
        for (std::size_t i; (i = line.find("  ")) != std::string::npos;)
            line.erase(i, 1);
        // It has no arrows. The letters stand for keys that do the same.
        for (auto [arrow, stand] : {std::pair{"→", ">"}, {"←", "<"}, {"↑", "W"}, {"↓", "S"}})
            for (std::size_t i; (i = line.find(arrow)) != std::string::npos;)
                line.replace(i, std::string(arrow).size(), stand);
    }
    float w = MeasureTextEx(face, line.c_str(), px, spacing).x;
    DrawTextEx(face, line.c_str(), {std::round(x - w * align * .5f), std::round(y - px * .53f)}, px, spacing,
               tint);
}
void Views::panel(Rectangle b, Color line, Color fill) {
    if (b.height > 100)
        skin::frame(b, line, fill, ColorLerp(fill, shadow, .3f), true);
    else
        skin::slab(b, line, fill);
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
std::string Views::treeLabel() const { return num(r.budget()) + (r.bossTree ? " lượt nâng" : " xu"); }
bool Views::underway() const { return !save.finished(r.progress) && (!save.untouched(r.progress) || history.going()); }
bool Views::trialsShut() const {
    for (Mode m : {Mode::Campaign, Mode::Rush, Mode::Endless, Mode::Daily})
        if (!r.modeShut(m)) return false;
    return true;
}
std::string Views::shutStages() const {
    std::string list;
    for (int i = r.locks.stages + 1; i <= stageCount; ++i) list += (list.empty() ? "" : i == stageCount ? " và " : ", ") + num(i);
    return "Ải " + list;
}
std::string Views::forfeits() const {
    int stones = 0;
    for (int n : r.progress.stones) stones += n;
    return "Mất hết cây kỹ năng của bảy tướng, " + num(int(r.progress.artifacts.size())) + " cổ vật và " + num(stones) + " đá tiến hóa.";
}
void Views::enterRun() {
    if (renewing) {
        const bool dropped = underway();
        history.abandon();
        save.restart(r, newEclipse, dropped);
    }
    front = renewing = false;
    save.enter(r);
    intro = 3;
    toast = 0;
    saveNow();
}
void Views::giveUp() {
    quitting = false;
    if (r.trial() || r.phase != Phase::Lost) return;
    history.abandon(Outcome::Lost);
    r.menu();
    save.restart(r, r.progress.eclipse, true);
    front = false;
    saveNow();
}
void Views::saveNow() {
    if (r.trial()) return; // Only its result is kept.
    saveError = !save.write(r);
    saveError |= !records.write(r, save.picks.size(), save.waiting);
    unsaved = 0;
}
void Views::leave() {
    // From the hall there is nothing new, and another tab may have played on since.
    if (r.phase != Phase::Menu && r.midRoom() && !r.trial()) saveNow();
}
void Views::menu() {
    const auto &p = r.progress;
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .86f));
    art.draw("eclipseseal", {640, 45}, 57);
    text("KINGDOM", 640, 106, 65, gold, 1, true);
    text("CỔNG NHẬT THỰC", 640, 158, 22, paper);
    static const std::array<Color, stageCount> moods{rgb(0x7fd06a), rgb(0x6fb8c9), rgb(0xc27bff),
                                                     rgb(0xffb347), rgb(0x8fe0ff), rgb(0xff6fae)};
    for (int i = 0; i < stageCount; ++i) {
        const float x = 118 + 358.f * float(i % 3), y = i < 3 ? 190.f : 364.f;
        const bool done = p.stage > i + 1 || (save.finished(p) && p.stage == i + 1), current = p.stage == i + 1 && !done;
        const bool shut = i >= r.locks.stages;
        const Color accent = shut ? rim : current ? gold : done ? mint : rim;
        panel({x, y, 328, 162}, accent, current && !shut ? rgb(0x2c2a40) : ink);
        DrawRectangleGradientV(int(x + 8), int(y + 8), 134, 146, shadow, Fade(moods[i], .3f));
        DrawCircleGradient(int(x + 75), int(y + 84), 70, Fade(moods[i], .44f), BLANK);
        DrawEllipse(int(x + 75), int(y + 140), 48, 7, Fade(shadow, .65f));
        const Boss &b = r.bosses[i];
        const Vector2 px = art.size(b.sprite);
        art.draw(b.sprite, {x + 75, y + 82}, std::min(122.f, 128 * px.y / px.x), int(time * 7), false,
                 shut ? rgb(0x6b6678) : current || done ? WHITE : rgb(0xaba5b8));
        if (shut) skin::padlock(x + 75, y + 78, soft);
        text("ẢI  0" + num(i + 1), x + 235, y + 28, 20, accent);
        text(areas[i], x + 235, y + 62, 19, paper);
        text(b.name, x + 235, y + 92, 16, soft);
        text(shut ? "TẠM KHÓA" : current ? "ĐANG MỞ" : done ? "ĐÃ QUA" : "CHƯA MỞ", x + 235, y + 131, 16, accent);
    }
    const bool stuck = r.stageShut(); // Every stage that can be played now is behind.
    std::string label = stuck                         ? "Bắt đầu lượt mới"
                        : save.waiting != Phase::Menu ? "Nhận thưởng"
                        : !save.field.empty()  ? "Đánh tiếp ải  " + num(p.stage)
                        : save.room == 1     ? "Vào ải  " + num(p.stage)
                                             : "Tiếp tục   /   Phòng " + num(save.room);
    const bool fresh = save.waiting == Phase::Menu && save.picks.empty() && save.room == 1 && save.field.empty();
    const bool swap = button({211, 551, 252, 59}, "") || IsKeyPressed(KEY_H);
    art.figureIn(r.hero, art.look(r), false, {218, 556, 56, 48}, 1, int(time * 6) % 6);
    text(r.title(), 278, 571, 18, paper, 0);
    text(save.underway(p) ? "Cấp " + num(r.journal.level) + "   ·   xem tướng   ·   H" : "Đổi anh hùng   ·   H", 278, 594, 14, soft, 0);
    if (button({476, 551, 304, 59}, label, true) || IsKeyPressed(KEY_ENTER)) {
        if (stuck) {
            showTitle(true); // It asks before the deck is dropped.
            confirming = true;
        } else {
            choosing = launching = fresh;
            if (!fresh) enterRun();
        }
    } else if (swap) {
        choosing = true;
        launching = false;
    } else if (button({793, 551, 276, 59}, "Nâng cấp   ·   " + treeLabel()) ||
               IsKeyPressed(KEY_K))
        skills = true;
    goalButton({30, 85, 238, 46});
    if (button({1040, 85, 210, 46}, "Vũ khí   ·   V") || IsKeyPressed(KEY_V)) showArmory(true);
    if (r.weapon != Weapon::None) art.weaponIcon(r.weapon, {1068, 108}, 34);
    bagButton({1040, 26, 210, 46});
    const bool trialsOff = trialsShut();
    if (button({820, 26, 208, 46}, trialsOff ? "Thử thách: khóa" : "Thử thách   ·   C", false, !trialsOff) || (!trialsOff && IsKeyPressed(KEY_C)))
        showTrials(true);
    if (button({30, 26, 210, 46}, "Màn hình chính") || IsKeyPressed(KEY_ESCAPE)) showTitle(true);
    if (stuck)
        text("Bạn đã qua các ải đang mở. " + shutStages() + " đang được chỉnh lại, tiến trình của bạn vẫn được giữ.", 640, 649, 21, gold);
    else
        text("Mỗi ải 3 vòng:   quái và tinh anh   ·   boss phụ 2 thanh máu   ·   boss chính 5 thanh máu", 640, 649, 21, paper);
    text("WASD hoặc phím mũi tên để di chuyển     /     Space để lướt     /     Tự động tấn công", 640,
         683, 18, soft);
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
    skin::masonry(1280, 64);
    skin::rail(0, 64, 1280);
    // Experience runs the whole width, below the rail and behind the portrait and plaque.
    const bool topLevel = r.journal.level >= r.maxLevel;
    DrawRectangle(0, 70, 1280, 10, shadow);
    DrawRectangle(0, 72, topLevel ? 1280 : int(1280.f * r.journal.xp / r.xpNeeded()), 6,
                  r.levelTime > 0 ? paper : topLevel ? gold : mint);

    // Hero and health
    frameBox({10, 5, 86, 86}, danger ? ColorLerp(gold, blood, pulse) : gold, rgb(0x4d4668), ink);
    skin::glow(53, 48, 36, Fade(gold, .5f));
    art.figureIn(r.hero, art.look(r), r.evolved(Run::heroCard(r.hero)), {16, 11, 74, 70}, 2, int(time * 6) % 6);
    ribbon("Cấp " + num(r.journal.level), 53, 86, gold);
    art.draw("dropheart", {121, 17}, danger && pulse > .5f ? 27 : 22);
    gauge({150, 6, 272, 20}, hp, hpTrail, blood, p.maxHp < 40 ? 1 / p.maxHp : 0);
    // The shield below it flashes while it comes back.
    const Color steel = rgb(0x8fb4e8);
    const float guard = p.maxShield > 0 ? std::clamp(p.shield / p.maxShield, 0.f, 1.f) : 0;
    icon(shieldIcon, 121, 45, 2, guard > 0 ? steel : soft);
    gauge({150, 28, 272, 18}, guard, 0, steel, p.maxShield < 40 ? 1 / p.maxShield : 0);
    skin::digits(num(int(p.shield)) + " / " + num(int(p.maxShield)), 286, 37, 2, paper);
    auto life = num(int(std::ceil(p.hp))) + " / " + num(int(std::ceil(p.maxHp)));
    skin::digits(life, 286, 16, 2, paper);

    growth();

    // Dash
    const bool ready = p.dashCooldown <= 0;
    const Color wind = rgb(0x6fd9ff);
    keycap("Space", 134, 58, ready);
    gauge({170, 51, 160, 13}, 1 - p.dashCooldown / r.dashPeriod, 0,
          ready ? wind : ColorBrightness(wind, -.35f));
    text(ready ? "Lướt" : TextFormat("Lướt  %.1f", p.dashCooldown), 342, 57, 16, ready ? wind : soft, 0);

    // Stage plaque
    frameBox({534, -8, 212, 98}, rgb(0xd08a3c), rgb(0x2c2440), rgb(0x211a31));
    for (int x : {534, 746})
        skin::stud(float(x), 66, 5, rgb(0xd08a3c));
    text(roomTitle(), 640, 14, 17, soft);
    int left = int(std::ceil(r.duration - r.elapsed));
    Color clock = left >= 30 ? gold : r.bossRoom() ? ColorLerp(ORANGE, blood, pulse) : mint;
    skin::digits(TextFormat("%02d:%02d", left / 60, left % 60), 640, 43, 4, clock);
    DrawRectangle(586, 73, 100, 2, rgb(0x5a546f));
    for (int i = 1; i <= Run::lastRoom; ++i) {
        float x = 640.f + 36 * (i - 2);
        Color c = i < r.room ? rgb(0xb98645) : i == r.room ? paper : rgb(0x5a546f);
        if (i == r.room) skin::glow(x, 74, 15, Fade(gold, .8f));
        if (i > 1)
            icon(skullIcon, x, 74, i == Run::lastRoom ? 3 : 2, c);
        else
            skin::stud(x, 74, i == r.room ? 3 : 2, c);
    }

    // Kills, deck, pause
    icon(skullIcon, 802, 33, 3, paper);
    skin::digits(num(r.kills), 829, 24, 3, paper, 0);
    text("hạ gục", 827, 47, 15, soft, 0);
    int pairs = 0;
    for (int i = 0; i < int(r.pairs.size()); ++i)
        pairs += r.active(i);
    icon(swordIcon, 936, 33, 3, colors[1]);
    skin::digits(num(int(r.allies.size())) + "/" + num(r.maxSoldiers), 962, 24, 3, paper, 0);
    text("lính", 960, 47, 15, soft, 0);
    icon(starIcon, 1066, 33, 3, pairs ? gold : rim);
    skin::digits(num(pairs), 1092, 24, 3, paper, 0);
    text("cộng hưởng", 1090, 47, 15, soft, 0);
    squad(12, squadTop(), 46);
    if (toast > 0)
        for (size_t i = 0; i < toasts.size(); ++i)
            ribbon(toasts[i], 640, 212 + 32 * float(i), Fade(gold, std::min(1.f, toast)));
    if (button({1206, 9, 60, 46}, "")) paused = true;
    for (int x : {1227, 1239})
        DrawRectangle(x, 22, 7, 20, paper);

    bagButton({1204, 190, 66, 44});
    if (r.weapon != Weapon::None) {
        frameBox({1150, 190, 46, 44}, r.weaponCooldown > 0 ? rim : gold, ink, shadow, 2);
        art.weaponIcon(r.weapon, {1173, 211}, 34);
        if (r.weaponCooldown > 0) {
            DrawRectangle(1153, 218, 40, 13, Fade(ink, .91f));
            text(TextFormat("%.1f", r.weaponCooldown), 1173, 224, 13, paper);
        }
    }
    speedButtons();
    spellBar();
    if (auto boss = r.boss()) {
        const float life = boss->hp / boss->maxHp;
        bossTrail = r.elapsed < .1f ? life : std::max(life, bossTrail - delta * .25f);
        // Bosses close in from above, so their bar stays clear of them at the bottom edge.
        frameBox({340, 655, 600, 53}, rgb(0x8d4152), Fade(rgb(0x33203a), .96f), Fade(ink, .96f), 2);
        icon(skullIcon, 366, 681, 4, rgb(0xffb29a));
        text(r.bossOf(*boss).name, 394, 669, 19, paper, 0);
        // One bar at a time, with the next one behind it. A bar that is gone does not come back.
        static constexpr std::array tints{0xff4a5cu, 0xff7a45u, 0xffb83eu, 0x9a6bffu, 0x4fb4ffu};
        const int phases = int(r.bossOf(*boss).phases.size()), left = phases - boss->wrath;
        const float bar = std::clamp(life * float(phases) - float(left - 1), 0.f, 1.f), trail = std::clamp(bossTrail * float(phases) - float(left - 1), 0.f, 1.f);
        auto tint = [&](int n) { return rgb(tints[std::size_t(n - 1) % tints.size()]); };
        gauge({392, 681, 536, 19}, bar, trail, tint(left));
        if (left > 1) DrawRectangle(int(394 + 532 * bar), 696, int(532 * (1 - bar)), 2, tint(left - 1));
        if (phases > 1)
            for (int i = 0; i < phases; ++i)
                skin::stud(918 - 17 * float(i), 668, 6, i < left ? tint(i + 1) : rgb(0x4a3a52));
        if (boss->armor > 0) DrawRectangle(394, 703, int(532 * boss->armor / boss->maxArmor), 3, rgb(0xb9cbe6));
        if (r.shielded(*boss)) text("Đang có khiên", 660, 669, 17, rgb(0xe58aff));
        if (r.bossRoom()) return;
    }
    const bool surge = std::fmod(r.elapsed, float(r.surgePeriod)) > r.surgePeriod - 3 &&
                       r.elapsed + 3 < r.duration;
    if (surge || intro > 0) {
        frameBox({430, 101, 420, 42}, surge ? ColorLerp(gold, blood, pulse) : rim, Fade(ink, .92f),
                 Fade(ink, .92f), 2);
        text(surge ? "Bầy quái đang áp sát!" : r.bossRoom() ? "Hạ boss trước khi hết giờ" : "Sống sót tới hết giờ   ·   Né đòn bằng Space", 640, 122,
             surge ? 22 : 19, surge ? gold : paper);
    }
}
void Views::cast(Spell spell) {
    if (r.castSpell(spell)) saveNow(); // Spent for good, also when the game closes now.
}
void Views::spellBar() {
    if (std::none_of(r.spells.begin(), r.spells.end(), [](int n) { return n > 0; })) return;
    const float y = r.boss() && r.bossRoom() ? 586.f : 646.f;
    for (int i = 0; i < spellCount; ++i) {
        const Rectangle b{516.f + 64 * float(i), y, 56, 56};
        const int held = r.spells[std::size_t(i)];
        const bool can = held > 0 && !r.ritual, over = held && CheckCollisionPointRec(mouse, b);
        frameBox(b, over ? paper : can ? colors[2] : rim, Fade(ink, held ? .92f : .55f), Fade(shadow, held ? .92f : .55f), 2);
        portrait(Run::spellCard(Spell(i)), {b.x + 28, b.y + 27}, 44, false);
        if (!can) DrawRectangleRec({b.x + 3, b.y + 3, 50, 50}, Fade(ink, held ? .45f : .72f));
        if (held > 1) text("×" + num(held), b.x + 52, b.y + 12, 15, paper, 2);
        if (held) keycap(num(i + 1), b.x + 28, b.y + 54, can);
        if (over) {
            const std::string label = r.catalog[Run::spellCard(Spell(i))].name + ":  " + r.catalog[Run::spellCard(Spell(i))].description;
            const float w = measure(label, 16) + 28;
            DrawRectangleRec({640 - w / 2, y - 36, w, 28}, Fade(ink, .94f));
            text(label, 640, y - 22, 16, paper);
            if (click) cast(Spell(i));
        }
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
    frameBox(b, rgb(0xd08a3c), rgb(0x2f2a4c), rgb(0x272240));
    const float x = b.x + b.width / 2, y = b.y + b.height / 2;
    skin::glow(x, y, 108, Fade(gold, .4f));
    // The eclipse: a ring of light behind a dark disc.
    for (int i = 0; i < 12; ++i) {
        const float a = i * PI / 6;
        skin::diamond(x + 78 * std::cos(a), y + 78 * std::sin(a), i % 3 ? 1 : 3, gold, 4);
    }
    skin::disc(x, y, 58, 58, rgb(0xa75430));
    skin::disc(x, y, 54, 54, gold);
    skin::disc(x - 2, y + 2, 50, 50, paper);
    skin::disc(x + 4, y - 4, 48, 48, ink);
}
void Views::cardFace(int slot, Rectangle b, bool over) {
    const int c = r.choices[slot];
    const Card &card = r.catalog[c];
    const Color accent = accentOf(card.category), deep = ColorLerp(ink, accent, .3f);
    const float x = b.x + b.width / 2, y = b.y;
    const bool relic = card.category == Category::Artifact;
    const int star = r.stars[slot];
    const bool evo = !relic && star >= 3;
    const Color rank = starColors[star - 1];
    if (over)
        for (int i = 1; i <= 4; ++i)
            DrawRectangleRec({b.x - 4 * i, b.y - 4 * i, b.width + 8 * i, b.height + 8 * i},
                             Fade(accent, .07f));
    frameBox(b, over ? paper : relic ? accent : rank, over ? rgb(0x3b3754) : rgb(0x302d47), rgb(0x1d1c2d));
    // Header corners stay empty: 32 px at each side is reserved for per-card controls.
    const float label = MeasureTextEx(art.font, kinds[int(card.category)], 17, .35f).x;
    icon(*emblems[int(card.category)], x - label / 2 - 6, y + 27, 2, accent);
    text(kinds[int(card.category)], x + 14, y + 27, 17, accent);

    const Rectangle scene{b.x + 16, y + 48, b.width - 32, 148};
    frameBox(scene, ColorLerp(ink, accent, .55f), rgb(0x1a1929), deep, 2);
    skin::glow(x, scene.y + 72, 66, Fade(accent, .42f));
    for (int k = 0; k < 16; ++k) {
        float px = scene.x + 10 + (k * 97 + slot * 29) % int(scene.width - 20);
        float py = scene.y + scene.height - 10 - std::fmod(k * k * 23 + time * (9 + k % 5), 128.f);
        DrawRectangle(int(px) / 2 * 2, int(py) / 2 * 2, 2, k % 3 ? 2 : 4, Fade(accent, .7f));
    }
    const float floor = scene.y + 126;
    const bool lead = Run::kindOf(c) == 0;
    if (troop(c) || lead) {
        skin::disc(x, floor + 4, 108, 14, shadow);
        skin::disc(x, floor, 104, 13, ColorLerp(ink, accent, .3f));
        skin::disc(x, floor - 2, 96, 9, ColorLerp(ink, accent, .5f));
        const int step = int(time * 7);
        if (lead)
            art.hero(Run::ownerOf(c), evo || r.evolved(c), {x, floor - 30}, 3, 0, step % 6, false);
        else {
            auto key = (evo ? "evo" : "ally") + num(c);
            auto size = art.size(key);
            const float scale = art.sheeted(0) ? 4.f : evo ? (c == 4 ? 3 : 4) : c == 4 ? 4 : c == 5 ? 5 : 6;
            art.draw(key, {x, floor - size.y * scale / 2}, size.y * scale, step);
        }
    } else {
        frameBox({x - 68, scene.y + 6, 136, 136}, accent, deep, deep, 2);
        portrait(c, {x, scene.y + 74}, 128, false);
    }
    if (r.shapeOf(c) >= 0)
        ribbon("Vật phẩm đặc biệt", x, scene.y + 16, rgb(0x6fd9ff));
    else if (relic && r.count(c)) ribbon("Đã có, đổi " + num(r.spareCoins) + " xu", x, scene.y + 16, gold);
    if (!relic) {
        cardExtras({c, star}, scene);
        elementTag(c, scene.x + 5, scene.y + 42);
        cardTools(slot, b);
    }
    text(evo ? card.evolvedName : card.name, x, y + 224, 28, paper);
    DrawRectangle(int(x) - 60, int(y) + 245, 120, 2, ColorLerp(ink, accent, .5f));
    skin::stud(x, y + 246, 3, accent);
    describe(relic ? card.description : r.blurb({c, star}), x, y + 268, b.width - 40, 18);
    const Rectangle foot{b.x + 42, y + b.height - 62, b.width - 84, 40};
    frameBox(foot, accent, over ? accent : rgb(0x29273d), over ? ColorBrightness(accent, -.2f) : ink, 2);
    keycap(num(slot + 1), x - 32, foot.y + 20);
    text("Chọn", x + 18, foot.y + 20, 22, over ? ink : accent);

    if (!relic) {
        const float w = 74 + MeasureTextEx(art.font, starNames[star - 1], 17, .35f).x + 14 * (star - 1);
        skin::slab({std::round(x - w / 2), y - 18, std::round(w), 28}, rank, rank);
        text(starNames[star - 1], x - w / 2 + 16, y - 4, 17, ink, 0);
        for (int i = 0; i < star; ++i)
            icon(starIcon, x + w / 2 - 20 - 14 * i, y - 4, 2, rgb(0x3a2a3d));
    }
}
void Views::choices() {
    const bool relic = r.phase == Phase::Artifacts, ready = relic || !r.rolled || rolling <= 0;
    const bool settled = ready && dealt >= dice::fly; // The dice lie in their two slots.
    const std::array<float, dice::count> slot{281, 334, 387};
    const int result = r.rolled ? Run::quality(r.dice) : 1;
    int focus = -1;
    hint.clear();
    DrawRectangleGradientV(0, 0, 1280, 720, Fade(shadow, .95f), Fade(rgb(0x1a1730), .86f));
    const std::string heading = relic ? "RƯƠNG CỔ VẬT CỦA BOSS" : r.rolled ? (r.rollLevel() ? "LÊN CẤP " + num(r.rollLevel()) : std::string("TUNG XÚC XẮC")) : "THƯỞNG VƯỢT PHÒNG";
    text(heading, 640, 43, 38, gold);
    const float half = measure(heading, 38) / 2 + 26;
    for (float side : {-1.f, 1.f}) {
        const int end = int(640 + side * (half + 130)), start = int(640 + side * half);
        skin::rail(std::min(start, end), 41, 130);
        skin::stud(float(end), 43, 2, gold);
        skin::stud(start + side * 22, 43, 3, gold);
        skin::stud(float(start), 43, 5, gold);
    }

    if (ready) bagButton({1090, 22, 156, 44});
    if (relic)
        text("Chọn một cổ vật. Cổ vật được giữ đến khi bạn bỏ cuộc.", 640, 118, 23, paper);
    else if (!r.rolled)
        text("Chọn một lính sao Bạc.", 640, 118, 24, paper);
    else {
        frameBox({250, 77, 780, 74}, rim, rgb(0x2b2940), ink, 2);
        for (float x : slot) skin::disc(x, 134, 20, 7, shadow, 2);
        if (settled)
            for (int i = 0; i < dice::count; ++i)
                if (r.dice[i]) dice::draw({slot[i], 114}, 20, dice::pose(i, r.dice[i], 9, throws).turn, skin::outline);
        // The lights run along the row until all dice lie still.
        const float age = dice::toss - rolling;
        const bool known = ready || age > dice::still;
        const int tier = known ? result : 1 + int(age * 15) % 3;
        for (int i = 0; i < 3; ++i) { // Platinum comes from merging only.
            const bool on = tier == i + 1;
            const Color metal = known ? starColors[i] : ColorLerp(ink, starColors[i], .55f);
            Rectangle b{421.f + 200 * i, 88, 194, 52};
            frameBox(b, on ? metal : rgb(0x45415a), on ? ColorLerp(ink, metal, .42f) : ink,
                     on ? ColorLerp(ink, metal, .2f) : ink, 2);
            text(starNames[i], b.x + 12, b.y + 17, 22, on ? paper : soft, 0);
            medals(i + 1, b.x + 185 - 4 * (i + 1), b.y + 18, 1);
            text(std::array{"Các tổ hợp còn lại", "Ba số liền nhau", "Ba mặt giống nhau"}[i], b.x + 12, b.y + 38, 15,
                 on ? metal : rgb(0x8d88a3), 0);
        }
    }

    for (int i = 0; i < 3; ++i) {
        Rectangle b{140.f + 350 * i, 182, 300, 376};
        // Cards turn over one after another once the die has settled.
        const float wait = r.rolled && !relic ? .14f : 0, turn = ready ? std::clamp((dealt - wait - i * .11f) / .26f, 0.f, 1.f) : 0;
        const bool open = turn >= 1, over = open && CheckCollisionPointRec(mouse, b);
        if (over) {
            b.y -= 8;
            focus = r.choices[i];
        }
        const float squeeze = std::max(.02f, std::abs(1 - 2 * turn)), x = b.x + b.width / 2;
        skin::disc(x, 566, 138 * squeeze, 10, Fade(shadow, .7f), 2);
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
            const int c = r.choices[i], forged = relic ? 0 : r.merges({c, r.stars[i]});
            const unsigned before = activePairs();
            if (r.choose(i)) {
                if (!relic) announce(c, forged, before);
                if (r.phase == Phase::Cards)
                    toss(); // The next draft follows at once.
                else if (relic || r.elapsed == 0)
                    intro = 2;
                saveNow();
            }
            return;
        }
    }

    // Artifacts survive into new campaigns, so there can be up to six.
    const float wide = relic ? 144 + 52.f * std::clamp(int(r.progress.artifacts.size()) + 1, 3, 6) : 300;
    const float left = relic ? 640 - wide / 2 : 140;
    frameBox({left, 584, wide, 54}, rgb(0x4a465f), rgb(0x242237), ink, 2);
    if (relic) {
        text("Đang có", left + 20, 611, 22, paper, 0);
        slots(r.progress.artifacts, left + 132, 589, 44, true);
    } else {
        text("Giữ:  " + (r.locked < 0 ? "chưa có" : r.catalog[r.locked].name + " (" + starNames[r.lockedStar - 1] + ")"), left + 16, 601, 17,
             r.locked < 0 ? soft : gold, 0);
        text("Phép: nhặt ở hố tím trong phòng 1", left + 16, 623, 17,
             soft, 0);
        text("Đội hình", 70, 196, 17, soft);
        squad(43, 212, 54, focus);
        if (hint.empty() && focus >= 0 && r.completes(focus) >= 0) {
            const auto &pair = r.pairs[r.completes(focus)];
            hint = pair.name + ":  " + pair.description;
        }
        if (hint.empty() && focus >= 0) hint = elementHint(focus);
    }
    if (!relic) {
        const bool can = ready && r.canReroll;
        const bool pressed = r.rolled && button({490, 584, 300, 54}, r.canReroll ? "Tung lại" : "Đã tung lại", false, can);
        if (r.rolled) keycap("R", 758, 611, can);
        if ((pressed || (can && IsKeyPressed(KEY_R))) && r.reroll()) {
            toss();
            saveNow();
        }
        const bool tree = !r.trial() && button({840, 584, 300, 54}, "Nâng cấp   ·   " + treeLabel());
        if (!r.trial()) keycap("K", 1108, 611);
        if (ready && !r.trial() && (tree || IsKeyPressed(KEY_K))) skills = true;
    }
    text(relic ? "Cổ vật có hiệu lực ở mọi phòng, đến khi bạn bỏ cuộc." : !hint.empty() ? hint
                 : "Ba bản giống nhau, cùng số sao sẽ ghép lên một sao.",
         640, 682, 19, hint.empty() ? soft : gold);
    if (relic || !r.rolled || settled) return;
    // The throw takes the stage in front of the face-down cards, then the dice move up to their slots.
    constexpr Vector2 middle{640, 410};
    constexpr float big = 50;
    const Color metal = starColors[result - 1];
    if (!ready) {
        const float age = dice::toss - rolling;
        DrawRectangle(0, 156, 1280, 564, Fade(shadow, .72f * std::min(1.f, age / .12f)));
        dice::tumble(middle, big, r.dice, age, throws, metal, result);
        if (const float shown = age - dice::still; shown > 0) {
            const std::string name = starNames[result - 1];
            const float pop = 40 + 14 * std::max(0.f, 1 - shown / .1f);
            text(name, 642, 504, pop, shadow);
            text(name, 640, 502, pop, metal);
            medals(result, 640, 538, 3);
        }
        return;
    }
    const float t = dealt / dice::fly, k = t * t * (3 - 2 * t);
    for (int i : {0, 2, 1}) {
        const Vector2 from = dice::rest(i, middle, big);
        dice::draw({from.x + (slot[i] - from.x) * k, from.y + (114 - from.y) * k - 26 * std::sin(PI * k)},
                   big + (20 - big) * k, dice::pose(i, r.dice[i], 9, throws).turn, metal);
    }
}
void Views::toss() {
    ++throws;
    rolling = r.phase == Phase::Cards && r.rolled ? dice::toss : 0;
    audibleToss = rolling > 0;
    dealt = 0;
}
void Views::showToss(float age) {
    rolling = dice::toss - age;
    dealt = std::max(0.f, -rolling);
    rolling = std::max(0.f, rolling);
}
void Views::setSpeed(int times) {
    if (settings.speed == times) return;
    settings.speed = times;
    if (!settings.write()) saveError = true;
}
void Views::speedButtons() {
    for (int n = 1; n <= 3; ++n)
        if (button({1138.f + 45 * float(n - 1), 242, 42, 36}, "x" + num(n), settings.speed == n)) setSpeed(n);
    keycap("Tab", 1116, 260);
}
void Views::reward() {
    if (r.phase == Phase::Cards || (r.phase == Phase::Artifacts && recapped)) {
        choices();
        return;
    }
    if (pactOpen && r.pactReward().card >= 0)
        pact();
    else if (r.phase == Phase::Event)
        pitScreen();
    else if (r.trial())
        trialRecap();
    else
        recap();
}
void Views::bidFarewell(const Enemy &boss) {
    lord = boss;
    outro = Fx::scene;
    r.warnings.clear(); // Its last threats die with it.
    r.beams.clear();
    r.waves.clear();
    r.swings.clear();
    std::erase_if(r.shots, [](auto &s) { return s.hostile; });
}
void Views::frame(float dt, float scale, Vector2 offset, bool interactive) {
    if (morph > 0 && interactive) { // Everything else waits for the evolution scene.
        const bool skip = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || web::tapped() || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);
        const float left = morph - std::min(dt, .1f);
        morph = skip && morph < 2.9f ? 0 : std::max(left, 0.f);
        if (morph <= 0 && r.phase == Phase::Cards) toss();
        interactive = false;
    }
    const bool parting = outro > 0;
    if (parting) {
        const bool skip = interactive && (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || web::tapped() || IsKeyPressed(KEY_ENTER));
        outro = skip && outro < Fx::scene - .4f ? 0 : std::max(0.f, outro - std::min(dt, .1f));
        if (outro <= 0 && r.phase == Phase::Cards) toss();
        interactive = false;
    }
    if (web::on && ranks.version != web::ranksVersion()) {
        ranks.version = web::ranksVersion();
        readRanks(web::ranks());
    }
    mouse = interactive ? Vector2{(GetMouseX() - offset.x) / scale, (GetMouseY() - offset.y) / scale}
                        : Vector2{-1, -1};
    click = interactive && (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) | web::tapped());
    time += dt;
    delta = dt;
    dealt = rolling > 0 ? 0 : dealt + dt;
    rolling = std::max(0.f, rolling - dt);
    if (rolling > 0 && interactive && (click || IsKeyPressed(KEY_ENTER))) { // Skip the throw.
        rolling = 0;
        dealt = dice::fly;
        click = false;
    }
    if (!paused) toast = std::max(0.f, toast - dt);
    if (interactive && !web::on && IsKeyPressed(KEY_F11)) {
        settings.fullscreen = !settings.fullscreen;
        applySettings();
    }
#ifdef KINGDOM_DEV
    if (IsKeyPressed(KEY_F1)) debug = !debug;
#endif
    if (interactive && IsKeyPressed(KEY_B) && (bagOpen || bagAllowed())) bagOpen = !bagOpen;
    if (r.phase == Phase::Playing && interactive && !options && !bagOpen) {
        if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) paused = !paused;
        if (settings.autoPause && !(IsWindowFocused() && web::focused())) paused = true;
        if (!paused) {
            intro = std::max(0.f, intro - dt);
            float dx =
                (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) - (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A));
            float dy =
                (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) - (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W));
            dash |= IsKeyPressed(KEY_SPACE);
            if (IsKeyPressed(KEY_E) && r.useStone()) saveNow(); // Spent for good, also when the game closes now.
            for (int i = 0; i < spellCount; ++i)
                if (IsKeyPressed(KEY_ONE + i)) cast(Spell(i));
            if (IsKeyPressed(KEY_TAB)) setSpeed(settings.speed % 3 + 1);
            if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON) && !r.allies.empty()) {
                const Vec at = r.cameraCenter();
                r.placeSquad(at.x + mouse.x - 640, at.y + mouse.y - 395);
            }
            // More steps of the same length, so the rules stay the same at any speed.
            accumulator += std::min(dt, .20f) * float(settings.speed);
            while (accumulator >= 1.f / 60 && r.phase == Phase::Playing) {
                const int form = r.form();
                const Enemy *boss = r.bossRoom() && !r.trial() ? r.boss() : nullptr;
                const Enemy last = boss ? *boss : Enemy{};
                r.tick(dx, dy, dash);
                dash = false;
                accumulator -= 1.f / 60;
                if (boss && !r.boss() && r.phase != Phase::Playing && r.phase != Phase::Lost) bidFarewell(last);
                if (r.form() > form) {
                    showMorph(r.form(), 0);
                    accumulator = 0;
                    break;
                }
            }
            if (r.phase != Phase::Playing) {
                accumulator = 0;
                if (r.phase == Phase::Cards) { // A level-up. The room goes on afterwards.
                    if (outro <= 0) toss();
                    saveNow(); // Closing the game must not throw the dice again.
                }
                else {
                    if (r.phase != Phase::Event) r.trial() ? endTrial() : records.submit(r);
                    recapped = false;
                    saveNow();
                }
            }
        }
    }
    if (interactive) follow(r.phase == Phase::Playing && !paused && !options && !bagOpen ? dt : 0);
    if (sounds) {
        const float level = float(settings.effects) / 10;
        const bool quiet = front || (settings.autoPause && !(IsWindowFocused() && web::focused()));
        sounds->update(r, quiet ? 0.f : level * level, dt, audibleToss);
    }
    audibleToss = false;
    art.fx.update(r, parting ? std::min(dt, .1f) : 0);
    auto c = r.cameraCenter();
    const Vector2 jolt = art.fx.shake();
    if (settings.shake) {
        c.x += jolt.x;
        c.y += jolt.y;
    }
    BeginScissorMode(int(offset.x), int(offset.y), int(1280 * scale), int(720 * scale));
    BeginMode2D({{offset.x + 640 * scale, offset.y + 395 * scale},
                 {std::round(c.x), std::round(c.y)},
                 0,
                 scale});
    art.field(r, time);
    if (r.phase == Phase::Playing) {
        art.landmarks(r);
        art.gems(r, r.elapsed);
        art.omens(r, r.elapsed);
        art.weaponEffects(r);
        if (!r.allies.empty() && (r.post.x != 0 || r.post.y != 0)) { // The chosen post of the soldiers.
            const int x = int(r.player.x + r.post.x), y = int(r.player.y + r.post.y);
            DrawEllipseLines(x, y, 26, 11, Fade(gold, .8f));
            DrawRectangle(x - 1, y - 30, 3, 31, rgb(0x5b3a2a));
            DrawTriangle({float(x + 2), float(y - 30)}, {float(x + 2), float(y - 16)}, {float(x + 20), float(y - 23)}, gold);
        }
        art.actors(r, r.elapsed);
        art.eclipse(r, r.elapsed);
        art.levelUp(r);
        art.evolution(r, time);
    }
    if (parting) { // It shudders where it fell, and goes with the last blast.
        const float past = Fx::scene - outro;
        const bool stands = past < Fx::dying;
        if (stands) {
            Enemy body = lord;
            body.x += 5 * std::sin(past * 70) * past;
            body.flash = std::fmod(past, .16f) < .07f ? .1f : 0;
            body.cast = body.charge = body.tell = body.swing = body.hop = body.veil = body.strike = body.armor = 0;
            r.enemies.push_back(body); // Only for this drawing.
        }
        art.actors(r, r.elapsed + past);
        if (stands) r.enemies.pop_back();
    }
    EndMode2D();
    BeginMode2D({offset, {}, 0, scale});
    if (morph > 0)
        morphScene();
    else if (parting)
        ; // Nothing covers its last moments.
    else if (options)
        settingsScreen();
    else if (bagOpen)
        bag();
    else if (skills)
        abilities();
    else if (goalsOpen && r.phase == Phase::Menu)
        goalBoard();
    else if (historyOpen && r.phase == Phase::Menu)
        historyScreen();
    else if (ranksOpen && r.phase == Phase::Menu)
        rankScreen();
    else if (trialsOpen && r.phase == Phase::Menu)
        trials();
    else if (armoryOpen && r.phase == Phase::Menu)
        armory();
    else if (choosing && r.phase == Phase::Menu)
        heroes();
    else if (r.phase == Phase::Menu && front)
        title();
    else if (r.phase == Phase::Menu)
        menu();
    else if (r.phase != Phase::Playing)
        reward();
    else if (!paused) {
        hud();
        omenHud();
        const auto type = hazardFor(mapFor(r.progress.stage, r.room));
        const auto underfoot = r.hazardAt(r.player.x, r.player.y);
        const Color status = underfoot != Hazard::None || r.terrainBurn > 0 ? rgb(0xffb064) : soft;
        const std::string label = r.terrainBurn > 0 && underfoot != Hazard::Lava
                                    ? "Đang cháy" : hazardHint(type);
        DrawRectangle(16, 663, 335, 31, Fade(ink, .86f));
        text(label, 26, 678, 17, status, 0);
        curseList();
        if (interactive && IsKeyPressed(KEY_M)) showMap = !showMap;
        if (showMap) {
            frameBox({1050, 555, 220, 154}, rim, Fade(ink, .93f), ink, 2);
            art.minimap(r, {1060, 563, 200, 120});
            text("[M]  Bản đồ", 1061, 694, 15, paper, 0);
            if (r.fort.state == FortState::Fighting)
                text(num(r.fort.guards) + " hộ vệ", 1258, 694, 15, gold, 2);
        }
    } else {
        DrawRectangle(0, 0, 1280, 720, Fade(shadow, .82f));
        panel({331, 127, 618, 412}, gold, ink);
        squad(12, squadTop(), 46);
        text("Cấp " + num(r.journal.level) + ":   +" + num(int(std::lround(r.levelBonus(0)))) + " máu tối đa   ·   +" +
                 num(int(std::lround(r.levelBonus(1) * 100))) + "% sát thương",
             640, 325, 18, mint);
        text("CỘNG HƯỞNG", 640, 556, 19, gold);
        synergies(560, 588);
        curseList();
        text("TẠM DỪNG", 640, 196, 34, gold);
        text("WASD / mũi tên   ·   Space lướt   ·   F11 toàn màn hình", 640, 257, 20, paper);
        text("Chuột phải chọn chỗ đứng cho lính   ·   Tab đổi tốc độ x1, x2, x3", 640, 281, 18, paper);
        text(r.trial() ? "Về sảnh sẽ kết thúc lượt thử thách này."
             : !r.bossRoom() ? "Về sảnh hoặc thoát game sẽ lưu trận này để đánh tiếp."
                             : "Về sảnh sẽ lưu đội hình và bắt đầu lại phòng này.", 640, 304, 18, soft);
        lawBanner();
        if (button({466, 349, 348, 48}, "Tiếp tục   ·   P", true)) paused = false;
        bagButton({466, 408, 348, 48});
        if (button({649, 467, 165, 48}, "Cài đặt")) options = true;
        if (button({466, 467, 173, 48}, "Về đại sảnh")) {
            if (r.trial()) {
                endTrial();
                leaveTrial();
            } else {
                saveNow();
                r.menu();
                paused = false;
                accumulator = 0;
            }
        }
    }
    if (debug)
        text(TextFormat("%d FPS    %d enemies   %d shots   %d effects   %.0f, %.0f", GetFPS(),
                        int(r.enemies.size()), int(r.shots.size()), art.fx.count(), r.player.x, r.player.y),
             15, 690, 20, WHITE, 0);
    if (settings.showFps && !debug) text(TextFormat("%d FPS", GetFPS()), 1268, r.phase == Phase::Playing && showMap ? 504 : 706, 16, soft, 2);
    if (saveError)
        text("Không thể đọc hoặc ghi tiến trình", 640, 22, 17, ORANGE);
    else if (!art.has("card9"))
        text("Thiếu hình vật phẩm", 1140, r.phase == Phase::Playing && showMap ? 530 : 692, 18, ORANGE);
    EndMode2D();
    EndScissorMode();
}
} // namespace arena
