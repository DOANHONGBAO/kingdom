#include "AssetManager.hpp"
#include <algorithm>
#include <cmath>

namespace kingdom {
namespace {
Color rgb(unsigned value) { return GetColor((value << 8) | 255u); }

void pine(Image &img, int x, int y, int size) {
    ImageDrawRectangle(&img, x - 1, y - 5, 3, 6, rgb(0x19202b));
    for (int h = 0; h < size; ++h) {
        const int w = (h + h % (size / 3)) / 3;
        int row = y - size + h - 2;
        ImageDrawLine(&img, x - w - 1, row, x + w + 1, row, rgb(0x152e30));
        ImageDrawLine(&img, x - w, row, x, row, rgb(h % 5 == 0 ? 0x44835c : 0x27614c));
    }
}

void keep(Image &img) {
    auto block = [&](int x, int y, int w, int h, unsigned color) {
        ImageDrawRectangle(&img, x, y, w, h, rgb(color));
    };
    auto tower = [&](int x, int y) {
        block(x - 4, y, 9, 29 - y, 0x141e34);
        block(x - 3, y, 7, 28 - y, 0x516385);
        block(x - 3, y, 4, 28 - y, 0xabb7bf);
        for (int i = 0; i < 7; ++i) {
            int w = i * 2 / 3;
            block(x - w - 1, y + i - 6, 2 * w + 3, 1, 0x101421);
            block(x - w, y + i - 6, 2 * w + 1, 1, 0x22487b);
            block(x - w, y + i - 6, w + 1, 1, 0x4197c9);
        }
        block(x - 4, y + 1, 9, 1, 0xf6d48b);
        block(x - 1, y + 3, 2, 4, 0x20273a);
        block(x - 1, y + 4, 1, 2, 0xffce70);
        block(x - 3, y + 8, 2, 1, 0xd8d4c4);
    };
    block(15, 1, 1, 10, 0xc99a57);
    block(16, 1, 6, 4, 0x61bce1);
    block(20, 2, 4, 2, 0x61bce1);
    tower(15, 12);
    tower(6, 18);
    tower(24, 18);
    block(9, 20, 13, 10, 0x101421);
    for (int x = 9; x <= 21; x += 4)
        block(x - 1, 18, 3, 4, 0xc6cac8);
    block(9, 21, 13, 8, 0x7588a1);
    block(9, 21, 13, 1, 0xf6d48b);
    block(12, 25, 7, 5, 0x20273a);
    block(13, 24, 5, 1, 0x20273a);
    for (int x : {10, 20})
        block(x, 24, 1, 2, 0xffb960);
    block(2, 28, 10, 2, 0x323347);
    block(19, 28, 10, 2, 0x323347);
}

void portal(Image &img) {
    for (int side : {-1, 1}) {
        for (int y = 2; y < 29; ++y) {
            int offset = y < 12 ? 7 + (12 - y) / 2 : 7 + (y - 12) / 4;
            int w = std::min(y / 3, 5);
            int x = 16 + side * offset;
            ImageDrawLine(&img, x - w, y, x + w, y, rgb(0x191327));
            ImageDrawLine(&img, x, y, x - side * w, y, rgb(0x532844));
            ImageDrawPixel(&img, x - side * w, y, rgb(0xf07369));
        }
    }
    for (int r = 10; r > 0; --r) {
        unsigned color = r >= 9   ? 0x21152e
                         : r == 8 ? 0x963965
                         : r == 7 ? 0xff975b
                         : r == 6 ? 0xf04053
                                  : 0x391633;
        ImageDrawCircle(&img, 16, 19, r, rgb(color));
    }
    for (int i = -4; i <= 4; ++i) {
        int w = (4 - std::abs(i)) / 2;
        ImageDrawLine(&img, 16 - w, 19 + i, 16 + w, 19 + i, rgb(0xff865e));
    }
    for (int i = 0; i < 3; ++i)
        ImageDrawRectangle(&img, 7 - i * 2, 25 + i * 2, 19 + i * 4, 2, rgb(i % 2 ? 0x21152e : 0x693251));
    ImageDrawRectangle(&img, 14, 7, 5, 5, rgb(0x251630));
    ImageDrawRectangle(&img, 15, 8, 3, 3, rgb(0xffbd71));
}
} // namespace

Image makePlaceholder(std::string_view key) {
    const bool lake = key == "tile.lake";
    const bool building = key.starts_with("building.");
    Image img = GenImageColor(32, 32, building ? BLANK : rgb(lake ? 0x20516f : 0x405743));
    if (building) {
        if (key == "building.keep")
            keep(img);
        else if (key == "building.portal")
            portal(img);
        else
            ImageDrawRectangle(&img, 4, 4, 24, 24, MAGENTA);
        ImageResizeNN(&img, 96, 96);
        return img;
    }
    for (int i = 0; i < 49; ++i) {
        int x = (i * 17 + i * i * 3) % 32, y = (i * 7 + 3) % 32;
        ImageDrawRectangle(&img, x, y, lake ? 3 + i % 5 : 1 + i % 3, 1,
                           rgb(lake ? (i % 4 ? 0x24617a : 0x68bbbe) : (i % 3 ? 0x344338 : 0x798552)));
    }
    if (key == "tile.forest") {
        pine(img, 7, 20, 15);
        pine(img, 23, 24, 18);
        pine(img, 13, 31, 21);
    } else if (key == "tile.mountain") {
        for (int i = 0; i < 26; ++i) {
            const int w = (i + 1) / 2, x = 16 - i / 7;
            ImageDrawLine(&img, 15 - w, i + 3, 17 + w, i + 3, rgb(0x212337));
            ImageDrawLine(&img, 16 - w, i + 3, 16 + w, i + 3, rgb(i < 7 ? 0x9092a3 : 0x393850));
            ImageDrawLine(&img, 16 - w, i + 3, x + i % 3, i + 3, rgb(i < 9 ? 0xd3d5ce : 0x787992));
            if (i > 12) ImageDrawPixel(&img, x - i / 4, i + 3, rgb(0xaca6ac));
        }
    } else if (!lake && key != "tile.plains") {
        ImageDrawRectangle(&img, 0, 0, 16, 16, MAGENTA);
        ImageDrawRectangle(&img, 16, 16, 16, 16, MAGENTA);
    }
    return img;
}
} // namespace kingdom
