#include "Views.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>
// Screens for the eclipse, secret rooms and the end-of-battle summary.
namespace arena {
namespace {
const Color gold = rgb(0xffcc67), paper = rgb(0xfff3d8), ink = rgb(0x181827), soft = rgb(0xc4c2d8),
            rim = rgb(0x676079), mint = rgb(0x74ebce), shadow = rgb(0x100f1f), violet = rgb(0xb48cff);
std::string num(int n) { return std::to_string(n); }
std::string clock(float seconds) {
    const int s = int(seconds);
    return TextFormat("%02d:%02d", s / 60, s % 60);
}
std::string grouped(double value) {
    auto s = std::to_string(static_cast<long long>(std::llround(value)));
    for (int i = int(s.size()) - 3; i > 0; i -= 3)
        s.insert(std::size_t(i), ".");
    return s;
}
struct Option {
    const char *title, *detail;
};
struct Room {
    const char *title, *story;
    std::array<Option, 3> options;
};
const std::array<Room, secretCount> rooms{{
    {"Thương nhân bóng đêm",
     "Một kẻ trùm kín mặt mở chiếc áo choàng đầy hàng lạ.",
     {{{"Bình máu", "Hồi đầy máu"}, {"Bùa phép", ""}, {"Rời đi", "Trở lại trận đấu"}}}},
    {"Bàn thờ máu",
     "Ngọn lửa đỏ thì thầm, đòi một lễ vật xứng đáng.",
     {{{"Hiến máu", ""}, {"Dâng vàng", "Hồi 50% máu"}, {"Rời đi", "Trở lại trận đấu"}}}},
    {"Hầm kho báu",
     "Sau cánh cửa là vàng, và tiếng thở của thứ gì đó đang ngủ.",
     {{{"Phá cửa", "Đấu 2 quái tinh anh, mỗi con rơi 1 rương"},
       {"Lẻn vào trộm", "50% được 25 vàng, 50% gọi bầy quái"},
       {"Rời đi", "Trở lại trận đấu"}}}},
    {"Suối ánh trăng",
     "Mặt nước sáng dịu giữa bóng tối. Bạn chỉ được chọn một điều.",
     {{{"Uống nước", "Hồi đầy máu"}, {"Ngâm mình", "-6% sát thương nhận vào"}, {"Vớt đáy suối", "+15 vàng"}}}},
}};
} // namespace

void Views::pointer(Vec at, Color c, bool strong, float roof) {
    const Vec cam = r.cameraCenter();
    const float x = at.x - cam.x + 640, y = at.y - cam.y + 395;
    if (x > 10 && x < 1270 && y > roof && y < 710) return;
    const float dx = x - 640, dy = y - 395;
    const float k = std::min(590 / std::max(1.f, std::abs(dx)), (dy < 0 ? 325 - roof : 245.f) / std::max(1.f, std::abs(dy)));
    const Vector2 p{640 + dx * k, 395 + dy * k};
    const float a = std::atan2(dy, dx), size = strong ? 17.f : 13.f;
    c = Fade(c, strong ? 1.f : .55f + .3f * std::sin(time * 4));
    auto corner = [&](float turn, float len) {
        return Vector2{p.x + len * std::cos(a + turn), p.y + len * std::sin(a + turn)};
    };
    DrawTriangle(corner(0, size + 5), corner(-2.4f, size + 5), corner(2.4f, size + 5), Fade(shadow, .9f));
    DrawTriangle(corner(0, size), corner(-2.4f, size), corner(2.4f, size), c);
}

void Views::omenHud() {
    for (auto &e : r.enemies)
        if (e.affix != Affix::None) pointer({e.x, e.y}, rgb(0xff6b5e), true);
    for (auto &d : r.drops)
        if (d.chest) pointer({d.x, d.y}, gold, true);
    if (r.portal.open) pointer({r.portal.x, r.portal.y}, violet, false);

    // The moon slides over the sun as the room darkens.
    if (!r.bossRoom()) {
        const float d = r.darkness();
        const Vector2 sun{1236, 116};
        DrawRectangleRec({1118, 88, 152, 56}, Fade(ink, .78f));
        DrawCircleGradient(int(sun.x), int(sun.y), 38, Fade(d > .9f ? violet : gold, .5f), Fade(gold, 0));
        DrawCircleV(sun, 23, shadow);
        DrawCircleV(sun, 20, ColorLerp(gold, rgb(0xff8a4a), d));
        BeginBlendMode(BLEND_ALPHA);
        const float slide = 40 * (1 - d) + 1.5f;
        // Keep the moon inside the sun's rim by drawing vertical slices.
        for (int i = -20; i <= 20; ++i) {
            const float in = 400.f - i * i, m = 400.f - (i - slide) * (i - slide);
            if (m <= 0) continue;
            const float h = std::sqrt(std::min(in, m));
            DrawRectangleRec({sun.x + i, sun.y - h, 1, 2 * h}, rgb(0x241a3d));
        }
        EndBlendMode();
        text("Nhật thực", 1204, 107, 15, soft, 2);
        text(num(int(std::round(d * 100))) + "%", 1204, 126, 18, d > .5f ? violet : paper, 2);
    }
    DrawRectangleRec({1178, 146, 92, 34}, Fade(ink, .78f));
    art.shard({1248, 163}, 3);
    text(num(r.journal.shards), 1232, 163, 21, paper, 2);

    float x = 28, wide = 0;
    for (int n : r.journal.boons)
        wide += n > 1 ? 50.f : n ? 34.f : 0.f;
    if (wide > 0) DrawRectangleRec({10, 100, wide + 6, 38}, Fade(ink, .78f));
    for (int b = 0; b < boonCount; ++b)
        if (const int n = r.journal.boons[b]) {
            art.boon(b, {x, 118}, 3);
            if (n > 1) text("×" + num(n), x + 14, 129, 15, paper, 0);
            x += n > 1 ? 50 : 34;
        }

    if (r.newsTime > 0 && !r.news.empty()) {
        const float a = std::min(1.f, r.newsTime * 2), w = MeasureTextEx(art.font, r.news.c_str(), 21, .35f).x + 60;
        DrawRectangleRec({640 - w / 2, 152, w, 40}, Fade(ink, .9f * a));
        DrawRectangleRec({640 - w / 2, 152, w, 2}, Fade(violet, a));
        DrawRectangleRec({640 - w / 2, 190, w, 2}, Fade(violet, a));
        text(r.news, 640, 172, 21, Fade(paper, a));
    }
}

void Views::secretRoom() {
    const auto &room = rooms[int(r.secret)];
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .84f));
    panel({130, 88, 1020, 544}, violet, ink);
    art.secret(r.secret, {150, 108, 420, 504}, time);
    text("PHÒNG BÍ MẬT", 604, 134, 17, violet, 0);
    text(room.title, 604, 172, 35, paper, 0);
    text(room.story, 604, 220, 18, soft, 0);
    text("Máu " + num(int(std::ceil(r.player.hp))) + " / " + num(int(std::ceil(r.player.maxHp))), 604, 285, 19, soft, 0);
    art.shard({1096, 284}, 3);
    text(num(r.journal.shards) + " vàng", 1078, 285, 19, paper, 2);
    const std::string boon =
        std::string(boonInfo[r.boonOffer].name) + "  " + boonInfo[r.boonOffer].effect;
    for (int i = 0; i < 3; ++i) {
        const Rectangle b{604, 312.f + 98 * i, 518, 86};
        const int cost = r.price(i);
        const bool can = r.journal.shards >= cost;
        const bool pressed = button(b, "", false, can);
        std::string detail = room.options[i].detail;
        if (r.secret == Secret::Merchant && i == 1) detail = boon;
        if (r.secret == Secret::Altar && i == 0) detail = "Mất 40% máu hiện tại, nhận 2 lần " + boon;
        keycap(num(i + 1), b.x + 30, b.y + 44, can);
        text(room.options[i].title, b.x + 58, b.y + 29, 23, can ? paper : soft, 0);
        text(detail, b.x + 58, b.y + 58, 17, can ? soft : rim, 0);
        if (cost) {
            art.shard({b.x + b.width - 26, b.y + 29}, 2);
            text(num(cost), b.x + b.width - 40, b.y + 29, 20, can ? gold : rgb(0xff7768), 2);
        }
        if ((pressed || (can && IsKeyPressed(KEY_ONE + i))) && r.decide(i)) return;
    }
}

