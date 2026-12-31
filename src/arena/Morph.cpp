// The evolution scene, and what the HUD tells about the next form.
#include "Views.hpp"
#include "Skin.hpp"
#include <algorithm>
#include <cmath>
namespace arena {
using namespace skin;
namespace {
const Color gold = rgb(0xffcc67), paper = rgb(0xfff3d8), ink = rgb(0x181827), soft = rgb(0xc4c2d8), sky = rgb(0x7ce6ff),
            dim = rgb(0x4a465f), rim = rgb(0x6d6685), shadow = rgb(0x100f1f);
std::string num(int n) { return std::to_string(n); }
void tile(Rectangle b, Color line, Color fill) { skin::frame(b, line, fill, fill, false); }
constexpr float reveal = 1.25f, morphSpan = 4.6f;
}

void Views::showMorph(int form, float age) {
    morphForm = form;
    morph = form ? morphSpan - age : 0;
}

void Views::morphScene() {
    const float age = morphSpan - morph;
    const bool shown = age >= reveal;
    const Look &look = r.looks[r.hero];
    const Color glow = Fx::glowOf(r.hero);
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .93f));
    const Vector2 mid{640, 300};
    const float power = shown ? 1.f : age / reveal;
    for (int i = 0; i < 18; ++i) {
        const float a = 20.f * float(i) + time * (shown ? 14 : 60);
        DrawCircleSector(mid, shown ? 620.f : 260 * power, a, a + (i % 2 ? 6.f : 10.f), 6, Fade(i % 3 ? glow : gold, shown ? .16f : .3f * power));
    }
    skin::glow(mid.x, mid.y, 200, Fade(glow, .5f * power));
    skin::disc(mid.x, 432, 170, 20, Fade(shadow, .9f), 4);
    // The two forms trade places faster and faster until the new one stays.
    const bool fresh = shown || std::fmod(age * age * 5, 1.f) > .62f;
    const bool strike = shown && std::fmod(age, 1.5f) < .36f;
    art.figure(r.hero, fresh ? morphForm : morphForm - 1, false, {mid.x, 368}, 6, strike ? 2 : 0,
               strike ? int(std::fmod(age, 1.5f) / .06f) : int(time * 6) % 6, false, shown ? WHITE : fresh ? glow : rgb(0x8a86a8));
    if (!shown) {
        for (int i = 0; i < 26; ++i) { // Sparks rush in.
            const float k = std::fmod(age * 1.6f + float(i) * .137f, 1.f), a = float(i) * 2.4f, far = 330 * (1 - k);
            const int s = k < .5f ? 8 : 4;
            DrawRectangle(int(mid.x + far * std::cos(a)) / 4 * 4, int(mid.y + far * .8f * std::sin(a)) / 4 * 4, s, s, Fade(i % 3 ? glow : WHITE, k));
        }
        text("Anh hùng đang tiến hóa...", 640, 510, 26, soft);
        return;
    }
    const float after = age - reveal, flash = std::max(0.f, 1 - after / .45f);
    for (int i = 0; i < 3; ++i) {
        const float grow = after / .8f - .15f * float(i);
        if (grow > 0 && grow < 1) DrawRing(mid, 560 * grow, 560 * grow + 14 * (1 - grow), 0, 360, 80, Fade(i % 2 ? WHITE : glow, 1 - grow));
    }
    const int k = morphForm - 1;
    text("TIẾN HÓA LẦN " + num(morphForm), 640, 52, 30, glow);
    text(k < int(look.forms.size()) ? look.forms[k] : r.title(), 640, 94, 46, gold);
    if (k < int(look.powers.size())) {
        const std::string &all = look.powers[k];
        const auto cut = all.find(": ");
        panel({330, 470, 620, 104}, glow, ink);
        ribbon("Chiêu mới", 640, 470, gold);
        text(all.substr(0, cut), 640, 506, 28, paper);
        if (cut != std::string::npos) {
            std::string rest = all.substr(cut + 2);
            if (rest.starts_with("đ")) rest.replace(0, 2, "Đ");
            else rest[0] = char(std::toupper(static_cast<unsigned char>(rest[0])));
            describe(rest, 640, 540, 580, 18);
        }
    }
    const int forms = int(r.evolveAt.size());
    for (int i = 0; i < forms; ++i) {
        const Rectangle box{640 + (float(i) - float(forms) / 2) * 92 + 6, 596, 80, 74};
        tile(box, i == k ? gold : i < k ? glow : dim, ink);
        art.figureIn(r.hero, i + 1, false, {box.x + 4, box.y + 3, 72, 52}, 1, int(time * 6) % 6);
        if (i > k) DrawRectangleRec({box.x + 4, box.y + 4, 72, 52}, Fade(ink, .72f));
        text("Cấp " + num(r.evolveAt[i]), box.x + 40, box.y + 63, 14, i <= k ? paper : soft);
    }
    if (after > .8f) text("Nhấp chuột hoặc Enter để tiếp tục", 640, 694, 16, soft);
    if (flash > 0) DrawRectangle(0, 0, 1280, 720, Fade(WHITE, flash));
}

void Views::growth() {
    auto box = [&](float x, float full, Color c) {
        tile({x, 5, 44, 54}, full >= 1 ? gold : rim, ink);
        const float h = 48 * std::clamp(full, 0.f, 1.f);
        DrawRectangleRec({x + 3, 56 - h, 38, h}, Fade(c, .42f));
    };
    const int form = r.form(), forms = int(r.evolveAt.size());
    const Color glow = Fx::glowOf(r.hero);
    if (form < forms) {
        const int from = form ? r.evolveAt[form - 1] : 1, to = r.evolveAt[form];
        const float full = (float(r.journal.level - from) + float(r.journal.xp) / float(std::max(1, r.xpNeeded()))) / float(to - from);
        box(438, full, glow);
        art.figureIn(r.hero, form + 1, false, {441, 6, 38, 38}, 1, 0);
        DrawRectangleRec({441, 8, 38, 36}, Fade(ink, .45f));
        text("Cấp " + num(to), 460, 50, 13, paper);
    }
    if (r.shifted() || r.canShift()) { // A stone waits for its key, then the box runs empty.
        const bool on = r.shifted();
        box(486, on ? r.shapeTime / r.shapeSpan : 1, on ? gold : Fade(sky, .9f));
        portrait(r.shapeCard(r.hero), {508, 26}, 24, false);
        text(on ? TextFormat("%.0fs", std::ceil(r.shapeTime)) : "E  x" + num(r.progress.stones[r.hero]), 508, 50, 13, on ? gold : paper);
    }
}
} // namespace arena
