// The portrait is the root. Every line joins a skill to its prerequisite.
#include "Views.hpp"
#include "Skin.hpp"

namespace arena {
namespace {
const Color gold = rgb(0xffcc67), paper = rgb(0xfff3d8), ink = rgb(0x181827),
            soft = rgb(0xc4c2d8), dim = rgb(0x4a465f), shadow = rgb(0x100f1f);
constexpr Vector2 root{640, 133};
constexpr std::array<Vector2, heroUpgradeCount> positions{{
    {150, 249}, {335, 249}, {520, 249}, {150, 354}, {150, 459}, {335, 354},
    {335, 459}, {520, 354}, {520, 459}, {705, 249}, {705, 354}, {705, 459},
    {1034, 249}, {920, 354}, {1072, 354}, {920, 459}, {1072, 459}, {1198, 354}
}};
constexpr std::array<int, heroUpgradeCount> walk{Power, Drill, Sorcery, Vitality, Mending, Plating, Agility,
    Tempo, Gale, Purse, Greed, Refining, 12, 13, 15, 14, 16, 17};
constexpr std::array<const char *, upgradeCount> treeIcons{
    "treepower", "treevital", "treemove", "treedrill", "treespell", "treeheal",
    "treearmor", "treetempo", "treedash", "treepurse", "treegreed", "treerelic"
};
constexpr std::array<std::array<int, 6>, Run::heroCount> personalIcons{{
    {Tempo, Power, Agility, Tempo, Gale, Tempo},
    {Vitality, Plating, Power, Mending, Tempo, Vitality},
    {Power, Power, Gale, Tempo, Mending, Power},
    {Agility, Gale, Power, Plating, Tempo, Gale},
    {Power, Power, Vitality, Tempo, Plating, Power},
    {Mending, Plating, Power, Vitality, Tempo, Mending},
    {Tempo, Power, Gale, Vitality, Agility, Tempo}
}};
Rectangle tile(int id) {
    const auto p = positions[id];
    const float width = id < upgradeCount ? 164 : id == 17 ? 100 : 140;
    return {p.x - width / 2, p.y - 33, width, 66};
}
std::string effect(const Node &up, int rank) {
    std::string out = up.text;
    const auto at = out.find("{}");
    const bool share = out.compare(at + 2, 1, "%") == 0;
    std::string value = TextFormat("%.1f", up.value * rank * (share ? 100 : 1));
    if (value.ends_with(".0")) value.resize(value.size() - 2);
    else if (const auto dot = value.find('.'); dot != std::string::npos) value[dot] = ',';
    out.replace(at, 2, value);
    return out;
}
} // namespace

void Views::abilities() {
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .95f));
    panel({22, 18, 1252, 684}, gold, ink);
    text("CÂY KỸ NĂNG", 640, 52, 32, gold);
    text(std::to_string(r.progress.points) + " xu", 1218, 56, 22, gold, 2);
    const bool next = IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_DOWN);
    const bool prev = IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_UP);
    if (next || prev)
        node = (node + (next ? 1 : heroUpgradeCount - 1)) % heroUpgradeCount;

    for (int id : walk) {
        const auto &up = r.upgradeNode(id);
        const auto to = positions[id];
        const auto from = up.parent < 0 ? root : positions[up.parent];
        const Color color = r.unlocked(id) ? rgb(id < upgradeCount ? 0x619caa : 0xa67be1) : dim;
        const float mid = 198.f + (up.parent < 0 ? 0.f : (from.y - 249.f) + 110.f);
        const Vector2 a{from.x, from.y + 30}, b{to.x, to.y - 32};
        if (up.parent >= 0 && from.y >= to.y) {
            DrawLineEx(a, b, 3, color);
        } else {
            DrawLineEx(a, {a.x, mid}, 3, color);
            DrawLineEx({a.x, mid}, {b.x, mid}, 3, color);
            DrawLineEx({b.x, mid}, b, 3, color);
        }
    }
    skin::glow(root.x, root.y - 8, 60, Fade(gold, .28f));
    portrait(Run::heroCard(r.hero), {root.x, root.y - 10}, 69, false);
    text(r.catalog[Run::heroCard(r.hero)].name, root.x, 173, 19, paper);

    for (int i = 0; i < heroUpgradeCount; ++i) {
        const int id = walk[i], have = r.level(id);
        const auto &up = r.upgradeNode(id);
        const auto box = tile(id);
        const bool over = CheckCollisionPointRec(mouse, box);
        if (over && click) node = i;
        const bool chosen = node == i, open = r.unlocked(id);
        const auto hue = rgb(id < upgradeCount ? 0x89ced9 : 0xca9df8);
        skin::frame(box, chosen ? gold : open ? hue : dim, open ? rgb(0x33304b) : rgb(0x262235), ink, false);
        const float x = positions[id].x;
        const int visual = id < upgradeCount ? id : personalIcons[r.hero][id - upgradeCount];
        art.draw(treeIcons[visual], {x, box.y + 17}, 29, 0, false, open ? WHITE : rgb(0xa198b4));
        text(up.name, x, box.y + 41, id == 17 ? 14 : 16, open ? paper : soft);
        text(std::to_string(have) + "/" + std::to_string(up.levels), x, box.y + 56, 14, open ? hue : soft);
    }
    const int id = walk[node];
    const auto &up = r.upgradeNode(id);
    const auto box = tile(id);
    if (((click && CheckCollisionPointRec(mouse, box)) || IsKeyPressed(KEY_ENTER)) && r.upgrade(id))
        saveNow();
    const int have = r.level(id);
    text(up.name, 640, 530, 21, gold);
    const std::string stats = effect(up, have) + (have < up.levels ? " → " + effect(up, have + 1) : "");
    const std::string cadence = up.text.ends_with("theo nhịp")
        ? TextFormat("   ·   Nhịp %g giây", r.treeRecoveryInterval()) : "";
    text(stats + cadence, 640, 559, 18, paper);
    std::string note;
    if (!r.unlocked(id))
        note = "Cần " + r.upgradeNode(up.parent).name + " bậc " + std::to_string(id < upgradeCount ? r.unlockLevel : 2);
    else if (have == up.levels) note = "Đã tối đa";
    else note = "Giá " + std::to_string(up.cost) + " xu   ·   Enter để mua";
    text(note, 640, 587, 17, soft);
    text("Cổ vật", 67, 623, 16, gold, 0);
    int inspected = -1;
    for (std::size_t i = 0; i < r.progress.artifacts.size(); ++i) {
        const int c = r.progress.artifacts[i];
        const Vector2 at{155 + 39.f * float(i), 623};
        portrait(c, at, 31, false);
        if (CheckCollisionPointCircle(mouse, at, 16)) inspected = c;
    }
    if (inspected >= 0)
        text(r.catalog[inspected].name + "   ·   " + r.catalog[inspected].description, 401, 623, 16, paper, 0);
    text("← → ↑ ↓ chọn   ·   Nâng cấp riêng cho tướng đang chọn", 67, 653, 17, soft, 0);
    if (button({1016, 628, 204, 49}, "Trở lại   ·   Esc") || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_K)) skills = false;
}
} // namespace arena
