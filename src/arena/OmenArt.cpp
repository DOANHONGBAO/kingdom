#include "Art.hpp"
#include <algorithm>
#include <cmath>
// Art drawn by the game itself for the eclipse, elites, loot and secret rooms.
// No image files, so it looks the same with or without the local art set.
namespace arena {
namespace {
Color tone(char c) {
    switch (c) {
    case '#': return rgb(0x17162b);
    case 'b': return rgb(0x5b3427);
    case 'B': return rgb(0x8f5432);
    case 'n': return rgb(0xbd7a41);
    case 'g': return rgb(0xffbd3b);
    case 'G': return rgb(0xb87428);
    case 'w': return rgb(0xfff5af);
    case 'v': return rgb(0x3b2a63);
    case 'V': return rgb(0x5d4096);
    case 'p': return rgb(0x9b6bf0);
    case 'P': return rgb(0xd9b8ff);
    case 's': return rgb(0x4b4a63);
    case 'S': return rgb(0x77768f);
    case 'l': return rgb(0xa7a6bb);
    case 'r': return rgb(0xe23936);
    case 'R': return rgb(0x8d263d);
    case 'o': return rgb(0xff8442);
    case 'c': return rgb(0x3d81f6);
    case 'C': return rgb(0x73faff);
    case 'e': return rgb(0x3f8f6a);
    case 'E': return rgb(0x74ebce);
    default: return WHITE;
    }
}
const std::vector<const char *> chestRows{
    "....########....", "..##nBBBBBBn##..", ".#nBBgBBBBgBBn#.", "#nBBBgBBBBgBBBn#", "#BBBBgBBBBgBBBB#",
    "#gggggg##gggggg#", "#GGGGG#ww#GGGGG#", "#BBBBG#gg#GBBBB#", "#BBBBgG##GgBBBB#", "#BbBBgBBBBgBBbB#",
    "#bbBBgBBBBgBBbb#", "#bbbbGbbbbGbbbb#", "################"};
const std::vector<const char *> shardRows{"...###...", "..#wgg#..", ".#wggGG#.", ".#gggGG#.", "##ggGG###",
                                          "#w##G#wg#", "#gg##wgG#", "#gGG#gGG#", ".#######."};
const std::vector<const char *> coinRows{"..#####..", ".#wwggg#.", "#wgg##gG#", "#wg##ggG#", "#gg#gggG#",
                                         "#gg##ggG#", "#ggg##GG#", ".#gGGGG#.", "..#####.."};
const std::vector<const char *> crownRows{"#...#...#", "g#.#g#.#g", "gg#ggg#gg", "ggggggggg", "GgrGgGrgG",
                                          "#########"};
const std::vector<const char *> merchantRows{
    ".......#####........", "......#VVVVV#.......", ".....#VVpVVVV#......", "....#VVpVVVVVv#.....",
    "....#VVVV####v#.....", "....#VV######v#.....", "....#V##w##w#v#.....", "....#vv######v#.....",
    ".....#vv####v#......", "....#VvgggggvV##....", "...#VVVvgwgvVVVV#...", "..#VVVVVvvvVVVVVv#..",
    "..#VVvVVVVVVVVvVv#..", ".#VVv#VVVVVVVV#vVv#.", ".#VVv#BBBBBBBB#vVv##", ".#nn##GGgGGGGG##nn#g",
    "..##.#VVVvVVVV#.##gw", ".....#VVVvVVVv#..#gg", ".....#VVvvVVVv#...##", "....#VVVvvVVVVv#....",
    "....#VVvvvvVVVv#....", "...#vvvvvvvvvvvv#...", "...##############..."};
const std::vector<const char *> altarRows{
    ".........#........", "........#r#.......", "........#ro#......", ".......#rooo#.....", "......#roowo#.....",
    "......#rowwor#....", ".......#owwo#.....", "...#####GggG#####.", "..#lllll####llllS#", "..#SSSSSSSSSSSSSs#",
    "...##############.", "....#SSrSSSSrSs#..", "....#SSrSSSSrSs#..", "....#SSSrSSrSSs#..", "....#SSSrrrrSSs#..",
    "....#SSSSrrSSSs#..", "...##SSSSRRSSSs##.", "..#lllllllllllllS#", "..#sssssssssssssss#", "..################"};
const std::vector<const char *> vaultRows{
    "......########......", "....##llllllll##....", "...#llSSSSSSSSll#...", "..#lSS########SSl#..",
    ".#lSS#ssssssss#SSl#.", ".#lS#ssgssssgss#Sl#.", "#lS#ssss####ssss#Sl#", "#lS#sss#gggg#sss#Sl#",
    "#lS#sss#gwwg#sss#Sl#", "#lS#sgs#gwwg#sgs#Sl#", "#lS#sss#g##g#sss#Sl#", "#lS#sss#G##G#sss#Sl#",
    "#lS#sss#G##G#sss#Sl#", "#lS#ssss####ssss#Sl#", "#lS#sgssssssssgs#Sl#", "#lS#ssssssssssss#Sl#",
    "#lS#ssgssssssgss#Sl#", "#SS#ssssssssssss#SS#", "####################"};
const std::vector<const char *> springRows{
    ".........##.........", "........#CC#........", "........#Cw#........", ".......#CwwC#.......",
    ".......#cCwc#.......", "...##...#cc#...##...", "..#CC#...##...#CC#..", "..#cC#..C..C..#Cc#..",
    "...##..C.ww.C..##...", ".....C.C.CC.C.C.....", "..####c#cCCc#c####..", ".#llllcCCwwCCcllll#.",
    "#lSScCCCwwwwCCCcSSl#", "#lSccCCCCwwCCCCccSl#", ".#lSSccccccccccSSl#.", "..#sSSSSSSSSSSSSs#..",
    "...#ssssssssssss#...", "....############...."};
const std::array<std::vector<const char *>, boonCount> boonRows{{
    {"....###", "...#wl#", "..#wl#.", "##wl#..", "#gG#...", "#nG#...", "###...."},       // blade
    {".#####.", "#wwwww#", "#n###n#", "#rrrrr#", "#rgrgr#", "#RRRRR#", ".#####."},       // drum
    {".##.##.", "#rr#rr#", "#rwrrr#", "#rrrrR#", ".#rrR#.", "..#R#..", "...#..."},       // charm
    {"..###..", "..#C#..", ".##C#..", "#w#CC#.", "#ww#CC#", "#wccccc", "#######"},       // boots
    {"...#...", "..#r#..", ".#rr#..", ".#rrr#.", "#rwrrR#", "#rrrRR#", ".#####."}}};     // blood seal
} // namespace

void Art::stamp(const std::vector<const char *> &rows, Vector2 at, float size, Color tint) {
    std::size_t w = 0;
    for (auto line : rows)
        w = std::max(w, std::char_traits<char>::length(line));
    const float x0 = std::round(at.x - w * size / 2), y0 = std::round(at.y - rows.size() * size / 2);
    for (std::size_t y = 0; y < rows.size(); ++y)
        for (int x = 0; rows[y][x]; ++x)
            if (rows[y][x] != '.')
                DrawRectangleRec({x0 + x * size, y0 + y * size, size, size}, ColorTint(tone(rows[y][x]), tint));
}
void Art::chest(Vector2 at, float size) const { stamp(chestRows, at, size); }
void Art::shard(Vector2 at, float size) const { stamp(shardRows, at, size); }
void Art::coin(Vector2 at, float size) const { stamp(coinRows, at, size); }
void Art::boon(int id, Vector2 at, float size) const { stamp(boonRows.at(id), at, size); }
const std::vector<const char *> &Art::emblemRows(Element element) {
    static const std::array<std::vector<const char *>, 4> rows{{
        {},
        {"....#....", "...#o#...", "..#oo#.#.", ".#oogo#o#", "#oogggoo#", "#ogwwgoo#", "#ogwwwgo#", ".#ogwgo#.", "..#####.."},
        {"...###...", "...#C#...", ".###w###.", "#C#CwC#C#", "#wwwwwww#", "#C#CwC#C#", ".###w###.", "...#C#...", "...###..."},
        {"....####.", "...#ww#..", "..#wg#...", ".#wg###..", "#wgggg#..", ".###gg#..", "..#gg#...", ".#gG#....", ".###....."}}};
    return rows[std::size_t(element)];
}
void Art::emblem(Element element, Vector2 at, float size) { stamp(emblemRows(element), at, size); }

namespace {
Color affixColor(Affix a) {
    return a == Affix::Fury ? rgb(0xff4b4b) : a == Affix::Ember ? rgb(0xff9b36) : rgb(0xb27bff);
}
void gate(Vector2 at, float t, float left) {
    const float open = std::clamp(std::min(left, 3.f) / 3, 0.f, 1.f);
    DrawEllipse(int(at.x), int(at.y + 40), 38 * open, 9, Fade(BLACK, .4f));
    for (int i = 5; i >= 0; --i) {
        const float k = (i + 1) / 6.f, wobble = 1 + .05f * std::sin(t * 4 + i);
        DrawEllipse(int(at.x), int(at.y), 32 * k * open * wobble, 45 * k * wobble,
                    ColorLerp(rgb(0x160b2e), rgb(0x9b6bf0), k * k * .8f));
    }
    for (int i = 0; i < 14; ++i) {
        const float a = t * 1.5f + i * .4488f, r = i % 2 ? 1.12f : 1.f;
        const int s = i % 3 ? 4 : 6;
        DrawRectangle(int(at.x + 34 * open * r * std::cos(a)) - s / 2, int(at.y + 47 * r * std::sin(a)) - s / 2,
                      s, s, i % 2 ? rgb(0xd9b8ff) : rgb(0x73faff));
    }
}
} // namespace

// Below the actors.
void Art::omens(const Run &r, float t) const {
    if (r.portal.open) {
        DrawCircleGradient(int(r.portal.x), int(r.portal.y), 105 + 8 * std::sin(t * 3), Fade(rgb(0x9b6bf0), .5f),
                           Fade(rgb(0x9b6bf0), 0));
        gate({r.portal.x, r.portal.y}, t, r.portal.remaining);
    }
    for (auto &d : r.drops) {
        const float hop = 3 * std::sin(t * 4 + d.x);
        if (d.chest) {
            DrawCircleGradient(int(d.x), int(d.y), 70 + 6 * std::sin(t * 5), Fade(rgb(0xffbd3b), .6f),
                               Fade(rgb(0xffbd3b), 0));
            DrawRectangleGradientV(int(d.x) - 13, int(d.y) - 150, 26, 150, Fade(rgb(0xfff5af), 0),
                                   Fade(rgb(0xfff5af), .45f));
            DrawEllipse(int(d.x), int(d.y + 21), 27, 7, Fade(BLACK, .4f));
            chest({d.x, d.y + hop}, 3);
        } else if (d.age < 40 || int(t * 8) % 2) {
            DrawEllipse(int(d.x), int(d.y + 11), 7, 2, Fade(BLACK, .35f));
            shard({d.x, d.y + hop}, 2);
        }
    }
    for (auto &e : r.enemies) {
        if (e.affix == Affix::None) continue;
        const Color c = affixColor(e.affix);
        const float pulse = .5f + .5f * std::sin(t * 6);
        DrawCircleGradient(int(e.x), int(e.y), e.radius * 2.3f, Fade(c, .55f), Fade(c, 0));
        DrawRing({e.x, e.y + e.radius * .75f}, e.radius * 1.12f, e.radius * 1.12f + 3, 0, 360, 40,
                 Fade(c, .55f + .4f * pulse));
        if (e.cast > 0) {
            const float grow = 1 - e.cast / .75f;
            DrawRing({e.x, e.y}, e.radius * (2.4f - 1.2f * grow), e.radius * (2.4f - 1.2f * grow) + 5, 0, 360,
                     48, WHITE);
            if (e.affix == Affix::Fury) {
                const float dx = r.player.x - e.x, dy = r.player.y - e.y, len = std::max(1.f, std::hypot(dx, dy));
                DrawLineEx({e.x, e.y}, {e.x + dx / len * 260 * grow, e.y + dy / len * 260 * grow}, 16,
                           Fade(c, .38f));
            }
        }
        if (e.charge > 0)
            for (int i = 1; i <= 4; ++i)
                DrawCircleV({e.x - e.heading.x * i * 20, e.y - e.heading.y * i * 20}, e.radius * (1 - i * .16f),
                            Fade(c, .4f - .08f * i));
    }
}

// Above the actors: darkness with a pool of light around the player, then the elite nameplates.
void Art::eclipse(const Run &r, float t) {
    const float dark = r.darkness();
    if (dark > 0) {
        if (!veil.id) {
            const int n = 256;
            Image img = GenImageColor(n, n, BLANK);
            auto px = static_cast<Color *>(img.data);
            for (int y = 0; y < n; ++y)
                for (int x = 0; x < n; ++x) {
                    // The square is drawn 2800 units wide and must hide its own edge.
                    const float d = std::hypot(x - n / 2 + .5f, y - n / 2 + .5f) * 2800 / n;
                    const float k = std::clamp((d - 120) / 400, 0.f, 1.f);
                    px[y * n + x] = Color{255, 255, 255, static_cast<unsigned char>(255 * (.24f + .76f * k * k * (3 - 2 * k)))};
                }
            veil = LoadTextureFromImage(img);
            UnloadImage(img);
            SetTextureFilter(veil, TEXTURE_FILTER_BILINEAR);
        }
        const auto &p = r.player;
        const float size = 2800 * (1 + .012f * std::sin(t * 2.3f));
        DrawTexturePro(veil, {0, 0, 256, 256}, {p.x - size / 2, p.y - size / 2, size, size}, {}, 0,
                       Fade(rgb(0x0c0722), .82f * dark));
        // Threats stay readable in the dark.
        for (auto &s : r.shots)
            if (s.hostile) DrawCircleV({s.x, s.y}, s.radius * .8f, Fade(rgb(0xffd257), dark));
        for (auto &d : r.drops)
            if (!d.chest) DrawRectangle(int(d.x) - 2, int(d.y) - 2, 4, 4, Fade(rgb(0xe9d6ff), dark));
    }
    for (auto &e : r.enemies) {
        if (e.affix == Affix::None) continue;
        const float top = e.y - std::max(e.radius * 1.35f, foeHeight(r.progress.stage, e) * .5f);
        stamp(crownRows, {e.x, top - 5}, 3);
        const std::string name = affixNames[int(e.affix)];
        const float w = MeasureTextEx(font, name.c_str(), 18, .35f).x;
        DrawTextEx(font, name.c_str(), {std::round(e.x - w / 2) + 1, std::round(top - 49)}, 18, .35f, BLACK);
        DrawTextEx(font, name.c_str(), {std::round(e.x - w / 2), std::round(top - 50)}, 18, .35f,
                   ColorBrightness(affixColor(e.affix), .35f));
        DrawRectangle(int(e.x) - 42, int(top) - 29, 84, 10, rgb(0x17162b));
        DrawRectangle(int(e.x) - 40, int(top) - 27, int(80 * std::clamp(e.hp / e.maxHp, 0.f, 1.f)), 6,
                      affixColor(e.affix));
    }
}

void Art::secret(Secret kind, Rectangle b, float t) const {
    const std::array<Color, secretCount> glow{rgb(0x9b6bf0), rgb(0xe23936), rgb(0xffbd3b), rgb(0x73faff)};
    const Color accent = glow[int(kind)];
    DrawRectangleRec(b, rgb(0x17162b));
    const float floor = b.y + b.height * .78f;
    // Masonry, with a few stones catching the light.
    for (int row = 0; b.y + row * 22 < floor; ++row)
        for (int col = -1; col * 44 < b.width; ++col) {
            const float x = b.x + col * 44 + (row % 2) * 22, y = b.y + row * 22;
            const float l = std::max(x + 1, b.x), rr = std::min(x + 43, b.x + b.width);
            if (rr <= l) continue;
            const int h = (row * 7 + col * 13 + 50) % 5;
            DrawRectangleRec({l, y + 1, rr - l, std::min(20.f, floor - y - 1)},
                             ColorLerp(rgb(0x211f38), rgb(0x322e50), h / 4.f));
        }
    DrawRectangleRec({b.x, floor, b.width, b.y + b.height - floor}, rgb(0x2a2540));
    DrawRectangleRec({b.x, floor, b.width, 4}, rgb(0x4b456b));
    const Vector2 mid{b.x + b.width / 2, b.y + b.height * .55f};
    const float radius = std::min(b.width, b.height) * .5f;
    DrawCircleGradient(int(mid.x), int(mid.y), radius + 5 * std::sin(t * 3), Fade(accent, .5f), Fade(accent, 0));
    for (float x : {b.x + 38, b.x + b.width - 38}) {
        const float y = b.y + b.height * .4f;
        DrawCircleGradient(int(x), int(y), 42 + 3 * std::sin(t * 11 + x), Fade(rgb(0xff8442), .5f),
                           Fade(rgb(0xff8442), 0));
        DrawRectangle(int(x) - 3, int(y) + 6, 6, 26, rgb(0x8f5432));
        DrawRectangle(int(x) - 6, int(y) - 6, 12, 12, rgb(0xff8442));
        DrawRectangle(int(x) - 3, int(y) - 11 - int(t * 9) % 3, 6, 12, rgb(0xfff5af));
    }
    const auto &rows = kind == Secret::Merchant ? merchantRows
                       : kind == Secret::Altar  ? altarRows
                       : kind == Secret::Vault  ? vaultRows
                                                : springRows;
    const float size = 8, half = rows.size() * size / 2;
    DrawEllipse(int(mid.x), int(floor + 20), 96, 12, Fade(BLACK, .45f));
    stamp(rows, {mid.x, floor + 20 - half + (kind == Secret::Merchant ? 2 * std::sin(t * 2) : 0)}, size);
    for (int i = 0; i < 18; ++i) {
        const float x = b.x + 12 + (i * 83) % int(b.width - 24);
        const float y = b.y + b.height - 12 - std::fmod(i * i * 31 + t * (12 + i % 6), b.height - 24);
        DrawRectangle(int(x), int(y), 3, 3, Fade(accent, .6f));
    }
}
} // namespace arena
