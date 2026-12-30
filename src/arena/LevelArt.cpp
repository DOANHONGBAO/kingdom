#include "Art.hpp"
#include <algorithm>
#include <cmath>
// Experience gems and the level-up flourish. The gem sprites are original art from tools/draw_items.py.
namespace arena {
// Below the actors.
void Art::gems(const Run &r, float t) const {
    const Vec cam = r.cameraCenter();
    for (auto &g : r.gems) {
        if (std::abs(g.x - cam.x) > 660 || std::abs(g.y - cam.y) > 420) continue;
        const int tier = g.value >= 20 ? 2 : g.value >= 4 ? 1 : 0, s = 3 + tier;
        const int x = int(std::round(g.x)), y = int(std::round(g.y + 2 * std::sin(t * 4 + g.x)));
        DrawRectangle(x - 2 * s, int(g.y) + 3 * s, 4 * s, 2, Fade(BLACK, .35f));
        constexpr std::array keys{"dropxp0", "dropxp1", "dropxp2"};
        draw(keys[tier], {float(x), float(y)}, 16 + 4.f * tier);
    }
}

// Above the actors.
void Art::levelUp(const Run &r) const {
    if (r.levelTime <= 0 || r.evolveTime > 0) return;
    const float age = 2 - r.levelTime, fade = std::min(1.f, r.levelTime * 1.5f);
    const Color gold = rgb(0xffcc67);
    const auto &p = r.player;
    if (age < .5f) {
        const float grow = age / .5f;
        DrawRing({p.x, p.y + 12}, 20 + 70 * grow, 26 + 74 * grow, 0, 360, 40, Fade(gold, .8f * (1 - grow)));
        DrawRectangleGradientV(int(p.x) - 20, int(p.y) - 150, 40, 170, Fade(gold, 0), Fade(gold, .5f * (1 - grow)));
    }
    const std::string label = "Lên cấp " + std::to_string(r.journal.level) + "!";
    const float w = MeasureTextEx(font, label.c_str(), 24, .35f).x;
    const float x = std::round(p.x - w / 2), y = std::round(p.y - 70 - 22 * std::min(1.f, age));
    DrawTextEx(font, label.c_str(), {x + 2, y + 2}, 24, .35f, Fade(BLACK, fade));
    DrawTextEx(font, label.c_str(), {x, y}, 24, .35f, Fade(gold, fade));
}
} // namespace arena
