// The list of past runs.
#include "Views.hpp"
#include "Skin.hpp"
#include <algorithm>
#include <cmath>
#include <ctime>
namespace arena {
namespace {
const Color gold = rgb(0xffcc67), paper = rgb(0xfff3d8), ink = rgb(0x181827), soft = rgb(0xc4c2d8), mint = rgb(0x74ebce),
            shadow = rgb(0x100f1f), blood = rgb(0xff7768), row = rgb(0x232238);
constexpr int perPage = 6;
std::string num(int n) { return std::to_string(n); }
std::string grouped(double n) {
    std::string s = std::to_string(static_cast<long long>(std::llround(n)));
    for (int i = int(s.size()) - 3; i > 0; i -= 3)
        s.insert(std::size_t(i), ".");
    return s;
}
std::string span(double seconds) {
    const int minutes = int(seconds) / 60;
    if (minutes >= 60) return num(minutes / 60) + " giờ " + num(minutes % 60) + " phút";
    return minutes ? num(minutes) + " phút " + num(int(seconds) % 60) + " giây" : num(int(seconds)) + " giây";
}
std::string when(std::int64_t begun) {
    const std::time_t at = std::time_t(begun);
    const std::tm *t = std::localtime(&at);
    return t ? TextFormat("%02d/%02d/%d  ·  %02d:%02d", t->tm_mday, t->tm_mon + 1, t->tm_year + 1900, t->tm_hour, t->tm_min) : "";
}
std::pair<const char *, Color> result(const Session &s) {
    switch (s.outcome) {
    case Outcome::Won: return {"KHẢI HOÀN", gold};
    case Outcome::Lost: return {"GỤC NGÃ", blood};
    case Outcome::Left: return {"BỎ DỞ", soft};
    default: return {"ĐANG CHƠI", mint};
    }
}
std::string modeName(const Session &s) {
    switch (s.mode) {
    case Mode::Rush: return "Đấu boss liên tiếp";
    case Mode::Endless: return "Vô tận";
    case Mode::Daily: return "Thử thách ngày  ·  " + grouped(s.score) + " điểm";
    default: return "Chiến dịch" + (s.eclipse ? "  ·  Nhật thực bậc " + num(s.eclipse) : std::string());
    }
}
} // namespace

void Views::follow(double played) {
    // The page asks before it closes on a boss or a trial. Any other fight is kept.
    web::busy(r.phase == Phase::Playing, r.trial() || r.bossRoom());
    if (played > 0 && (unsaved += float(played)) >= 5 && !r.trial() && !r.bossRoom()) saveNow();
    // As the simulation counts, which skips what a sleeping tab missed.
    const double pace = played > 0 ? std::min(played, .2) / played * settings.speed : 0;
    if (history.follow(r, played, std::int64_t(std::time(nullptr)), pace) && !history.write()) saveError = true;
    if (const Session *s = history.advanced ? history.campaign() : nullptr)
        web::report(s->cleared, s->mark, s->hero, s->level, s->eclipse);
}

void Views::showHistory(bool on) {
    historyOpen = on;
    historyPage = 0;
}

void Views::historyScreen() {
    backdrop();
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .8f));
    panel({90, 28, 1100, 664}, gold, ink);
    text("LỊCH SỬ CHƠI", 640, 70, 38, gold);
    const auto &runs = history.runs;
    double played = 0, felled = 0;
    int won = 0;
    for (const Session &s : runs) {
        played += s.time;
        felled += s.kills;
        won += s.outcome == Outcome::Won;
    }
    text(runs.empty() ? std::string("Chưa có lượt nào. Mỗi lượt chơi sẽ được ghi lại ở đây.")
                      : num(int(runs.size())) + " lượt gần nhất   ·   " + num(won) + " lần thắng   ·   " + span(played) +
                            " chiến đấu   ·   hạ " + grouped(felled) + " quái",
         640, 106, 18, soft);
    const int pages = std::max(1, (int(runs.size()) + perPage - 1) / perPage);
    historyPage = std::clamp(historyPage, 0, pages - 1);
    for (int i = 0; i < perPage && historyPage * perPage + i < int(runs.size()); ++i) {
        const Session &s = runs[std::size_t(historyPage * perPage + i)];
        const float y = 130.f + 80 * float(i);
        const auto [label, tint] = result(s);
        DrawRectangleRec({112, y, 1056, 74}, row);
        DrawRectangleRec({112, y, 5, 74}, tint);
        art.figureIn(s.hero, 0, false, {124, y + 5, 74, 64}, 1.25f, 0);
        text(r.catalog[Run::heroCard(s.hero)].name, 210, y + 24, 22, paper, 0);
        text(modeName(s), 210, y + 52, 17, soft, 0);
        const bool nights = s.mode == Mode::Endless || s.mode == Mode::Daily;
        text(nights ? "Cấp " + num(s.level)
                    : "Ải " + num(s.stage) + (s.boss ? s.room == 2 ? "  ·  Boss phụ" : "  ·  Boss" : "  ·  Phòng " + num(s.room)) + "  ·  Cấp " + num(s.level),
             540, y + 24, 19, paper, 0);
        text("Hạ " + grouped(s.kills) + "   ·   " + num(s.elites) + " tinh anh   ·   " + grouped(s.damage) + " sát thương", 540, y + 52, 16, soft, 0);
        text(label, 1150, y + 20, 19, tint, 2);
        text(span(s.time) + (s.mode == Mode::Campaign && s.falls ? "   ·   gục " + num(s.falls) + " lần" : ""), 1150, y + 41, 16, paper, 2);
        text(when(s.begun), 1150, y + 60, 15, soft, 2);
    }
    if (pages > 1) {
        text("Trang " + num(historyPage + 1) + "/" + num(pages), 1040, 652, 17, soft);
        if (button({922, 630, 52, 44}, "<", false, historyPage > 0) || IsKeyPressed(KEY_LEFT)) --historyPage;
        if (button({1106, 630, 52, 44}, ">", false, historyPage < pages - 1) || IsKeyPressed(KEY_RIGHT)) ++historyPage;
    }
    text(web::on ? "Lưu trong trình duyệt này. Xóa dữ liệu trang là mất." : "Lưu trên máy này.", 116, 652, 16, soft, 0);
    if (button({522, 630, 236, 48}, "Trở về   ·   Esc", true) || IsKeyPressed(KEY_ESCAPE)) historyOpen = false;
}
} // namespace arena
