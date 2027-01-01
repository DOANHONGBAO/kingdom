#include "Fx.hpp"
#include "Manner.hpp"
#include "Signature.hpp"
#include "Art.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
namespace arena {
namespace {
constexpr float circle = 2 * std::numbers::pi_v<float>;
enum Palette { fire, abyss, voidfire, holy };
// Mirrors the layout in tools/draw_effects.py.
enum Sheet { boom, smoke = 4, spark, muzzleFire = 9, muzzleHoly, pillar, spin = 14, spinGold, gash };
struct Strip {
    float x, y, w, h;
    int frames;
};
constexpr Strip strips[]{
    {0, 0, 64, 64, 9},     {0, 64, 64, 64, 9},    {0, 128, 64, 64, 9},   {0, 192, 64, 64, 9},
    {576, 0, 64, 64, 6},   {576, 64, 64, 64, 5},  {576, 480, 64, 64, 5}, {256, 480, 64, 64, 5},
    {576, 128, 64, 64, 5}, {576, 192, 64, 64, 5}, {512, 352, 64, 64, 5}, {0, 256, 64, 96, 8},
    {512, 256, 64, 96, 8}, {0, 352, 64, 96, 8},   {0, 544, 128, 128, 8}, {0, 672, 128, 128, 8},
    {672, 800, 64, 64, 5}, {672, 912, 64, 64, 5}, {672, 1024, 64, 64, 5}, {672, 1136, 64, 64, 5},
    {672, 1248, 64, 64, 5}, {672, 1360, 64, 64, 5}};
// The knight's blades, one row per look: steel, azure, lion gold, holy gold, eclipse, dragon fire.
constexpr unsigned edges[][3]{{0xffffff, 0xcfe6f5, 0x6fa3cf}, {0xffffff, 0xb4e4ff, 0x3f9bea}, {0xfffbe6, 0xffd873, 0xe58a1f},
                              {0xffffff, 0xfff0a8, 0xf2bf3e}, {0xfff6dc, 0xffb45a, 0xd42a30}, {0xfff8d0, 0xffc046, 0xee5a18}};
// When each frame of a blow ends, in seconds. The full blade stays a moment, then falls apart.
constexpr float beats[]{.025f, .085f, .125f, .165f, .2f, .235f, .27f};
constexpr float bladeReach = 62, bladeSpan = beats[6];
constexpr unsigned hues[4][3]{{0xffd65a, 0xffa030, 0xf0681f},
                              {0xb8ffd8, 0x74e8bd, 0x35bfa4},
                              {0xf6c0ff, 0xdc86ff, 0xb254f0},
                              {0xffffff, 0xa4ecff, 0x66c8ff}};
constexpr unsigned gold[3]{0xffffff, 0xffe07a, 0xffa030};
// Later heroes recolor the shared strips: shadow violet, thunder gold and blood red.
int toneOf(int card, bool burning) {
    const int owner = Run::ownerOf(card);
    return owner == 3 || owner == 5 ? voidfire : burning || card == 2 || card == 4 || owner == 4 || owner == 6 ? fire : holy;
}
Color tintOf(int card) {
    const int owner = Run::ownerOf(card);
    return owner == 4 ? rgb(0xffe88a) : owner == 5 ? rgb(0xff5a6e) : WHITE;
}
Color bladeTint(int card) {
    const int owner = Run::ownerOf(card);
    return owner == 3 ? rgb(0xc79bff) : owner == 5 ? rgb(0xff6478) : tintOf(card);
}
bool i2(float half) { return half < .5f; }
bool leads(int card) { return Run::kindOf(card) == 0; }
bool visible(const Run &r, float x, float y, float margin) {
    const Vec c = r.cameraCenter();
    return std::abs(x - c.x) < 640 + margin && std::abs(y - c.y) < 360 + margin;
}
} // namespace
Fx::Fx() {
    motes.reserve(maxMotes);
    bursts.reserve(maxBursts);
    marks.reserve(maxMarks);
    arcs.reserve(maxArcs);
    rings.reserve(maxRings);
    ghosts.reserve(maxGhosts);
    corpses.reserve(maxFallen);
    digits.reserve(maxNumbers);
    cuts.reserve(maxCuts);
    eruptions.reserve(maxEruptions);
}
Fx::~Fx() {
    if (sheet.id) UnloadTexture(sheet);
    if (bossSheet.id) UnloadTexture(bossSheet);
    for (const auto &own : atlases)
        if (own.id) UnloadTexture(own);
}
void Fx::load(const std::filesystem::path &atlas) {
    if (!std::filesystem::is_regular_file(atlas)) return;
    sheet = LoadTexture(atlas.string().c_str());
    if (sheet.id) SetTextureFilter(sheet, TEXTURE_FILTER_POINT);
    spells.load(atlas.parent_path().parent_path() / "spells");
    if (const auto own = atlas.parent_path() / "bossfx.png"; std::filesystem::is_regular_file(own)) bossSheet = LoadTexture(own.string().c_str());
    if (bossSheet.id) SetTextureFilter(bossSheet, TEXTURE_FILTER_POINT);
    for (int i = 1; i < int(atlases.size()); ++i)
        if (const auto own = atlas.parent_path() / "boss" / (std::string(styleNames[i]) + ".png"); std::filesystem::is_regular_file(own)) {
            atlases[i] = LoadTexture(own.string().c_str());
            SetTextureFilter(atlases[i], TEXTURE_FILTER_POINT);
        }
}
float Fx::roll(float min, float max) {
    seed = seed * 1664525u + 1013904223u;
    return min + (max - min) * float(seed >> 8) / 16777216.f;
}
void Fx::mote(float x, float y, float angle, float speed, float span, float size, Color c, float lift) {
    if (int(motes.size()) < maxMotes)
        motes.push_back(
            {x, y, std::cos(angle) * speed, std::sin(angle) * speed, span, span, size, lift, c});
}
void Fx::spray(float x, float y, int n, float speed, float span, float size, int palette, float lift) {
    n = int(std::ceil(n * detail));
    for (int i = 0; i < n; ++i)
        mote(x, y, roll(0, circle), roll(.25f, 1) * speed, roll(.5f, 1) * span, roll(.6f, 1) * size,
             rgb(hues[palette][i % 3]), lift);
}
void Fx::burst(int id, float x, float y, float size, float span, float turn, bool follow, Color tint) {
    if (int(bursts.size()) < maxBursts) bursts.push_back({id, x, y, size, span, span, turn, follow, tint});
}
Color Fx::glowOf(int hero) {
    static constexpr unsigned glow[]{0x9cf58a, 0xffd98a, 0xff8a3c, 0xb45cff, 0x7ce6ff, 0xff4a62, 0xffb04a};
    return rgb(glow[std::size_t(std::clamp(hero, 0, 6))]);
}
void Fx::ring(float x, float y, float size, float span, Color c) {
    if (int(rings.size()) < maxRings) rings.push_back({x, y, size, span, span, c});
}
void Fx::blast(float x, float y, float radius, int palette, bool hostile, Color tint) {
    if (int(marks.size()) >= maxMarks) marks.erase(marks.begin());
    marks.push_back({palette, x, y, radius * 2, 2.6f, 2.6f});
    burst(smoke, x + roll(-8, 8), y - radius * .35f, radius * 1.7f, .85f);
    burst(boom + palette, x, y, radius * 2.25f, .5f, 0, false, tint);
    spray(x, y, int(radius * .24f), radius * 4.2f, .6f, 7, palette, 90);
    if (!hostile) return;
    // Fire columns burst out of the ground inside the danger circle.
    const int columns = radius > 70 ? 3 : 1;
    for (int i = 0; i < columns; ++i) {
        const float side = columns == 1 ? 0 : (i - 1) * radius * .52f;
        burst(pillar + palette, x + side, y + (i == 1 ? -radius * .22f : radius * .16f),
              radius * (columns == 1 || i == 1 ? 1.75f : 1.35f), .62f + .06f * i);
    }
}
void Fx::react(const Cue &c, const Run &r) {
    if (!visible(r, c.x, c.y, 180)) return;
    const int theme = (r.progress.stage - 1) % 3;
    const float turn = std::atan2(c.dy, c.dx);
    // Shot sources: 0 archer, 1 knight, 2 mage, 3..5 soldiers, 7 stars. -1 is unknown.
    const int tone = toneOf(c.card, c.burning);
    const Color tint = tintOf(c.card);
    const bool lead = leads(c.card) && !c.minor; // The hero hits harder than the soldiers.
    const int edge = Run::ownerOf(c.card) == r.hero ? bladeOf(r, c.type == Cue::Slash && c.burning && !c.minor) : -1;
    const bool signature = heroStrike(c, r.hero);
    if (signature || soldierStrike(c) >= 0) {
        // A squad volley may fill the budget. Always leave room for the player.
        if (signatures.size() < 8 || signature) {
            if (signatures.size() >= 12) signatures.erase(signatures.begin());
            signatures.push_back({c, 0});
        }
    }
    switch (c.type) {
    case Cue::Shot: {
        const float reach = signature ? 62 : lead ? 132 : c.card == 4 ? 62 : 34;
        burst(tone == fire ? muzzleFire : muzzleHoly, c.x + c.dx * 16, c.y + c.dy * 16, reach, lead ? .22f : .17f,
              turn * RAD2DEG);
        if (!lead) break;
        for (int i = 0, n = int((signature ? 4 : 11) * detail); i < n; ++i)
            mote(c.x + c.dx * 18, c.y + c.dy * 18, turn + roll(-.5f, .5f), roll(160, 560),
                 roll(.12f, .3f), 5, rgb(hues[tone][i % 3]));
        trauma = std::max(trauma, c.card == 2 ? .38f : .3f);
        break;
    }
    case Cue::Hit: {
        if (edge >= 0) { // Cut open across the blow, with splinters flying on.
            burst(gash + edge, c.x, c.y, lead ? 80 : 44, lead ? .24f : .18f, turn * RAD2DEG + roll(-14, 14));
            if (lead && !bursts.empty() && bursts.back().life == bursts.back().span) bursts.back().life += .075f; // First the blade, then the wound.
            for (int i = 0, n = int((lead ? 9 : 3) * detail); i < n; ++i)
                mote(c.x, c.y, turn + roll(-.6f, .6f), roll(160, lead ? 620 : 300), roll(.16f, .36f), lead ? 6 : 4, rgb(edges[edge][i % 3]), 160);
            break;
        }
        // A burst next to the hero would hide the spinning blade.
        if (lead && std::hypot(c.x - r.player.x, c.y - r.player.y) > 75)
            burst(boom + tone, c.x, c.y, 78, .3f, 0, false, tint);
        burst(spark + tone, c.x, c.y, lead ? 104 : 32, .22f, roll(0, 90), false, tint);
        for (int i = 0, n = int((lead ? 12 : 3) * detail); i < n; ++i)
            mote(c.x, c.y, turn + roll(-.8f, .8f), roll(80, lead ? 460 : 180), roll(.15f, .38f),
                 lead ? 7 : 4, ColorTint(rgb(hues[tone][i % 3]), tint), 60);
        break;
    }
    case Cue::Kill:
        if (c.card != -1 && int(corpses.size()) < maxFallen)
            corpses.push_back({c.card, c.x, c.y, c.x < r.player.x ? -1.f : 1.f, c.size, .55f, .55f, c.dx < 0});
        if (c.size > 40 && styled(c.style)) {
            for (int i = 0; i < 5; ++i) {
                const float a = roll(0, circle), d = c.size * roll(.2f, 1.1f);
                if (int(eruptions.size()) < maxEruptions)
                    eruptions.push_back({c.style, c.x + d * std::cos(a), c.y + d * std::sin(a), c.size * roll(2, 3), .56f + .2f * i, .56f, i % 2 == 0});
            }
            if (int(eruptions.size()) < maxEruptions) eruptions.push_back({c.style, c.x, c.y, c.size * 6, .7f + dying, .7f, false});
            ring(c.x, c.y, c.size * 5, .8f, styleTone(c.style, 0));
            trauma = 1;
            break;
        }
        if (c.size > 40) // A boss goes down in a chain of explosions.
            for (int i = 0; i < 6; ++i) {
                const float a = circle * i / 6 + roll(-.4f, .4f), d = c.size * roll(.6f, 1.7f);
                blast(c.x + d * std::cos(a), c.y + d * std::sin(a), c.size * roll(.8f, 1.3f), i % 2 ? int(fire) : theme, false);
                ring(c.x, c.y, c.size * (3 + 1.6f * i), .5f + .12f * i, i % 2 ? WHITE : rgb(hues[theme][0]));
            }
        burst(smoke, c.x, c.y - 4, c.size * 3.2f, .45f);
        burst(spark + theme, c.x, c.y, c.size * 3.4f, .22f, roll(0, 90));
        spray(c.x, c.y, 9, 210, .45f, 6, theme, 150);
        // A soul rises. Elites and bosses leave a wave of light as well.
        for (int i = 0, n = int(4 * detail); i < n; ++i)
            mote(c.x + roll(-5, 5), c.y - 4 * i, -circle / 4 + roll(-.2f, .2f), roll(40, 90), roll(.6f, .9f), 7.f - i, Fade(WHITE, .8f), -60);
        if (c.size > 25) {
            ring(c.x, c.y, c.size * 4.2f, .55f, rgb(hues[theme][0]));
            ring(c.x, c.y, c.size * 2.8f, .4f, WHITE);
            spray(c.x, c.y, 26, 420, .8f, 8, theme, 60);
            trauma = std::max(trauma, .35f);
        }
        break;
    case Cue::Blast:
        if (edge >= 0 && !c.hostile) {
            quake(c, edge);
        } else if (c.hostile) {
            if (styled(c.style)) erupt(c.style, c.x, c.y, c.size);
            else blast(c.x, c.y, c.size, theme, true);
            const float gap = std::hypot(c.x - r.player.x, c.y - r.player.y);
            trauma = std::max(trauma, gap < 260 ? .75f : .45f);
        } else if (c.minor) { // Where a dash begins and ends. A full blast here would hide the hero and the foes around.
            if (int(marks.size()) >= maxMarks) marks.erase(marks.begin());
            marks.push_back({tone, c.x, c.y, c.size * 1.3f, .7f, .7f});
            ring(c.x, c.y, c.size, .34f, glowOf(r.hero));
            ring(c.x, c.y, c.size * .7f, .26f, WHITE);
            for (int i = 0, n = int(22 * detail); i < n; ++i) {
                const float a = circle * i / n;
                mote(c.x + 24 * std::cos(a), c.y + 24 * std::sin(a), a, c.size * 2.6f, .3f, 6, i % 3 ? glowOf(r.hero) : WHITE);
            }
            trauma = std::max(trauma, .32f);
        } else if (c.size > 150) {
            // A shock wave around the hero. Its ring is drawn from Run::effects.
            for (int i = 0, n = int(30 * detail); i < n; ++i) {
                const float a = circle * i / n;
                mote(c.x + 30 * std::cos(a), c.y + 30 * std::sin(a), a, c.size * 2.9f, .34f, 7,
                     ColorTint(rgb(hues[tone][i % 3]), tint));
                if (i % 4 == 0)
                    burst(smoke, c.x + c.size * .8f * std::cos(a), c.y + c.size * .8f * std::sin(a), 54, .5f);
            }
            trauma = std::max(trauma, .5f);
        } else {
            blast(c.x, c.y, c.size, tone, false, tint);
            trauma = std::max(trauma, lead ? .32f : .18f);
        }
        break;
    case Cue::Slash:
        if (c.hostile && c.arc > 0) {
            if (c.style!=Style::Abyss) strike(c, turn); // The queen has her own ground-level sweep.
            break;
        }
        if (c.hostile) { // Of a foe that blinks. Its trail is drawn with the bodies.
            for (int i = 0, n = int(10 * detail); i < n; ++i) {
                const float d = c.size * roll(.1f, 1);
                mote(c.x + c.dx * d, c.y + c.dy * d, turn + roll(-.5f, .5f), roll(120, 420), roll(.14f, .3f), 5, i % 2 ? rgb(0xffd0e8) : rgb(0xff4a78));
            }
            break;
        }
        if (c.arc > 0) {
            if (edge >= 0) {
                cleave(c, turn, edge);
                break;
            }
            if (c.minor && c.burning) { // A cone of fire that rolls outwards.
                for (int row = 1; row <= 3; ++row)
                    for (int i = -row; i <= row; ++i) {
                        const float a = turn + c.arc * .85f * float(i) / float(row), d = c.size * .28f * float(row);
                        burst(int(boom) + int(fire), c.x + d * std::cos(a), c.y + d * std::sin(a), 46.f + 14 * row, .26f + .1f * row);
                    }
                for (int i = 0, n = int(26 * detail); i < n; ++i)
                    mote(c.x, c.y, turn + roll(-c.arc, c.arc), roll(.8f, 3.2f) * c.size, roll(.3f, .6f), 7, rgb(hues[fire][i % 3]), -60);
                break;
            }
            const Color hue = c.burning ? rgb(0xffc83c) : leads(c.card) ? glowOf(r.hero) : rgb(0xa4ecff);
            if (int(cuts.size()) < maxCuts) cuts.push_back({c.x, c.y, turn, c.arc, c.size, .24f, .24f, lead, hue});
            for (int i = 0, n = int((lead ? 14 : 5) * detail); i < n; ++i) {
                const float a = turn + roll(-c.arc, c.arc), reach = c.size * roll(.7f, 1);
                mote(c.x + reach * std::cos(a), c.y + reach * std::sin(a), a + .5f, roll(120, 300), roll(.18f, .36f), 6, i % 3 ? hue : WHITE);
            }
            if (lead) trauma = std::max(trauma, .24f);
            break;
        }
        burst(c.burning || Run::ownerOf(c.card) == 4 ? spinGold : spin, c.x, c.y, c.size * 128 / 58, .34f, turn * RAD2DEG + 40, lead,
              c.burning || Run::ownerOf(c.card) == 4 ? WHITE : bladeTint(c.card));
        if (!lead) break; // Soldiers get the blade alone, without sparks or shaking.
        for (int i = 0, n = int(18 * detail); i < n; ++i) {
            // Sparks leave along the direction in which the blade travels.
            const float a = circle * i / 18 + turn, reach = c.size * roll(.8f, 1);
            mote(c.x + reach * std::cos(a), c.y + reach * std::sin(a), a + 1.25f, roll(90, 240),
                 roll(.2f, .42f), 6, c.burning ? rgb(gold[i % 3]) : ColorTint(rgb(hues[holy][i % 3]), bladeTint(c.card)));
        }
        trauma = std::max(trauma, .26f);
        break;
    case Cue::Arc:
        if (int(arcs.size()) >= maxArcs) break;
        arcs.push_back({c.x, c.y, c.dx, c.dy, .2f, .2f, seed});
        for (int i = 0, n = int(4 * detail); i < n; ++i)
            mote(c.x + c.dx, c.y + c.dy, roll(0, circle), roll(60, 220), roll(.12f, .28f), 5,
                 rgb(gold[i % 2]));
        break;
    case Cue::Cast:
    case Cue::Tell:
    case Cue::Break:
        if (styled(c.style)) {
            ring(c.x, c.y, c.size * 3.2f, .5f, styleTone(c.style, 1));
            ring(c.x, c.y, c.size * 2.2f, .4f, styleTone(c.style, 0));
            for (int i = 0, n = int(34 * detail); i < n; ++i)
                mote(c.x, c.y, roll(0, circle), roll(100, 420), roll(.35f, .7f), roll(5, 9), styleTone(c.style, i));
            trauma = std::max(trauma, .4f);
            break;
        }
        burst(spark + theme, c.x, c.y, c.size * 5, .3f);
        ring(c.x, c.y, c.size * 3.2f, .5f, rgb(hues[theme][1]));
        spray(c.x, c.y, 34, 420, .7f, 9, theme);
        trauma = std::max(trauma, .4f);
        break;
    case Cue::Block:
        if (!c.hostile) break;
        // Splinters fly off the great shield of a foe. It bursts with the last blow.
        for (int i = 0, n = int((c.size > 30 ? 26 : 5) * detail); i < n; ++i)
            mote(c.x, c.y, turn + roll(-1.1f, 1.1f), roll(120, c.size > 30 ? 520 : 300), roll(.16f, c.size > 30 ? .6f : .3f), c.size > 30 ? 8 : 5,
                 i % 3 ? rgb(0xa8d4ff) : WHITE, 160);
        if (c.size > 30) ring(c.x, c.y, 120, .3f, rgb(0xbfe2ff));
        break;
    default: // Audio-only events.
        break;
    }
}
// The row of blades for this hero, or -1 for the plain effects. A hero gets one with a new row in draw_effects.py.
int Fx::bladeOf(const Run &r, bool gold) {
    if (r.hero != 1) return -1;
    return r.shifted() ? 5 : std::max(r.form(), gold || r.evolved(Run::heroCard(r.hero)) ? 2 : 0);
}
void Fx::blade(const Cue &c, float turn, float reach, int edge, float wait) {
    if (int(cuts.size()) < maxCuts)
        cuts.push_back({c.x, c.y, turn, c.arc, reach, bladeSpan + wait, bladeSpan, true, WHITE, edge, backhand});
}
void Fx::cleave(const Cue &c, float turn, int edge) {
    if (c.minor) { // The dragon's breath: burning blades roll outwards one after another.
        for (int i = 0; i < 3; ++i)
            blade(c, turn + (float(i) - 1) * c.arc * .55f, c.size * (.78f + .11f * float(i)), edge, .05f * float(i));
        for (int i = 0; i < 5; ++i) {
            const float a = turn + c.arc * .45f * float(i - 2), d = c.size * roll(.6f, .85f);
            burst(int(boom) + int(fire), c.x + d * std::cos(a), c.y + d * std::sin(a), 58, .4f);
        }
    } else {
        blade(c, turn, c.size, edge, 0);
        backhand = !backhand; // The next blow comes back from the other side.
        trauma = std::max(trauma, .5f + .03f * float(edge));
    }
    for (int i = 0, n = int(16 * detail); i < n; ++i) {
        const float a = turn + roll(-c.arc, c.arc) * 1.2f, d = c.size * roll(.75f, 1);
        mote(c.x + d * std::cos(a), c.y + d * std::sin(a), a + (backhand ? .9f : -.9f), roll(140, 420), roll(.16f, .38f), 6, rgb(edges[edge][i % 3]));
    }
}
// Blows that go all around the knight or strike the ground.
void Fx::quake(const Cue &c, int edge) {
    if (c.card == 17) { // The whirl: blades chase each other through a full turn.
        for (int i = 0; i < 9; ++i) {
            backhand = false;
            blade(c, circle * float(i) / 9, c.size, edge, .018f * float(i));
        }
    } else {
        if (int(marks.size()) >= maxMarks) marks.erase(marks.begin());
        marks.push_back({edge > 1 ? int(fire) : int(holy), c.x, c.y, c.size * 1.5f, 1.6f, 1.6f});
        // The ground splits outwards. A gash leans 70 degrees in its cell, so it is turned back to point away.
        const int splits = 7;
        for (int i = 0; i < splits; ++i) {
            const float a = circle * (float(i) + .5f) / splits + roll(-.15f, .15f), d = c.size * roll(.6f, .72f);
            burst(gash + edge, c.x + d * std::cos(a), c.y + d * std::sin(a), c.size * roll(.65f, .95f), .42f, a * RAD2DEG - 70);
            if (!bursts.empty() && bursts.back().sheet == gash + edge) bursts.back().life *= .62f; // Only the thin cracks, not the flash.
            const float b = a + circle * .5f / splits;
            if (i % 2) burst(smoke, c.x + d * std::cos(b), c.y + d * std::sin(b), c.size * .55f, .5f);
        }
    }
    ring(c.x, c.y, c.size, .34f, rgb(edges[edge][2]));
    ring(c.x, c.y, c.size * .8f, .28f, WHITE);
    for (int i = 0, n = int(24 * detail); i < n; ++i)
        mote(c.x, c.y, roll(0, circle), c.size * roll(2, 4), roll(.25f, .5f), 7, rgb(edges[edge][i % 3]), 90);
    trauma = std::max(trauma, .6f);
}
void Fx::ambient(const Run &r, float dt) {
    const int theme = (r.progress.stage - 1) % 3;
    auto often = [&](float perSecond) { return roll(0, 1) < perSecond * dt * detail; };
    for (auto &w : r.warnings)
        if (visible(r, w.x, w.y, 80) && often(6 + 14 * (1 - w.remaining / w.duration))) {
            const float a = roll(0, circle), d = w.radius * std::sqrt(roll(0, 1));
            mote(w.x + d * std::cos(a), w.y + d * std::sin(a), -circle / 4, roll(30, 110), .5f, 6,
                 styled(w.style) ? styleTone(w.style, int(roll(0, 3))) : rgb(hues[theme][int(roll(0, 3))]));
        }
    for (auto &e : r.enemies)
        if (e.kind == Kind::Boss) {
            const bool rage = e.hp < e.maxHp * .45f;
            const Style style = r.bossOf(e).style;
            const bool own = styled(style);
            if (own && mannerOf(style).live) mannerOf(style).live(*this, e, r, dt);
            for (int i = 0; i < (rage ? 3 : 1); ++i)
                if (often(38))
                    mote(e.x + roll(-1.5f, 1.5f) * e.radius, e.y + roll(-.9f, 1.1f) * e.radius, -circle / 4,
                         roll(40, 130), roll(.5f, 1), 7, own ? styleTone(style, int(roll(0, 3))) : rgb(hues[theme][int(roll(0, 3))]));
            if (rage && !own && often(5))
                burst(pillar + theme, e.x + roll(-1.4f, 1.4f) * e.radius, e.y + e.radius * roll(.9f, 1.3f),
                      roll(48, 74), .55f);
        }
    // Some foes shed what they are made of. Only the first few on screen do.
    int shed = 30;
    for (auto &e : r.enemies) {
        const int kind = 3 * theme + int(e.kind);
        if (e.kind == Kind::Boss || (kind != 2 && kind != 4 && kind != 7 && kind != 8) || !visible(r, e.x, e.y, 20)) continue;
        if (--shed < 0) break;
        if (!often(kind == 7 ? 9 : 5)) continue;
        const float back = e.faceLeft ? 1.f : -1.f;
        const Color c = kind == 2 ? rgb(i2(roll(0, 1)) ? 0x9cf58a : 0xe07cae) : kind == 4 ? rgb(0x7ce6ff) : rgb(hues[fire][int(roll(0, 3))]);
        mote(e.x + back * roll(4, 20), e.y + roll(-14, 14), -circle / 4 + back * .6f, roll(15, 50), roll(.35f, .7f), 5, Fade(c, .85f), -30);
    }
    // Steps raise dust, and a hero with a gold skill leaves light behind.
    const auto &p = r.player;
    const bool grown = r.evolved(Run::heroCard(r.hero));
    stride += dt;
    if (p.moving && stride > .16f) {
        stride = 0;
        for (int i = 0; i < 2; ++i)
            mote(p.x + roll(-9, 9), p.y + 19, -circle / 4 + roll(-1.2f, 1.2f), roll(12, 34), roll(.25f, .45f), 6, Fade(rgb(0xd8ccb4), .6f), -20);
    }
    if (grown && often(14))
        mote(p.x + roll(-20, 20), p.y + roll(4, 20), -circle / 4, roll(30, 70), roll(.5f, .9f), 5, i2(roll(0, 1)) ? WHITE : glowOf(r.hero), -30);
    if (p.dash > 0 && (ghosts.empty() || std::hypot(ghosts.back().x - p.x, ghosts.back().y - p.y) > 24)) {
        if (ghosts.empty()) ring(p.x, p.y + 14, 46, .3f, glowOf(r.hero));
        if (int(ghosts.size()) >= maxGhosts) ghosts.erase(ghosts.begin());
        ghosts.push_back({p.x, p.y, .32f, .32f, p.aimX < 0});
    }
    int trails = 90; // Trailing sparks are the first thing a crowded fight gives up.
    for (auto &s : r.shots) {
        if (s.water!=Water::None) continue; // Foam is already animated beneath the hero.
        const bool lead = !s.hostile && !s.minor && leads(s.card);
        if ((!lead && !s.hostile) || !visible(r, s.x, s.y, 20)) continue;
        if (--trails < 0) break;
        const int tone = s.hostile ? theme : toneOf(s.card, s.burning);
        if (often(lead ? 60 : 16))
            mote(s.x + roll(-4, 4), s.y + roll(-4, 4), roll(0, circle), roll(5, 45), roll(.15f, .34f),
                 lead ? 6 : 5, styled(s.style) ? styleTone(s.style, int(roll(0, 3))) : rgb(hues[tone][int(roll(0, 3))]));
    }
    if (r.player.dash > 0 && often(90))
        mote(r.player.x + roll(-12, 12), r.player.y + roll(-16, 18), 0, 0, .32f, 8,
             rgb(hues[holy][int(roll(0, 3))]));
}
// Damage is read from the health a foe lost since the last frame.
void Fx::count(const Run &r) {
    std::unordered_map<int, float> now;
    now.reserve(r.enemies.size());
    for (auto &e : r.enemies) {
        now.emplace(e.id, e.hp);
        const auto was = health.find(e.id);
        const float lost = was == health.end() ? 0 : was->second - e.hp;
        if (lost < 1 || !visible(r, e.x, e.y, 0)) continue;
        const auto open = std::find_if(digits.begin(), digits.end(), [&](const Number &n) { return n.id == e.id && n.life > n.span * .6f; });
        if (open != digits.end()) {
            open->amount += lost;
            open->x = e.x;
        } else if (int(digits.size()) < maxNumbers)
            digits.push_back({e.id, e.x, e.y - e.radius - 12, lost, .7f, .7f});
    }
    health = std::move(now);
}
void Fx::update(Run &r, float linger) {
    float dt = linger > 0 ? linger : r.elapsed - clock;
    clock = linger > 0 ? clock + linger : r.elapsed;
    if (linger <= 0 && (dt < 0 || dt > 1 || r.phase != Phase::Playing)) { // Another room began.
        motes.clear();
        bursts.clear();
        marks.clear();
        arcs.clear();
        rings.clear();
        ghosts.clear();
        corpses.clear();
        digits.clear();
        cuts.clear();
        eruptions.clear();
        scraps.clear();
        signatures.clear();
        health.clear();
        spells.clear();
        trauma = 0;
        if (dt < 0 || r.phase != Phase::Playing) {
            r.cues.clear();
            return;
        }
        dt = 0;
    }
    // Below about 50 FPS the effects thin out, and they recover slowly.
    if (!steady) detail = std::clamp(detail + (GetFrameTime() > .020f ? -.04f : .01f), .25f, 1.f);
    std::erase_if(signatures, [dt](Signature &s) { return (s.age += dt) >= .32f; });
    for (auto &c : r.cues) {
        if (spells.react(c, r, *this)) continue;
        react(c, r);
        act(c, r);
    }
    r.cues.clear();
    if (dt <= 0) return;
    count(r);
    ambient(r, dt);
    spells.update(dt);
    std::erase_if(eruptions, [&](Eruption &e) { return (e.life -= dt) <= 0; });
    std::erase_if(scraps, [&](Scrap &p) {
        if ((p.wait -= dt) > 0) return false;
        const float drag = std::exp(-p.drag * dt);
        p.vx *= drag;
        p.vy = p.vy * drag + p.lift * dt;
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        p.turn += p.spin * dt;
        return (p.age += dt) >= p.span;
    });
    std::erase_if(cuts, [&](Cut &c) { return (c.life -= dt) <= 0; });
    std::erase_if(corpses, [&](Fallen &f) {
        f.x += f.push * 130 * dt * f.life / f.span;
        return (f.life -= dt) <= 0;
    });
    std::erase_if(digits, [&](Number &n) {
        n.y -= 60 * dt * n.life / n.span;
        return (n.life -= dt) <= 0;
    });
    trauma = std::max(0.f, trauma - dt * 1.9f);
    std::erase_if(motes, [&](Mote &m) {
        const float drag = std::exp(-3.2f * dt);
        m.vx *= drag;
        m.vy = m.vy * drag + m.lift * dt;
        m.x += m.vx * dt;
        m.y += m.vy * dt;
        return (m.life -= dt) <= 0;
    });
    std::erase_if(bursts, [&](Burst &b) { return (b.life -= dt) <= 0; });
    std::erase_if(arcs, [&](Arc &a) { return (a.life -= dt) <= 0; });
    std::erase_if(rings, [&](Ring &w) { return (w.life -= dt) <= 0; });
    std::erase_if(ghosts, [&](Ghost &g) { return (g.life -= dt) <= 0; });
    std::erase_if(marks, [&](Mark &m) { return (m.life -= dt) <= 0; });
}
Vector2 Fx::shake() const {
    const float k = 7 * trauma * trauma;
    return {std::round(k * std::sin(clock * 71)), std::round(k * std::cos(clock * 87))};
}
void Fx::stamp(Rectangle src, Vector2 at, Vector2 size, float turn, Color tint, Vector2 pivot) const {
    DrawTexturePro(sheet, src, {std::round(at.x), std::round(at.y), size.x, size.y},
                   {size.x * pivot.x, size.y * pivot.y}, turn, tint);
}
void Fx::ground(const Run &r) const {
    if (!ready()) return;
    spells.ground(r);
    for (auto &m : marks)
        stamp({64.f * m.palette, 480, 64, 64}, {m.x, m.y}, {m.size, m.size}, 0,
              Fade(WHITE, std::min(1.f, m.life / m.span * 1.6f)));
    showScraps(true);
    eruption(true);
    for (auto &w : rings) {
        const float k = w.life / w.span, reach = w.size * (1 - k * k);
        DrawRing({w.x, w.y}, reach, reach + 2 + 7 * k, 0, 360, 40, Fade(w.color, .85f * k));
    }
    if (r.evolved(Run::heroCard(r.hero))) { // A broken seal turns around the feet.
        const auto &p = r.player;
        const Color glow = glowOf(r.hero);
        DrawCircleGradient(int(p.x), int(p.y + 8), 62, Fade(glow, .3f + .06f * std::sin(clock * 4)), Fade(glow, 0));
        for (int i = 0; i < 4; ++i)
            for (int k = 0; k < 8; ++k) {
                const float a = clock * 1.4f + circle * (float(i) / 4 + k * .02f);
                const int x = int(p.x + 38 * std::cos(a)), y = int(p.y + 18 + 14 * std::sin(a));
                DrawRectangle(x / 2 * 2, y / 2 * 2, 4, 4, Fade(k > 5 ? WHITE : glow, .35f + .08f * k));
            }
    }
    const int theme = (r.progress.stage - 1) % 3;
    for (auto &e : r.enemies)
        if (e.kind == Kind::Boss) {
            const float pulse = 1 + .08f * std::sin(e.age * 5);
            const Color c = styled(r.bossOf(e).style) ? styleTone(r.bossOf(e).style, 1) : rgb(hues[theme][1]);
            DrawCircleGradient(int(e.x), int(e.y + e.radius), e.radius * 2.9f * pulse, Fade(c, .42f),
                               Fade(c, 0));
        }
}
void Fx::beams(const Run &r) const {
    if (!ready()) return;
    BeginBlendMode(BLEND_ADDITIVE);
    for (auto &s : r.shots) {
        if (s.hostile || s.minor || !leads(s.card)) continue;
        const Color c = rgb(hues[toneOf(s.card, s.burning)][2]);
        const float turn = std::atan2(s.vy, s.vx) * RAD2DEG, len = std::hypot(s.vx, s.vy);
        // The trail never reaches back past the muzzle.
        const float reach = std::min(118.f, std::hypot(s.x - r.player.x, s.y - r.player.y));
        constexpr int steps = 7;
        for (int i = 0; i < steps; ++i) {
            const float k = 1 - float(i) / steps, back = reach * i / steps, w = std::round(20 * k) + 2;
            const Vector2 at{s.x - s.vx / len * back, s.y - s.vy / len * back};
            const float l = reach / steps;
            DrawRectanglePro({at.x, at.y, l, w}, {l, w / 2}, turn, Fade(c, .42f * k));
            DrawRectanglePro({at.x, at.y, l, w * .4f}, {l, w * .2f}, turn, Fade(WHITE, .5f * k));
        }
        DrawCircleGradient(int(s.x), int(s.y), 36, Fade(c, .6f), Fade(c, 0));
    }
    EndBlendMode();
}
void Fx::air(const Run &r) const {
    if (!ready()) return;
    // Light first, in one additive batch.
    BeginBlendMode(BLEND_ADDITIVE);
    for (auto &b : bursts)
        if (b.sheet < smoke && b.life > b.span * .45f) {
            const float k = (b.life / b.span - .45f) / .55f;
            const Color c = rgb(hues[b.sheet - boom][2]);
            DrawCircleGradient(int(b.x), int(b.y), b.size * .95f, Fade(c, .55f * k), Fade(c, 0));
        }
    EndBlendMode();
    spells.air(r);
    eruption(false);
    showScraps(false);
    for (auto &b : bursts) {
        if (b.sheet >= gash) continue; // Drawn by blades().
        const Strip &s = strips[b.sheet];
        const int frame = std::clamp(int((1 - b.life / b.span) * s.frames), 0, s.frames - 1);
        const bool column = b.sheet >= pillar && b.sheet < spin;
        const Vector2 at = b.follow ? Vector2{r.player.x, r.player.y} : Vector2{b.x, b.y};
        // Flames thin out over the hero, so the player never loses sight of him.
        const bool dense = b.sheet < smoke || column;
        const float gap = std::hypot(b.x - r.player.x, b.y - (column ? b.size * .5f : 0) - r.player.y);
        const float veil = dense && gap < b.size * .5f + 14 ? .5f : 1.f;
        stamp({s.x + s.w * frame, s.y, s.w, s.h}, at, {b.size, b.size * s.h / s.w}, b.turn, Fade(b.tint, veil),
              {.5f, column ? .9f : .5f});
    }
    for (auto &c : cuts)
        if (c.edge == -2) sweep(c);
        else if (c.edge < 0) crescent(c, r);
    // Short class-specific marks at each dash afterimage. No position history
    // beyond the existing capped ghost buffer is needed.
    for (const Ghost &g : ghosts) {
        const float a = g.life / g.span;
        const Color tint = Fade(glowOf(r.hero), .83f * a);
        const float x = g.x, y = g.y + 12 - 28 * (1-a);
        switch (r.hero) {
        case 0: DrawTriangle({x-6,y+3}, {x+4,y}, {x+6,y-6}, tint); break;
        case 1: DrawRectangle(int(x)-1,int(y)-7,3,14,tint); DrawRectangle(int(x)-5,int(y)-1,11,3,tint); break;
        case 2: DrawTriangle({x,y-12}, {x-5,y+4}, {x+5,y+3}, tint); break;
        case 3: DrawLineEx({x-10,y+8},{x+10,y-8},3,tint); break;
        case 4: DrawLineEx({x+5,y-10},{x-4,y},3,tint); DrawLineEx({x-4,y},{x+3,y+8},3,tint); break;
        case 5: DrawTriangle({x-10,y-5},{x,y+4},{x+10,y-5},tint); break;
        case 6: DrawRing({x,y},6*a,9*a,0,360,8,Fade(rgb(0x38ffe0),a)); break;
        }
    }
    for (const auto &[cue, age] : signatures) {
        const int soldier = soldierStrike(cue);
        if (soldier >= 0) {
            const float u = age / .32f;
            const Color tint = Fade(rgb(soldier == 0 ? 0xaaff61 : soldier == 1 ? 0xffad45 : 0x80eaff), 1 - u);
            for (int i = -1; i <= 1; ++i) {
                const float a = std::atan2(cue.dy, cue.dx) + i * (soldier == 0 ? .13f : .48f);
                const Vector2 dir{std::cos(a), std::sin(a)};
                const float d = soldier == 2 ? cue.size * (.62f + u * .34f) : 18 + 38 * u;
                const Vector2 end{cue.x + dir.x * d, cue.y + dir.y * d};
                if (soldier == 1) DrawRectangle(int(end.x), int(end.y + 18*u*u), 4, 4, tint);
                else DrawLineEx({end.x - dir.x * 10, end.y - dir.y * 10}, end, 2, tint);
            }
        } else if (r.hero == 0 || r.hero == 2) rangerMagic(cue, age, r);
        else if (r.hero >= 5) bloodTech(cue, age, r);
        else meleeFlair(cue, age, r);
    }
    for (auto &a : arcs) {
        // A bolt in five straight pieces that jumps to a new shape halfway through.
        const float k = a.life / a.span, len = std::max(1.f, std::hypot(a.dx, a.dy));
        unsigned s = a.seed + (k < .5f);
        Vector2 path[6]{{a.x, a.y}};
        for (int i = 1; i < 6; ++i) {
            s = s * 1664525u + 1013904223u;
            const float off = i == 5 ? 0 : (float(s >> 24) / 255 - .5f) * std::min(34.f, len * .5f);
            path[i] = {a.x + a.dx * i / 5 - a.dy / len * off, a.y + a.dy * i / 5 + a.dx / len * off};
        }
        for (int i = 0; i < 5; ++i)
            DrawLineEx(path[i], path[i + 1], 7, Fade(rgb(0xffb52e), .55f * k));
        for (int i = 0; i < 5; ++i)
            DrawLineEx(path[i], path[i + 1], 3, Fade(rgb(0xfffbd0), std::min(1.f, k * 2)));
    }
    for (auto &m : motes) {
        const float k = m.life / m.span;
        const float size = std::max(2.f, std::round(m.size * std::min(1.f, k * 1.5f)));
        DrawRectangleRec({std::round(m.x - size / 2), std::round(m.y - size / 2), size, size},
                         Fade(m.color, std::min(1.f, k * 2.2f)));
    }
}
// The knight's blades and the wounds they leave. Shots are drawn later, so a blow never hides one.
void Fx::blades(const Run &r) const {
    if (!ready()) return;
    auto swing = [&](const Cut &c, Color tint) {
        const float age = c.span - c.life;
        if (c.edge < 0 || age < 0) return;
        const int frame = int(std::find_if(std::begin(beats), std::end(beats) - 1, [&](float end) { return age < end; }) - std::begin(beats));
        const float scale = c.reach / bladeReach, w = 96 * scale, h = 112 * scale;
        const Vector2 at = c.follow ? Vector2{r.player.x, r.player.y} : Vector2{c.x, c.y};
        DrawTexturePro(sheet, {96.f * frame, 800.f + 112 * c.edge, 96, c.flip ? -112.f : 112.f}, {std::round(at.x), std::round(at.y), w, h},
                       {8 * scale, h / 2}, c.turn * RAD2DEG, tint);
    };
    for (auto &c : cuts)
        swing(c, WHITE);
    for (auto &b : bursts)
        if (b.sheet >= gash && b.life <= b.span) {
            const Strip &s = strips[b.sheet];
            const int frame = std::clamp(int((1 - b.life / b.span) * s.frames), 0, s.frames - 1);
            stamp({s.x + s.w * frame, s.y, s.w, s.h}, {b.x, b.y}, {b.size, b.size}, b.turn, b.tint);
        }
    BeginBlendMode(BLEND_ADDITIVE); // The fresh blade glares.
    for (auto &c : cuts)
        if (c.span - c.life < beats[1]) swing(c, Fade(rgb(edges[std::max(0, c.edge)][2]), .55f));
    EndBlendMode();
}
void Fx::wave(const Shot &s, const Run &r, float t) const {
    if (std::hypot(s.x - r.player.x, s.y - r.player.y) < 48) return; // It leaves the sword, not the body.
    const int edge = std::max(0, bladeOf(r, false));
    stamp({144.f * edge + 48 * (int(t * 18) % 3), 1472, 48, 48}, {s.x, s.y}, {96, 96}, std::atan2(s.vy, s.vx) * RAD2DEG, WHITE);
}
// A sword of light drops on a foe, stands for a moment and fades. The age is in seconds.
void Fx::verdict(float x, float y, float age, float left) const {
    const float fall = std::min(1.f, age / .07f), fade = std::min(1.f, left / .14f);
    if (fall < 1) {
        const float w = 22;
        DrawRectangleGradientV(int(x - w / 2), int(y) - 430, int(w), 430, Fade(rgb(edges[4][2]), 0), Fade(rgb(edges[4][1]), .8f));
    } else {
        const float k = std::min(1.f, (age - .07f) / .2f);
        DrawEllipse(int(x), int(y + 12), 16 + 44 * k, 6 + 14 * k, Fade(rgb(edges[4][2]), .7f * (1 - k)));
        DrawEllipse(int(x), int(y + 12), 10 + 26 * k, 4 + 8 * k, Fade(rgb(edges[4][0]), 1 - k));
    }
    stamp({672, 868, 96, 40}, {x, y + 14 - 300 * (1 - fall)}, {192, 80}, 90, Fade(WHITE, fade), {.96f, .5f});
}
// Built from blocks on the pixel grid: a white edge, the color of the blade and a fading tail.
void Fx::crescent(const Cut &c, const Run &r) const {
    const float age = 1 - c.life / c.span, sweep = std::min(1.f, age * 2.4f), fade = std::min(1.f, 2.2f * (1 - age));
    const float x = c.follow ? r.player.x : c.x, y = c.follow ? r.player.y : c.y;
    const float from = c.turn - c.half, span = 2 * c.half * sweep;
    const int steps = std::max(3, int(span * c.reach / 3.5f));
    for (int i = 0; i <= steps; ++i) {
        const float k = float(i) / steps, a = from + span * k; // k is 1 at the tip of the blade.
        const float thick = c.reach * .36f * std::sin(std::numbers::pi_v<float> * std::min(1.f, .12f + .8f * k)) * (1 - .5f * age);
        for (float d = 0; d < thick; d += 4) {
            const float reach = c.reach - d, share = d / thick;
            const Color tone = share < .3f ? WHITE : share < .7f ? c.color : ColorBrightness(c.color, -.35f);
            DrawRectangle(int(std::floor((x + reach * std::cos(a)) / 2)) * 2 - 2, int(std::floor((y + reach * std::sin(a)) / 2)) * 2 - 2, 5, 5,
                          Fade(tone, fade * (.25f + .75f * k) * (share < .7f ? 1.f : .6f)));
        }
    }
}
// A round bullet with a dark rim, a loud color and a white core, readable on every map.
void Fx::missile(const Shot &s, int stage, float t) const {
    static constexpr unsigned tones[][2]{{0xff4a30, 0xffb84a}, {0xff2f92, 0xffa8d8}, {0xff5a1e, 0xffe25c}};
    const Color deep = rgb(tones[stage][0]), light = rgb(tones[stage][1]);
    const float size = s.radius * (1.25f + .08f * std::sin(t * 18 + s.y)), len = std::max(1.f, std::hypot(s.vx, s.vy));
    for (int i = 3; i > 0; --i) {
        const float back = size * .62f * float(i);
        DrawCircleSector({s.x - s.vx / len * back, s.y - s.vy / len * back}, size * (1 - .2f * float(i)), 0, 360, 12, Fade(deep, .42f - .1f * float(i)));
    }
    DrawCircleSector({s.x, s.y}, size + 5, 0, 360, 16, Fade(deep, .28f));
    DrawCircleSector({s.x, s.y}, size + 2, 0, 360, 16, rgb(0x2a0f22));
    DrawCircleSector({s.x, s.y}, size, 0, 360, 16, deep);
    DrawCircleSector({s.x, s.y}, size * .72f, 0, 360, 12, light);
    DrawCircleSector({s.x - size * .1f, s.y - size * .1f}, size * .42f, 0, 360, 10, WHITE);
}
} // namespace arena
