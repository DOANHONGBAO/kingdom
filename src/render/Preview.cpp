#include "Preview.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <random>

namespace kingdom {
namespace {
constexpr std::array keys{"tile.plains", "tile.forest",   "tile.mountain",
                          "tile.lake",   "building.keep", "building.portal"};
constexpr std::array names{"PLAINS", "FOREST", "MOUNTAIN", "LAKE", "KEEP", "PORTAL"};
Color ink(unsigned hex) { return GetColor((hex << 8) | 255u); }
void label(const char *text, int x, int y, int size, unsigned color) {
    DrawText(text, x - MeasureText(text, size) / 2, y, size, ink(color));
}

// An original pixel panorama for the texture inspection screen.
void landscape(float t) {
    std::minstd_rand rng(147);
    DrawRectangleGradientV(0, 0, 1280, 340, ink(0x10142b), ink(0x865277));
    DrawRectangleGradientV(0, 260, 1280, 100, ink(0x6a4368), ink(0xf79878));
    for (int i = 0; i < 145; ++i) {
        int x = rng() % 320 * 4, y = rng() % 62 * 4;
        Color star = Fade(ink(0xffedb2), 0.6f + 0.35f * std::sin(t * 2 + i));
        DrawRectangle(x, y, 3, 3, star);
        if (i % 16 == 0) {
            DrawRectangle(x - 4, y, 11, 3, star);
            DrawRectangle(x, y - 4, 3, 11, star);
        }
    }
    DrawCircleGradient(972, 108, 135, Fade(ink(0xffaf83), 0.38f), BLANK);
    for (int i = -13; i <= 13; ++i) {
        int half = int(std::sqrt(182 - i * i));
        int cut = std::abs(i + 4) > 12 ? half : 6 - int(std::sqrt(156 - (i + 4) * (i + 4)));
        if (cut > -half)
            DrawRectangle(972 - 4 * half, 108 + i * 4, 4 * (std::min(half, cut) + half), 4,
                          ink(0xffdda5));
    }
    for (int layer = 0; layer < 3; ++layer) {
        auto color = ink(std::array{0x704165, 0x392d50, 0x211e3b}[layer]);
        for (int x = 0; x < 320; ++x) {
            float distance = std::abs(x - 160) / 160.f;
            int y = 84 + layer * 4 -
                    int(distance * (27 + 9 * std::sin(x * 0.17 + layer) +
                                    12 * std::sin(x * 0.065 + layer * 6.9) + 3 * std::sin(x * 0.46))) +
                    int(rng() % 3);
            DrawRectangle(x * 4, y * 4, 4, 448 - y * 4, color);
        }
    }
    DrawRectangleGradientV(0, 348, 1280, 100, ink(0x664167), ink(0x1f2946));
    for (int i = 0; i < 135; ++i) {
        int y = rng() % 25, x = 160 + int(rng() % (30 + 3 * y)) - 15 - y * 3 / 2;
        DrawRectangle(4 * x, 348 + 4 * y, 4 * (1 + rng() % 6), 4, Fade(ink(0xffac87), 0.7f - y * .026f));
    }
    for (int x = 0; x < 320; ++x) {
        int d = std::abs(160 - x);
        int base = 117 - d * d / 490 - int(rng() % 3);
        DrawRectangle(x * 4, base * 4, 4, 480 - base * 4, ink(0x101421));
        if (d > 50 && rng() % 3 == 0) {
            int h = 4 + int(rng() % (d / 5));
            for (int y = 0; y < h; ++y) {
                int w = (y + y % 6) / 5;
                DrawRectangle((x - w) * 4, (base - h + y) * 4, (2 * w + 1) * 4, 4, ink(0x101421));
            }
        }
    }
}

void title() {
    // Seven glyphs with stepped metallic highlights.
    constexpr int letters[][7] = {{17, 18, 20, 24, 20, 18, 17}, {31, 4, 4, 4, 4, 4, 31},
                                  {17, 25, 25, 21, 19, 19, 17}, {15, 16, 16, 23, 17, 17, 15},
                                  {30, 17, 17, 17, 17, 17, 30}, {14, 17, 17, 17, 17, 17, 14},
                                  {17, 27, 27, 21, 17, 17, 17}};
    for (int layer : {1, 0})
        for (int i = 0; i < 7; ++i)
            for (int y = 0; y < 7; ++y)
                for (int x = 0; x < 5; ++x)
                    if (letters[i][y] & (16 >> x)) {
                        int left = 394 + (6 * i + x) * 12, top = 124 + 12 * y + layer * 8;
                        DrawRectangle(left, top, 12, 12,
                                      ink(layer ? 0x451f39
                                                : (y < 3    ? 0xffedb6
                                                   : y == 3 ? 0xffd078
                                                            : 0xe79b55)));
                        if (!layer && (y == 0 || !(letters[i][y - 1] & (16 >> x))))
                            DrawRectangle(left, top, 12, 3, ink(0xfff7da));
                    }
    for (int x = -5; x <= 5; ++x) {
        int h = std::abs(x) == 5 ? 5 : 6 - std::min(3, std::abs(x) * 2);
        DrawRectangle(638 + x * 5, 88 - 5 * h, 5, h * 5, ink(0xffce77));
    }
    DrawRectangle(613, 92, 55, 4, ink(0xe79b55));
    for (int x : {451, 690})
        DrawRectangle(x, 80, 139, 2, ink(0xb78064));
    label("M0    /    ASSET PREVIEW", 640, 244, 20, 0xffedf0);
}

struct Sheet {
    std::array<Texture2D, keys.size()> textures{};
    int selected = 4;

