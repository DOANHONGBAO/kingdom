#pragma once
// Pixel-art interface kit drawn from code: every shape sits on a 2 px grid and uses a
// short hue-shifted colour ramp in place of smooth gradients. No image files are needed.
#include "Art.hpp"
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <string>
namespace arena::skin {
inline const Color outline = rgb(0x140f1e);
struct Ramp {
    Color dark, low, mid, high;
};
// Shadows lean to purple and lights to cream, as in hand-picked pixel palettes.
inline Ramp ramp(Color c) {
    auto mix = [&](unsigned to, float t) {
        Color m = ColorLerp(c, rgb(to), t);
        m.a = c.a;
        return m;
    };
    return {mix(0x2a1430, .72f), mix(0x5a1f3c, .46f), c, mix(0xfff6cf, .62f)};
}
inline void cell(int x, int y, int w, int h, Color c) { DrawRectangle(x, y, w, h, c); }
inline void diamond(float cx, float cy, int r, Color c, int p = 2) {
    int x = int(std::round(cx)), y = int(std::round(cy));
    for (int i = -r; i <= r; ++i) {
        int half = r - std::abs(i);
        cell(x - half * p - p / 2, y + i * p - p / 2, (2 * half + 1) * p, p, c);
    }
}
// A faceted jewel: outline, bright upper left, dark lower right.
inline void stud(float cx, float cy, int r, Color c, int p = 2) {
    const Ramp k = ramp(c);
    int x = int(std::round(cx)), y = int(std::round(cy));
    diamond(cx, cy, r + 1, outline, p);
    for (int j = -r; j <= r; ++j)
        for (int i = -r + std::abs(j); i <= r - std::abs(j); ++i)
            cell(x + i * p - p / 2, y + j * p - p / 2, p, p,
                 std::abs(i) + std::abs(j) == r ? (i + j < 0 ? k.high : k.low)
                 : i + j < 0                    ? k.mid
                                                : k.low);
}
inline void disc(float cx, float cy, float rx, float ry, Color c, int p = 4) {
    int x = int(std::round(cx)), y = int(std::round(cy)), n = int(ry / p);
    for (int j = -n; j <= n; ++j) {
        float t = j / (ry / p);
        int half = int(rx / p * std::sqrt(std::max(0.f, 1 - t * t)));
        if (half) cell(x - half * p, y + j * p - p / 2, 2 * half * p, p, c);
    }
}
inline void padlock(float x, float y, Color c) {
    DrawRing({x, y}, 9, 14, 180, 360, 20, c);
    DrawRectangleRec({x - 17, y + 1, 34, 27}, c);
    DrawRectangleRec({x - 3, y + 10, 6, 10}, outline);
}
// Light in three flat steps instead of a blurred halo.
inline void glow(float x, float y, float r, Color c) {
    for (float k : {1.f, .74f, .48f})
        disc(x, y, r * k, r * k, Fade(c, c.a / 255.f * .34f));
}
// Two flat tones joined by an ordered dither.
inline void fill(int x, int y, int w, int h, Color top, Color bottom, int p = 2) {
    if (h < 100) return cell(x, y, w, h, ColorLerp(top, bottom, .5f)); // Keep text backgrounds quiet.
    cell(x, y, w, h, top);
    const int start = y + h * 11 / 20 / p * p;
    cell(x, start, w, y + h - start, bottom);
    for (int row = 0; row < 4; ++row) {
        const bool above = row < 2;
        const int gap = row == 0 || row == 3 ? 4 : 2, sy = start + (row - 2) * p;
        for (int i = (row % 2) * p; i + p <= w; i += gap * p)
            cell(x + i, sy, p, p, above ? bottom : top);
    }
}
// Vine scroll for one corner, mirrored into the other three.
inline void corners(int x, int y, int w, int h, Color c, int p = 2) {
    static constexpr const char *vine[]{"####.....###..", "#...##..#...#.", "#.....##..#.#.", "#..##...#..#..",
                                        ".#..#...##....", ".#.##.....#...", "..#......#....", "..#.#...#.....",
                                        ".#.###........", "#...#.........", "#.#...........", "#..#..........",
                                        ".##..........."};
    for (int j = 0; j < 13; ++j)
        for (int i = 0; i < 14; ++i)
            if (vine[j][i] == '#')
                for (int fx : {0, 1})
                    for (int fy : {0, 1})
                        cell(fx ? x + w - (i + 1) * p : x + i * p, fy ? y + h - (j + 1) * p : y + j * p, p,
                             p, c);
}
// Chased metal border. Glints and rivets break up the long edges.
inline void frame(Rectangle b, Color line, Color top, Color bottom, bool heavy) {
    constexpr int p = 2;
    int x = int(b.x), y = int(b.y), w = int(b.width) / p * p, h = int(b.height) / p * p;
    const Ramp k = ramp(line);
    cell(x, y - p, w, h + 2 * p, outline);
    cell(x - p, y, w + 2 * p, h, outline);
    cell(x + p, y, w - 2 * p, h, k.low);
    cell(x, y + p, w, h - 2 * p, k.low);
    cell(x + p, y, w - 2 * p, p, k.mid);
    cell(x, y + p, p, h - 2 * p, k.mid);
    const int in = heavy ? 3 * p : 2 * p;
    if (heavy) {
        cell(x + p, y + p, w - 2 * p, p, k.mid);
        cell(x + p, y + p, p, h - 2 * p, k.mid);
        cell(x + p, y + h - 2 * p, w - 2 * p, p, k.dark);
        cell(x + w - 2 * p, y + p, p, h - 2 * p, k.dark);
    }
    // Light falls from the upper left, with one faint return glint further along.
    cell(x + 5 * p, y, w / 5 / p * p, p, k.high);
    cell(x, y + 5 * p, p, h / 6 / p * p, k.high);
    if (heavy) cell(x + (w * 5 / 7) / p * p, y, 9 * p, p, k.high);
    cell(x + in - p, y + in - p, w - 2 * in + 2 * p, h - 2 * in + 2 * p, outline);
    fill(x + in, y + in, w - 2 * in, h - 2 * in, top, bottom);
    if (heavy && w > 150 && h > 100) {
        const Color thread = ColorLerp(bottom, line, .34f);
        const int m = in + 2 * p;
        for (int i : {y + m, y + h - m - p})
            cell(x + m + 13 * p, i, w - 2 * m - 26 * p, p, thread);
        for (int i : {x + m, x + w - m - p})
            cell(i, y + m + 12 * p, p, h - 2 * m - 24 * p, thread);
        corners(x + m, y + m, w - 2 * m, h - 2 * m, thread);
    }
    if (heavy)
        for (int i : {x + 2 * p, x + w - 2 * p})
            for (int j : {y + 2 * p, y + h - 2 * p})
                stud(float(i), float(j), 2, line);
}
// Raised button with a lip under the face.
inline void slab(Rectangle b, Color line, Color face) {
    constexpr int p = 2;
    int x = int(b.x), y = int(b.y), w = int(b.width) / p * p, h = int(b.height) / p * p;
    cell(x + p, y + h, w - 2 * p, 3 * p, outline);
    frame(b, line, face, ColorLerp(face, outline, .16f), false);
    cell(x + 2 * p, y + 2 * p, w - 4 * p, p, ColorLerp(face, rgb(0xfff6cf), .22f));
    cell(x + 2 * p, y + h - 4 * p, w - 4 * p, 2 * p, ColorLerp(face, outline, .45f));
    for (int i : {x + 5 * p, x + w - 5 * p})
        if (w > 120) stud(float(i), y + h * .5f, 1, line);
}
inline void gauge(Rectangle v, float f, float trail, Color c, float tick) {
    constexpr int p = 2;
    int x = int(v.x), y = int(v.y), w = int(v.width) / p * p, h = int(v.height) / p * p;
    const Ramp gold = ramp(rgb(0xe0983f)), k = ramp(c);
    cell(x + p, y, w - 2 * p, h, outline);
    cell(x, y + p, w, h - 2 * p, outline);
    cell(x + p, y + p, w - 2 * p, p, gold.high);
    cell(x + p, y + 2 * p, w - 2 * p, h - 4 * p, gold.mid);
    cell(x + p, y + h - 2 * p, w - 2 * p, p, gold.low);
    for (int i = 12 * p; i < w - 10 * p; i += 26 * p)
        cell(x + i, y + p, 9 * p, p, gold.mid);
    const int ix = x + 2 * p, iy = y + 2 * p, iw = w - 4 * p, ih = h - 4 * p;
    cell(ix, iy, iw, ih, rgb(0x2b1b33));
    cell(ix, iy, iw, p, outline);
    auto span = [&](float t) { return int(std::ceil(iw * std::clamp(t, 0.f, 1.f) / p)) * p; };
    const int full = span(f), lost = span(trail);
    if (lost > full) cell(ix + full, iy, lost - full, ih, rgb(0xd98a4e));
    if (full) {
        const int rows = ih / p, light = std::max(1, rows / 5), deep = std::max(1, rows / 3);
        cell(ix, iy, full, ih, k.mid);
        cell(ix, iy + ih - deep * p, full, deep * p, k.low);
        if (rows > 6) {
            cell(ix, iy + ih - p, full, p, k.dark);
            for (int i = 0; i + p <= full; i += 2 * p)
                cell(ix + i, iy + ih - (deep + 1) * p, p, p, k.low);
        }
        // Broken highlight, brighter near the front of the fill.
        for (int i = p; i < full - p; i += 17 * p)
            cell(ix + i, iy + (rows > 6 ? p : 0), std::min(12 * p, full - p - i), light * p,
                 ColorLerp(k.mid, k.high, .62f));
        cell(ix + full - p, iy, p, ih, k.high);
    }
    if (tick > 0)
        for (float t = tick; t < .999f; t += tick)
            cell(ix + span(t), iy, p, ih, Fade(outline, .55f));
    if (h >= 18)
        for (int i : {x, x + w})
            stud(float(i), y + h * .5f, h >= 26 ? 5 : 3, rgb(0xe0983f));
}
// Dressed stone for the top bar.
inline void masonry(int w, int h) {
    constexpr int p = 2, tall = 22;
    cell(0, 0, w, h, rgb(0x15111f));
    for (int row = 0; row * tall < h; ++row)
        for (int x = row % 2 ? -26 : 0, n = 0; x < w; ++n) {
            unsigned q = unsigned(row * 73 + n * 151 + 17) * 2654435761u >> 9;
            int len = 44 + int(q % 5) * 6, y = row * tall, high = std::min(tall, h - y) - p;
            const Color stone = rgb(std::initializer_list<unsigned>{0x2a2438, 0x2d273c, 0x272234}.begin()[q % 3]);
            cell(x, y, len - p, high, stone);
            cell(x, y, len - p, p, ColorLerp(stone, rgb(0x8a7f9c), .24f));
            cell(x, y + high - p, len - p, p, ColorLerp(stone, outline, .5f));
            for (int i = 0; i < 3; ++i) {
                unsigned g = q >> (3 * i);
                cell(x + 4 + int(g % 17) * p, y + 4 + int(g % 6) * p, p * (1 + int(g % 2)), p,
                     ColorLerp(stone, i ? outline : rgb(0x8a7f9c), .22f));
            }
            x += len;
        }
}
inline void rail(int x, int y, int w) {
    const Ramp k = ramp(rgb(0xd08a3c));
    cell(x, y - 2, w, 8, outline);
    cell(x, y, w, 2, k.mid);
    cell(x, y + 2, w, 2, k.low);
    for (int i = 10; i < w; i += 128)
        cell(x + i, y, 26, 2, k.high);
}
// Bold 5x7 numerals for values that change during play.
inline int digits(const std::string &s, float cx, float cy, int p, Color c, int align = 1) {
    static constexpr const char *glyphs[]{
        ".###.##.####.####.####.####.##.###.", "..##..###...##...##...##...##..####",
        ".###.##.##...##..##..##..##...#####", ".###.##.##...##..##....####.##.###.",
        "...##..###.#.####.#######...##...##", "#######...####....##...####.##.###.",
        ".###.##...####.##.####.####.##.###.", "#####...##...##..##..##...##...##..",
        ".###.##.####.##.###.##.####.##.###.", ".###.##.####.##.####...##..##.##..."};
    auto advance = [](char ch) { return ch == ':' ? 3 : ch == ' ' ? 2 : 6; };
    int w = -1;
    for (char ch : s)
        w += advance(ch);
    const int left = int(std::round(cx)) - w * p * align / 2, y = int(std::round(cy)) - 7 * p / 2;
    const Ramp k = ramp(c);
    for (int pass : {0, 1}) {
        int x = left;
        auto dot = [&](int i, int j) {
            if (pass)
                cell(x + i * p, y + j * p, p, p, j < 2 ? k.high : j < 5 ? k.mid : ColorLerp(k.mid, k.low, .5f));
            else
                cell(x + i * p - 2, y + j * p - 2, p + 4, p + 6, outline);
        };
        for (char ch : s) {
            if (ch >= '0' && ch <= '9') {
                for (int i = 0; i < 35; ++i)
                    if (glyphs[ch - '0'][i] == '#') dot(i % 5, i / 5);
            } else if (ch == ':') {
                for (int j : {1, 2, 4, 5})
                    for (int i : {0, 1})
                        dot(i, j);
            } else if (ch == '/')
                for (int j = 0; j < 7; ++j)
                    dot(4 - (j + 1) / 2, j);
            x += advance(ch) * p;
        }
    }
    return w * p;
}
} // namespace arena::skin
