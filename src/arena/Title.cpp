// Title screen and settings. The scene is drawn from code, so it needs no image files.
#include "Views.hpp"
#include "Skin.hpp"
#include <algorithm>
#include <cmath>
#include <tuple>
namespace arena {
namespace {
const Color gold = rgb(0xffcc67), paper = rgb(0xfff3d8), ink = rgb(0x181827), soft = rgb(0xc4c2d8),
            dim = rgb(0x4a465f), shadow = rgb(0x100f1f);
std::string num(int n) { return std::to_string(n); }
void block(float x, float y, float w, float h, Color c) { DrawRectangleRec({x, y, w, h}, c); }
void ridge(float base, float tall, float pitch, float phase, Color c) {
    for (int x = 0; x < 1280; x += 8) {
        const float wave = .6f * std::sin(x * pitch + phase) + .3f * std::sin(x * pitch * 2.7f + phase * 3) +
                           .1f * std::sin(x * pitch * 9 + phase);
        const float y = std::round((base - tall * wave) / 8) * 8;
        block(float(x), y, 8, 720 - y, c);
    }
}
void tower(float x, float foot, float w, float h, Color c, bool lit) {
    block(x, foot - h, w, h, c);
    for (float i = -8; i < w + 8; i += 16)
        block(x + i, foot - h - 16, 8, 16, c);
    block(x - 8, foot - h - 8, w + 16, 12, c);
    if (lit)
        for (float y = foot - h + 24; y < foot - 30; y += 44)
            block(x + w / 2 - 4, y, 8, 14, rgb(0xffb25a));
}
} // namespace

void Views::backdrop() {
    static const std::array<Color, 7> sky{rgb(0x120d26), rgb(0x1f1539), rgb(0x34204f), rgb(0x552c5f),
                                          rgb(0x833d62), rgb(0xb4555a), rgb(0xe08355)};
    // Flat bands joined by checkered rows, as in old palettes.
    for (int i = 0; i < 7; ++i) {
        block(0, 76.f * i, 1280, 76, sky[i]);
        if (i)
            for (int row = 0; row < 2; ++row)
                for (int x = row * 4; x < 1280; x += 16 - 8 * row)
                    block(float(x), 76.f * i - 8 + 4 * row, 4, 4, sky[i]);
    }
    for (int i = 0; i < 90; ++i) {
        const float y = float(i * i * 37 % 330);
        block(float(i * 211 % 1280), y, i % 7 ? 2.f : 4.f, i % 7 ? 2.f : 4.f,
              Fade(paper, (.35f + .3f * std::sin(time * 1.7f + i)) * (1 - y / 360)));
    }
    const Vector2 sun{905, 224};
    skin::glow(sun.x, sun.y, 236 + 8 * std::sin(time * .9f), Fade(rgb(0xff9a5a), .42f));
    for (int i = 0; i < 24; ++i) {
        const float a = i * PI / 12 + time * .04f, far = 140 + (i % 2 ? 14 : 30) + 6 * std::sin(time * 2 + i);
        skin::diamond(sun.x + far * std::cos(a), sun.y + far * std::sin(a), i % 2 ? 1 : 2, gold, 4);
    }
    skin::disc(sun.x, sun.y, 126, 126, rgb(0xc65a3a));
    skin::disc(sun.x, sun.y, 118, 118, gold);
    skin::disc(sun.x, sun.y, 110, 110, paper);
    skin::disc(sun.x + 5, sun.y - 3, 104, 104, rgb(0x150f25));

    ridge(452, 54, .0061f, 1.4f, rgb(0x5b2f56));
    const Color wall = rgb(0x331c40);
    block(1010, 420, 190, 130, wall);
    for (float x = 1010; x < 1200; x += 16)
        block(x, 408, 8, 12, wall);
    tower(1000, 550, 40, 200, wall, true);
    tower(1080, 550, 52, 254, wall, true);
    tower(1172, 550, 40, 180, wall, true);
    ridge(506, 26, .0083f, 4.1f, rgb(0x2c1938));
    ridge(590, 14, .0052f, 2.2f, rgb(0x1a1128));
    for (int i = 0; i < 46; ++i) {
        const float x = std::fmod(i * 173.3f + 26 * std::sin(time * .6f + i), 1280.f),
                    y = 720 - std::fmod(i * 97.1f + time * (16 + i % 9 * 3), 560.f);
        const float s = i % 5 ? 4 : 6;
        block(std::round(x / 2) * 2, std::round(y / 2) * 2, s, s, Fade(i % 3 ? rgb(0xff9a5a) : gold, .55f));
    }
    // The chosen hero stands in front.
    const int left = (r.hero + 1) % Run::heroCount, right = (r.hero + Run::heroCount - 1) % Run::heroCount, step = int(time * 6);
    for (auto [id, x, y, size] : {std::tuple{left, 750.f, 566.f, 4.f}, std::tuple{right, 1060.f, 566.f, 4.f},
                                  std::tuple{r.hero, 905.f, 584.f, 5.f}}) {
        skin::disc(x, y + 10 * size, 15 * size, 3 * size, Fade(shadow, .75f));
        art.figure(id, id == r.hero ? art.look(r) : 0, false, {x, y}, size, 0, (step + id) % 6, x > 1000);
    }
    DrawRectangleGradientH(0, 0, 700, 720, Fade(shadow, .82f), Fade(shadow, 0));
}

void Views::beginAnew(int eclipse) {
    newEclipse = eclipse;
    confirming = false;
    priorHero = r.hero;
    if (!r.heroOpen(r.hero)) save.setHero(r, Save{}.hero, true); // Shut for now, so a new run needs another.
    renewing = choosing = launching = true;
}

void Views::title() {
    backdrop();
    for (int i : {6, 0})
        text("KINGDOM", 330.f, 116.f + i, 65, i ? rgb(0x4a1f2e) : gold, 1, true);
    text("CỔNG NHẬT THỰC", 330, 178, 24, paper);
    skin::rail(180, 206, 300);
    skin::stud(330, 208, 5, gold);

    const auto &p = r.progress;
    // Leaving before the first room is cleared leaves the save as good as new, but the run was begun.
    const bool going = underway(), stuck = r.stageShut(), trialsOff = trialsShut();
    struct Item {
        std::string label, note;
        bool enabled;
    };
    const std::array<Item, 6> items{{
        {"Tiếp tục",
         stuck   ? "Ải " + num(p.stage) + " đang tạm khóa"
         : going ? "Ải " + num(p.stage) +
                     (save.waiting == Phase::Artifacts ? "  ·  Rương cổ vật"
                      : save.waiting != Phase::Menu    ? "  ·  Rương vòng " + num(save.room)
                      : save.room == Run::lastRoom                 ? "  ·  Boss chính"
                      : save.room > 1                ? "  ·  Boss phụ"
                                                       : (save.field.empty() ? "  ·  Phòng " : "  ·  Đánh dở phòng ") + num(save.room))
         : save.finished(p) ? "Đã khải hoàn"
                            : "Chưa có lượt chơi",
         going && !stuck},
        {"Bắt đầu mới", p.eclipseOpen && !r.modeShut(Mode::Campaign) ? "Chọn bậc Nhật thực" : "", true},
        {"Thử thách", trialsOff ? "Tạm khóa" : "Boss, vô tận, mỗi ngày", !trialsOff},
        {"Cây nâng cấp", treeLabel(), true},
        {"Cài đặt", "", true},
        {"Thoát", "", true},
    }};
    constexpr int count = web::on ? 5 : 6; // A page has no way out but its tab.
    int pressed = -1;
    if (!confirming) {
        const int step = IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S) ? 1
                         : IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W) ? count - 1
                                                                       : 0;
        cursor = (cursor + step) % count;
        while (!items[cursor].enabled) cursor = (cursor + (step ? step : 1)) % count;
        if (IsKeyPressed(KEY_ENTER)) pressed = cursor;
        if (IsKeyPressed(KEY_K)) pressed = 3;
    }
    const Vector2 pointer = mouse;
    if (confirming) mouse = {-1, -1};
    for (int i = 0; i < count; ++i) {
        const Rectangle b{130, 236.f + 70 * i, 400, 54};
        if (items[i].enabled && CheckCollisionPointRec(mouse, b)) cursor = i;
        const bool on = cursor == i;
        if (on) {
            DrawRectangleRec({b.x - 5, b.y - 5, b.width + 10, b.height + 14}, Fade(gold, .3f));
            skin::stud(b.x - 24, b.y + 27, 4, gold);
        }
        if (button(b, "", on, items[i].enabled)) pressed = i;
        const bool lone = items[i].note.empty();
        text(items[i].label, lone ? 330.f : 156.f, b.y + 27, 24, !items[i].enabled ? soft : on ? ink : paper,
             lone ? 1 : 0);
        text(items[i].note, 506, b.y + 27, 17, !items[i].enabled ? rgb(0x8d88a3) : on ? ink : gold, 2);
    }
    mouse = pointer;
    text("↑ ↓ chọn    ·    Enter xác nhận    ·    F11 toàn màn hình", 330, 676, 16, soft);

    if (!confirming && pressed < 0) {
        if (web::on) rankButtons();
        goalButton({800, 640, 312, 50});
        if (button({560, 640, 228, 50}, "Lịch sử   ·   L") || IsKeyPressed(KEY_L)) showHistory(true);
    }
    if (pressed == 0) {
        if (r.weapon == Weapon::None && save.waiting == Phase::Menu) showArmory(true, true);
        else enterRun();
    }
    if (pressed == 1) {
        if (p.eclipseOpen && !r.modeShut(Mode::Campaign))
            showTrials(true); // Pick a level, which also warns about the campaign under way.
        else if (going)
            confirming = true;
        else
            beginAnew();
    }
    if (pressed == 2) showTrials(true, r.progress.eclipseOpen ? 0 : 1);
    if (pressed == 3) skills = true;
    if (pressed == 4) options = true;
    if (pressed == 5) leaving = true;
    if (!confirming || pressed == 1) return; // The same key press must not answer the dialog.

    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .72f));
    panel({330, 226, 620, 268}, gold, ink);
    text("BẮT ĐẦU CHIẾN DỊCH MỚI?", 640, 276, 30, gold);
    if (stuck) {
        text("Lượt đang chờ ở ải " + num(p.stage) + " sẽ kết thúc, bộ lính và cấp sẽ mất.", 640, 314, 19, paper);
        text("Muốn chơi tiếp lượt đó thì chờ ải " + num(p.stage) + " mở lại.", 640, 342, 18, rgb(0xffcc67));
        text("Cây kỹ năng, cổ vật, đá tiến hóa, xu và anh hùng vẫn được giữ.", 640, 370, 18, soft);
    } else {
        text("Như vậy là bỏ cuộc lượt đang chơi ở ải " + num(p.stage) + ".", 640, 314, 19, paper);
        text(forfeits(), 640, 342, 18, rgb(0xff7768));
        text("Xu, anh hùng đã mở và kỷ lục vẫn được giữ.", 640, 370, 18, soft);
    }
    // Enter opened this question, so here it is the safe answer.
    if (button({390, 406, 240, 56}, "Bắt đầu mới   ·   X") || IsKeyPressed(KEY_X))
        beginAnew();
    else if (button({650, 406, 240, 56}, "Quay lại   ·   Enter", true) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_ESCAPE))
        confirming = false;
}

