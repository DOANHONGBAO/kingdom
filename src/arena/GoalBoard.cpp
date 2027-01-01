#include "Views.hpp"
#include "Skin.hpp"
#include <cmath>

namespace arena {
namespace {
const Color ink = rgb(0x191828), paper = rgb(0xfff2d9), gold = rgb(0xffca68), soft = rgb(0xb8b4cf),
            dim = rgb(0x4b4766), mint = rgb(0x71e4bf), violet = rgb(0xca9afb);
const std::vector<const char *> sun{
    "......g......", "..g..gwg..g..", ".gwggwwwggwg.", "..ggggggggg..", "..GgGgGgGgG..", "...GGGGGGG..."};
const std::vector<const char *> moon{
    ".P...........", ".PP....P..P..", "pPPp..P.P....", "pPPPp..P.....", ".pPPPP....pP.",
    "..pPPPPPPPp..", "...VpppppV...", "....VVVVV...."};
std::string num(int n) { return std::to_string(n); }
} // namespace

void Art::adorn(int style, Vector2 at, float scale, float time, float lift) {
    if (!style) return;
    const float y = at.y - scale * (lift + std::sin(time * 3));
    const Color glow = style == 1 ? gold : violet;
    skin::glow(at.x, y, 10 * scale, Fade(glow, .37f));
    stamp(style == 1 ? sun : moon, {at.x, y}, scale);
    for (int i = 0; i < 6; ++i) {
        float t = time * 1.6f + i * 1.0472f;
        skin::stud(at.x + scale * 15 * std::cos(t), at.y + scale * (4 + 6 * std::sin(t)),
                   std::max(1, int(scale * .6f)), glow);
    }
}

void Views::goalButton(Rectangle box) {
    const int n = r.pending();
    const std::string label = n ? "Nhận thưởng (" + num(n) + ")   ·   Q" : "Nhiệm vụ   ·   Q";
    if (button(box, label, n != 0) || IsKeyPressed(KEY_Q)) {
        goalsOpen = true;
        if (n)
            for (int i = 0; i < int(goals.size()); ++i)
                if (r.ready(i)) {
                    goalCursor = i;
                    break;
                }
    }
}

void Views::goalBoard() {
    DrawRectangle(0, 0, 1280, 720, Fade(ink, .95f));
    text("NHIỆM VỤ VÀ THÀNH TỰU", 640, 55, 40, gold);
    text("Tiến độ được ghi khi thắng phòng và giữ lại qua các chiến dịch.", 640, 96, 19, soft);
    text("NHIỆM VỤ", 92, 143, 21, mint, 0);
    text("THÀNH TỰU", 666, 143, 21, violet, 0);
    const int step = IsKeyPressed(KEY_UP) ? 7 : IsKeyPressed(KEY_DOWN) ? 1
                     : IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT) ? 4 : 0;
    goalCursor = (goalCursor + step) % int(goals.size());
    for (int i = 0; i < int(goals.size()); ++i) {
        const auto &g = goals[i];
        const auto &p = r.progress;
        const float x = i < 4 ? 82 : 656, y = 167 + 108.f * (i % 4);
        const Rectangle box{x, y, 542, 98};
        const bool over = CheckCollisionPointRec(mouse, box);
        if (over && click) goalCursor = i;
        const bool focus = goalCursor == i, done = (p.claimed & (1 << i)) != 0;
        const bool style = g.prize == Prize::Style, hero = g.prize == Prize::Hero;
        const bool wearing = style && p.style == g.item;
        const bool duplicate = !done && (hero ? r.heroOwned(g.item) : !style && r.count(g.item));
        const bool full = duplicate && p.points > Run::maxPoints - Run::spareCoins;
        const bool ready = r.ready(i);
        const Color accent = ready ? gold : done ? mint : soft;
        skin::frame(box, focus ? gold : over ? paper : dim, focus ? rgb(0x3b3550) : rgb(0x2b2940), ink, false);
        skin::glow(x + 50, y + 48, 36, Fade(i < 4 ? mint : violet, .28f));
        if (style) {
            const float lift = art.headroom(r.hero, 0, false);
            art.heroIn(r.hero, false, {x + 8, y + 28, 84, 64}, 2, int(time * 6) % 6);
            Art::adorn(g.item, {x + 50, y + 28 + 2 * lift}, 2, time, lift);
        } else if (hero)
            art.heroIn(g.item, false, {x + 8, y + 8, 84, 82}, 2, int(time * 6) % 6);
        else
            portrait(g.item, {x + 50, y + 48}, 55, false);
        text(g.name, x + 98, y + 21, 20, paper, 0);
        text(g.task, x + 98, y + 45, 16, soft, 0);
        std::string prize = style ? (g.item == 1 ? "Vương miện mặt trời" : "Trăng tím")
                                  : r.catalog[hero ? Run::heroCard(g.item) : g.item].name;
        if (duplicate) prize += "   ·   Đã có, đổi 2 xu";
        text(prize, x + 98, y + 68, 16, accent, 0);
        const std::string state = done ? (style ? (wearing ? "Tháo" : "Trang bị") : "Đã nhận")
                                : ready ? (full ? "Túi xu đầy" : hero && !duplicate && r.heroShut(g.item) ? "Tạm khóa" : "Nhận")
                                        : num(p.milestones[i]) + "/" + num(g.target);
        text(state, x + 519, y + 23, 17, accent, 2);
        DrawRectangleRec({x + 98, y + 82, 420, 4}, dim);
        DrawRectangleRec({x + 98, y + 82, 420.f * p.milestones[i] / g.target, 4}, accent);
        if ((over && click) || (focus && IsKeyPressed(KEY_ENTER))) {
            if (done && style ? r.wear(wearing ? 0 : g.item) : r.claim(i)) saveNow();
        }
    }
    text("Mũi tên để chọn   ·   Enter để nhận hoặc đổi ngoại hình", 88, 648, 18, soft, 0);
    text(num(r.progress.points) + " xu", 895, 648, 19, gold, 2);
    if (button({928, 623, 270, 52}, "Quay lại   ·   Esc") || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_Q))
        goalsOpen = false;
}
} // namespace arena
