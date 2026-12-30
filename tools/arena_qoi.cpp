// Convert a single decompressed GameMaker image page to raw RGBA for the local importer.
#include <array>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <vector>

int main(int argc, char **argv) {
    if (argc != 2) return 1;
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
    using Pixel = std::array<uint8_t, 4>;
    const int count = std::atoi(argv[1]);
    if (count <= 0 || count > 4096 * 4096) return 2;
    std::vector<Pixel> rgba;
    rgba.reserve(count);
    std::array<Pixel, 64> recent{};
    Pixel color{0, 0, 0, 255};
    auto next = []() {
        int v = std::getchar();
        if (v == EOF) std::exit(3);
        return v;
    };
    while (int(rgba.size()) < count) {
        int tag = next(), copies = 1;
        if (tag < 64)
            color = recent[tag];
        else if (tag < 96)
            copies = tag - 63;
        else if (tag < 128)
            copies = (tag - 96) * 256 + next() + 33;
        else if (tag >= 240) {
            for (int ch = 0; ch < 4; ++ch)
                if (tag & (8 >> ch)) color[ch] = next();
        } else {
            int n = tag < 192 ? 1 : tag < 224 ? 2 : 3;
            int delta = tag;
            for (int i = 1; i < n; ++i)
                delta = delta * 256 + next();
            for (int ch = n == 3 ? 3 : 2; ch >= 0; --ch) {
                int bits = n == 1 ? 2 : (n == 2 && ch > 0) ? 4 : 5;
                int mid = 1 << (bits - 1);
                color[ch] += ((delta & (2 * mid - 1)) ^ mid) - mid;
                delta >>= bits;
            }
        }
        if (int(rgba.size()) + copies > count) return 4;
        recent[(color[0] ^ color[1] ^ color[2] ^ color[3]) & 63] = color;
        rgba.insert(rgba.end(), copies, color);
    }
    return std::fwrite(rgba.data(), sizeof(Pixel), count, stdout) == size_t(count) ? 0 : 5;
}