void Views::recap() {
    const auto &log = r.journal;
    const bool chest = r.phase == Phase::Chest, lost = r.phase == Phase::Lost,
               boss = r.phase == Phase::Artifacts;
    const Color accent = lost ? rgb(0xff7768) : gold;
    const Vector2 pointer = mouse;
    const bool asked = lost && quitting; // Before the buttons, so that one press cannot also answer the question.
    if (asked) mouse = {-1, -1};
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .84f));
    panel({110, 40, 1060, 640}, accent, ink);
    text(chest  ? "VƯỢT PHÒNG " + num(r.room)
         : lost ? "THẤT BẠI"
         : boss ? "HẠ GỤC BOSS"
                : "KHẢI HOÀN",
         640, 82, 38, accent);
    text(chest  ? "Tổng kết từ đầu lượt chơi"
         : lost ? "Trụ được " + clock(r.elapsed) + " ở " + (r.bossRoom() ? "phòng boss" : "phòng " + num(r.room))
         : boss ? r.bosses[r.progress.stage - 1].name + "  ·  " + clock(log.bossTime[r.progress.stage - 1])
                : "Bạn đã hạ cả ba boss và giữ được cổ vật.",
         640, 119, 19, soft);

    if (chest) art.chest({864, 82}, 3, ChestLook::Room);

    // Left: totals against personal bests.
    const double total = std::accumulate(log.damage.begin(), log.damage.end(), 0.);
    struct Row {
        const char *label;
        std::string value, best;
        int flag;
    };
    std::vector<Row> rows{{"Hạ gục", grouped(log.kills), grouped(records.kills), Records::Kills},
                          {"Sát thương", grouped(total), grouped(records.damage), Records::Damage},
                          {"Quái tinh anh", num(log.elites), num(records.elites), Records::Elites},
                          {"Phòng bí mật", num(log.secrets), "", 0}};
    if (const float best = records.bossTime[r.progress.stage - 1]; boss && best > 0)
        rows.push_back({"Hạ boss", clock(log.bossTime[r.progress.stage - 1]), clock(best), Records::Boss});
    float y = 164;
    for (auto &row : rows) {
        const bool fresh = (records.beaten & row.flag) != 0;
        DrawRectangleRec({146, y, 400, 56}, rgb(0x232238));
        DrawRectangleRec({146, y, 4, 56}, fresh ? mint : rim);
        text(row.label, 166, y + 28, 19, soft, 0);
        text(row.value, 530, y + (row.best.empty() ? 28 : 20), 25, paper, 2);
        if (!row.best.empty())
            text(fresh ? "Kỷ lục mới" : "Kỷ lục  " + row.best, 530, y + 44, 14, fresh ? mint : soft, 2);
        y += 62;
    }
    y += 22;
    art.shard({166, y}, 3);
    text(num(log.shards) + " vàng", 186, y, 19, paper, 0);
    text("Cấp " + num(log.level), 530, y, 22, mint, 2);
    y += 38;
    float x = 162;
    for (int b = 0; b < boonCount; ++b)
        if (const int n = log.boons[b]) {
            art.boon(b, {x, y}, 3);
            text("×" + num(n), x + 16, y + 1, 17, paper, 0);
            x += 62;
        }

    // Right: who did the work.
    text("Sát thương theo thẻ", 586, 176, 22, paper, 0);
    std::vector<int> order;
    for (int i = 0; i < int(log.damage.size()) && i <= int(r.catalog.size()); ++i)
        if (log.damage[i] >= 1) order.push_back(i);
    std::sort(order.begin(), order.end(), [&](int a, int b) { return log.damage[a] > log.damage[b]; });
    if (order.empty()) text("Chưa gây sát thương nào.", 586, 220, 19, soft, 0);
    const double most = order.empty() ? 1 : log.damage[order[0]];
    if (order.size() > 7) order.resize(7);
    y = 200;
    for (int id : order) {
        const double value = log.damage[id];
        const Color c = id == 0 ? gold
                                : std::array{mint, rgb(0x97c8ff), rgb(0xf29eff),
                                             gold}[int(r.catalog[id - 1].category)];
        DrawRectangleRec({586, y, 44, 44}, rgb(0x2f2c45));
        if (id == 0)
            art.champion({608, y + 24}, 2, 0, 0, false);
        else
            portrait(id - 1, {608, y + 22}, 38, false, r.evolved(id - 1) ? 3 : 0);
        text(id == 0 ? "Đòn đánh của bạn" : (r.evolved(id - 1) ? r.catalog[id - 1].evolvedName : r.catalog[id - 1].name), 644, y + 12, 18, paper, 0);
        text(grouped(value) + "   " + num(int(std::round(100 * value / total))) + "%", 1134, y + 12, 18, soft, 2);
        DrawRectangleRec({644, y + 28, 490, 12}, rgb(0x2f2c45));
        DrawRectangleRec({644, y + 28, std::max(3.f, float(490 * value / most)), 12}, c);
        y += 50;
    }

    if (chest) {
        const bool can = log.shards >= r.tradeCost();
        if (button({146, 568, 400, 40}, "Đổi " + num(r.tradeCost()) + " vàng lấy phước lành   ·   T", false, can) ||
            (can && IsKeyPressed(KEY_T))) {
            if (r.trade()) saveNow();
        }
        if (r.newsTime > 0 && !r.news.empty()) {
            r.newsTime = std::max(0.f, r.newsTime - delta);
            text(r.news, 860, 588, 19, mint);
        }
    }
    if (r.pending() && (chest || boss || r.phase == Phase::Victory))
        text("Có quà nhiệm vụ   ·   Nhấn Q tại đại sảnh", 860, 563, 16, gold);
    if (chest && r.bossRoom() && !r.trial() && r.bossTree && r.subSteps)
        text("Hạ boss phụ: +" + num(r.subSteps) + " lượt nâng cây kỹ năng", 346, 546, 18, mint);
    if (boss) {
        const bool stone = r.progress.stage == r.stages() && r.shapeOf(r.shapeCard(r.hero)) >= 0;
        panel({146, 556, 416, 48}, gold, rgb(0x2c2440));
        art.coin({168, 580}, 3);
        text("+" + num(r.bossPay()) + " xu", 184, 580, 18, gold, 0);
        text(r.bossTree && r.bossSteps ? "+" + num(r.bossSteps) + " lượt nâng" : "", 254, 580, 18, mint, 0);
        if (stone) {
            portrait(r.shapeCard(r.hero), {396, 580}, 32, false);
            text("+1 đá tiến hóa", 418, 580, 18, gold, 0);
        } else {
            art.chest({396, 579}, 2, ChestLook::Gold);
            text("Rương cổ vật", 418, 580, 18, gold, 0);
        }
    }
    const std::string label = r.pactReward().card >= 0 ? "Xem giao ước   ·   Enter"
                              : chest  ? "Nhận thưởng   ·   Enter"
                              : lost ? "Thử lại   ·   Enter"
                              : boss ? "Mở rương cổ vật   ·   Enter"
                                     : "Màn hình chính   ·   Enter";
    const bool tree = r.phase != Phase::Victory;
    const Rectangle next = lost ? Rectangle{650, 616, 484, 48} : tree ? Rectangle{586, 616, 548, 48} : Rectangle{440, 616, 400, 48};
    if (button(next, label, true) || (!asked && IsKeyPressed(KEY_ENTER))) {
        if (chest) {
            if (r.pactReward().card >= 0) {
                pactOpen = true;
                return;
            }
            r.openChest();
            toss();
        } else if (lost) {
            r.start();
            intro = 2;
        } else if (boss)
            recapped = true, dealt = 0; // The cards turn over as the chest opens.
        else {
            r.menu();
            showTitle(true);
        }
        saveNow();
        return;
    }
    const Rectangle upgrades = lost ? Rectangle{358, 616, 280, 48} : Rectangle{146, 616, 400, 48};
    if (tree && (button(upgrades, "Nâng cấp   ·   " + treeLabel()) || (!asked && IsKeyPressed(KEY_K))))
        skills = true;
    if (lost && (button({146, 616, 200, 48}, "Bỏ cuộc   ·   X") || (!asked && IsKeyPressed(KEY_X)))) quitting = true;
    mouse = pointer;
    if (!asked) return;

    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .72f));
    panel({330, 226, 620, 268}, accent, ink);
    text("BỎ CUỘC?", 640, 276, 30, accent);
    text("Lượt này kết thúc, bộ thẻ và cấp sẽ mất.", 640, 314, 19, paper);
    text(forfeits(), 640, 342, 18, accent);
    text("Xu, anh hùng đã mở và kỷ lục vẫn được giữ.", 640, 370, 18, soft);
    // Enter retries on the screen behind, so here it is the safe answer.
    if (button({390, 406, 240, 56}, "Bỏ cuộc   ·   X") || IsKeyPressed(KEY_X))
        giveUp();
    else if (button({650, 406, 240, 56}, "Quay lại   ·   Enter", true) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_ESCAPE))
        quitting = false;
}
} // namespace arena
