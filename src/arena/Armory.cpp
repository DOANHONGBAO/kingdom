#include "Views.hpp"
#include "Skin.hpp"
#include <cmath>

namespace arena {
void Views::armory() {
    const auto gold = rgb(0xffcc67), paper = rgb(0xfff3d8), ink = rgb(0x181827),
               soft = rgb(0xc4c2d8), rim = rgb(0x676079);
    struct Item {
        const char *name, *timing, *attack, *dash;
        unsigned color;
    };
    static constexpr std::array<Item, 4> items{{
        {"Nguyệt Luân", "1,5 giây", "Quét một vòng quanh người, trúng mọi quái ở gần.",
         "Hất lùi quái quanh bạn. Boss giữ nguyên vị trí.", 0xffce64},
        {"Thương Sấm", "2 giây", "Nhắm quái gần nhất và đâm xuyên cả hàng phía sau.",
         "Phóng thương xa hơn theo hướng lướt.", 0x89dcff},
        {"Đèn Hồn", "2,5 giây", "Đốt cháy cụm quái quanh mục tiêu trong 2 giây.",
         "Bùng lửa quanh người và đốt quái trong vùng.", 0xff9164},
        {"Ấn Băng", "2 giây", "Làm chậm nhóm quái bên cạnh mục tiêu gần nhất.",
         "Đóng băng quái xung quanh trong chốc lát.", 0x86f2db},
    }};
    DrawRectangle(0, 0, 1280, 720, Fade(rgb(0x100f1f), .94f));
    text("VŨ KHÍ PHỤ", 640, 61, 43, gold);
    text("Chọn một vũ khí cho " + r.catalog[Run::heroCard(r.hero)].name + ". Đòn đánh chính của anh hùng vẫn giữ nguyên.",
         640, 108, 20, soft);
    if (IsKeyPressed(KEY_LEFT)) weaponChoice = weaponChoice <= 1 ? 4 : weaponChoice - 1;
    if (IsKeyPressed(KEY_RIGHT)) weaponChoice = weaponChoice % 4 + 1;
    for (int i = 0; i < 4; ++i) {
        const float x = 199 + i * 294;
        const Rectangle b{x - 138, 152, 276, 396};
        const auto &item = items[i];
        const auto hue = rgb(item.color);
        const bool hover = CheckCollisionPointRec(mouse, b);
        if ((click && hover) || IsKeyPressed(KEY_ONE + i)) weaponChoice = i + 1;
        const bool on = weaponChoice == i + 1;
        skin::frame(b, on ? gold : hover ? paper : rim, ColorLerp(ink, hue, on ? .25f : .12f),
                    ColorLerp(ink, hue, on ? .12f : .04f), false);
        text(std::to_string(i + 1), x - 115, 176, 18, on ? gold : soft);
        if (on) text("Đã chọn", x + 114, 176, 16, gold, 2);
        skin::glow(x, 230, 79, Fade(hue, on ? .5f : .25f));
        skin::disc(x, 279, 49, 7, Fade(ink, .85f), 2);
        Art::weaponIcon(Weapon(i + 1), {x, 229 + (on ? 4 * std::sin(time * 3) : 0)}, 85);
        text(item.name, x, 310, 28, hue);
        DrawRectangle(int(x) - 102, 334, 204, 2, Fade(hue, .45f));
        text(std::string("Tự động   ·   ") + item.timing, x, 360, 17, hue);
        describe(item.attack, x, 386, 241, 18);
        text("Khi lướt", x, 456, 17, hue);
        describe(item.dash, x, 482, 241, 18);
    }
    if (button({300, 586, 220, 55}, "Quay lại   ·   Esc") || IsKeyPressed(KEY_ESCAPE)) {
        armoryOpen = false;
        choosing = fromHeroes;
    } else if (button({532, 586, 448, 55}, launching ? "Vào trận   ·   Enter" : "Trang bị   ·   Enter", true) ||
               IsKeyPressed(KEY_ENTER)) {
        r.weapon = Weapon(weaponChoice);
        armoryOpen = false;
        if (launching) enterRun();
        else saveNow();
    }
    text("Phím 1–4 hoặc ← → để chọn    ·    Có thể đổi bằng V tại đại sảnh", 640, 680, 17, soft);
}
} // namespace arena
