// The tree of lasting upgrades, bought with the coins that bosses and cleared rooms pay.
#include "Views.hpp"
#include "Skin.hpp"
#include <cmath>
namespace arena {
namespace {
const Color gold = rgb(0xffcc67), paper = rgb(0xfff3d8), ink = rgb(0x181827), soft = rgb(0xc4c2d8),
            dim = rgb(0x4a465f), shadow = rgb(0x100f1f);
std::string num(int n) { return std::to_string(n); }
struct Column {
    const char *name;
    Color tint;
    std::array<int, 3> nodes;
};
const std::array<Column, 4> columns{{{"CHIẾN ĐẤU", rgb(0xff8a6b), {Power, Drill, Sorcery}},
                                     {"SINH TỒN", rgb(0x74ebce), {Vitality, Mending, Plating}},
                                     {"TỐC ĐỘ", rgb(0x97c8ff), {Agility, Tempo, Gale}},
                                     {"KHO BÁU", rgb(0xffcc67), {Purse, Greed, Refining}}}};
const std::vector<const char *> shield{"#########", "#lllSSSs#", "#lSSSSSs#", "#lSSwSSs#", "#lSwwwSs#",
                                       "#lSSwSSs#", ".#lSSSs#.", "..#lSs#..", "...###..."},
    wind{".....##..", "....#CC#.", ".##..#CC#", "#CC####C#", "#CCCCCC#.", ".#######.", "#CCCCCC#.", ".####cC#.",
         "...#cc#..", "....##..."};
// "+{}% sát thương" becomes "+30% sát thương", or "+15% → +30% sát thương" between two levels.
std::string total(const Node &node, int level, int next = 0) {
    const auto at = node.text.find("{}");
    const bool share = node.text.compare(at + 2, 1, "%") == 0;
    auto amount = [&](int n) {
        std::string value = TextFormat("%.1f", node.value * n * (share ? 100 : 1));
        if (value.ends_with(".0"))
            value.resize(value.size() - 2);
        else
            value[value.find('.')] = ',';
        return node.text.substr(0, at) + value + (share ? "%" : "");
    };
    return amount(level) + (next ? " → " + amount(next) : "") + node.text.substr(at + (share ? 3 : 2));
}
} // namespace

void Views::abilities() {
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .92f));
    panel({40, 20, 1200, 680}, gold, ink);
    text("CÂY NÂNG CẤP", 640, 62, 38, gold);
    const std::string purse = num(r.progress.points) + " xu";
    art.coin({640 - measure(purse, 24) / 2 - 16, 98}, 3);
    text(purse, 648, 98, 24, paper);
    text("Hạ boss và vượt phòng để nhận xu. Nâng cấp giữ mãi qua mọi chiến dịch.", 640, 128, 17, soft);

    int col = node % 4, row = node / 4;
    if (IsKeyPressed(KEY_LEFT)) col = (col + 3) % 4;
    if (IsKeyPressed(KEY_RIGHT)) col = (col + 1) % 4;
    if (IsKeyPressed(KEY_UP)) row = (row + 2) % 3;
    if (IsKeyPressed(KEY_DOWN)) row = (row + 1) % 3;
    node = row * 4 + col;

    for (int i = 0; i < 4; ++i) {
        const auto &[name, tint, nodes] = columns[i];
        const float x = 205.f + 290 * i;
        text(name, x, 160, 18, tint);
        for (int j = 0; j < 3; ++j) {
            const int id = nodes[j], have = r.level(id);
            const Node &up = r.tree[id];
            const bool open = r.unlocked(id), full = have >= up.levels,
                       can = open && !full && r.progress.points >= up.cost;
            const Rectangle b{x - 133, 178.f + 118 * j, 266, 100};
            if (j) DrawRectangleRec({x - 3, b.y - 16, 6, 14}, open ? tint : dim);
            if (CheckCollisionPointRec(mouse, b)) node = j * 4 + i;
            const bool chosen = node == j * 4 + i;
            if (chosen) DrawRectangleRec({b.x - 5, b.y - 5, b.width + 10, b.height + 10}, Fade(tint, .45f));
            skin::frame(b, chosen ? paper : have ? tint : dim, open ? rgb(0x34304a) : rgb(0x201e30),
                        open ? rgb(0x282539) : rgb(0x1a1929), false);
            const Rectangle slot{b.x + 9, b.y + 10, 52, 52};
            skin::frame(slot, open ? tint : dim, ColorLerp(ink, tint, open ? .28f : .08f), ink, false);
            const Vector2 mid{slot.x + 26, slot.y + 26};
            switch (id) {
            case Power: art.boon(0, mid, 5); break;
            case Vitality: art.boon(2, mid, 5); break;
            case Agility: art.boon(3, mid, 5); break;
            case Tempo: art.boon(1, mid, 5); break;
            case Mending: art.boon(4, mid, 5); break;
            case Drill: portrait(3, mid, 44, false); break;
            case Sorcery: portrait(7, mid, 44, false); break;
            case Refining: portrait(9, mid, 44, false); break;
            case Plating: Art::stamp(shield, mid, 4); break;
            case Gale: Art::stamp(wind, mid, 4); break;
            case Purse: art.shard(mid, 4); break;
            case Greed: art.chest(mid, 2.5f); break;
            }
            if (!open) DrawRectangleRec(slot, Fade(ink, .6f));
            text(up.name, b.x + 70, b.y + 22, 19, open ? paper : soft, 0);
            for (int k = 0; k < up.levels; ++k)
                DrawRectangleRec({b.x + 70 + 26 * k, b.y + 42, 22, 9}, k < have ? tint : dim);
            text(full ? total(up, have) : have ? total(up, have, have + 1) : total(up, 1), b.x + 12, b.y + 79, 16, open ? soft : rgb(0x8d88a3), 0);
            if (full)
                text("Tối đa", b.x + b.width - 12, b.y + 46, 15, tint, 2);
            else {
                text(num(up.cost), b.x + b.width - 34, b.y + 46, 18, can ? gold : soft, 2);
                art.coin({b.x + b.width - 20, b.y + 46}, 2);
            }
            if (chosen && (click ? CheckCollisionPointRec(mouse, b) : IsKeyPressed(KEY_ENTER)) && r.upgrade(id))
                saveNow();
        }
    }

    const int id = columns[node % 4].nodes[node / 4], have = r.level(id);
    const Node &up = r.tree[id];
    std::string note = up.name + ":  ";
    if (!r.unlocked(id))
        note += "cần " + r.tree[up.parent].name + " bậc " + num(r.unlockLevel);
    else if (have >= up.levels)
        note += total(up, have) + ", đã tối đa";
    else
        note += (have ? total(up, have, have + 1) : total(up, 1)) +
                (r.progress.points < up.cost ? ", còn thiếu " + num(up.cost - r.progress.points) + " xu"
                                             : ", giá " + num(up.cost) + " xu");
    text(note, 640, 543, 19, paper);

    DrawRectangle(90, 564, 1100, 2, dim);
    text("Cổ vật", 90, 598, 21, gold, 0);
    if (r.progress.artifacts.empty()) text("Mỗi boss rơi một rương cổ vật.", 180, 598, 18, soft, 0);
    int shown = -1;
    for (std::size_t i = 0; i < r.progress.artifacts.size(); ++i) {
        const int c = r.progress.artifacts[i];
        const Vector2 at{204 + 56.f * float(i), 598};
        portrait(c, at, 42, false);
        if (CheckCollisionPointCircle(mouse, at, 26)) shown = c;
    }
    if (shown >= 0)
        text(r.catalog[shown].name + ":  " + r.catalog[shown].description, 1190, 598, 18, paper, 2);
    else if (!r.progress.artifacts.empty())
        text("Rê chuột để xem hiệu ứng.", 1190, 598, 17, soft, 2);
    if (button({522, 630, 236, 48}, "Trở lại") || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_K)) skills = false;
}
} // namespace arena
