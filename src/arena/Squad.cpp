// Hero choice, squad column, stars and merging, synergies, and the lock and banish tools.
#include "Views.hpp"
#include "Skin.hpp"
#include <algorithm>
#include <cmath>
namespace arena {
namespace {
const Color gold = rgb(0xffcc67), paper = rgb(0xfff3d8), ink = rgb(0x181827), soft = rgb(0xc4c2d8),
            dim = rgb(0x4a465f), shadow = rgb(0x100f1f), blood = rgb(0xf0475a), sky = rgb(0x6fd9ff);
const Color mint = rgb(0x74ebce);
std::string num(int n) { return std::to_string(n); }
void tile(Rectangle b, Color line, Color fill) { skin::frame(b, line, fill, fill, false); }
} // namespace

void Views::medals(int star, float x, float y, int size) const {
    for (int i = 0; i < star; ++i)
        skin::stud(x + (i - (star - 1) * .5f) * (5 * size + 3), y, size, starColors[star - 1]);
}

void Views::ribbon(const std::string &s, float x, float y, Color c) {
    const float w = MeasureTextEx(art.font, s.c_str(), 16, .35f).x + 26;
    skin::frame({std::round(x - w / 2), y - 13, w, 26}, c, c, c, false);
    text(s, x, y, 16, ink);
}

float Views::squadTop() const {
    const auto &boons = r.journal.boons;
    return std::any_of(boons.begin(), boons.end(), [](int n) { return n > 0; }) ? 150.f : 104.f;
}

void Views::squad(float x, float y, float size, int focus) {
    std::vector<int> owned{Run::heroCard(r.hero)};
    for (int c = 3; c < int(r.catalog.size()); ++c)
        if (c != owned[0] && r.catalog[c].category != Category::Artifact && r.count(c)) owned.push_back(c);
    // A long list shrinks so that it never leaves the screen.
    const float gap = std::min(size + 10, (660 - y) / std::max(1, int(owned.size())));
    size = std::min(size, gap - 5);
    for (int c : owned) {
        const int star = r.star(c);
        const auto held = r.stock(c);
        Rectangle b{x, y, size, size};
        const Color accent = star ? starColors[star - 1] : mint;
        if (c == focus)
            DrawRectangleRec({b.x - 4, b.y - 4, size + 8, size + 8},
                             Fade(gold, .35f + .25f * std::sin(time * 6)));
        tile(b, accent, Fade(star >= 3 ? rgb(0x57421f) : rgb(0x2c2941), .94f));
        portrait(c, {x + size / 2, y + size / 2 - 3}, size - 12, false, r.evolved(c) ? 3 : star);
        medals(star, x + size / 2, y + size - 5);
        art.emblem(r.element(c), {x + 7, y + 7}, 2);
        // Copies waiting to be merged, best star first.
        int row = 0;
        for (int i = 3; i >= 0; --i)
            if (held[i]) {
                const float at = y + 7 + 13 * row++;
                DrawRectangleRec({x + size + 3, at - 7, 25, 13}, Fade(shadow, .75f));
                skin::stud(x + size + 9, at, 1, starColors[i]);
                text(num(held[i]), x + size + 16, at, 14, starColors[i], 0);
            }
        y += gap;
    }
}

void Views::synergies(float x, float y) {
    int n = 0;
    for (int i = 0; i < int(r.pairs.size()); ++i)
        if (r.active(i)) {
            text(r.pairs[i].name, x - 12, y + 23 * n, 18, gold, 2);
            text(r.pairs[i].description, x + 4, y + 23 * n++, 17, soft, 0);
        }
    if (!n) text("Ghép đúng cặp thẻ để mở cộng hưởng.", x, y, 18, soft);
}

unsigned Views::activePairs() const {
    unsigned bits = 0;
    for (int i = 0; i < int(r.pairs.size()); ++i)
        bits |= unsigned(r.active(i)) << i;
    return bits;
}

void Views::announce(int card, int forged, unsigned before) {
    toasts.clear();
    if (forged)
        toasts.push_back("Ghép sao " + std::string(starNames[forged - 1]) + "   ·   " +
                         (forged >= 3 ? r.catalog[card].evolvedName : r.catalog[card].name));
    // One card can open two pairs at once.
    for (int i = 0; i < int(r.pairs.size()); ++i)
        if ((activePairs() & ~before) >> i & 1) toasts.push_back("Cộng hưởng   ·   " + r.pairs[i].name);
    toast = toasts.empty() ? 0.f : 4.f;
}

void Views::cardTools(int slot, Rectangle b) {
    const int c = r.choices[slot];
    if (!r.canTake(c)) return;
    const bool held = r.locked == c, spare = int(r.banned.size()) < r.maxBanned && c >= 3 && c < 9;
    Rectangle keep{b.x + 11, b.y + 12, 30, 30}, drop{b.x + b.width - 41, b.y + 12, 30, 30};
    const bool overKeep = CheckCollisionPointRec(mouse, keep), overDrop = CheckCollisionPointRec(mouse, drop);
    tile(keep, held ? gold : overKeep ? paper : dim, held ? rgb(0x7a5620) : ink);
    const int kx = int(keep.x) + 15, ky = int(keep.y) + 16;
    const Color metal = held ? paper : overKeep ? gold : soft;
    DrawRing({float(kx + (held ? 0 : 4)), float(ky - 3)}, 4, 6.5f, 180, 360, 16, metal);
    DrawRectangle(kx - 7, ky - 2, 14, 11, metal);
    DrawRectangle(kx - 1, ky + 1, 2, 5, ink);
    if (c >= 3 && c < 9) {
        tile(drop, overDrop && spare ? blood : dim, ink);
        const Color cross = !spare ? dim : overDrop ? paper : blood;
        DrawLineEx({drop.x + 9, drop.y + 9}, {drop.x + 21, drop.y + 21}, 4, cross);
        DrawLineEx({drop.x + 21, drop.y + 9}, {drop.x + 9, drop.y + 21}, 4, cross);
    }
    const std::string name = r.catalog[c].name;
    if (overKeep)
        hint = held ? "Bỏ giữ thẻ " + name : "Giữ " + name + ": thẻ này sẽ có mặt trong lượt sau.";
    else if (overDrop && c >= 3 && c < 9)
        hint = spare ? "Loại " + name + " khỏi rương đến hết chiến dịch. Còn " +
                           num(r.maxBanned - int(r.banned.size())) + " lượt."
                     : "Đã dùng hết lượt loại thẻ.";
}

// Returns true when the input belonged to a tool, so the card itself is not picked.
bool Views::useTools(int slot, Rectangle b) {
    const Rectangle keep{b.x + 11, b.y + 12, 30, 30}, drop{b.x + b.width - 41, b.y + 12, 30, 30};
    const bool key = IsKeyPressed(KEY_ONE + slot);
    const bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    const bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    const bool onKeep = click && CheckCollisionPointRec(mouse, keep);
    const bool onDrop = click && CheckCollisionPointRec(mouse, drop);
    const bool dropping = onDrop || (key && ctrl), keeping = onKeep || (key && shift && !ctrl);
    if (!keeping && !dropping) return false;
    if (dropping ? r.banish(slot) : r.lock(slot)) saveNow();
    return true;
}

void Views::elementTag(int card, float x, float y) {
    const Element e = r.element(card);
    if (e == Element::None) return;
    // Beside a skill picture there is only room for the name.
    const std::string label = std::string(Run::kindOf(card) < 1 ? "Hệ " : "") + elementInfo[int(e)].name;
    const float w = MeasureTextEx(art.font, label.c_str(), 16, .35f).x + 34;
    DrawRectangleRec({x, y - 12, std::round(w), 24}, Fade(shadow, .82f));
    art.emblem(e, {x + 14, y}, 2);
    text(label, x + 27, y, 16, elementColor(e), 0);
}

std::string Views::elementHint(int card) const {
    const Element e = r.element(card);
    if (e == Element::None) return {};
    return std::string("Hệ ") + elementInfo[int(e)].name + ":  " + elementInfo[int(e)].effect +
           (card >= 3 && card < 6 && r.kindred(card) ? ". Cùng hệ với anh hùng nên hiệu ứng mạnh hơn." : ".");
}

void Views::cardExtras(Pick pick, Rectangle scene) {
    const int forged = r.merges(pick), pair = r.completes(pick.card);
    const float x = scene.x + scene.width / 2;
    if (forged)
        ribbon("Ghép lên sao " + std::string(starNames[forged - 1]) + "!", x, scene.y + 16, starColors[forged - 1]);
    else if (pair >= 0)
        ribbon("Cộng hưởng: " + r.pairs[pair].name, x, scene.y + 16, sky);
    // Progress towards the next star, for copies equal to this one.
    if (pick.star < 4 && !forged) {
        const int have = r.stock(pick.card)[pick.star - 1];
        DrawRectangleRec({x - 28, scene.y + scene.height - 19, 56, 17}, Fade(shadow, .85f));
        for (int i = 0; i < 3; ++i)
            skin::stud(x + (i - 1) * 14, scene.y + scene.height - 11, 2,
                       i < have          ? starColors[pick.star - 1]
                       : i == have ? ColorLerp(dim, starColors[pick.star - 1], .45f + .3f * std::sin(time * 5))
                                         : dim);
    }
}

void Views::heroes() {
    DrawRectangle(0, 0, 1280, 720, Fade(shadow, .9f));
    text("CHỌN ANH HÙNG", 640, 52, 38, gold);
    const bool bound = !renewing && save.underway(r.progress); // One hero sees a campaign through.
    text(bound ? r.title() + " đi cùng bạn tới hết chiến dịch. Ở đây chỉ xem và mở khóa anh hùng khác."
               : "Chọn một anh hùng cho cả chiến dịch. Lính nhận khi lên cấp sẽ đi theo, tối đa " + num(r.maxSoldiers) + ".",
         640, 90, 19, bound ? gold : soft);
    struct Profile {
        const char *style, *trait;
        std::array<int, 3> rating;
        unsigned glow;
    };
    static constexpr std::array<Profile, Run::heroCount> profiles{{
        {"Bắn tên rất nhanh, chạy nhanh.", "Giữ khoảng cách và bắn liên tục.", {4, 2, 5}, 0x8fdc74},
        {"Vung kiếm 45 độ về phía trước, máu dày.", "Mỗi nhát trúng mọi quái trong tầm trước mặt.", {5, 3, 4}, 0xff7a5c},
        {"Cầu lửa chậm nhưng nổ lan cả bầy.", "Đánh từ xa, mạnh khi quái đứng đông.", {4, 4, 3}, 0xff9a45},
        {"Máu siêu mỏng, sát thương cực lớn.", "Đi sát để chém, lướt ra trước khi trúng đòn.", {1, 5, 4}, 0xa78bff},
        {"Búa nặng làm choáng mọi quái trúng đòn.", "Quái choáng đứng yên và không gây sát thương. Boss choáng ngắn hơn.", {5, 4, 1}, 0xffe07a},
        {"Tự mất máu, chém trúng thì hút lại.", "Càng ít máu, lưỡi hái càng mạnh, tối đa gấp đôi.", {4, 4, 2}, 0xff5a6e},
        {"Bắn yếu nhưng dựng ụ súng tự bắn.", "5 giây dựng một ụ, đứng cùng lúc 2 ụ.", {4, 2, 3}, 0x6fd9ff},
    }};
    static constexpr std::array<const char *, 3> traits{"Máu", "Sát thương", "Tốc đánh"};
    constexpr int n = Run::heroCount;
    // A locked hero can be looked at, while the one chosen before stays chosen.
    int viewed = eyed >= 0 ? eyed : r.hero;
    auto look = [&](int i) {
        eyed = i == r.hero || (r.heroOpen(i) && !bound) ? -1 : i;
        if (eyed < 0) save.setHero(r, i, renewing);
        viewed = i;
    };
    text("Phím T: dùng hoặc cất vật phẩm đổi hình dạng.", 84, 52, 15, soft, 0);
    text(num(r.progress.points) + " xu", 1196, 52, 22, paper, 2);
    art.coin({1216, 52}, 3);
    for (int i = 0; i < n; ++i) {
        const float x = 124 + 172.f * i;
        const Rectangle b{x - 80, 118, 160, 166};
        const bool on = viewed == i, over = CheckCollisionPointRec(mouse, b), open = r.heroOpen(i);
        const Color glow = rgb(profiles[i].glow);
        skin::frame(b, on ? gold : over ? paper : dim, on ? ColorLerp(ink, glow, .42f) : rgb(0x26243a),
                    ColorLerp(ink, glow, on ? .2f : .08f), false);
        skin::glow(x, 196, on ? 62.f : 44.f, Fade(glow, on ? .5f : .28f));
        skin::disc(x, 240, 44, 7, Fade(shadow, .8f), 2);
        art.hero(i, false, {x, 218}, 2, on ? 1 : 0, int(time * (on ? 10 : 6)) % (on ? 8 : 6), false);
        if (!open) {
            DrawRectangleRec({b.x + 4, b.y + 4, b.width - 8, 130}, Fade(ink, .62f));
            DrawRing({x, 180}, 9, 14, 180, 360, 20, soft);
            DrawRectangleRec({x - 17, 181, 34, 27}, soft);
            DrawRectangleRec({x - 3, 190, 6, 10}, ink);
            text(num(r.heroPrice(i)) + " xu", x - 10, 226, 19, r.progress.points >= r.heroPrice(i) ? gold : soft);
            art.coin({x + 28, 226}, 2);
        }
        text(r.catalog[Run::heroCard(i)].name, x, 266, 15, on ? gold : open ? paper : soft);
        text(num(i + 1), b.x + 14, b.y + 17, 15, on ? gold : soft);
        art.emblem(r.element(Run::heroCard(i)), {b.x + b.width - 18, b.y + 18}, 2);
        if ((over && click) || IsKeyPressed(KEY_ONE + i)) look(i);
    }
    if (IsKeyPressed(KEY_LEFT)) look((viewed + n - 1) % n);
    if (IsKeyPressed(KEY_RIGHT)) look((viewed + 1) % n);

    // The chosen hero in full: stats, skills, evolution and pairs.
    const Profile &who = profiles[viewed];
    const int base = Run::heroCard(viewed);
    const Card &card = r.catalog[base];
    const Color glow = rgb(who.glow);
    panel({44, 298, 1192, 324}, glow, rgb(0x25233a));
    skin::frame({62, 316, 228, 288}, ColorLerp(ink, glow, .5f), ink, ColorLerp(ink, glow, .28f), false);
    skin::glow(176, 420, 90, Fade(glow, .5f));
    skin::disc(176, 486, 76, 11, Fade(shadow, .8f), 2);
    // He shows his attack every other second.
    const float beat = std::fmod(time, 2.4f);
    const bool strike = beat < .36f;
    // Pointing at a form or at the special item shows it in full.
    const int forms = int(r.evolveAt.size()), item = r.shapeCard(viewed);
    const bool special = r.shapeOf(item) >= 0, owned = special && !renewing && r.ownsShape(viewed), worn = owned && r.wears(viewed); // A new run starts without it.
    const Rectangle pocket{236, 324, 46, 46};
    const bool overItem = special && CheckCollisionPointRec(mouse, pocket);
    int shown = overItem ? Art::shapeLook : 0;
    std::string name = shown ? r.looks[viewed].shape : card.name, power;
    for (int k = 0; k < forms; ++k) {
        const Rectangle tab{68.f + 54 * k, 538, 52, 62};
        const bool over = CheckCollisionPointRec(mouse, tab);
        if (over) {
            shown = k + 1;
            if (k < int(r.looks[viewed].forms.size())) name = r.looks[viewed].forms[k];
            if (k < int(r.looks[viewed].powers.size())) power = r.looks[viewed].powers[k];
        }
        tile(tab, over ? paper : dim, ink);
        art.figureIn(viewed, k + 1, false, {tab.x + 3, tab.y + 3, 46, 42}, 1, int(time * 6) % 6);
        text(num(r.evolveAt[k]), tab.x + 26, 590, 14, over ? paper : soft);
    }
    const int row0 = strike ? 2 : 0, frame0 = strike ? int(beat / .06f) : int(time * 6) % 6;
    const bool grown = CheckCollisionPointRec(mouse, {682, 510, 540, 92}); // So does the form of a gold skill.
    if (grown) {
        shown = 0;
        name = card.evolvedName;
    }
    art.figure(viewed, shown, grown, {176, 452}, 3, row0, frame0, false);
    text(name, 176, 520, 18, grown ? gold : paper);
    elementTag(base, 70, 336);
    if (special) {
        tile(pocket, overItem ? paper : worn ? sky : dim, worn ? rgb(0x24405c) : ink);
        portrait(item, {pocket.x + 23, pocket.y + 23}, 24, false);
        if (!owned) DrawRectangleRec({pocket.x + 3, pocket.y + 3, 40, 40}, Fade(ink, .55f));
        if (overItem)
            text(r.catalog[item].name + (!owned ? ": ở rương boss" : worn ? ": đang dùng" : ": đang cất"), 176, 498, 14, worn ? sky : soft);
        if (owned && ((overItem && click) || IsKeyPressed(KEY_T))) {
            r.wear(viewed, !worn);
            saveNow();
        }
    }

    if (overItem) power = r.catalog[item].description;
    if (power.empty()) {
        describe(who.style, 480, 334, 340, 20);
        describe(who.trait, 480, 360, 340, 17);
    } else {
        text(overItem ? "Hạ quái để đầy thanh, rồi hóa hình " + num(int(r.shapeSpan)) + " giây" : "Mở ở lần tiến hóa này", 480, 330, 17, gold);
        describe(power, 480, 358, 340, 18);
    }
    text(elementInfo[int(r.element(base))].effect, 480, 410, 16, elementColor(r.element(base)));
    for (int k = 0; k < 3; ++k) {
        const float y = 434.f + 26 * k;
        text(traits[k], 316, y, 17, soft, 0);
        for (int j = 0; j < 5; ++j)
            DrawRectangleRec({430.f + j * 42, y - 6, 38, 12}, j < who.rating[k] ? glow : dim);
    }
    DrawRectangle(316, 514, 326, 2, dim);
    text("Cộng hưởng", 316, 534, 15, soft, 0);
    int row = 0;
    for (auto &pair : r.pairs)
        if (pair.cards[0] == base || pair.cards[1] == base) {
            const float y = 560.f + 26 * row++;
            text("+ " + r.catalog[pair.cards[pair.cards[0] == base]].name, 316, y, 17, paper, 0);
            text(pair.name, 642, y, 17, sky, 2);
        }

    DrawRectangle(662, 318, 2, 284, dim);
    for (int k = 0; k < 3; ++k) {
        const int c = Run::heroCard(viewed, k == 2 ? 0 : k + 1);
        const float y = 318.f + 96 * k;
        const Rectangle slot{682, y, 78, 84};
        skin::frame(slot, k == 2 ? gold : glow, ColorLerp(ink, k == 2 ? gold : glow, .28f), ink, false);
        if (k == 2)
            art.heroIn(viewed, true, {684, y + 2, 74, 80}, 2, int(time * 6) % 6);
        else
            portrait(c, {721, y + 42}, 64, false);
        text(k == 2 ? card.evolvedName : r.catalog[c].name, 778, y + 15, 19, k == 2 ? gold : paper, 0);
        text(k == 0 ? "Tự kích hoạt" : k == 1 ? "Khi lướt" : "Khi có kỹ năng sao Vàng", 1214, y + 15, 15, soft, 2);
        describe(r.blurb({c, k == 2 ? 3 : 1}), 996, y + 43, 420, 17);
    }
    if (eyed >= 0) {
        if (r.heroOpen(eyed)) {
            text("Muốn chơi anh hùng này, hãy bắt đầu chiến dịch mới.", 640, 667, 20, gold);
            if (IsKeyPressed(KEY_ESCAPE) || button({44, 640, 230, 54}, "Quay lại   ·   Esc")) eyed = -1;
            return;
        }
        const int cost = r.heroPrice(eyed), missing = cost - r.progress.points;
        const bool pressed = button({434, 640, 412, 54}, cost == 0 ? "Nhận miễn phí   ·   Enter" : missing > 0 ? "Còn thiếu " + num(missing) + " xu" : "Mở khóa   ·   " + num(cost) + " xu   ·   Enter", true, missing <= 0);
        text("Hạ boss và vượt phòng để nhận xu.", 862, 667, 17, soft, 0);
        if ((pressed || IsKeyPressed(KEY_ENTER)) && r.unlockHero(eyed)) {
            if (!bound) {
                save.setHero(r, eyed, renewing);
                eyed = -1;
            }
            saveNow();
        } else if (IsKeyPressed(KEY_ESCAPE))
            eyed = -1; // Back to the chosen hero.
        return;
    }
    if (button({494, 640, 292, 54}, launching ? "Chọn vũ khí   ·   Enter" : "Xong   ·   Enter", true) ||
        IsKeyPressed(KEY_ENTER)) {
        choosing = false;
        if (launching)
            showArmory(true, true, true);
        else
            saveNow();
    } else if (IsKeyPressed(KEY_ESCAPE)) {
        choosing = false;
        if (renewing) save.setHero(r, priorHero, true);
        renewing = false;
        saveNow();
    }
}
} // namespace arena
