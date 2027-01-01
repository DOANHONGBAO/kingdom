// The trials screen, their summary, and the few words they add to the fight.
#include "Views.hpp"
#include "Skin.hpp"
#include <cmath>
#include <ctime>
namespace arena {
namespace {
const Color gold = rgb(0xffcc67), paper = rgb(0xfff3d8), ink = rgb(0x181827), soft = rgb(0xc4c2d8), mint = rgb(0x74ebce),
            dim = rgb(0x4a465f), shadow = rgb(0x100f1f), blood = rgb(0xff7768), violet = rgb(0xb48cff);
std::string num(int n) { return std::to_string(n); }
std::string clock(float seconds) {
    const int s = int(seconds);
    return s >= 3600 ? TextFormat("%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60) : TextFormat("%02d:%02d", s / 60, s % 60);
}
std::string tenths(float seconds) { return clock(seconds) + TextFormat(",%d", int(seconds * 10) % 10); }
std::string dayName(int date) { return TextFormat("%02d/%02d/%d", date % 100, date / 100 % 100, date / 10000); }
struct Tab {
    const char *name, *note;
    Color tint;
};
const std::array<Tab, 4> tabs{{{"Cấp độ Nhật thực", "Chiến dịch khó dần", gold},
                               {"Đấu boss liên tiếp", "Chỉ có boss, tính giờ", blood},
                               {"Vô tận", "Trụ được bao lâu", violet},
                               {"Thử thách hôm nay", "Mỗi ngày một đề", mint}}};
} // namespace

int Views::today() {
    const std::time_t now = std::time(nullptr);
    const std::tm *t = std::localtime(&now);
    return t ? (t->tm_year + 1900) * 10000 + (t->tm_mon + 1) * 100 + t->tm_mday : 20260101;
}

void Views::showTrials(bool on, int tab) {
    trialsOpen = on;
    trialTab = tab;
    trialHero = r.heroOpen(r.hero) ? r.hero : Save{}.hero;
    trialWeapon = std::max(1, int(r.weapon));
    eclipseLevel = r.progress.eclipseOpen;
}

void Views::startTrial(Mode mode) {
    if (!r.enter(mode, trialHero, today())) return;
    if (mode != Mode::Daily) r.weapon = Weapon(trialWeapon); // The campaign gets its own back.
    trialsOpen = false;
    intro = 3;
    toast = 0;
}

void Views::laws(unsigned on, float x, float y, float width) {
    int row = 0;
    for (int i = 0; i < lawCount; ++i) {
        if (!(on >> i & 1)) continue;
        const float at = y + 25 * float(row++);
        skin::diamond(x + 6, at, 2, gold);
        text(lawInfo[i].name, x + 20, at, 17, paper, 0);
        text(lawInfo[i].text, x + width, at, 16, soft, 2);
    }
}

void Views::lawBanner() { // Right of the pause panel, where all eight fit.
    if (!r.laws) return;
    text("LUẬT ĐANG BẬT", 1112, 84, 19, gold);
    float y = 116;
    for (int i = 0; i < lawCount; ++i) {
        if (!(r.laws >> i & 1)) continue;
        text(lawInfo[i].name, 1112, y, 17, paper);
        describe(lawInfo[i].text, 1112, y + 20, 290, 15);
        y += 68;
    }
}

std::string Views::roomTitle() const {
    const int stage = r.progress.stage;
    if (r.mode == Mode::Rush) return "BOSS " + num(stage) + "/" + num(r.stages()) + "  ·  " + clock(r.survived());
    if (r.trial()) return (r.bossRoom() ? "BOSS  ·  " : "ĐÊM " + num(r.wave + 1) + "  ·  ") + clock(r.survived());
    return "ẢI " + num(stage) + (r.finalRoom() ? "  ·  BOSS CHÍNH" : r.bossRoom() ? "  ·  BOSS PHỤ" : "  ·  PHÒNG " + num(r.room)) +
           (r.progress.eclipse ? "  ·  BẬC " + num(r.progress.eclipse) : "");
}

void Views::trials() {
    backdrop();
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .84f));
    text("THỬ THÁCH", 640, 52, 38, gold);
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) trialTab = (trialTab + 1) % 4;
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) trialTab = (trialTab + 3) % 4;
    for (int i = 0; i < 4; ++i) {
        const Rectangle b{44, 100.f + 130 * i, 290, 114};
        if (click && CheckCollisionPointRec(mouse, b)) trialTab = i;
        const bool on = trialTab == i;
        const Color tint = tabs[i].tint;
        skin::frame(b, on ? tint : dim, on ? ColorLerp(ink, tint, .3f) : rgb(0x26243a), on ? ColorLerp(ink, tint, .14f) : ink, false);
        text(tabs[i].name, b.x + 22, b.y + 34, 21, on ? paper : soft, 0);
        text(r.modeShut(Mode(i)) ? "Tạm khóa" : tabs[i].note, b.x + 22, b.y + 62, 16, soft, 0);
        const Result *day = board.day(today());
        const std::string best = i == 0   ? "Đã mở bậc " + num(r.progress.eclipseOpen) + "/" + num(lawCount)
                                 : i == 1 ? (board.rush.empty() ? "" : "Kỷ lục  " + tenths(board.rush[0].time))
                                 : i == 2 ? (board.endless.empty() ? "" : "Kỷ lục  " + clock(board.endless[0].time))
                                          : (day ? "Hôm nay  " + num(day->score) + " điểm" : "Chưa thử hôm nay");
        text(best.empty() ? "Chưa có kỷ lục" : best, b.x + 22, b.y + 88, 16, tint, 0);
    }
    const Color tint = tabs[trialTab].tint;
    const Rectangle box{356, 100, 880, 504};
    panel(box, tint, ink);
    const float mid = box.x + box.width / 2;
    text(tabs[trialTab].name, mid, 136, 30, tint);

    const int turn = int(IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) - int(IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A));
    bool go = IsKeyPressed(KEY_ENTER);
    std::string label = "Vào trận   ·   Enter";
    if (trialTab == 0) {
        eclipseLevel = std::clamp(eclipseLevel + turn, 0, r.progress.eclipseOpen);
        text("Thắng cả chiến dịch để mở bậc kế tiếp. Mỗi bậc giữ các luật cũ và thêm một luật mới.", mid, 170, 17, soft);
        for (int i = 0; i <= lawCount; ++i) {
            const Rectangle b{mid - 351 + 78.f * float(i), 192, 70, 50};
            const bool open = i <= r.progress.eclipseOpen;
            if (button(b, open ? num(i) : "", eclipseLevel == i, open)) eclipseLevel = i;
            if (!open) skin::diamond(b.x + 35, b.y + 25, 3, dim);
        }
        for (int i = 0; i < lawCount; ++i) {
            const bool on = i < eclipseLevel;
            const float y = 268.f + 32 * i;
            text(num(i + 1), 404, y, 18, on ? gold : dim, 1);
            text(lawInfo[i].name, 430, y, 19, on ? paper : rgb(0x8d88a3), 0);
            text(lawInfo[i].text, 1196, y, 17, on ? soft : rgb(0x77728c), 2);
        }
        text(eclipseLevel ? "Quái và boss thêm " + num(10 * eclipseLevel) + "% máu, " + num(6 * eclipseLevel) + "% sát thương. Mỗi boss trả thêm " +
                                num(eclipseLevel) + " xu."
                          : "Chiến dịch gốc, chưa có luật thêm.",
             mid, 536, 18, mint);
        const bool going = underway() && !r.stageShut();
        text(going ? "Bắt đầu là bỏ cuộc ở ải " + num(r.progress.stage) + ". " + forfeits()
                   : "Cây kỹ năng, cổ vật và đá tiến hóa đi theo bạn sang lượt mới.",
             mid, 566, 17, going ? blood : soft);
        label = "Bắt đầu bậc " + num(eclipseLevel) + "   ·   Enter";
    } else {
        const bool fixed = trialTab == 3;
        const DailyPlan day = r.daily(today());
        auto change = [&](int step) { // Past the locked ones.
            do
                trialHero = (trialHero + step + Run::heroCount) % Run::heroCount;
            while (!r.heroOpen(trialHero));
        };
        if (turn && !fixed) change(turn);
        const int who = fixed ? day.hero : trialHero;
        skin::frame({384, 172, 236, 250}, ColorLerp(ink, tint, .5f), ink, ColorLerp(ink, tint, .28f), false);
        skin::disc(502, 356, 70, 10, Fade(shadow, .8f), 2);
        art.hero(who, false, {502, 296}, 5, 0, int(time * 6) % 6, false);
        text(r.catalog[Run::heroCard(who)].name, 502, 396, 18, paper);
        const int arm = fixed ? day.weapon : trialWeapon;
        art.weaponIcon(Weapon(arm), {412, fixed ? 456.f : 544.f}, 40);
        text(std::array{"Nguyệt Luân", "Thương Sấm", "Đèn Hồn", "Ấn Băng"}[arm - 1], 440, fixed ? 456.f : 544.f, 18, paper, 0);
        if (!fixed && (button({558, 524, 62, 40}, "V") || IsKeyPressed(KEY_V))) trialWeapon = trialWeapon % 4 + 1;
        if (!fixed) {
            if (button({384, 434, 112, 44}, "Trước")) change(-1);
            if (button({508, 434, 112, 44}, "Sau")) change(1);
            text("Phím trái, phải để đổi anh hùng", 502, 500, 15, soft);
        } else if (!r.heroOpen(who))
            text("Cho mượn trong thử thách", 502, 498, 16, tint);
        const float left = 652;
        float y = 188;
        auto line = [&](const std::string &s, Color c = soft) {
            text(s, left, y, 17, c, 0);
            y += 26;
        };
        if (trialTab == 1) {
            line("Hạ " + num(r.stages()) + " boss liền nhau, chỉ tính thời gian đánh.", paper);
            line("Tung xúc xắc lấy thẻ trước mỗi boss. Giữa hai boss hồi 50% máu.");
            line("Nâng cấp và cổ vật của bạn có hiệu lực. Chết là đấu lại từ đầu.");
        } else if (trialTab == 2) {
            line("Mỗi đêm 90 giây, cứ ba đêm lại có một boss.", paper);
            line("Hạ một boss là thêm một luật Nhật thực. Quái mạnh lên mãi.");
            line("Nâng cấp và cổ vật của bạn có hiệu lực. Mỗi đêm chỉ hồi 20% máu.");
        } else {
            line(dayName(day.date) + "  ·  anh hùng, thẻ và luật giống nhau cả ngày", paper);
            line("Thẻ đầu trận:  " + r.catalog[day.cards[0]].name + ",  " + r.catalog[day.cards[1]].name);
            line("Cổ vật:  " + r.catalog[day.artifact].name + ". Không tính nâng cấp của bạn.");
            y += 4;
            laws(day.laws, left, y, 556);
            y += 54;
            line("Điểm: quái 10, tinh anh 150, boss 2.000, mỗi giây trụ được 5.");
        }
        y += 14;
        DrawRectangle(int(left), int(y) - 10, 556, 2, dim);
        const auto &list = trialTab == 1 ? board.rush : trialTab == 2 ? board.endless : board.daily;
        text(fixed ? "Điểm cao nhất từng ngày" : "Kỷ lục trên máy này", left, y + 12, 19, tint, 0);
        if (list.empty()) text("Chưa có lượt nào.", left, y + 44, 17, soft, 0);
        for (int i = 0; i < std::min(5, int(list.size())); ++i) {
            const Result &e = list[i];
            const float at = y + 44 + 27 * float(i);
            text(fixed ? dayName(e.date) : num(i + 1) + ".", left, at, 17, soft, 0);
            text(fixed ? num(e.score) + " điểm" : trialTab == 1 ? tenths(e.time) : clock(e.time), left + (fixed ? 110.f : 30.f), at, 18, paper, 0);
            text(r.catalog[Run::heroCard(e.hero)].name, left + 236, at, 16, soft, 0);
            text(fixed ? num(e.tries) + " lượt" : trialTab == 1 ? dayName(e.date) : num(e.waves) + " đêm  ·  " + dayName(e.date), left + 556, at, 16, soft, 2);
        }
    }
    const bool shut = r.modeShut(Mode(trialTab));
    go |= button({610, 626, 372, 56}, shut ? "Tạm khóa" : label, true, !shut);
    if (button({44, 626, 290, 56}, "Trở lại   ·   Esc") || IsKeyPressed(KEY_ESCAPE)) {
        trialsOpen = false;
        return;
    }
    if (!go || shut) return;
    if (trialTab == 0) {
        trialsOpen = false;
        beginAnew(eclipseLevel);
    } else
        startTrial(Mode(trialTab));
}

