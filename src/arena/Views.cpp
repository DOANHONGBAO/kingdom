#include "Views.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>
namespace arena {
namespace {
const Color gold = rgb(0xffcc67), paper = rgb(0xfff3d8), ink = rgb(0x181827), soft = rgb(0xc4c2d8),
            rim = rgb(0x676079), mint = rgb(0x74ebce), panelBg = rgb(0x242438), shadow = rgb(0x100f1f);
const std::array<const char *, 3> areas{"Đồng Cỏ Gió", "Nghĩa Địa Sương", "Khe Nứt Hư Không"};
const std::array<Color, 3> colors{mint, rgb(0x97c8ff), rgb(0xf29eff)};
std::string num(int n) { return std::to_string(n); }
void bar(Rectangle v, float f, Color c) {
    DrawRectangleRec(v, shadow);
    DrawRectangle(int(v.x + 2), int(v.y + 2), int((v.width - 4) * std::clamp(f, 0.f, 1.f)),
                  int(v.height - 4), c);
}
} // namespace
void Views::text(const std::string &s, float x, float y, float size, Color tint, int align,
                 bool heading) {
    auto face = heading ? art.title : art.font;
    float spacing = heading ? 1.3f : .35f;
    float w = MeasureTextEx(face, s.c_str(), size, spacing).x;
    DrawTextEx(face, s.c_str(), {std::round(x - w * align * .5f), std::round(y - size * .53f)}, size,
               spacing, tint);
}
void Views::panel(Rectangle b, Color line, Color fill) {
    int x = int(b.x), y = int(b.y), w = int(b.width), h = int(b.height);
    DrawRectangle(x + 4, y + 6, w - 8, h, Fade(shadow, .9f));
    DrawRectangle(x + 4, y, w - 8, h, shadow);
    DrawRectangle(x, y + 4, w, h - 8, shadow);
    DrawRectangle(x + 3, y + 3, w - 6, h - 6, line);
    DrawRectangle(x + 5, y + 5, w - 10, h - 10, fill);
    for (int i : {x + 6, x + w - 6})
        for (int j : {y + 6, y + h - 6})
            DrawPoly({float(i), float(j)}, 4, 4, 0, line);
}
bool Views::button(Rectangle b, const std::string &label, bool primary, bool enabled) {
    bool hover = enabled && CheckCollisionPointRec(mouse, b);
    auto c = enabled ? (primary ? (hover ? paper : gold) : hover ? gold : rim) : rim;
    panel(b, c,
          primary && enabled ? (hover ? rgb(0xffdc8a) : rgb(0xefad4e))
          : hover            ? rgb(0x41425b)
                             : panelBg);
    text(label, b.x + b.width * .5f, b.y + b.height * .5f, 22, enabled ? (primary ? ink : paper) : soft);
    return hover && click;
}
void Views::saveNow() { saveError = !save.write(r); }
void Views::menu() {
    const auto &p = r.progress;
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .86f));
    art.draw("relic33", {640, 45}, 57);
    text("KINGDOM", 640, 106, 65, gold, 1, true);
    text("CỔNG NHẬT THỰC", 640, 158, 22, paper);
    for (int i = 0; i < 3; ++i) {
        float x = 282 + 358 * i;
        bool current = p.stage == i + 1, done = int(p.artifacts.size()) > i;
        auto accent = current ? gold : done ? mint : rim;
        float y = current ? 194 : 206;
        panel({x - 164, y, 328, 308}, accent, current ? rgb(0x2c2a40) : ink);
        text("ẢI  0" + num(i + 1), x, y + 28, 20, accent);
        DrawRectangleGradientV(int(x - 156), int(y + 50), 312, 146, shadow, Fade(colors[i], .26f));
        DrawCircleGradient(int(x), int(y + 125), 82, Fade(colors[i], .44f), BLANK);
        for (int k = 0; k < 19; ++k) {
            int a = int(x) + ((k * 29) % 289) - 144;
            int b = int(y + 181) - int(std::fmod(k * 19 + time * 12, 122.f));
            DrawRectangle(a, b, 2, 2, Fade(colors[i], .7f));
        }
        DrawEllipse(int(x), int(y + 182), 73, 9, Fade(shadow, .65f));
        art.draw("boss" + num(i), {x, y + 123}, 128, int(time * 7), false,
                 current || done ? WHITE : rgb(0xaba5b8));
        text(areas[i], x, y + 223, 28, paper);
        text(r.bossNames[i], x, y + 252, 19, soft);
        text(current ? (done ? "CHƠI LẠI" : "ĐANG MỞ")
             : done  ? "ĐÃ QUA"
                     : "CHƯA MỞ",
             x, y + 281, 16, accent);
    }
    std::string label = save.waiting != Phase::Menu ? "Nhận thưởng"
                        : save.picks.empty() ? "Vào ải  " + num(p.stage)
                                             : "Tiếp tục   /   Phòng " + num(int(save.picks.size() + 1));
    if (button({344, 551, 304, 59}, label, true) || IsKeyPressed(KEY_ENTER)) {
        save.enter(r);
        intro = 3;
        saveNow();
    } else if (button({660, 551, 276, 59}, "Kỹ năng   ·   " + num(p.points) + " điểm") ||
               IsKeyPressed(KEY_K))
        skills = true;
    text("3 phòng sinh tồn   ·   5 phút mỗi phòng   ·   1 trận boss", 640, 649, 21, paper);
    text("WASD hoặc phím mũi tên để di chuyển     /     Space để lướt     /     Tự động tấn công", 640,
         683, 18, soft);
}
void Views::abilities() {
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .87f));
    panel({132, 52, 1016, 615}, gold, ink);
    text("CÂY KỸ NĂNG", 640, 109, 36, paper);
    text(num(r.progress.points) + " điểm còn lại   ·   Mỗi bậc tốn 1 điểm", 640, 153, 22, gold);
    DrawLineEx({640, 185}, {640, 204}, 3, rim);
    DrawLineEx({335, 204}, {945, 204}, 3, rim);
    for (int i = 0; i < 3; ++i) {
        float x = 335 + 305 * i;
        int n = r.progress.skills[i];
        DrawLineEx({x, 204}, {x, 243}, 3, colors[i]);
        DrawCircle(int(x), 257, 40, shadow);
        DrawRing({x, 257}, 37, 40, 0, 360, 40, colors[i]);
        art.draw(std::array{"relic40", "relic19", "relic35"}[i], {x, 256}, 52);
        text(std::array{"Sức mạnh", "Sinh lực", "Nhanh nhẹn"}[i], x, 332, 27, paper);
        text(std::array{"+15% sát thương", "+20 máu tối đa", "+8% tốc chạy"}[i], x, 365, 20, soft);
        for (int j = 0; j < r.maxSkill; ++j) {
            float step = 196.f / r.maxSkill;
            DrawRectangleRec({x - 98 + j * step, 402, step - 5, 12}, j < n ? colors[i] : rim);
        }
        const bool can = n < r.maxSkill && r.progress.points > 0;
        if (button({x - 108, 440, 216, 48},
                   n == r.maxSkill ? "Tối đa" : "Nâng bậc   " + num(n) + " / " + num(r.maxSkill), can,
                   can) &&
            r.upgrade(i))
            saveNow();
    }
    text("Cổ vật", 228, 539, 21, gold, 0);
    if (r.progress.artifacts.empty()) text("Hạ boss để nhận cổ vật vĩnh viễn.", 325, 539, 20, soft, 0);
    int shown = -1;
    for (size_t i = 0; i < r.progress.artifacts.size(); i++) {
        int c = r.progress.artifacts[i];
        float x = 336 + 60 * i;
        art.draw("card" + num(c), {x, 538}, 44);
        if (CheckCollisionPointCircle(mouse, {x, 538}, 25)) shown = c;
    }
    if (shown >= 0)
        text(r.catalog[shown].name + "   ·   " + r.catalog[shown].description, 640, 574, 18, paper);
    if (button({522, 596, 236, 48}, "Trở lại") || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_K))
        skills = false;
}
void Views::hud() {
    auto &p = r.player;
    DrawRectangle(0, 0, 1280, 70, ink);
    DrawRectangle(0, 68, 1280, 2, gold);
    art.champion({37, 37}, 2, 0, 0, false);
    text(num(int(std::ceil(p.hp))) + " / " + num(int(p.maxHp)) + " HP", 70, 21, 19, paper, 0);
    bar({69, 37, 192, 15}, p.hp / p.maxHp, mint);
    text(p.dashCooldown > 0 ? "Lướt  " + std::string(TextFormat("%.1f", p.dashCooldown))
                            : "Space   Lướt",
         289, 21, 18, gold, 0);
    bar({288, 39, 119, 10}, 1 - p.dashCooldown / r.dashPeriod, gold);
    text("ẢI " + num(r.progress.stage) +
             (r.bossRoom() ? "    /    BOSS" : "    /    PHÒNG " + num(r.room)),
         545, 34, 21, paper);
    int left = int(std::ceil(r.duration - r.elapsed));
    text(TextFormat("%02d:%02d", left / 60, left % 60), 726, 33, 34, left < 30 ? ORANGE : gold);
    text(num(r.kills) + " hạ gục", 858, 34, 19, soft);
    for (size_t i = 0; i < r.cards.size(); ++i) {
        int c = r.cards[i];
        float x = 966 + 49 * i;
        if (c == 1)
            art.champion({x, 36}, 2, 0, 0, false, true);
        else
            art.draw(c < 6 ? "ally" + num(c) : "card" + num(c), {x, 34}, 34);
    }
    if (button({1107, 10, 158, 47}, "Tạm dừng")) paused = true;
    if (auto boss = r.boss()) {
        DrawRectangle(407, 80, 466, 51, Fade(ink, .92f));
        text(r.bossNames[r.progress.stage - 1], 640, 96, 19, paper);
        bar({417, 110, 446, 14}, boss->hp / boss->maxHp, rgb(0xff7768));
    } else if (std::fmod(r.elapsed, float(r.surgePeriod)) > r.surgePeriod - 3 &&
               r.elapsed + 3 < r.duration) {
        DrawRectangle(480, 85, 320, 39, Fade(ink, .9f));
        text("Bầy quái đang áp sát!", 640, 104, 22, gold);
    } else if (intro > 0) {
        DrawRectangle(401, 85, 478, 39, Fade(ink, .83f));
        text("Sống sót 5 phút   ·   Né đòn bằng Space", 640, 104, 20, paper);
    }
}
void Views::choices() {
    bool relic = r.phase == Phase::Artifacts;
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .88f));
    text(relic ? "CỔ VẬT CỦA BOSS" : "RƯƠNG CHIẾN LỢI PHẨM", 640, 68, 38, gold);
    if (!relic) {
        art.draw("die" + num(rolling > 0 ? 1 + int(time * 22) % 6 : r.die), {395, 139}, 62);
        text(rolling > 0 ? "Đang tung xúc xắc…"
                         : "Mặt " + num(r.die) + "   ·   Bảo đảm có " +
                               std::string(r.die <= 2   ? "lính"
                                           : r.die <= 4 ? "phép thuật"
                                                        : "anh hùng"),
             449, 130, 23, paper, 0);
        text("1–2  Lính      3–4  Phép thuật      5–6  Anh hùng", 449, 158, 18, soft, 0);
    } else
        text("Chọn một cổ vật để giữ cho các ải sau.", 640, 131, 23, paper);
    if (rolling > 0) return;
    for (int i = 0; i < 3; ++i) {
        int c = r.choices[i];
        const Card &card = r.catalog[c];
        float x = 290 + 350 * i;
        Rectangle box{x - 152, 207, 304, 330};
        bool over = CheckCollisionPointRec(mouse, box);
        if (over) box.y -= 7;
        float y = box.y;
        Color accent = relic ? gold : colors[int(card.category)];
        panel(box, over ? paper : accent, over ? rgb(0x38364f) : panelBg);
        text(std::array{"ANH HÙNG", "LÍNH", "PHÉP THUẬT", "CỔ VẬT"}[int(card.category)], x, y + 31, 18,
             accent);
        DrawCircleGradient(int(x), int(y + 119), 79, Fade(accent, .37f), BLANK);
        if (c == 1)
            art.champion({x, y + 118}, 4, 0, int(time * 7) % 6, false, true);
        else if (c == 3 || c == 5) {
            for (int j : {-1, 1})
                art.draw("ally" + num(c), {x + j * 41, y + 116 + j * 6}, 62, int(time * 7) + j + 1,
                         j > 0);
        } else
            art.draw(c < 6 ? "ally" + num(c) : "card" + num(c), {x, y + 117}, c == 4 ? 72 : 91,
                     int(time * 7));
        text(card.name, x, y + 195, 26, paper);
        std::istringstream parts(card.description);
        std::string line, word;
        float row = y + 234;
        while (parts >> word) {
            auto test = line.empty() ? word : line + " " + word;
            if (MeasureTextEx(art.font, test.c_str(), 19, .35f).x > 262) {
                text(line, x, row, 19, soft);
                line = word;
                row += 24;
            } else
                line = test;
        }
        text(line, x, row, 19, soft);
        text("[" + num(i + 1) + "]    Chọn", x, y + 302, 20, accent);
        if ((over && click) || IsKeyPressed(KEY_ONE + i)) {
            if (r.choose(i)) {
                intro = 2;
                saveNow();
            }
            return;
        }
    }
    if (!relic) {
        if ((button({351, 585, 282, 55}, r.canReroll ? "Tung lại   ·   R" : "Đã tung lại", false,
                    r.canReroll) ||
             IsKeyPressed(KEY_R)) &&
            r.reroll()) {
            rolling = .47f;
            saveNow();
        }
        if (button({649, 585, 281, 55}, "Kỹ năng   ·   " + num(r.progress.points) + " điểm") ||
            IsKeyPressed(KEY_K))
            skills = true;
    }
    text(relic ? "Cổ vật có hiệu lực vĩnh viễn" : "Chọn một thẻ cho đội hình đến hết ải này.", 640, 675,
         20, paper);
}
void Views::reward() {
    if (r.phase == Phase::Cards || r.phase == Phase::Artifacts) {
        choices();
        return;
    }
    const bool chest = r.phase == Phase::Chest, lost = r.phase == Phase::Lost;
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .78f));
    panel({307, 113, 666, 484}, gold, ink);
    text(chest ? "VƯỢT PHÒNG " + num(r.room) : lost ? "THẤT BẠI" : "KHẢI HOÀN", 640, 174, 38, gold);
    art.draw(chest ? "relic31" : lost ? "relic15" : "relic33", {640, 289 + 4 * std::sin(time * 3)}, 146);
    text(chest  ? "Mở rương để tung xúc xắc và nhận thẻ."
         : lost ? "Thử lại phòng này với đội hình hiện tại."
                : "Bạn đã hạ cả ba boss và giữ được cổ vật.",
         640, 395, 22, paper);
    if (button({430, 435, 420, 62},
               chest  ? "Mở rương   ·   Enter"
               : lost ? "Thử lại   ·   Enter"
                      : "Về đại sảnh",
               true) ||
        IsKeyPressed(KEY_ENTER)) {
        if (chest) {
            r.openChest();
            rolling = .58f;
        } else if (lost) {
            r.start();
            intro = 2;
        } else
            r.menu();
        saveNow();
        return;
    }
    if (r.phase != Phase::Victory &&
        button({480, 518, 320, 47}, "Kỹ năng   ·   " + num(r.progress.points) + " điểm"))
        skills = true;
}
void Views::frame(float dt, float scale, Vector2 offset, bool interactive) {
    mouse = interactive ? Vector2{(GetMouseX() - offset.x) / scale, (GetMouseY() - offset.y) / scale}
                        : Vector2{-1, -1};
    click = interactive && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
    time += dt;
    rolling = std::max(0.f, rolling - dt);
    if (interactive && IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();
#ifdef KINGDOM_DEV
    if (IsKeyPressed(KEY_F1)) debug = !debug;
#endif
    if (r.phase == Phase::Playing && interactive) {
        if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) paused = !paused;
        if (!IsWindowFocused()) paused = true;
        if (!paused) {
            intro = std::max(0.f, intro - dt);
            float dx =
                (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) - (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A));
            float dy =
                (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) - (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W));
            dash |= IsKeyPressed(KEY_SPACE);
            accumulator += std::min(dt, .20f);
            while (accumulator >= 1.f / 60 && r.phase == Phase::Playing) {
                r.tick(dx, dy, dash);
                dash = false;
                accumulator -= 1.f / 60;
            }
            if (r.phase != Phase::Playing) {
                accumulator = 0;
                saveNow();
            }
        }
    }
    auto c = r.cameraCenter();
    BeginScissorMode(int(offset.x), int(offset.y), int(1280 * scale), int(720 * scale));
    BeginMode2D({{offset.x + 640 * scale, offset.y + 395 * scale},
                 {std::round(c.x), std::round(c.y)},
                 0,
                 scale});
    art.field(r, time);
    if (r.phase == Phase::Playing) art.actors(r, r.elapsed);
    EndMode2D();
    BeginMode2D({offset, {}, 0, scale});
    if (skills)
        abilities();
    else if (r.phase == Phase::Menu)
        menu();
    else if (r.phase != Phase::Playing)
        reward();
    else if (!paused)
        hud();
    else {
        DrawRectangle(0, 0, 1280, 720, Fade(shadow, .82f));
        panel({331, 127, 618, 460}, gold, ink);
        text("TẠM DỪNG", 640, 196, 34, gold);
        text("WASD / mũi tên   ·   Space lướt   ·   F11 toàn màn hình", 640, 257, 20, paper);
        text("Về sảnh sẽ lưu đội hình và bắt đầu lại phòng này.", 640, 300, 19, soft);
        if (button({466, 349, 348, 60}, "Tiếp tục   ·   P", true)) paused = false;
        if (button({466, 435, 348, 60}, "Về đại sảnh")) {
            saveNow();
            r.menu();
            paused = false;
            accumulator = 0;
        }
    }
    if (debug)
        text(TextFormat("%d FPS    %d enemies   %d shots   %.0f, %.0f", GetFPS(), int(r.enemies.size()),
                        int(r.shots.size()), r.player.x, r.player.y),
             15, 690, 20, WHITE, 0);
    if (saveError)
        text("Không thể đọc hoặc ghi tiến trình", 640, 22, 17, ORANGE);
    else if (!art.has("soldier") || !art.has("relic31"))
        text("Thiếu ảnh cục bộ", 1140, 692, 18, ORANGE);
    EndMode2D();
    EndScissorMode();
}
} // namespace arena
