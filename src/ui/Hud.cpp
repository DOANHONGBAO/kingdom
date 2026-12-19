#include "render/Sprites.hpp"
#include <algorithm>
#include <cmath>

namespace kingdom {
namespace {
const Color base = rgb(0x422e32), panel = rgb(0xffedbd), edge = rgb(0x885137), gold = rgb(0xffd069),
            ink = rgb(0x402d2c), muted = rgb(0x835539), teal = rgb(0x146856), red = rgb(0xbb343b),
            navy = rgb(0x27516a), ivory = rgb(0xfff2d3);
void icon(Texture2D tex, int x, int y, int size) {
    DrawTexturePro(tex, {0, 0, float(tex.width), float(tex.height)},
                   {float(x), float(y), float(size), float(size)}, {}, 0, WHITE);
}
void frame(Rectangle r, Color fill, Color line) {
    int x = int(r.x), y = int(r.y), w = int(r.width), h = int(r.height);
    DrawRectangle(x + 3, y, w - 6, h, base);
    DrawRectangle(x, y + 3, w, h - 6, base);
    DrawRectangle(x + 2, y + 2, w - 4, h - 5, line);
    DrawRectangle(x + 3, y + 3, w - 6, h - 8, fill);
    DrawRectangle(x + 4, y + 3, w - 8, 2, Fade(WHITE, .33f));
    DrawRectangle(x + 3, y + h - 7, w - 6, 2, Fade(base, .12f));
}
void ribbon(int y) {
    DrawRectangle(1051, y + 3, 214, 40, navy);
    DrawRectangle(1051, y + 43, 214, 2, rgb(0x153343));
    DrawRectangle(1052, y + 4, 212, 2, rgb(0x4c8794));
    for (int x : {1054, 1258})
        DrawRectangle(x, y + 36, 5, 5, gold);
}
} // namespace
Hud::Hud(AssetManager &a, const World &world) : font(a.uiFont()), assets(a) {
    Image map = GenImageColor(world.width, world.height, BLANK);
    constexpr std::array colors{0xb7d873, 0x40865d, 0x429ec8, 0x606482};
    for (int y = 0; y < world.height; ++y)
        for (int x = 0; x < world.width; ++x)
            ImageDrawPixel(&map, x, y, rgb(colors[int(world.terrain({x, y}))]));
    mapTexture = LoadTextureFromImage(map);
    UnloadImage(map);
}
Hud::~Hud() { UnloadTexture(mapTexture); }
void Hud::text(const char *value, float x, float y, float size, Color color, int align) const {
    float width = align ? MeasureTextEx(font, value, size, .25f).x : 0;
    DrawTextEx(font, value, {std::round(x - width * align * .5f), std::round(y)}, size, .25f, color);
}
void Hud::draw(Session &s, bool interactive) {
    auto &g = s.game;
    auto button = [&](Rectangle r, const char *title, bool active = false, bool enabled = true,
                      bool primary = false) {
        bool hover =
            enabled && interactive && !s.help && !s.finished() && CheckCollisionPointRec(s.mouse, r);
        Color fg = active ? ivory : ink;
        Color fill = primary  ? (hover ? rgb(0xffdf73) : rgb(0xffb442))
                     : active ? (hover ? rgb(0x309885) : rgb(0x1d8079))
                              : (hover ? rgb(0xffefba) : rgb(0xf4cf90));
        frame(r, fill, active ? rgb(0x164458) : edge);
        text(title, r.x + r.width / 2, r.y + (r.height - 22) / 2, 21, enabled ? fg : muted, 1);
        return hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
    };
    int allies = 0, enemies = g.queued();
    for (auto &u : g.units)
        u.enemy ? ++enemies : ++allies;

    DrawRectangle(0, 0, 1280, 57, panel);
    DrawRectangle(0, 0, 222, 56, navy);
    DrawRectangle(221, 0, 3, 56, base);
    DrawRectangle(0, 56, 1280, 2, rgb(0x73573e));
    for (int i = -5; i <= 5; ++i) {
        int h = std::abs(i) == 5 ? 6 : 7 - std::min(4, std::abs(i) * 2);
        DrawRectangle(38 + i * 3, 36 - h * 3, 3, h * 3, gold);
    }
    DrawRectangle(23, 38, 33, 3, gold);
    text("KINGDOM", 70, 10, 32, gold);
    DrawRectangle(252, 31, 238, 12, base);
    text("Thành Người", 254, 5, 19, ink);
    text(TextFormat("%d / %d", int(g.keepHp), int(g.keepMax)), 488, 6, 18, teal, 2);
    DrawRectangle(254, 33, 234, 8, base);
    DrawRectangle(254, 33, int(234 * g.keepHp / g.keepMax), 8, rgb(0x72dfc1));
    art::portrait(assets, "sword", {543, 27}, 38, false);
    text(TextFormat("%d / %d", allies, g.cap), 570, 15, 23, ink);
    art::portrait(assets, "grunt", {688, 27}, 38, true);
    art::icon(assets.optional("ui.hourglass"), {796, 28}, 26);
    text(TextFormat("%d", enemies), 718, 15, 23, red);
    text(TextFormat("%02d:%02d", int(s.elapsed) / 60, int(s.elapsed) % 60), 845, 16, 21, muted, 1);
    if (button({901, 9, 111, 38}, s.paused ? "Tiếp tục" : "Tạm dừng", s.paused)) s.paused = !s.paused;
    for (int i = 1; i <= 3; ++i)
        if (button({1020.f + 56 * (i - 1), 9, 50, 38}, TextFormat("%dx", i), s.speed == i)) s.speed = i;
    if (button({1209, 9, 53, 38}, assets.optional("ui.book").id ? "" : "?")) s.help = true;
    art::icon(assets.optional("ui.book"), {1235, 27}, 26);
    DrawRectangleLinesEx({8, 64, 1032, 648}, 4, base);
    DrawRectangleLinesEx({10, 66, 1028, 644}, 2, gold);
    frame({1048, 68, 220, 218}, panel, edge);
    ribbon(68);
    text(TextFormat("ĐỢT  %02d / %02d", g.wave, g.maxWaves), 1063, 79, 24, gold);
    text(g.wave < g.maxWaves ? TextFormat("%ds", int(std::ceil(g.countdown))) : "Cuối", 1252, 79, 24,
         ivory, 2);
    const World &world = g.world;
    const auto view = s.viewport();
    frame({minimap.x - 4, minimap.y - 4, minimap.width + 8, minimap.height + 8}, base, edge);
    DrawTexturePro(mapTexture, {0, 0, float(world.width), float(world.height)}, minimap, {}, 0, WHITE);
    const float sx = minimap.width / world.width, sy = minimap.height / world.height;
    auto dot = [&](Cell c, Color color, int r) {
        int x = int(minimap.x + (c.x + .5f) * sx), y = int(minimap.y + (c.y + .5f) * sy);
        DrawRectangle(x - r, y - r, r * 2 + 1, r * 2 + 1, base);
        DrawRectangle(x - r + 1, y - r + 1, r * 2 - 1, r * 2 - 1, color);
    };
    for (const auto &mine : world.mines)
        dot(mine.cell, mine.ore == Ore::Gold ? YELLOW : mine.ore == Ore::Iron ? WHITE : SKYBLUE, 1);
    dot(world.keep, BLUE, 3);
    dot(world.portal, VIOLET, 3);
    for (const auto &unit : g.units)
        if (!unit.enemy || g.seen(unit)) dot(unit.cell(), unit.enemy ? RED : SKYBLUE, 1);
    Rectangle window =
        GetCollisionRec(minimap, {minimap.x + view.x / tile * sx, minimap.y + view.y / tile * sy,
                                  view.width / tile * sx, view.height / tile * sy});
    DrawRectangleLinesEx(window, 1.5f, WHITE);
    text("Đợt kế", 1219, 116, 18, muted, 1);
    art::portrait(assets, "grunt", {1199, 153}, 34, true);
    text(TextFormat("× %d", g.nextGrunts()), 1220, 142, 21, ink);
    art::portrait(assets, "shaman", {1199, 195}, 34, true);
    text(TextFormat("× %d", g.nextShamans()), 1220, 184, 21, ink);
    if (g.wave < g.maxWaves) {
        if (button({1060, 232, 196, 43}, "Gọi đợt sớm", false, true, true)) g.callWave();
    } else
        text("Giữ vững thành!", 1158, 240, 21, red, 1);
    if (view.width > world.width * tile + 340 / s.camera.zoom) {
        frame({22, 80, 172, 615}, panel, edge);
        frame({854, 80, 172, 615}, panel, edge);
        text("ĐỊA HÌNH", 108, 105, 24, ink, 1);
        text(TextFormat("%d × %d ô", world.width, world.height), 108, 137, 19, teal, 1);
        for (int i = 0; i < 4; ++i) {
            const float y = 198 + i * 56;
            art::icon(
                assets.get(std::array{"tile.plains", "tile.forest", "tile.lake", "tile.mountain"}[i]),
                {53, y}, 32);
            text(std::array{"Đồng bằng", "Rừng", "Hồ", "Núi"}[i], 79, y - 10, 18, ink);
        }
        for (int i = 0; i < 3; ++i) {
            const float y = 451 + i * 77;
            auto icon =
                assets.optional(std::array{"node.mine", "node.mine.iron", "node.mine.diamond"}[i]);
            if (!icon.id) icon = assets.get("node.mine");
            art::icon(icon, {54, y}, 44);
            text(std::array{"Vàng", "Sắt", "Kim cương"}[i], 83, y - 10, 18, ink);
        }
        text("BẢN ĐỒ", 940, 105, 24, ink, 1);
        art::icon(assets.get("building.keep"), {940, 200}, 104);
        text("Thành Người", 940, 263, 20, teal, 1);
        art::icon(assets.get("building.portal"), {940, 356}, 104);
        text("Thành Quái", 940, 417, 20, rgb(0x6a408f), 1);
        text("Con lăn", 940, 494, 20, ink, 1);
        text("Phóng to / thu nhỏ", 940, 520, 17, muted, 1);
        text("Phím mũi tên", 940, 570, 20, ink, 1);
        text("Di chuyển", 940, 596, 17, muted, 1);
        text("Home   Toàn cảnh", 940, 648, 18, teal, 1);
    }
    frame({1048, 298, 220, 307}, panel, edge);
    const Unit *u = s.selected.empty() ? nullptr : g.find(s.selected.front());
    ribbon(298);
    text("ĐIỀU QUÂN", 1063, 309, 21, gold);
    text(TextFormat("%d chọn", int(s.selected.size())), 1252, 311, 18, ivory, 2);
    if (u) {
        art::portrait(assets, u->kind, {1087, 372}, 46, false);
        const char *name = u->kind == "sword" ? "Kiếm sĩ" : u->kind == "archer" ? "Cung thủ" : "Thợ mỏ";
        text(s.selected.size() == 1 ? name : "Nhóm lính", 1118, 342, 22, ink);
        text(u->retaliating              ? "Phản công!"
             : u->mining                 ? "Đang đào"
             : u->destination            ? "Di chuyển"
             : u->order == Order::Gather ? (u->mine ? "Đến mỏ" : "Không có mỏ")
             : u->order == Order::Wait   ? "Giữ vị trí"
             : u->target != -1           ? "Giao chiến"
                                         : "Canh gác",
             1118, 369, 18, u->retaliating ? red : teal);
        text(TextFormat("Tầm đánh %.0f   /   Mỏ %.0f", u->xAttack, u->xGather), 1063, 401, 18, muted);
    } else {
        text("Nhấp chọn lính", 1158, 360, 21, ink, 1);
        text("hoặc kéo khung chọn", 1158, 389, 18, muted, 1);
    }
    for (int i = 0; i < 3; ++i) {
        Order order = static_cast<Order>(i);
        float y = 435.f + i * 54;
        bool active = u && std::ranges::all_of(s.selected, [&](int id) {
                          auto v = g.find(id);
                          return v && v->order == order;
                      });
        if (button({1062, y, 192, 45}, std::array{"Chờ đợi", "Tấn công", "Khai thác"}[i], active,
                   u != nullptr))
            s.order(order);
        auto action = assets.optional(std::array{"ui.wait", "ui.attack", "ui.gather"}[i]);
        art::icon(action, {1085, y + 21}, i == 0 ? 36 : 28);
        text(std::array{"Z", "X", "C"}[i], 1231, y + 12, 18, active ? gold : muted, 1);
    }
    if (button({1048, 617, 220, 41}, "Tab    Chọn tất cả"))
        s.select({0, 0}, {g.world.width * tile, g.world.height * tile}, false);
    Cell c = s.pointedCell();
    if (CheckCollisionPointRec(s.mouse, field) && g.world.inside(c)) {
        const char *name = std::array{"Đồng bằng", "Rừng", "Hồ", "Núi"}[int(g.world.terrain(c))];
        if (g.world.forbidden(c))
            name = "Vùng cấm";
        else if (g.world.inKeep(c))
            name = "Thành Người";
        else if (auto mine = g.world.mineAt(c))
            name = mine->ore == Ore::Gold   ? "Mỏ vàng"
                   : mine->ore == Ore::Iron ? "Mỏ sắt"
                                            : "Mỏ kim cương";
        else if (g.world.coverAt(c) > 0 && g.world.terrain(c) == Terrain::Plains)
            name = TextFormat("Nấp +%.0f%%", 100 * g.world.coverAt(c));
        text(TextFormat("(%d, %d)   %s", c.x, c.y, name), 1158, 674, 18, ivory, 1);
    } else
        text("Chuột phải để ra lệnh", 1158, 674, 18, ivory, 1);
    if (s.messageTime > 0 || s.paused) {
        frame({353, 79, 342, 38}, navy, gold);
        text(s.messageTime > 0 ? s.message.c_str() : "TẠM DỪNG   /   Space để tiếp tục", 524, 87, 19,
             gold, 1);
    }
    if (s.help || s.finished()) {
        DrawRectangle(0, 0, 1280, 720, Fade(base, .76f));
        frame({346, 131, 588, 458}, panel, gold);
        text(s.help      ? "Cẩm nang chỉ huy"
             : g.victory ? "Bảo vệ thành công"
                         : "Thành đã thất thủ",
             640, 159, 34, muted, 1);
        if (s.help) {
            const char *lines[] = {"Kéo chuột trái để chọn nhóm. Shift để thêm lính.",
                                   "Chuột phải lên đất, mỏ hoặc quái để ra lệnh.",
                                   "Z giữ vị trí, X đánh, C khai thác mỏ.",
                                   "Khi bị đánh, lính chờ hoặc đào mỏ sẽ phản công.",
                                   "Phím mũi tên hoặc WASD để di chuyển bản đồ.",
                                   "Cuộn để zoom, Home đặt lại góc nhìn. F11 toàn màn hình.",
                                   "Space tạm dừng. Phím 1, 2, 3 thay đổi tốc độ."};
            int y = 220;
            for (auto l : lines) {
                text(l, 375, y, 20, ink);
                y += 38;
            }
            text("Nhấp để đóng", 640, 523, 21, teal, 1);
        } else {
            icon(assets.get(g.victory ? "building.keep" : "building.portal"), 576, 238, 128);
            text(TextFormat("Đợt %d / %d    |    %d lính còn lại", g.wave, g.maxWaves, allies), 640, 413,
                 24, ink, 1);
            text("Nhấn Enter để chơi lại", 640, 518, 22, teal, 1);
        }
    }
}
} // namespace kingdom