    void draw(AssetManager &assets) {
        landscape(float(GetTime()));
        title();
        for (int i : {4, 5}) {
            auto tex = textures[i];
            DrawTexturePro(tex, {0, 0, float(tex.width), float(tex.height)},
                           {i == 4 ? 92.f : 996.f, 168, 192, 192}, {}, 0, WHITE);
        }
        DrawRectangle(0, 448, 1280, 272, ink(0x101421));
        for (int i = 0; i < int(keys.size()); ++i) {
            if (IsKeyPressed(KEY_ONE + i) ||
                (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
                 CheckCollisionPointRec(GetMousePosition(), {float(72 + 192 * i), 460, 176, 168})))
                selected = i;
        }
        if (IsKeyPressed(KEY_RIGHT)) selected = (selected + 1) % 6;
        if (IsKeyPressed(KEY_LEFT)) selected = (selected + 5) % 6;
        for (int i = 0; i < int(keys.size()); ++i) {
            int x = 160 + 192 * i;
            bool active = i == selected;
            DrawRectangle(x - 84, 460, 168, 164, ink(active ? 0x303044 : 0x191e30));
            if (active) DrawRectangleLinesEx({float(x - 84), 460, 168, 164}, 3, ink(0xe7ac62));
            auto tex = textures[i];
            DrawTexturePro(tex, {0, 0, float(tex.width), float(tex.height)},
                           {float(x - 48), 478, 96, 96}, {}, 0, WHITE);
            label(names[i], x, 588, 20, active ? 0xffdc91 : 0xb6bdd1);
        }
        auto current = textures[selected];
        DrawText(TextFormat("%s   /   %i x %i   /   %s", keys[selected], current.width, current.height,
                            assets.isFallback(keys[selected]) ? "PROCEDURAL" : "PNG"),
                 76, 660, 20, ink(0x8cd4c0));
        DrawText("1 - 6   SELECT      ESC   EXIT", 890, 660, 20, ink(0xa3a9c1));
    }
};
} // namespace

int preview(AssetManager &assets, bool smoke, bool capture) {
    Sheet sheet;
    for (std::size_t i = 0; i < keys.size(); ++i) {
        auto texture = assets.get(keys[i]);
        if (!IsTextureValid(texture) || texture.id != assets.get(keys[i]).id) return 2;
        sheet.textures[i] = texture;
    }
    for (int frame = 0; smoke ? frame < 5 : !WindowShouldClose(); ++frame) {
        BeginDrawing();
        ClearBackground(BLACK);
        sheet.draw(assets);
        EndDrawing();
    }
    if (smoke) {
        Image screen = LoadImageFromScreen();
        if (!IsImageValid(screen)) return 3;
        bool valid = screen.width == 1280 && screen.height == 720 &&
                     ColorToInt(GetImageColor(screen, 640, 713)) == ColorToInt(ink(0x101421));
        if (capture) valid &= ExportImage(screen, "preview.png");
        UnloadImage(screen);
        if (!valid) return 4;
    }
    return 0;
}
} // namespace kingdom
