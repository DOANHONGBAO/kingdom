// The lessons before the first campaign: what they say, and how they begin and end. Their rules are in Practice.cpp.
#include "Views.hpp"
#include "Skin.hpp"
#include <algorithm>
#include <cmath>
namespace arena {
namespace {
const Color gold = rgb(0xffcc67), paper = rgb(0xfff3d8), ink = rgb(0x181827), soft = rgb(0xc4c2d8), mint = rgb(0x74ebce),
            dim = rgb(0x4a465f), shadow = rgb(0x100f1f), blood = rgb(0xff7768);
constexpr std::array<const char *, lessonCount> titles{"Di chuyển", "Đánh quái", "Lướt né đòn", "Lên cấp", "Ghép lính", "Tiến hóa"};
} // namespace

bool Views::newcomer() const {
    return !settings.taught && !underway() && save.untouched(r.progress) && history.runs.empty() && !r.progress.points;
}

void Views::beginLessons(bool launch) {
    auto kept = std::make_unique<Run>(r);
    if (!Coach::begin(r, coach)) {
        r = *kept;
        return;
    }
    campaign = std::move(kept);
    launchAfter = launch;
    front = paused = dash = false;
    intro = toast = accumulator = 0;
}

void Views::endLessons() {
    if (!learning()) return;
    r = *campaign;
    campaign.reset();
    morph = toast = accumulator = 0;
    paused = dash = false;
    front = true;
    settings.taught = true;
    saveError |= !settings.write();
    if (launchAfter) beginAnew();
}

// On the ground, below the hero.
void Views::lessonField() {
    if (!coach.beacon) return;
    const auto [x, y] = coach.spot;
    const float beat = .5f + .5f * std::sin(time * 5);
    skin::glow(x, y, 58 + 8 * beat, Fade(gold, .5f));
    DrawEllipseLines(int(x), int(y), 46, 26, gold);
    DrawEllipseLines(int(x), int(y), 44, 25, gold);
    const float tip = y - 26 - 12 * beat;
    DrawTriangle({x - 17, tip - 24}, {x, tip}, {x + 17, tip - 24}, gold);
}

void Views::lessonHud() {
    if (coach.lesson == Lesson::Done) {
        DrawRectangle(0, 0, 1280, 720, Fade(shadow, .84f));
        panel({240, 104, 800, 512}, gold, ink);
        text("SẴN SÀNG RA TRẬN", 640, 156, 38, gold);
        const std::array<std::pair<const char *, const char *>, 4> rules{{
            {"Ba phòng mỗi ải", "Sống sót 5 phút, rồi hạ boss phụ và boss chính."},
            {"Phòng 1 có kho báu", "Tìm pháo đài và cổng bí mật trên bản đồ nhỏ."},
            {"Hạ boss để mạnh lên", "Mỗi boss cho một lượt nâng cây kỹ năng."},
            {"Thua thì đánh lại phòng đó", "Bỏ cuộc mới mất cây kỹ năng và cổ vật."},
        }};
        for (int i = 0; i < int(rules.size()); ++i) {
            const float y = 200.f + 76 * float(i);
            DrawRectangleRec({290, y, 700, 66}, rgb(0x232238));
            DrawRectangleRec({290, y, 4, 66}, gold);
            text(rules[i].first, 314, y + 21, 21, paper, 0);
            text(rules[i].second, 314, y + 47, 18, soft, 0);
        }
        if (button({450, 532, 380, 56}, launchAfter ? "Chọn anh hùng   ·   Enter" : "Màn hình chính   ·   Enter", true) || IsKeyPressed(KEY_ENTER))
            endLessons();
        return;
    }

    const bool finger = web::touch();
    std::string line, keys;
    switch (coach.lesson) {
    case Lesson::Walk:
        line = finger ? "Kéo ngón tay bên trái để đi tới vòng sáng." : "Đi tới vòng sáng.";
        break;
    case Lesson::Fight: line = "Tướng tự đánh. Bạn chỉ cần đứng đủ gần quái."; break;
    case Lesson::Dash:
        line = coach.missed ? "Chưa kịp. Lướt ngay khi thấy vòng đỏ." : "Vòng đỏ sắp nổ, hãy lướt ra. Đang lướt thì không trúng đòn.";
        if (finger) line += " Nút Lướt ở bên phải.";
        break;
    case Lesson::Roll: line = "Quái chết rơi ngọc. Nhặt ngọc để lên cấp, cứ " + std::to_string(r.rollEvery) + " cấp được tung xúc xắc."; break;
    case Lesson::Merge: {
        const std::string name = r.catalog[coach.favourite].name;
        line = coach.forged ? "Ba lính thành một, cao hơn một sao và mạnh hơn hẳn. Xem lính đánh!"
                            : "Tặng bạn thêm một " + name + ". Đủ ba bản cùng sao sẽ ghép lại. Nhặt ngọc để tung tiếp.";
        break;
    }
    case Lesson::Evolve:
        line = coach.forged ? "Dạng mới có thêm chiêu. Thử với bầy quái này!"
                            : "Cứ 30 cấp tướng đổi dạng và có chiêu mới. Nhặt ngọc để lên cấp 30.";
        break;
    case Lesson::Done: break;
    }
    const bool well = coach.praise > 0;
    if (well) line = "Tốt lắm!";
    const int now = int(coach.lesson);
    panel({270, 104, 740, 98}, well ? mint : gold, Fade(ink, .94f));
    text(titles[now], 292, 128, 24, well ? mint : gold, 0);
    for (int i = 0; i < lessonCount; ++i)
        skin::stud(988 - 18 * float(lessonCount - 1 - i), 128, 4, i < now || (i == now && well) ? mint : i == now ? gold : dim);
    if (coach.goal > 0) text(std::to_string(coach.done) + " / " + std::to_string(coach.goal), 860, 128, 20, paper, 2);
    text(line, 640, 171, 20, coach.missed && !well ? blood : paper);
    if (!finger && !well && coach.lesson == Lesson::Walk) {
        DrawRectangleRec({512, 209, 256, 34}, Fade(ink, .86f));
        float x = 532;
        for (const char *key : {"W", "A", "S", "D"}) x += keycap(key, x, 226) + 8;
        text("hoặc phím mũi tên", x, 226, 17, paper, 0);
    }
    if (!finger && !well && coach.lesson == Lesson::Dash) keycap("Space", 640, 226, r.player.dashCooldown <= 0);

    constexpr float roof = 206; // The panel covers what is above.
    if (coach.beacon) pointer(coach.spot, gold, true, roof);
    if (!well)
        for (const Gem &g : r.gems) pointer({g.x, g.y}, mint, true, roof);
    for (const Enemy &e : r.enemies) pointer({e.x, e.y}, blood, false, roof);
    if (button({1040, 104, 226, 44}, "Bỏ qua   ·   X") || IsKeyPressed(KEY_X)) endLessons();
}

// Below the cards, in place of the tools that only a real campaign has.
void Views::lessonDraft() {
    panel({130, 578, 1020, 128}, gold, ink);
    text(coach.lesson == Lesson::Merge ? "Chọn " + r.catalog[coach.favourite].name + " để đủ ba bản cùng sao" : "Ba số liền nhau: cả ba thẻ là sao Bạc. Chọn một lính!",
         640, 606, 24, gold);
    text("Ba mặt giống nhau ra sao Vàng, ba số liền nhau ra sao Bạc, còn lại ra sao Đồng.", 640, 640, 19, paper);
    text("Trong trận thật, mỗi lượt được tung lại một lần.", 640, 668, 18, soft);
}
} // namespace arena