void Views::applySettings() {
    if (web::on) { // The page decides the size, and the screen the frame rate.
        saveError |= !settings.write();
        return;
    }
    if (IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE) != settings.fullscreen) ToggleBorderlessWindowed();
    const int screen = GetCurrentMonitor(), wide = GetMonitorWidth(screen), high = GetMonitorHeight(screen);
    while (settings.size > 0 && (settings.sizes[settings.size][0] > wide || settings.sizes[settings.size][1] > high))
        --settings.size;
    const auto [w, h] = settings.sizes[settings.size];
    if (!settings.fullscreen && (GetScreenWidth() != w || GetScreenHeight() != h)) {
        ClearWindowState(FLAG_WINDOW_MAXIMIZED);
        SetWindowSize(w, h);
        const Vector2 corner = GetMonitorPosition(screen);
        SetWindowPosition(int(corner.x) + (wide - w) / 2, int(corner.y) + std::max(32, (high - h) / 2));
    }
    SetTargetFPS(settings.rates[settings.rate]);
    saveError |= !settings.write();
}

float Views::loudness() const {
    if (settings.autoPause && !(IsWindowFocused() && web::focused())) return 0;
    const bool waiting = r.phase == Phase::Cards || r.phase == Phase::Chest ||
                         (r.phase == Phase::Playing && (paused || bagOpen || options));
    const float level = float(settings.music) / 10; // Squared, because ears hear ratios.
    return level * level * (waiting ? .4f : 1.f);
}

