#include "Views.hpp"
#include "Skin.hpp"

namespace arena {
namespace {
const Color plum = rgb(0x2e203e), ink = rgb(0x171529), red = rgb(0xff8398), gold = rgb(0xffce66),
            paper = rgb(0xfff4dc), soft = rgb(0xcfc5de);
const std::vector<const char *> seal{
    "#...........#", "#R...r.....R#", ".#r..o..#.r#.", ".#ro#o#orr#..", "..#rooorR#...",
    "...#RRRR#....", "..#rwwrww#...", "..#RrrrRr#...", "...#R#R#R#...", "....#r#r#....",
    ".....#r#.....", "......#......"};
} // namespace

void Views::curseList() {
    if (!r.progress.curses) return;
    int y = 300;
    for (int i = 0; i < int(curseInfo.size()); ++i) {
        if (!(r.progress.curses & (1 << i))) continue;
        DrawRectangle(995, y, 275, 50, Fade(ink, .88f));
        Art::stamp(seal, {1015, float(y + 24)}, 2);
        text(curseInfo[i].name, 1036, y + 14, 16, red, 0);
        text(curseInfo[i].effect, 1036, y + 34, 14, paper, 0);
        y += 53;
    }
}

void Views::pact() {
    const auto pick = r.pactReward();
    const auto &card = r.catalog.at(pick.card);
    const auto &curse = curseInfo.at(r.progress.stage - 1);
    const bool relic = card.category == Category::Artifact;
    DrawRectangle(0, 0, 1280, 720, Fade(ink, .91f));
    text("GIAO ƯỚC NHẬT THỰC", 640, 91, 42, gold);
    text("Ải " + std::to_string(r.progress.stage) + "   ·   Lựa chọn sau phòng 2", 640, 137, 19, soft);
    panel({141, 188, 467, 312}, red, plum);
    panel({672, 188, 467, 312}, gold, rgb(0x2c293b));
    text("LỜI NGUYỀN", 374, 224, 22, red);
    text(relic ? "CỔ VẬT" : "THẺ KỸ NĂNG", 905, 224, 22, gold);
    skin::glow(374, 301, 68, Fade(red, .35f));
    Art::stamp(seal, {374, 301}, 6);
    skin::glow(905, 301, 68, Fade(gold, .35f));
    portrait(pick.card, {905, 301}, 76, false, pick.star);
    if (!relic) medals(pick.star, 905, 345, 2);
    text(curse.name, 374, 372, 26, red);
    text(relic ? card.name : card.evolvedName + "  ·  " + starNames.at(pick.star - 1), 905, 372, 24, gold);
    text(curse.effect, 374, 419, 20, paper);
    describe(relic ? card.description : r.blurb(pick), 905, 411, 425, 17);
    text("Đến hết chiến dịch", 374, 474, 17, soft);
    text(relic ? "Giữ đến khi bỏ cuộc" : "Đến hết chiến dịch", 905, 474, 17, soft);
    text("Dù chọn cách nào, bạn vẫn nhận đủ phần thưởng vượt phòng.", 640, 543, 20, paper);
    const bool decline = button({223, 588, 396, 58}, "Từ chối   ·   Esc") || IsKeyPressed(KEY_ESCAPE);
    const bool accept = button({661, 588, 396, 58}, "Nhận lời nguyền   ·   Y", true) || IsKeyPressed(KEY_Y);
    if ((decline || accept) && r.openChest(accept && !decline)) {
        pactOpen = false;
        toss();
        saveNow();
    }
}
} // namespace arena
