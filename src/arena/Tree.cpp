// The skill tree as a constellation around the portrait. tools/draw_tree.py places the nodes.
#include "Skin.hpp"
#include "Views.hpp"

namespace arena {
namespace {
const Color gold = rgb(0xffcc67), paper = rgb(0xfff3d8), ink = rgb(0x181827), soft = rgb(0xc4c2d8),
            faint = rgb(0x4a4460), shadow = rgb(0x0d0c18), path = rgb(0x9fd8ff);
constexpr Vector2 root{470, 362}; // Must match CX, CY of the tool.
constexpr std::array<float, 3> reach{8, 15, 25};
constexpr std::array<const char *, upgradeCount> icons{"treepower", "treevital", "treemove", "treedrill", "treespell", "treeheal",
                                                       "treearmor", "treetempo", "treedash",  "treepurse", "treegreed", "treerelic"};
constexpr std::array<unsigned, upgradeCount> hues{0xff7a5c, 0xff9ab8, 0x93e08c, 0xe3b56c, 0x74b4ff, 0xff5f7e,
                                                  0xb4bfd8, 0xffd35c, 0x6fe3d2, 0xffc23d, 0xd9a24a, 0xc48aff};

std::string num(int n) { return std::to_string(n); }
std::string amount(float value) {
    std::string out = TextFormat("%.2f", value);
    while (out.back() == '0') out.pop_back();
    if (out.back() == '.') out.pop_back();
    if (const auto dot = out.find('.'); dot != std::string::npos) out[dot] = ',';
    return out;
}
std::string worded(const TreeStat &stat, float points) {
    std::string out = stat.text;
    return out.replace(out.find("{}"), 2, amount(points));
}
void arc(Vector2 a, Vector2 b, float bend, float width, Color color) {
    const float dx = b.x - a.x, dy = b.y - a.y, d = std::max(1.f, std::hypot(dx, dy));
    const Vector2 pull{(a.x + b.x) / 2 + dy / d * 2 * bend, (a.y + b.y) / 2 - dx / d * 2 * bend};
    const int steps = bend == 0 ? 1 : 8;
    Vector2 from = a;
    for (int i = 1; i <= steps; ++i) {
        const float t = float(i) / float(steps), u = 1 - t;
        const Vector2 to{u * u * a.x + 2 * u * t * pull.x + t * t * b.x, u * u * a.y + 2 * u * t * pull.y + t * t * b.y};
        DrawLineEx(from, to, width, color);
        from = to;
    }
}
} // namespace

void Views::abilities() {
    const int count = int(r.tree.size());
    node = std::clamp(node, 0, count - 1);
    auto place = [&](int id) { return id < 0 ? root : Vector2{r.tree[id].x, r.tree[id].y}; };
    auto hue = [&](int id) { return rgb(hues[r.statOf(id)]); };

    // The arrows go to the closest node in their direction.
    const Vector2 step{float(IsKeyPressed(KEY_RIGHT)) - float(IsKeyPressed(KEY_LEFT)), float(IsKeyPressed(KEY_DOWN)) - float(IsKeyPressed(KEY_UP))};
    if (step.x != 0 || step.y != 0) {
        float best = 1e9f;
        int next = node;
        for (int i = 0; i < count; ++i) {
            const Vector2 to{place(i).x - place(node).x, place(i).y - place(node).y};
            const float along = to.x * step.x + to.y * step.y, aside = std::abs(to.x * step.y) + std::abs(to.y * step.x);
            if (i == node || along <= 0 || aside > along * 1.8f) continue;
            if (const float far = along + 2 * aside; far < best) best = far, next = i;
        }
        node = next;
    }
    int over = -1;
    float closest = 1e9f;
    for (int i = 0; i < count; ++i) {
        const float gap = std::hypot(mouse.x - place(i).x, mouse.y - place(i).y);
        if (gap <= reach[r.tree[i].size] + 4 && gap < closest) closest = gap, over = i;
    }
    bool buy = IsKeyPressed(KEY_ENTER);
    if (click && over >= 0) {
        buy |= over == node;
        node = over;
    }

    DrawRectangle(0, 0, 1280, 720, shadow);
    for (unsigned i = 0; i < 150; ++i) { // Faint stars.
        const unsigned q = (i * 7919 + 13) * 2654435761u;
        DrawRectangle(int(q % 880), int(q / 880 % 720), q >> 28 > 12 ? 2 : 1, q >> 28 > 12 ? 2 : 1, Fade(paper, .10f + .05f * float(q >> 30)));
    }
    skin::glow(root.x, root.y, 150, Fade(rgb(0x6a3a2c), .34f));

    const int shown = over >= 0 ? over : node;
    const auto way = r.wayTo(shown);
    auto onWay = [&](int id) { return id < 0 || r.owned(id) || std::find(way.begin(), way.end(), id) != way.end(); };
    auto held = [&](int id) { return id < 0 || r.owned(id); };
    const float beat = .5f + .5f * std::sin(float(GetTime()) * 3.2f);
    for (const auto &link : r.links) {
        const Vector2 a = place(link.a), b = place(link.b);
        if (held(link.a) && held(link.b)) {
            arc(a, b, link.bend, 7, Fade(gold, .20f));
            arc(a, b, link.bend, 3, gold);
        } else if (way.size() > 1 && onWay(link.a) && onWay(link.b)) {
            arc(a, b, link.bend, 2, Fade(path, .75f));
        } else {
            arc(a, b, link.bend, 2, held(link.a) || held(link.b) ? rgb(0x8d7650) : rgb(0x3b3549));
        }
    }
    for (int i = 0; i < count; ++i) {
        const auto at = place(i);
        const int size = r.tree[i].size;
        const bool mine = r.owned(i), open = !mine && r.unlocked(i);
        const Color full = hue(i), dull = ColorLerp(full, ink, .58f);
        const float radius = std::array{6.f, 13.f, 23.f}[size];
        if (size == 2) { // An ember around the large ones.
            DrawCircleV(at, 34, Fade(mine ? full : rgb(0x5a2f26), mine ? .30f : .34f));
            DrawCircleV(at, 29, Fade(mine ? full : rgb(0x3a2020), .42f));
        } else if (mine) {
            DrawCircleV(at, radius + 5, Fade(full, .28f));
        }
        if (open) DrawRing(at, radius + 3, radius + 4.5f + 1.5f * beat, 0, 360, 32, Fade(full, .45f + .5f * beat));
        const Color rim = mine ? gold : open ? full : size ? rgb(0x75633f) : ColorLerp(dull, faint, .3f);
        DrawCircleV(at, radius, skin::outline);
        DrawCircleV(at, radius - 1, rim);
        DrawCircleV(at, radius - (size ? 3.f : 2.5f), mine && !size ? full : mine ? ColorLerp(full, ink, .55f) : ink);
        if (size)
            art.draw(icons[r.statOf(i)], at, size == 2 ? 30.f : 17.f, 0, false, mine || open ? WHITE : rgb(0x8e87a0));
        else if (!mine)
            DrawCircleV(at, 2.5f, open ? full : dull);
    }
    const auto spot = place(node);
    DrawRing(spot, reach[r.tree[node].size] + 3, reach[r.tree[node].size] + 5, 0, 360, 36, paper);
    skin::glow(root.x, root.y, 46, Fade(gold, .5f));
    DrawCircleV(root, 34, skin::outline);
    DrawCircleV(root, 32, gold);
    DrawCircleV(root, 29, ink);
    portrait(Run::heroCard(r.hero), {root.x, root.y}, 46, false);

    // Right: the node in view, then everything the hero has from the tree.
    panel({880, 18, 382, 684}, gold, ink);
    text("CÂY KỸ NĂNG", 1071, 52, 30, gold);
    text(r.catalog[Run::heroCard(r.hero)].name + "   ·   " + treeLabel(), 1071, 84, 19, paper);
    const int stat = r.statOf(shown);
    const auto &info = r.stats[stat];
    const float now = r.points(stat);
    const bool mine = r.owned(shown);
    DrawRectangleRec({900, 104, 342, 150}, rgb(0x232238));
    DrawRectangleRec({900, 104, 4, 150}, hue(shown));
    art.draw(icons[stat], {934, 134}, 32);
    text(r.nodeName(shown), 962, 126, 22, gold, 0);
    text(worded(info, r.gain(shown)), 962, 150, 19, paper, 0);
    text(mine ? "Đang có  " + worded(info, now) : "Đang có  " + amount(now) + "   →   " + amount(now + r.gain(shown)), 918, 180, 17, soft, 0);
    const bool payable = r.budget() >= r.stepCost(shown);
    std::string note;
    if (mine) note = "Đã nâng";
    else if (way.size() > 1) note = "Cần nâng " + num(int(way.size()) - 1) + " nút trên đường sáng trước";
    else if (!payable) note = r.bossTree ? "Hạ boss phụ hoặc boss chính để có lượt nâng" : "Giá " + num(r.stepCost(shown)) + " xu, chưa đủ";
    if (!note.empty()) text(note, 1071, 224, 17, soft);
    else if (button({918, 204, 306, 38}, (r.bossTree ? "Nâng" : "Mua " + num(r.stepCost(shown)) + " xu") + std::string("   ·   Enter"), true)) buy = true;

    text("Tổng cộng", 900, 278, 18, gold, 0);
    for (int i = 0; i < upgradeCount; ++i) {
        const float y = 303 + 23.f * float(i), points = r.points(i);
        const Color color = points > 0 ? rgb(hues[i]) : faint;
        art.draw(icons[i], {911, y}, 17, 0, false, points > 0 ? WHITE : rgb(0x77708c));
        text(r.stats[i].name, 928, y, 16, points > 0 ? paper : soft, 0);
        text(points > 0 ? worded(r.stats[i], points) : "0", 1240, y, 16, color, 2);
    }
    text("Cổ vật", 900, 596, 16, gold, 0);
    int inspected = -1;
    for (std::size_t i = 0; i < r.progress.artifacts.size(); ++i) {
        const Vector2 at{976 + 39.f * float(i), 596};
        portrait(r.progress.artifacts[i], at, 31, false);
        if (CheckCollisionPointCircle(mouse, at, 16)) inspected = r.progress.artifacts[i];
    }
    if (inspected >= 0) {
        panel({560, 640, 700, 56}, gold, ink);
        text(r.catalog[inspected].name + "   ·   " + r.catalog[inspected].description, 910, 668, 16, paper);
    } else {
        text("Phím mũi tên hoặc chuột để chọn", 1071, 625, 15, soft);
        if (button({970, 642, 202, 42}, "Trở lại   ·   Esc")) skills = false;
    }
    if (buy && r.upgrade(node)) saveNow();
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_K)) skills = false;
}
} // namespace arena