void Views::settingsScreen() {
    if (r.phase == Phase::Menu) backdrop();
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .8f));
    panel({310, 60, 660, 600}, gold, ink);
    text("CÀI ĐẶT", 640, 108, 38, gold);
    if (web::on) settings.fullscreen = web::fullscreen(); // Esc leaves it as well.
    const auto [w, h] = settings.sizes[settings.size];
    auto state = [](bool on) { return std::string(on ? "Bật" : "Tắt"); };
    struct Row {
        const char *label;
        std::string value;
        bool enabled;
    };
    const std::array<Row, 6> rows{{{"Toàn màn hình", state(settings.fullscreen), true},
                                   {"Kích thước cửa sổ", web::on ? "Theo trang web" : num(w) + " × " + num(h), !web::on && !settings.fullscreen},
                                   {"Giới hạn khung hình", web::on ? "Theo màn hình" : num(settings.rates[settings.rate]) + " FPS", !web::on},
                                   {"Rung màn hình", state(settings.shake), true},
                                   {"Tự dừng khi rời cửa sổ", state(settings.autoPause), true},
                                   {"Hiện số khung hình", state(settings.showFps), true}}};
    for (int i = 0; i < 6; ++i) {
        const float y = 137.f + 47 * i;
        text(rows[i].label, 360, y + 21, 20, rows[i].enabled ? paper : soft, 0);
        if (!button({700, y, 220, 42}, rows[i].value, false, rows[i].enabled)) continue;
        if (i == 0 && web::on) web::toggleFullscreen();
        else if (i == 0) settings.fullscreen = !settings.fullscreen;
        if (i == 1) {
            const int screen = GetCurrentMonitor(), next = (settings.size + 1) % 4;
            const bool fits = settings.sizes[next][0] <= GetMonitorWidth(screen) &&
                              settings.sizes[next][1] <= GetMonitorHeight(screen);
            settings.size = fits ? next : 0;
        }
        if (i == 2) settings.rate = (settings.rate + 1) % 4;
        if (i == 3) settings.shake = !settings.shake;
        if (i == 4) settings.autoPause = !settings.autoPause;
        if (i == 5) settings.showFps = !settings.showFps;
        applySettings();
    }
    auto volumeRow = [&](const char *label, float y, int &volume) {
        text(label, 360, y + 21, 20, paper, 0);
        text(volume ? num(volume * 10) + "%" : "Tắt", 810, y + 21, 20, paper);
        const int step = int(button({868, y, 52, 42}, "+", false, volume < 10)) -
                         int(button({700, y, 52, 42}, "-", false, volume > 0));
        if (step) {
            volume += step;
            saveError |= !settings.write();
        }
    };
    volumeRow("Âm lượng nhạc", 419, settings.music);
    volumeRow("Âm lượng hiệu ứng", 466, settings.effects);
    DrawRectangle(360, 519, 560, 2, dim);
    text("Di chuyển: WASD hoặc phím mũi tên    ·    Lướt: Space", 640, 539, 17, soft);
    text("Tạm dừng: P hoặc Esc    ·    Túi đồ: B    ·    Nâng cấp: K    ·    Đổi anh hùng: H", 640, 562, 17, soft);
    if (button({522, 584, 236, 50}, "Xong", true) || IsKeyPressed(KEY_ESCAPE)) options = false;
}
} // namespace arena
