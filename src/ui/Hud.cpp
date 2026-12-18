#include "core/Session.hpp"
#include <algorithm>
#include <cmath>

namespace kingdom {
namespace {
const Color base = rgb(0x111622), panel = rgb(0x1a2232), edge = rgb(0x39445b), gold = rgb(0xffce79),
            ink = rgb(0xf6f0de), muted = rgb(0xabbad0), teal = rgb(0x72dfc1), red = rgb(0xff8e7c);
void icon(Texture2D tex, int x, int y, int size) {
    DrawTexturePro(tex, {0, 0, float(tex.width), float(tex.height)},
                   {float(x), float(y), float(size), float(size)}, {}, 0, WHITE);
}
void frame(Rectangle r, Color fill, Color line) {
    DrawRectangleRec(r, fill);
    DrawRectangleLinesEx(r, 1, line);
    for (float x : {r.x, r.x + r.width - 3})
        for (float y : {r.y, r.y + r.height - 3})
            DrawRectangle(int(x), int(y), 3, 3, line);
}
} // namespace
Hud::Hud(AssetManager &a) : font(a.uiFont()), assets(a) {}
Hud::~Hud() = default;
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
        Color fg = primary ? base : active ? gold : ink;
        frame(r,
              primary  ? (hover ? rgb(0xffdf9e) : gold)
              : hover  ? rgb(0x35455e)
              : active ? rgb(0x44362f)
                       : rgb(0x242f43),
              primary || active ? gold
              : hover           ? muted
                                : edge);
        text(title, r.x + r.width / 2, r.y + (r.height - 22) / 2, 21, enabled ? fg : muted, 1);
        return hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
    };
    int allies = 0, enemies = g.queued();
    for (auto &u : g.units)
        u.enemy ? ++enemies : ++allies;
    DrawRectangle(0, 0, 1280, 57, panel);
    DrawRectangle(0, 56, 1280, 2, rgb(0x73573e));
    for (int i = -5; i <= 5; ++i) {
        int h = std::abs(i) == 5 ? 6 : 7 - std::min(4, std::abs(i) * 2);
        DrawRectangle(38 + i * 3, 36 - h * 3, 3, h * 3, gold);
    }
    DrawRectangle(23, 38, 33, 3, gold);
    text("KINGDOM", 70, 10, 32, gold);
    DrawRectangle(233, 12, 1, 32, edge);
    text("Thành Người", 254, 5, 19, ink);
    text(TextFormat("%d / %d", int(g.keepHp), int(g.keepMax)), 488, 6, 18, teal, 2);
    DrawRectangle(254, 33, 234, 8, base);
    DrawRectangle(254, 33, int(234 * g.keepHp / g.keepMax), 8, teal);
    icon(assets.get("unit.sword"), 524, 8, 38);
    text(TextFormat("%d / %d", allies, g.cap), 570, 15, 23, ink);
    icon(assets.get("monster.grunt"), 676, 8, 38);
    text(TextFormat("%d", enemies), 718, 15, 23, red);
    text(TextFormat("%02d:%02d", int(s.elapsed) / 60, int(s.elapsed) % 60), 845, 16, 21, muted, 1);
    if (button({901, 9, 111, 38}, s.paused ? "Tiếp tục" : "Tạm dừng", s.paused)) s.paused = !s.paused;
    for (int i = 1; i <= 3; ++i)
        if (button({1020.f + 56 * (i - 1), 9, 50, 38}, TextFormat("%dx", i), s.speed == i)) s.speed = i;
    if (button({1209, 9, 53, 38}, "?")) s.help = true;
    DrawRectangleLinesEx({11, 67, 1026, 642}, 1, rgb(0x8c7351));
    frame({1048, 68, 220, 218}, panel, edge);
    text(TextFormat("ĐỢT  %02d / %02d", g.wave, g.maxWaves), 1063, 79, 24, gold);
    text(g.wave < g.maxWaves ? TextFormat("%ds", int(std::ceil(g.countdown))) : "Cuối", 1252, 79, 24,
         ink, 2);
    DrawRectangle(1063, 113, 190, 1, edge);
    text("Đội hình sắp tới", 1063, 124, 19, muted);
    icon(assets.get("monster.grunt"), 1062, 152, 40);
    text(TextFormat("x %d", g.nextGrunts()), 1110, 161, 23, ink);
    icon(assets.get("monster.shaman"), 1165, 152, 40);
    text(TextFormat("x %d", g.nextShamans()), 1210, 161, 23, ink);
    if (g.wave < g.maxWaves) {
        if (button({1062, 216, 192, 52}, "Gọi đợt sớm", false, true, true)) g.callWave();
    } else
        text("Giữ vững thành!", 1158, 228, 21, red, 1);
    frame({1048, 298, 220, 307}, panel, edge);
    const Unit *u = s.selected.empty() ? nullptr : g.find(s.selected.front());
    text("ĐIỀU QUÂN", 1063, 309, 21, gold);
    text(TextFormat("%d chọn", int(s.selected.size())), 1252, 311, 18, muted, 2);
    if (u) {
        icon(assets.get("unit." + u->kind), 1061, 345, 47);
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
        text(std::array{"Z", "X", "C"}[i], 1077, y + 12, 18, active ? gold : muted);
    }
    if (button({1048, 617, 220, 41}, "Tab    Chọn tất cả"))
        s.select({0, 0}, {g.world.width * tile, g.world.height * tile}, false);
    Cell c{int(s.cursor.x / tile), int(s.cursor.y / tile)};
    if (CheckCollisionPointRec(s.mouse, field) && g.world.inside(c)) {
        const char *name = std::array{"Đồng bằng", "Rừng", "Hồ", "Núi"}[int(g.world.terrain(c))];
        if (g.world.forbidden(c))
            name = "Vùng cấm";
        else if (c == g.world.keep)
            name = "Thành Người";
        else if (std::ranges::find(g.world.mines, c) != g.world.mines.end())
            name = "Mỏ thử nghiệm";
        else if (g.world.coverAt(c) > 0 && g.world.terrain(c) == Terrain::Plains)
            name = TextFormat("Nấp +%.0f%%", 100 * g.world.coverAt(c));
        text(TextFormat("(%d, %d)   %s", c.x, c.y, name), 1158, 674, 18, muted, 1);
    } else
        text("Chuột phải để ra lệnh", 1158, 674, 18, muted, 1);
    if (s.messageTime > 0 || s.paused) {
        frame({353, 79, 342, 38}, base, gold);
        text(s.messageTime > 0 ? s.message.c_str() : "TẠM DỪNG   /   Space để tiếp tục", 524, 87, 19,
             gold, 1);
    }
    if (s.help || s.finished()) {
        DrawRectangle(0, 0, 1280, 720, Fade(base, .76f));
        frame({346, 131, 588, 458}, panel, gold);
        text(s.help      ? "Cẩm nang chỉ huy"
             : g.victory ? "Bảo vệ thành công"
                         : "Thành đã thất thủ",
             640, 159, 34, gold, 1);
        if (s.help) {
            const char *lines[] = {"Kéo chuột trái để chọn nhóm. Shift để thêm lính.",
                                   "Chuột phải lên đất, mỏ hoặc quái để ra lệnh.",
                                   "Z giữ vị trí, X đánh, C khai thác mỏ thử nghiệm.",
                                   "Khi bị đánh, lính chờ hoặc đào mỏ sẽ phản công.",
                                   "WASD hoặc kéo chuột giữa để di chuyển khi zoom.",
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
