#include "Dice.hpp"
#include "Skin.hpp"
#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif
#include <raymath.h>
#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif
#include <vector>
namespace arena::dice {
namespace {
constexpr float pitch = 1.02f; // The camera looks down steeply, so the upper face reads first.
constexpr int px = 2;
constexpr float spread = 134, corner = .26f;
constexpr std::array<Vector3, 6> normals{{{0, 1, 0}, {0, 0, 1}, {1, 0, 0}, {-1, 0, 0}, {0, 0, -1}, {0, -1, 0}}};
constexpr std::array<float, 3> landings{.34f, .68f, .88f}; // Shares of the throw at which the die hits.

float noise(unsigned n) {
    n = (n ^ 61u) ^ (n >> 16);
    n *= 9;
    n ^= n >> 4;
    n *= 0x27d4eb2du;
    n ^= n >> 15;
    return float(n % 1000) / 999;
}
Quaternion about(Vector3 axis, float angle) { return QuaternionFromAxisAngle(axis, angle); }
float late(int die) { return .06f * die; } // Each die trails the one before.
float nearer(int die) { return die == 1 ? 20.f : 0; } // The middle one lies closer to the camera.

bool pip(int face, float u, float v, float r) {
    constexpr float d = .46f;
    auto at = [&](float x, float y, float size) { return (u - x) * (u - x) + (v - y) * (v - y) < size * size; };
    if (face == 1) return at(0, 0, r * 1.5f);
    if (face % 2 && at(0, 0, r)) return true;
    if (at(-d, -d, r) || at(d, d, r)) return true;
    if (face >= 4 && (at(-d, d, r) || at(d, -d, r))) return true;
    return face == 6 && (at(-d, 0, r) || at(d, 0, r));
}
float box(Vector3 p) { // Distance to a cube of half size 1 with rounded edges.
    const Vector3 q{std::abs(p.x) - (1 - corner), std::abs(p.y) - (1 - corner), std::abs(p.z) - (1 - corner)};
    const Vector3 out{std::max(q.x, 0.f), std::max(q.y, 0.f), std::max(q.z, 0.f)};
    return Vector3Length(out) + std::min(std::max({q.x, q.y, q.z}), 0.f) - corner;
}
} // namespace

int top(Quaternion turn) {
    int best = 0;
    for (int i = 1; i < 6; ++i)
        if (Vector3RotateByQuaternion(normals[i], turn).y > Vector3RotateByQuaternion(normals[best], turn).y) best = i;
    return best + 1;
}

Pose pose(int die, int face, float age, unsigned seed) {
    const std::array upright{QuaternionIdentity(), about({1, 0, 0}, -PI / 2), about({0, 0, 1}, PI / 2),
                             about({0, 0, 1}, -PI / 2), about({1, 0, 0}, PI / 2), about({1, 0, 0}, PI)};
    const unsigned key = seed * 16 + die * 7;
    const float side = float(die - 1), start = shake + late(die), end = land + late(die);
    const float yaw = side * -.2f + (noise(key) - .5f) * .26f;
    const Quaternion still = QuaternionMultiply(about({0, 1, 0}, yaw), upright[std::clamp(face, 1, 6) - 1]);

    // Both spins run out at the landing. The slow end of the first tips the cube over its last edge.
    const float left = std::clamp((end - age) / end, 0.f, 1.f);
    const float loose = std::clamp((start + .34f - age) / start, 0.f, 2.f);
    const float lean = (noise(key + 1) - .5f) * .8f;
    const Quaternion roll = about(Vector3Normalize({die == 1 ? 1.f : lean, 0, die == 1 ? lean : -side}), (3.2f + noise(key + 2)) * 2 * PI * std::pow(left, 1.9f));
    const Quaternion wild = about(Vector3Normalize({1, .7f * side, .3f}), 5.5f * loose * loose);
    Pose p{QuaternionMultiply(roll, QuaternionMultiply(wild, still)), side * spread, 0};

    if (age < start) { // Rattled together, as in closed hands.
        const float beat = age * 34 + die * PI, in = std::min(1.f, age / .1f);
        p.x = side * (84 + 18 * std::sin(beat)) + 7 * std::sin(age * 47 + die);
        p.height = in * (50 + 28 * std::sin(beat * .8f + 1));
    } else if (age < end) {
        const float u = (age - start) / (end - start), out = 1 - (1 - u) * (1 - u);
        const float x0 = side * (84 + 18 * std::sin(start * 34 + die * PI)) + 7 * std::sin(start * 47 + die);
        const float h0 = 50 + 28 * std::sin((start * 34 + die * PI) * .8f + 1);
        p.x = Lerp(x0, side * spread, out);
        if (u < landings[0]) { // Up a little, then down to the table.
            const float t = u / landings[0];
            p.height = h0 * (1 - t * t) + 4 * 78 * t * (1 - t);
        } else
            for (int i = 1; i < 3; ++i)
                if (u >= landings[i - 1] && u < landings[i]) {
                    const float t = (u - landings[i - 1]) / (landings[i] - landings[i - 1]);
                    p.height = 4 * std::array{0.f, 62.f, 18.f}[i] * t * (1 - t);
                }
    }
    return p;
}

void draw(Vector2 at, float half, Quaternion turn, Color edge) {
    const int n = int(half / px * 1.78f) + 2, w = 2 * n + 1;
    const float unit = half / px, spot = half < 30 ? .15f : .19f; // Small pips must not run together.
    const Quaternion back = QuaternionInvert(turn);
    const float s = std::sin(pitch), c = std::cos(pitch);
    const Vector3 right = Vector3RotateByQuaternion({1, 0, 0}, back), up = Vector3RotateByQuaternion({0, c, -s}, back),
                  toEye = Vector3RotateByQuaternion({0, s, c}, back),
                  light = Vector3RotateByQuaternion(Vector3Normalize({-.5f, 1, .42f}), back);
    static std::vector<int> cells; // 0 empty, otherwise a colour below. Kept to avoid an allocation per frame.
    cells.assign(std::size_t(w) * w, 0);
    const std::array<Color, 10> tones{BLANK,         rgb(0x7d5f6b), rgb(0xb7987f), rgb(0xe3cfa4), rgb(0xfaf0d0),
                                      rgb(0xffffff), rgb(0x2a1c33), rgb(0x51395a), rgb(0xa81f34), rgb(0xe0484c)};
    for (int j = -n; j <= n; ++j)
        for (int i = -n; i <= n; ++i) {
            Vector3 p = Vector3Add(Vector3Scale(right, i / unit), Vector3Scale(up, -j / unit));
            if (Vector3LengthSqr(p) > 2.7f) continue; // Outside the corners.
            float depth = 2, gap = 1;
            for (int k = 0; k < 24 && depth > -2 && gap > .012f; ++k) {
                gap = box(Vector3Add(p, Vector3Scale(toEye, depth)));
                depth -= gap;
            }
            if (gap > .03f) continue;
            p = Vector3Add(p, Vector3Scale(toEye, depth));
            const float e = .02f, d = box(p);
            const Vector3 normal = Vector3Normalize({box({p.x + e, p.y, p.z}) - d, box({p.x, p.y + e, p.z}) - d,
                                                     box({p.x, p.y, p.z + e}) - d});
            const float lit = Vector3DotProduct(normal, light);
            int tone = lit > .97f ? 5 : lit > .72f ? 4 : lit > .38f ? 3 : lit > 0 ? 2 : 1;
            const float ax = std::abs(p.x), ay = std::abs(p.y), az = std::abs(p.z);
            const bool onY = ay >= ax && ay >= az, onZ = !onY && az >= ax;
            const int face = onY ? (p.y > 0 ? 1 : 6) : onZ ? (p.z > 0 ? 2 : 5) : p.x > 0 ? 3 : 4;
            const float u = onY || onZ ? p.x : p.y, v = onY ? p.z : onZ ? p.y : p.z;
            if (pip(face, u, v, spot)) tone = (face == 1 || face == 4 ? 8 : 6) + (lit > .72f && !pip(face, u - .07f, v - .07f, spot));
            cells[std::size_t(j + n) * w + i + n] = tone;
        }
    const int x0 = int(std::round(at.x / px)) * px - n * px, y0 = int(std::round(at.y / px)) * px - n * px;
    auto cell = [&](int i, int j) { return i < 0 || j < 0 || i >= w || j >= w ? 0 : cells[std::size_t(j) * w + i]; };
    for (int j = -1; j <= w; ++j)
        for (int i = -1; i <= w;) {
            auto tint = [&](int x) {
                if (const int tone = cell(x, j)) return tones[tone];
                return cell(x - 1, j) || cell(x + 1, j) || cell(x, j - 1) || cell(x, j + 1) ? edge : BLANK;
            };
            const Color now = tint(i);
            int end = i + 1;
            while (end <= w && ColorIsEqual(tint(end), now)) ++end;
            if (now.a) DrawRectangle(x0 + i * px, y0 + j * px, (end - i) * px, px, now);
            i = end;
        }
}

namespace {
// How far the centre of the cube hangs above its lowest corner, in half sizes.
float stand(Quaternion turn) {
    float low = 0;
    for (int i = 0; i < 8; ++i) {
        const float k = 1 - corner;
        const Vector3 v{i & 1 ? k : -k, i & 2 ? k : -k, i & 4 ? k : -k};
        low = std::max(low, -Vector3RotateByQuaternion(v, turn).y);
    }
    return low + corner;
}
} // namespace

Vector2 rest(int die, Vector2 middle, float half) {
    return {middle.x + (die - 1) * spread, middle.y + nearer(die) - half * std::cos(pitch)};
}

void tumble(Vector2 middle, float half, std::array<int, 3> faces, float age, unsigned seed, Color metal, int tier) {
    const float done = age - still;
    if (done > 0) { // The result bursts out from behind the dice, brighter for a better roll.
        const float grow = std::min(1.f, done / .12f);
        skin::glow(middle.x, middle.y - 18, (110 + 22 * tier) * grow, Fade(metal, .5f));
        const int rays = 10 + 8 * tier;
        for (int i = 0; i < rays; ++i) {
            const float a = 2 * PI * (i + noise(seed * 31 + i)) / rays, speed = 260 + 330 * noise(seed + i * 5);
            const float far = 60 + speed * done * (1 - done), size = 3 + tier * .8f * noise(i);
            skin::diamond(middle.x + 1.35f * far * std::cos(a), middle.y - 18 + .8f * far * std::sin(a),
                          int(std::max(0.f, size * (1 - done / .5f))), i % 3 ? metal : rgb(0xfff6cf));
        }
    }
    std::array<Pose, count> poses;
    for (int i = 0; i < count; ++i) {
        const Pose &p = poses[i] = pose(i, faces[i], age, seed);
        const float k = 1 / (1 + p.height / 90);
        skin::disc(middle.x + p.x, middle.y + nearer(i) + 6, half * 1.35f * k, half * .8f * k, Fade(skin::outline, .55f * k), 2);
    }
    for (int i = 0; i < count; ++i) { // Dust from every bounce.
        const float start = shake + late(i), span = land - shake;
        for (int hit = 0; hit < 3; ++hit) {
            const float t = age - start - span * landings[hit], life = .3f;
            if (t < 0 || t > life) continue;
            const float x = middle.x + pose(i, faces[i], start + span * landings[hit], seed).x;
            const int puffs = 9 - 2 * hit;
            for (int j = 0; j < puffs; ++j) {
                const float side = 2 * noise(seed + 17 * j + hit) - 1, t1 = t / life;
                skin::diamond(x + side * (half * .8f + 70 * t1), middle.y + nearer(i) + 14 - 26 * noise(j + 40) * t1 * (2 - t1),
                              int((4 - hit) * (1 - t1)), Fade(rgb(0xcbb8a0), .85f));
            }
        }
    }
    for (int i : {0, 2, 1}) {
        const Pose &p = poses[i];
        const Vector2 at{middle.x + p.x, middle.y + nearer(i) - (half * stand(p.turn) + p.height) * std::cos(pitch)};
        const bool lit = done > 0 && done < .09f;
        draw(at, half, p.turn, lit ? rgb(0xffffff) : done > 0 ? metal : skin::outline);
    }
}
} // namespace arena::dice
