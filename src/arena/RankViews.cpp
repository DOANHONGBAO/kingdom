// The leaderboard shared by the players of the web version, and the name they play under.
#include "Views.hpp"
#include "Skin.hpp"
#include <algorithm>
#include <cmath>
#include <nlohmann/json.hpp>
namespace arena {
namespace {
const Color gold = rgb(0xffcc67), paper = rgb(0xfff3d8), ink = rgb(0x181827), soft = rgb(0xc4c2d8), mint = rgb(0x74ebce),
            shadow = rgb(0x100f1f), blood = rgb(0xff7768), row = rgb(0x232238), own = rgb(0x3a3550);
constexpr int perPage = 10;
std::string num(int n) { return std::to_string(n); }
std::string clock(double seconds) {
    const int s = int(seconds);
    return s >= 3600 ? TextFormat("%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60) : TextFormat("%d:%02d", s / 60, s % 60);
}
std::string reached(int cleared) {
    if (cleared >= stageCount * Run::lastRoom) return "Phá đảo";
    const int stage = cleared / Run::lastRoom, room = cleared % Run::lastRoom;
    return room == 0 ? "Qua ải " + num(stage) : "Ải " + num(stage + 1) + (room == 1 ? "  ·  qua phòng 1" : "  ·  hạ boss phụ");
}
} // namespace

void Views::readRanks(const std::string &state) try {
    using Json = nlohmann::json;
    const auto j = Json::parse(state);
    auto next = ranks;
    next.name = j.value("name", "");
    next.state = j.value("state", "idle");
    next.waiting = j.value("waiting", false);
    next.asking = j.value("asking", false);
    next.total = j.value("total", 0);
    next.rows.clear();
    next.mine = {};
    auto read = [](const Json &from) {
        Rank to;
        to.name = from.at("name");
        to.cleared = from.at("cleared");
        to.time = from.at("time");
        to.hero = std::clamp(from.at("hero").get<int>(), 0, Run::heroCount - 1);
        to.level = from.at("level");
        to.eclipse = from.at("eclipse");
        to.mine = from.value("mine", false);
        to.place = from.value("rank", 0);
        return to;
    };
    if (j.contains("rows"))
        for (const Json &from : j["rows"]) {
            next.rows.push_back(read(from));
            next.rows.back().place = int(next.rows.size());
        }
    if (j.contains("mine") && j["mine"].is_object()) next.mine = read(j["mine"]);
    ranks = std::move(next);
} catch (const std::exception &) { // Never worth stopping the game for.
    ranks.state = "error";
}

void Views::showRanks(bool on, const std::string &state) {
    ranksOpen = on;
    ranksPage = 0;
    if (web::on && on) web::loadRanks();
    if (!web::on) readRanks(state);
}

void Views::rankButtons() {
    if (ranks.asking) return;
    if (button({760, 22, 234, 48}, "Xếp hạng   ·   R") || IsKeyPressed(KEY_R)) showRanks(true);
    const Rectangle b{1006, 22, 250, 48};
    if (button(b, ranks.name.empty() ? "Nhập tên   ·   N" : "") || IsKeyPressed(KEY_N)) web::askName(false);
    if (ranks.name.empty()) return;
    const bool wide = measure(ranks.name, 22) > b.width - 24;
    text(ranks.name, b.x + b.width / 2, b.y + 24, wide ? 17 : 22, gold);
}

void Views::rankScreen() {
    backdrop();
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .8f));
    panel({90, 20, 1100, 680}, gold, ink);
    text("BẢNG XẾP HẠNG", 640, 62, 32, gold);
    const bool known = ranks.state == "ready";
    text("Ai đi xa hơn đứng trên, bằng nhau thì ai nhanh hơn. Tính theo giờ trong trận, kể cả những lần gục.", 640, 92, 17, soft);
    const int pages = std::max(1, (int(ranks.rows.size()) + perPage - 1) / perPage);
    ranksPage = std::clamp(ranksPage, 0, pages - 1);
    auto line = [&](const Rank &rank, float y) {
        const Color tint = rank.place == 1 ? gold : rank.place == 2 ? rgb(0xc9d5ea) : rank.place == 3 ? rgb(0xd08a56) : rank.mine ? mint : soft;
        DrawRectangleRec({112, y, 1056, 43}, rank.mine ? own : row);
        DrawRectangleRec({112, y, 5, 43}, tint);
        text(num(rank.place), 156, y + 22, 22, tint);
        art.figureIn(rank.hero, 0, false, {196, y + 2, 48, 39}, 1, 0);
        text(rank.name, 260, y + 22, 22, rank.mine ? mint : paper, 0);
        text(reached(rank.cleared), 560, y + 22, 19, paper, 0);
        text("Cấp " + num(rank.level) + (rank.eclipse ? "  ·  Nhật thực " + num(rank.eclipse) : ""), 800, y + 22, 17, soft, 0);
        text(clock(rank.time), 1150, y + 22, 22, tint, 2);
    };
    const bool listed = !ranks.rows.empty() && (known || ranks.state == "loading");
    if (!listed) {
        const auto [head, tint] = ranks.state == "error" ? std::pair{"Chưa tải được bảng xếp hạng. Hãy kiểm tra mạng.", blood}
                                  : ranks.state == "off" ? std::pair{"Bảng xếp hạng chưa mở.", soft}
                                  : known                ? std::pair{"Chưa có ai. Hãy là người đầu tiên!", gold}
                                                         : std::pair{"Đang tải…", soft};
        text(head, 640, 330, 26, tint);
        text("Game vẫn chơi bình thường khi không có bảng xếp hạng.", 640, 366, 18, soft);
    }
    for (int i = 0; listed && i < perPage && ranksPage * perPage + i < int(ranks.rows.size()); ++i)
        line(ranks.rows[std::size_t(ranksPage * perPage + i)], 110 + 46.f * float(i));
    // The own place is always in sight.
    Rank mine = ranks.mine;
    mine.mine = true;
    if (known && mine.place && (mine.place - 1) / perPage != ranksPage) line(mine, 580);
    else
        text(ranks.name.empty() && !web::on   ? "Bảng xếp hạng chung chỉ có trên bản web."
             : ranks.name.empty()             ? "Bạn chưa nhập tên nên chưa được xếp hạng."
             : ranks.waiting                  ? "Thành tích mới của bạn sẽ được gửi khi có kết nối."
             : known && !mine.place           ? "Vượt phòng đầu tiên của một lượt chơi để có tên trên bảng."
             : known                          ? "Hạng của bạn: " + num(mine.place) + " trên " + num(ranks.total) + " người"
                                              : "",
             640, 602, 18, known && mine.place ? mint : soft);
    if (pages > 1) {
        text("Trang " + num(ranksPage + 1) + "/" + num(pages), 1040, 662, 17, soft);
        if (button({922, 638, 52, 48}, "<", false, ranksPage > 0) || IsKeyPressed(KEY_LEFT)) --ranksPage;
        if (button({1106, 638, 52, 48}, ">", false, ranksPage < pages - 1) || IsKeyPressed(KEY_RIGHT)) ++ranksPage;
    }
    if (ranks.asking) return; // The keys belong to the name field.
    if (button({122, 638, 226, 48}, ranks.name.empty() ? "Nhập tên   ·   N" : "Đổi tên   ·   N") || IsKeyPressed(KEY_N)) web::askName(false);
    if (ranks.state == "error" && (button({360, 638, 150, 48}, "Tải lại"))) web::loadRanks();
    if (button({522, 638, 236, 48}, "Trở về   ·   Esc", true) || IsKeyPressed(KEY_ESCAPE)) ranksOpen = false;
}
} // namespace arena
