// Original pixel art of Kingdom. Drawn here as text so it ships with the game and
// needs no local asset set. Each letter is one pixel, '.' is transparent.
#include "Art.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>
namespace arena {
namespace {
using Rows = std::vector<std::string_view>;
using Swap = std::vector<std::pair<char, char>>;

unsigned ink(char c) {
    switch (c) {
    case '#': return 0x17162b;
    case 's': return 0xf2bd8f;
    case 'S': return 0xc78661;
    case 'g': return 0x5fae5b;
    case 'G': return 0x2f6b4a;
    case 'e': return 0xa5dc74;
    case 'r': return 0xd8423f;
    case 'R': return 0x8a2338;
    case 'o': return 0xff8a3c;
    case 'b': return 0x4f86e8;
    case 'B': return 0x27417f;
    case 'c': return 0x74e6ff;
    case 'y': return 0xffc546;
    case 'Y': return 0xb9772a;
    case 'w': return 0xfff3d8;
    case 'W': return 0xb9bdd2;
    case 'k': return 0x737a95;
    case 'K': return 0x434862;
    case 'n': return 0x9a6540;
    case 'N': return 0x5b382f;
    case 'p': return 0x9a5be0;
    case 'P': return 0x553291;
    case 'v': return 0x3a3160;
    case 'x': return 0x6a5aa6;
    case 'd': return 0x5e1530;
    default: return 0xff00ff;
    }
}

const Rows archer{
    ".....######.......", //
    "....#gggeee#..##..", //
    "...#gGgggggg#.#n#.", //
    "..#gGG#####g#w.#n#", //
    "..#gG#sssss#.w..n#", //
    "..#gG#s#s#s#.w..n#", //
    "..#GG#sssss#.w..n#", //
    ".#rR#G#SSS#..w..n#", //
    ".#Rr#gyyg##ssw##n#", //
    "..##gGgyggssswwwn#", //
    "..#n#Ggyg##..w##n#", //
    "..#NnGggG#...w..n#", //
    "...##yyyy#...w.#n#", //
    "....#gGgg#...w#n#.", //
    "...#gGGggg#...##..", //
};
const Rows mage{
    "........###.......", //
    "......##rrr#......", //
    ".....#rrr##...##..", //
    "....#rRrr#...#oy#.", //
    "....#rRrrr#.#oywo#", //
    "...#rRRrrrr##yowy#", //
    ".##yyyyyyyyy##yo#.", //
    "#RRRRRRRRRRRR##n#.", //
    ".####sssss###.#n#.", //
    "...#ws#s#sw#..#n#.", //
    "...#wwssssw#..#n#.", //
    "..#rRwwwwww##.#n#.", //
    "..#rRRwwwwrrs#sn#.", //
    "..#rRrRwwRrrsssn#.", //
    "...##RrrRRr##.#n#.", //
    "....#RyyyyR#..#n#.", //
    "...#RrrRrrR#..#n#.", //
    "...#RrRRrrrR#.#N#.", //
};
const Rows legs[4]{
    {"....#n##n#", "....#N##N#", "....##..##"},
    {"...#n#.#n#", "..#N#...#N#", "..##....##"},
    {"....#n##n#", "....#N##N#", "....##..##"},
    {"....##nn#.", "....#NNN#.", "....####.."},
};
const Rows robe[4]{
    {"..#RrrRRrrrR#.#N#.", "..###########..#.."},
    {".#RrrRRrrrrR#.#N#.", ".############..#.."},
    {"..#RrrRRrrrR#.#N#.", "..###########..#.."},
    {"..#RrrRRrrrrR##N#.", "..############.#.."},
};
const Rows marksman{
    "....#####.....", //
    "...#pppPP#....", //
    "..#pPy###P#...", //
    "..#P#ssss#....", //
    "..#P#s#s##..#.", //
    "..#PP#sss#.#w#", //
    "...#PPP##.#wy#", //
    "..#ppyPp##y#w#", //
    ".y#pPyssnnnnwy", //
    "..#PpyPp##y#w#", //
    "...#yyyy#.#wy#", //
    "...#PpPp#..#w#", //
};
const Rows marksmanLegs[4]{
    {"...#N##N#...#.", "...##..##....."},
    {"..#N#..#N#..#.", "..##....##...."},
    {"...#N##N#...#.", "...##..##....."},
    {"....#NN#....#.", "....####......"},
};
const Rows dragon{
    "................##.##.....", //
    "...............#yr#yr#....", //
    ".....########.#rRrrrrr###.", //
    "...##YyyyyyyY#rR#wrrrrrrr#", //
    "..#YywwwwwyyYrrr#rrrrw#w#.", //
    ".#oYyyyyyyyyYRrrrrrr###...", //
    ".#oYYyyyyyyyYRRrrr#ooy#...", //
    "..##YYYYYYYYY#RRrrrw#w##..", //
    "....###nnnn###.#rrrrrrr#..", //
    "..##nn#####nn##.#######...", //
};
const Rows dragonWheel[3]{
    {".#nnn#yWyWy#NN#...........", "#NN##yW#k#Wy###...........", ".##.#Wkkykk#..............",
     "....#yW#k#Wy#.............", ".....#yWyWy#..............", "......#####..............."},
    {".#nnn#WyWyW#NN#...........", "#NN##Wyk#kyW###...........", ".##.#y#kyk#y#.............",
     "....#Wyk#kyW#.............", ".....#WyWyW#..............", "......#####..............."},
    {".#nnn#yWWWy#NN#...........", "#NN##Wk#y#kW###...........", ".##.#W#ykyk#W#............",
     "....#Wk#y#kW#.............", ".....#yWWWy#..............", "......#####..............."},
};
const Rows guard{
    "....##.##.......", //
    "...#rr#rr#......", //
    "...#yryry#......", //
    "..#wWWWWWk#..#..", //
    "..#Wk####k#.#w#.", //
    "..#Wkc#c#k#.#w#.", //
    "..#WWkkkk##.#w#.", //
    ".#bb#Wyyyyyy#w#.", //
    ".#bB#yBbbbBy#y#.", //
    ".#bB#yBbyybBys#.", //
    ".#BB#yBywwyBy#..", //
    "..#B#yBbyybBy#..", //
    "...##yBbbbBBy#..", //
    "....##yBBBBy#...", //
};
const Rows guardLegs[4]{
    {"...#KK#yyyy#....", "...#K#.####.....", "...##..##......."},
    {"..#KK##yyyy#....", "..#K#..####.....", "..##....##......"},
    {"...#KK#yyyy#....", "...#K#.####.....", "...##..##......."},
    {"....#KKyyyy#....", "....#KK###......", "....####........"},
};
const Rows wing{
    "..............##", //
    "...........###w#", //
    ".........##wwwy#", //
    ".......##wwwwyy#", //
    "......#wwwwyywy#", //
    ".....#wwwyywwyY#", //
    "....#wwyywwyyY#.", //
    "...#wyywwyyYY#..", //
    "..#yywwyyYY##...", //
    "..#wwyyY###.....", //
    ".#wyyY##........", //
    ".#yY##..........", //
    "..##............", //
};
const Rows flame[4]{
    {"...o...", "..oo...", "..oyo..", ".oyyoo.", ".oywyo.", "royywyo", "roywwyr", ".rowor."},
    {"....o..", "...oo..", ".ooyo..", ".oyyo..", "ooywyo.", "oywwyyo", "roywwyr", ".rowor."},
    {"...o...", "o..oo..", ".ooyoo.", ".oyyyo.", ".oywyoo", "royywyr", "roywwor", ".rowor."},
    {"..o....", "..oo.o.", "..oyo..", ".ooyyo.", ".oywyo.", "oyywyyo", "roywwyr", ".rowor."},
};

// Skill cards of the three heroes, in catalog order from 15.
const Rows volley{
    "..........####..", //
    ".........#wwy#..", //
    "........##wwy#..", //
    ".......#n##yy#..", //
    "......#n#.###...", //
    ".###.#n#........", //
    "#ew###.....####.", //
    "#eew#.....#wwy#.", //
    ".#e#n#...##wwy#.", //
    "..##.#n##n##yy#.", //
    "......#nn#.###..", //
    ".###.#nn#.......", //
    "#ew###..........", //
    "#eew#...........", //
    ".#e#............", //
    "..##............", //
};
const Rows gale{
    "................", //
    ".....####.......", //
    "....#cccc#......", //
    "....##..#c#.....", //
    "........#c#.....", //
    ".########c#.....", //
    "#cccccccc#.####.", //
    ".########.#wwww#", //
    "...........#..w#", //
    ".############w#.", //
    "#wwwwwwwwwwww#..", //
    ".############...", //
    "...#######......", //
    "..#ccccccc#.....", //
    "...#####cc#.....", //
    "......#cc#......", //
};
const Rows spin{
    "......######....", //
    "....##WWWWWW##..", //
    "...#WW######WW#.", //
    "..#W##......##W#", //
    ".#W#..#.......##", //
    ".#W#.#w#........", //
    "#W#..#ww#.......", //
    "#W#...#ww#...#..", //
    ".....#.#ww#.#W#.", //
    "......#y#ww#.#W#", //
    ".....#yYy#w#.#W#", //
    "....#n#yy##..#W#", //
    "###.##.##...#W#.", //
    "#WW##.....##WW#.", //
    ".##WW#####WWW#..", //
    "...##WWWWW##....", //
};
const Rows quake{
    "......####......", //
    ".....#WkkK#.....", //
    ".....#WkkK#.....", //
    ".....#WkkK#.....", //
    "......#nN#......", //
    "......#nN#......", //
    "..#...#nN#...#..", //
    ".#y#.######.#y#.", //
    ".#o##WWkkKK##o#.", //
    "..#o#WkkkKK#o#..", //
    "...###########..", //
    ".##nnn#o#nnnn##.", //
    "#nnN#yo##oy#Nnn#", //
    "#NN#oy#NN#yo#NN#", //
    ".##oo#NNNN#oo##.", //
    "...##.####.##...", //
};
const Rows meteor{
    ".............##.", //
    "...........##o#.", //
    "..........#oy#..", //
    "........##oyo#..", //
    ".......#ooyo##..", //
    ".....##royyo#...", //
    "....#roooyo#....", //
    "...#rRNNooo#....", //
    "..#NNnnNNro#....", //
    "..#NnooNNR#.....", //
    ".#NnooNnNN#.....", //
    ".#NNoNNooN#.....", //
    ".#NNNNnooN#.....", //
    "..#NNNNNN#......", //
    "...##NN##.......", //
    ".....##.........", //
};
const Rows embers{
    ".......#........", //
    "......#r#.......", //
    "......#ro#......", //
    ".....#roo#..#...", //
    "..#..#royo##r#..", //
    ".#r#.#oyyo#ro#..", //
    ".#or##oywyo#o#..", //
    ".#roo#oywwyoo#..", //
    "..#oyoywwwyyo#..", //
    "...#oyywwwyo#...", //
    "....########....", //
    "...#NNNNNNN#....", //
    "...#nnnnnnN###..", //
    "...#nnnnnnnnnN#.", //
    "...#NNNNNNNNNN#.", //
    "....##########..", //
};

#include "HeroSprites.hpp"

Image paint(const std::vector<Rows> &frames, const Swap &swap = {}) {
    std::size_t w = 0, h = 0;
    for (auto &rows : frames) {
        h = std::max(h, rows.size());
        for (auto line : rows)
            w = std::max(w, line.size());
    }
    Image image = GenImageColor(int(w * frames.size()), int(h), BLANK);
    for (std::size_t f = 0; f < frames.size(); ++f)
        for (std::size_t y = 0; y < frames[f].size(); ++y)
            for (std::size_t x = 0; x < frames[f][y].size(); ++x) {
                char c = frames[f][y][x];
                if (c == '.') continue;
                for (auto [from, to] : swap)
                    if (c == from) {
                        c = to;
                        break;
                    }
                ImageDrawPixel(&image, int(f * w + x), int(h - frames[f].size() + y), rgb(ink(c)));
            }
    return image;
}
// The body rides one pixel lower while the legs pass each other.
template <std::size_t N> std::vector<Rows> walk(const Rows &body, const Rows (&steps)[N]) {
    std::vector<Rows> frames;
    for (auto &step : steps) {
        Rows rows = body;
        rows.insert(rows.end(), step.begin(), step.end());
        frames.push_back(std::move(rows));
    }
    return frames;
}
} // namespace

void Art::paintOriginals() {
    auto add = [&](const char *key, const std::vector<Rows> &frames, const Swap &swap = {}) {
        if (images.contains(key)) return;
        Image image = paint(frames, swap);
        Texture2D tex = LoadTextureFromImage(image);
        UnloadImage(image);
        if (!tex.id) return;
        SetTextureFilter(tex, TEXTURE_FILTER_POINT);
        if (!images.emplace(key, Sprite{tex, int(frames.size())}).second) UnloadTexture(tex);
    };
    const Swap moon{{'g', 'w'}, {'e', 'c'}, {'G', 'b'}, {'n', 'y'}, {'N', 'Y'}, {'r', 'y'}, {'R', 'Y'}};
    const Swap inferno{{'r', 'P'}, {'R', '#'}, {'w', 'y'}, {'n', 'y'}, {'N', 'Y'}, {'o', 'p'}};
    add("hero0", walk(archer, legs));
    add("hero0e", walk(archer, legs), moon);
    add("hero2", walk(mage, robe));
    add("hero2e", walk(mage, robe), inferno);
    add("hero3", walk(assassin, assassinLegs));
    add("hero3e", walk(assassin, assassinLegs), {{'v', 'P'}, {'x', 'p'}, {'r', 'c'}, {'R', 'b'}, {'c', 'y'}});
    add("hero4", walk(warlord, warlordLegs));
    add("hero4e", walk(warlord, warlordLegs), {{'W', 'w'}, {'k', 'y'}, {'K', 'Y'}, {'b', 'p'}, {'B', 'P'}, {'o', 'W'}, {'y', 'w'}});
    add("hero5", walk(count, countLegs));
    add("hero5e", walk(count, countLegs), {{'K', 'W'}, {'k', 'w'}, {'r', 'y'}, {'R', 'Y'}, {'d', 'R'}});
    add("hero6", walk(engineer, engineerLegs));
    add("hero6e", walk(engineer, engineerLegs), {{'y', 'W'}, {'Y', 'k'}, {'n', 'b'}, {'N', 'B'}, {'o', 'y'}, {'c', 'o'}});
    add("dagger", {dagger});
    add("hammer", {hammer});
    add("scythe", {scythe});
    add("nailer", {nailer});
    add("turret", {turret});
    add("mine", {mineBlink[0], mineBlink[1]});
    add("rocket", {rocket});
    add("evo3", walk(marksman, marksmanLegs));
    add("evo4", walk(dragon, dragonWheel));
    add("evo5", walk(guard, guardLegs));
    int card = 15;
    for (const Rows *rows : {&volley, &gale, &spin, &quake, &meteor, &embers})
        add(("card" + std::to_string(card++)).c_str(), {*rows});
    card = 25;
    for (const Rows *rows : {&smokeIcon, &graze, &thunder, &magnet, &tribute, &bats, &missile, &minefield})
        add(("card" + std::to_string(card++)).c_str(), {*rows});
    add("wing", {wing});
    add("flame", {flame[0], flame[1], flame[2], flame[3]});
}

void Art::heroIn(int id, bool evolved, Rectangle box, float size, int frame) const {
    const Vector2 mid{box.x + box.width / 2, box.y + box.height / 2};
    if (!sheeted(id)) {
        hero(id, evolved, {mid.x, mid.y + 2}, evolved ? size : size + 1, 0, frame, false);
        return;
    }
    const float w = std::min(cellW, std::floor(box.width / size)), h = std::min(cellH, std::floor(box.height / size));
    const float x = std::floor(std::clamp(midX + 1 - w / 2, 0.f, cellW - w));
    const std::string key = "hero" + std::to_string(id) + (evolved ? "e" : "");
    float y = std::floor(std::clamp((!evolved ? 38.f : h < 50 ? 29.f : 31.f) - h / 2, 0.f, cellH - h));
    // A tall figure keeps its head in the frame and loses its feet instead.
    if (const auto it = crowns.find(key); it != crowns.end()) y = std::clamp(float(it->second) - 2, 0.f, y);
    DrawTexturePro(images.at(key).tex, {cellW * float(frame) + x, y, w, h},
                   {std::round(mid.x - w * size / 2), std::round(mid.y - h * size / 2), w * size, h * size}, {}, 0, WHITE);
}

void Art::hero(int id, bool evolved, Vector2 at, float size, int row, int frame, bool flip,
               Color tint) const {
    if (sheeted(id)) {
        const float left = flip ? cellW - midX : midX;
        DrawTexturePro(images.at("hero" + std::to_string(id) + (evolved ? "e" : "")).tex,
                       {cellW * float(frame), cellH * float(row), flip ? -cellW : cellW, cellH},
                       {std::round(at.x - left * size), std::round(at.y + (10 - foot) * size), cellW * size, cellH * size},
                       {}, 0, tint);
        return;
    }
    if (evolved) {
        const float beat = row == 1 ? float(frame / 2 % 2) : 0;
        const float y = at.y - (4 + beat) * size;
        draw("wing", {at.x - 12 * size, y}, 13 * size, 0, false, tint);
        draw("wing", {at.x + 12 * size, y}, 13 * size, 0, true, tint);
    }
    if (id == 1) {
        champion(at, size, row, frame, flip, evolved ? 2 : 0, tint);
        return;
    }
    const std::string key = "hero" + std::to_string(id) + (evolved ? "e" : "");
    // Standing sprites breathe by a pixel, and a shot kicks the body back.
    const int step = row == 1 ? frame / 2 : 0;
    const float bob = row == 0 && frame % 6 > 2 ? size : 0, kick = row == 2 && frame < 3 ? size : 0;
    const float height = this->size(key).y * size;
    // Weapons are separate sprites that turn around the hand. Angles lean forward from upright.
    struct Hold {
        const char *key;
        float x, y, gripX, gripY, rest;
        std::array<float, 6> swing;
    };
    static constexpr std::array<Hold, 5> holds{{
        {"dagger", -5, 3, 2.5f, 8, -28, {30, 70, 100, 40, -60, -40}}, // Behind the assassin's back.
        {"dagger", 4, 3, 2.5f, 8, 32, {-40, -75, 40, 115, 100, 60}},
        {"hammer", 6, 4, 6.5f, 13, 14, {-30, -65, -15, 95, 105, 55}},
        {"scythe", 8, 4, 7.5f, 14, 4, {-50, -85, 0, 85, 120, 50}},
        {"nailer", 4, 3, 5, 5, 0, {-14, -20, -12, -6, 0, 0}},
    }};
    const Vector2 body{at.x + (flip ? kick : -kick), at.y + bob};
    auto wield = [&](const Hold &h) {
        const auto it = images.find(h.key);
        if (it == images.end()) return;
        const Texture2D &tex = it->second.tex;
        const float w = float(tex.width), tall = float(tex.height);
        const float sway = row == 1 ? 7 * std::sin(float(frame) * PI / 4) : 0;
        const float turn = row == 2 ? h.swing[std::size_t(std::clamp(frame, 0, 5))] : h.rest + sway;
        DrawTexturePro(tex, {0, 0, flip ? -w : w, tall},
                       {std::round(body.x + (flip ? -h.x : h.x) * size), std::round(body.y + h.y * size), w * size, tall * size},
                       {(flip ? w - h.gripX : h.gripX) * size, h.gripY * size}, flip ? -turn : turn, tint);
    };
    if (id == 3) wield(holds[0]);
    draw(key, {body.x, body.y + 10 * size - height / 2}, height, step, flip, tint);
    if (id >= 3) wield(holds[std::size_t(id - 2)]);
}
} // namespace arena
