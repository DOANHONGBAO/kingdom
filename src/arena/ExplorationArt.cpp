#include "Art.hpp"
#include <cmath>

namespace arena {
namespace {
const auto ink = rgb(0x191729), gold = rgb(0xffcd57), red = rgb(0xff5561), cyan = rgb(0x73faff);
const std::vector<const char *> heart{
    ".##..##.", "#rr##rr#", "#wrrrrr#", "#rrrrrR#", ".#rrrR#.", "..#rR#..", "...##..."};
const std::vector<const char *> magnet{
    "###.###", "#w#.#w#", "#C#.#C#", "#C#.#C#", "#c###c#", ".#ccc#.", "..###.."};
const std::vector<const char *> castle{
    "#.#...#.#", "###.#.###", "#r#####r#", "#rrrRrrr#", "#rr###rr#", "#rr#.#rr#", "####.####"};
const std::vector<const char *> lock{
    "..####..", ".#gggg#.", ".#g..g#.", "########", "#wwgggg#", "#gg##gg#", "#GG##GG#", "########"};
} // namespace

void Art::minimap(const Run &r, Rectangle area) const {
    const float sx = area.width / (r.right - r.left), sy = area.height / (r.bottom - r.top);
    auto point = [&](float x, float y) {
        return Vector2{area.x + (x - r.left) * sx, area.y + (y - r.top) * sy};
    };
    DrawTexturePro(ground, {0, 0, float(ground.width), float(ground.height)}, area, {}, 0, rgb(0x9690aa));
    const auto c = r.cameraCenter();
    const auto corner = point(c.x - 640, c.y - 325);
    DrawRectangleLinesEx({corner.x, corner.y, sx * 1280, sy * 650}, 1, Fade(WHITE, .65f));
    auto dot = [&](Vector2 v, float size, Color color) {
        DrawCircleV(v, size + 1, ink);
        DrawCircleV(v, size, color);
    };
    for (auto &e : r.enemies)
        if (e.kind != Kind::Boss && e.affix == Affix::None) {
            auto p = point(e.x, e.y);
            DrawRectangle(int(p.x) - 1, int(p.y) - 1, 2, 2, rgb(0xff866c));
        }
    if (r.portal.open) {
        const auto v = point(r.portal.x, r.portal.y);
        dot(v, 5, rgb(0xd9a7ff));
        DrawCircleV(v, 2, ink);
    }
    for (auto &d : r.drops)
        if (d.chest) dot(point(d.x, d.y), 3, gold);
    for (auto &s : r.supplies) stamp(s.magnet ? magnet : heart, point(s.x, s.y), 1);
    const auto &f = r.fort;
    if (f.state == FortState::Unlocked) chest(point(f.x, f.y), .8f);
    else if (f.state == FortState::Sealed || f.state == FortState::Fighting)
        stamp(castle, point(f.x, f.y), 1.5f);
    for (auto &e : r.enemies)
        if (e.kind == Kind::Boss || e.affix != Affix::None) {
            const auto v = point(e.x, e.y);
            if (e.kind == Kind::Boss) DrawCircleV(v, 7, gold);
            dot(v, e.kind == Kind::Boss ? 5 : 3, red);
        }
    auto p = point(r.player.x, r.player.y);
    dot(p, 4, cyan);
    DrawCircleV(p, 2, WHITE);
}

void Art::landmarks(const Run &r) const {
    const auto c = r.cameraCenter();
    const auto &f = r.fort;
    if (f.state != FortState::Absent && std::abs(c.x - f.x) < 960 && std::abs(c.y - f.y) < 650) {
        const int x = int(f.x), y = int(f.y);
        const bool clear = f.state == FortState::Cleared || f.state == FortState::Unlocked;
        const auto banner = clear ? rgb(0x22bda6) : rgb(0xc93849);
        const auto stone = rgb(0x77768a), edge = rgb(0x46425b), high = rgb(0xc5bdd0);
        auto rect = [&](int dx, int dy, int w, int h, Color color) {
            DrawRectangle(x + dx, y + dy, w, h, color);
        };
        // An open courtyard. Missing wall sections are paths through the ruins.
        rect(-205, -130, 410, 273, Fade(ink, .56f));
        for (int j = -5; j <= 5; ++j)
            for (int i = -6; i <= 6; ++i) {
                int k = (i * i * 19 + j * j * 7 + i * j) % 9;
                Color tile = ColorLerp(edge, high, .23f + k * .045f);
                rect(i * 30 - 14, j * 24 - 11, 29, 23, tile);
                rect(i * 30 - 14, j * 24 - 11, 29, 2, ColorLerp(tile, high, .32f));
            }
        for (int i = -4; i <= 4; ++i) {
            if (std::abs(i) == 3) continue;
            int top = -162 + (i % 2 ? 9 : 0);
            rect(i * 34 - 17, top, 34, -top - 103, ink);
            rect(i * 34 - 15, top + 3, 31, -top - 110, edge);
            rect(i * 34 - 15, top + 3, 31, 16, stone);
            rect(i * 34 - 15, top + 3, 31, 5, high);
            rect(i * 34 - 15, top + 22, 31, 10, stone);
        }
        for (int side : {-1, 1}) {
            for (int row : {-1, 1}) {
                int a = side * 182, b = row * 124, h = row < 0 ? 92 : 53;
                rect(a - 33, b - h, 66, h + 12, ink);
                rect(a - 29, b - h, 58, h + 6, edge);
                for (int j = 0; j < h / 14; ++j) {
                    rect(a - 27, b - h + j * 14, 39, 12, stone);
                    rect(a - (j % 2 ? 14 : 0), b - h + j * 14, 2, 12, edge);
                    rect(a - 27, b - h + j * 14, 4, 12, high);
                }
                rect(a - 37, b - h - 7, 74, 24, ink);
                rect(a - 33, b - h - 3, 66, 16, stone);
                for (int k : {-1, 0, 1}) {
                    rect(a + k * 27 - 10, b - h - 14, 20, 20, ink);
                    rect(a + k * 27 - 7, b - h - 11, 14, 16, stone);
                    rect(a + k * 27 - 7, b - h - 11, 14, 6, high);
                }
                rect(a - 9, b - h + 24, 12, 21, ink);
                rect(a - 6, b - h + 28, 5, 14, gold);
                if (row > 0) continue;
                rect(a - 3, b - h - 67, 6, 56, ink);
                rect(a - 2, b - h - 65, 2, 54, gold);
                rect(a - 5, b - h - 72, 10, 9, gold);
                for (int j = 0; j < 10; ++j) {
                    int wave = int(3 * std::sin(5 * r.elapsed - j * .5f));
                    rect(a + 3 + j * 4, b - h - 58 + wave, 4, 26 - j, banner);
                    rect(a + 3 + j * 4, b - h - 59 + wave, 4, 3, gold);
                }
            }
        }
        if (!clear) {
            const float radius = f.state == FortState::Fighting ? Fort::retreat : Fort::trigger;
            DrawRing({f.x, f.y}, radius - 3, radius, 0, 360, 100, Fade(red, .55f));
        }
        DrawEllipse(x, y, 79, 55, edge);
        DrawEllipse(x, y, 74, 50, clear ? gold : banner);
        DrawEllipse(x, y, 71, 47, ink);
        if (f.state != FortState::Cleared) {
            if (clear) DrawCircleGradient(x, y, 88, Fade(gold, .9f), Fade(gold, 0));
            chest({f.x, f.y}, 4);
            if (!clear) stamp(lock, {f.x, f.y}, 3);
        }
    }
    for (const Supply &s : r.supplies) {
        if (std::abs(c.x - s.x) > 700 || std::abs(c.y - s.y) > 450) continue;
        const int x = int(s.x), y = int(s.y);
        DrawEllipse(x, y + 15, 32, 9, Fade(ink, .5f));
        DrawCircleGradient(x, y - 10, 54, Fade(s.magnet ? cyan : red, .66f), Fade(ink, 0));
        chest({s.x, s.y}, 3);
        stamp(s.magnet ? magnet : heart, {s.x, s.y - 40 + 4 * std::sin(r.elapsed * 4)}, 3);
    }
}
} // namespace arena