void Views::leaveTrial() {
    const int tab = int(r.mode);
    r.menu();
    showTrials(true, tab);
    paused = false;
    accumulator = 0;
}

void Views::endTrial() {
    board.submit(r, today());
    if (!board.write()) saveError = true;
}

void Views::trialRecap() {
    const bool won = r.phase == Phase::Victory;
    const Color tint = won ? gold : blood;
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .84f));
    panel({290, 60, 700, 600}, tint, ink);
    text(won ? "HẠ HẾT BOSS" : r.mode == Mode::Rush ? "GỤC NGÃ" : "ĐÊM NUỐT CHỬNG", 640, 108, 38, tint);
    text(std::string(tabs[int(r.mode)].name) + "  ·  " + r.catalog[Run::heroCard(r.hero)].name, 640, 144, 19, soft);
    const bool points = r.mode == Mode::Daily;
    const std::string main = points ? num(r.score()) + " điểm" : r.mode == Mode::Rush ? tenths(r.survived()) : clock(r.survived());
    text(main, 640, 216, 60, paper, 1, true);
    const Result *day = board.day(r.plan.date);
    text(board.rank == 0  ? "Kỷ lục mới!"
         : board.rank > 0 ? "Hạng " + num(board.rank + 1) + " trên máy này"
         : points && day  ? "Điểm cao nhất hôm nay:  " + num(day->score)
         : r.mode == Mode::Rush && !won ? "Phải hạ đủ " + num(r.stages()) + " boss mới tính kỷ lục"
         : !board.endless.empty() && r.mode == Mode::Endless ? "Kỷ lục:  " + clock(board.endless[0].time)
                                                              : "",
         640, 268, 20, board.rank == 0 ? mint : soft);
    const int bosses = r.mode == Mode::Rush ? r.wave : r.wave / Run::lastRoom;
    const std::array<std::pair<const char *, std::string>, 5> rows{{
        {"Boss đã hạ", num(bosses) + (r.mode == Mode::Rush ? "/" + num(r.stages()) : "")},
        {r.mode == Mode::Rush ? "Thời gian đánh" : "Thời gian trụ", clock(r.survived())},
        {"Hạ gục", num(r.journal.kills)},
        {"Quái tinh anh", num(r.journal.elites)},
        {"Cấp", num(r.journal.level)}}};
    float y = 290;
    for (auto &[name, value] : rows) {
        DrawRectangleRec({350, y, 580, 42}, rgb(0x232238));
        text(name, 370, y + 21, 18, soft, 0);
        text(value, 910, y + 21, 22, paper, 2);
        y += 48;
    }
    if (button({350, 576, 340, 52}, "Chơi lại   ·   Enter", true) || IsKeyPressed(KEY_ENTER)) {
        r.start();
        intro = 2;
    } else if (button({704, 576, 226, 52}, "Trở về   ·   Esc") || IsKeyPressed(KEY_ESCAPE))
        leaveTrial();
}
} // namespace arena
