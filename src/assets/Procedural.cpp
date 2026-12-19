#include "AssetManager.hpp"
#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace kingdom {
namespace {
Color rgb(unsigned value) { return GetColor((value << 8) | 255u); }

// Each stamp outlines its own silhouette before painting the interior.
// Overlapping hands, weapons and armour remain distinct at small scales.
using Rows = std::initializer_list<std::string_view>;
void stamp(Image &img, int left, int top, Rows rows) {
    constexpr std::string_view symbols = "#ksSWbcCBtgoYprRFvV";
    constexpr unsigned colors[] = {
        0x101421, 0x293049, 0x566381, 0x9eb7cf, 0xf2f6e5, // ink and steel
        0x173362, 0x2058a0, 0x329de0, 0x77e5fa,           // lapis
        0x55303a, 0xac5b2d, 0xf9aa38, 0xffed91,           // leather and gold
        0x401632, 0x852347, 0xcc354c, 0xfd6564,          // scarlet
        0x512859, 0x944682};                             // violet
    static_assert(sizeof(colors) / sizeof(*colors) == symbols.size());
    for (bool outline : {true, false}) {
        int y = top;
        for (const auto row : rows) {
            int x = left;
            for (char ch : row) {
                if (ch != '.') {
                    if (outline) {
                        ImageDrawRectangle(&img, x - 1, y, 3, 1, rgb(colors[0]));
                        ImageDrawRectangle(&img, x, y - 1, 1, 3, rgb(colors[0]));
                    } else {
                        const auto index = symbols.find(ch);
                        ImageDrawPixel(&img, x, y, index == symbols.npos ? MAGENTA : rgb(colors[index]));
                    }
                }
                ++x;
            }
            ++y;
        }
    }
}

void soldier(Image &img, std::string_view key) {
    const bool archer = key == "unit.archer";
    const bool miner = key == "unit.miner";
    if (archer) {
        stamp(img, 2, 10, {
            "WW..WW", ".SS.SS", "..g..g", "..tg.tg", "...g..g", "...tgggt",
            "...ootgt", "....tggt", "....tggt", "....tttt"});
    }
    stamp(img, 5, 17, {
        "..bccCCCCcccbk..", ".cCBBCcYooCBbcsk", "bCBCCccboCcccbSSs",
        "bccbbbcboCccbksskk", "bbbbkbccoCcbkgott", "bcbktttYotttktgt",
        "bbkcCBCCcCCcbk", "bkcCCccccccccb", "bkcoooooggggob",
        "k.bksSkb.kssk", "...kssk..kkssk", "..ktggt..kttggt", "..kkkkk..kkkkkk"});
    if (miner) {
        stamp(img, 7, 5, {
            "....ooooooo", "..oYYooggggg", ".oYYogggtgggg", ".YoooggoYYogt",
            "ooooogYWWYYgtg", "gggggtYWWYoggg", "YYYooooYYoggoggg", "ttttttgggggggggt",
            ".gtoooottotoot", ".ggooo##oog##g", ".tgooY##oog##g", "..tgggooggoggt",
            "...tggtgooggt", "....ttgggggt", "......tttt"});
        stamp(img, 19, 8, {
            "..WSSS..g", ".SSWWWSSt", "SSs.SWWSSs", "S...ssSSSSs", ".....gtsSSs",
            ".....gt..sS", "....og....s", "....gt", "....gt", "...og", "...gt",
            "...gt", "..og", "..gt", ".WSs", ".Ssk", ".kk", "gt"});
    } else if (archer) {
        stamp(img, 6, 3, {
            "..........BBCCc", "......BCCCCCcc", "....BCBCCCccb", "...BCBCCCCCcc",
            "..BCBCCccCBBcc", ".BCBCCcBBCCCBcc", ".CBCcCBccbbbcBc", "CBCCcCbbkkkkkbc",
            "CBccCbkk#######", "CccCbkk########", "cccbk##BB###BB#", "cccbk##BY###BY#",
            "bcbck#########b", "bcbbck#bcCCccbb", ".bccbcccCCcccb", "..bcccCCCCccb", "...bbbbcbbb"});
        stamp(img, 20, 9, {
            "o", ".og", ".Wog", ".S.og", "..S.og", "..S.og", "...S.gt",
            "...S.og", "....Sog", "....Sog.W", "ooogoggoWWS", "....Sog.W",
            "...SSsk", "...ksSk", "...Skgt", "..S.og", "..S.og", ".S.og", ".Wog", ".og", "o"});
    } else {
        stamp(img, 4, 1, {
            "...BBBBCCC", ".BBCCCCCCCCc", "BCCCCccbbbCCc", "CCcccb...bbCc",
            "ccb.......bbb", "bb"});
        stamp(img, 7, 5, {
            ".....WWWSS", "...WWWWSSSSs", "..WWWSSSSSsss", ".WWSWSSSSSSss",
            ".WSWSSSSSSSSss", "SSSSSSSSWSssss", "oYYooooYYooggoo", "SSskkkkYSskkks",
            "SSk####SS####k", "Ssk#BB#SS#BB#k", "ssk#CC#Ss#CC#k", ".sk####Ss####s",
            ".sSSsksSsksSs", "..sSSksSsksS", "....sssssss"});
        stamp(img, 20, 6, {
            ".........W", "........WS", ".......WWS", ".......WSs", "......WWs",
            "......WSs", ".....WWs", ".....WSs", "....WWs", "....WSs", ".Y.WWs",
            ".ooWSs", "..oos", "..gooo", ".gt..oo", "WSs...Y", "Ssk", "kt", "o"});
        stamp(img, 3, 17, {
            "...YYYoo", ".YYCCCCooo", "oYCBCCCCbgo", "oCBcCYcccbg", "oCCcYYoccbo",
            "oCcYYYYocbo", "oCccoYgcbbg", "gCccoYgcbbg", ".occcogbbg", "..occcbbg", "...googgo", "....ogo"});
    }
}

void fiend(Image &img, bool shaman) {
    if (shaman) {
        stamp(img, 10, 15, {
            "...vvVVVvvv", "..vVvvvVVVVvv", ".VvvvovvVvvvvv", "vVvvoYovvvvVvvv",
            "vvvvoovvvpvVVvv", "vvvvoovpppvvvvp", "vpvvoovppppvppv", ".pvooovvvvpvpv",
            "..vogogvvvppvvp", "..vogoogvvvvvvvp", ".vogoogoovvvvppp", ".vogoovgoovvvvppp",
            "vogoovvvgogvvvvpvp", "vggovvvvvvggvvvpppp", "gopppvpppvvvggggggg"});
        stamp(img, 1, 5, {
            "....F", "...FF", ".F.FYR", ".RFoYRF", "RFFYYFR", "RFYYYFR", "rRFYFRr",
            "oprrrpo", ".ooggo", "..gog", "...gt", "...gt", "...gt", "..ogt", "..FFRr",
            "..RFRr", "..rrr", "...og", "...gt", "...gt", "...gt", "...gt", "...gt", "..ogo"});
    } else {
        stamp(img, 8, 16, {
            "..pRRRFFFFRRRrrp", ".rRFFFRRRrrrrRRRr", ".rRRRorrggorrFFRRr", "pRRrrrgoogrpRFRRrr",
            "rRrrprroogppRRrrpp", "rrrpprrrrprpRrrp", "rooootogggttgooog", "prRrrrYoorrpRRFFr",
            "prRRrprrrprrRRRRr", ".prrrpppprrprrrp", ".prrpp....prrrp", "prrrrp....prrpp",
            "WSSrrp...WSSrrrp", "pprppp...pprrppp"});
        stamp(img, 1, 11, {
            "S", "sS", "sSS", "ksSS", "ksSSS", "ksSSS", ".ksSSS", ".ksSSS",
            "..ksSSS", "...ksss", "....ogggg", "...oggg", "..og.RFRr", ".....rrrp", ".......gt", ".......og"});
    }
    stamp(img, 8, 2, {
        ".W.................W", ".WS...............WS", ".WSs.............WSs", ".SSS..FFFFFRR...WSSs",
        ".sSSSFFFRRRRRRrWSSs", "..sSSSRRRFRRRRrssss", "...rRRRRFFFRRRrrrr", "..rRFRRRRFRRRRrrr",
        ".rRFFFRRRRRFFFRrr", ".rppRFFRFFFRpprrrr", ".r##ppRRRpp##prRRr", ".pYY##prp##YYprRr",
        ".poYYY#p#YYYo#rrp", ".rpogo#p#ogoprrr", ".rRppRRRRRpprRrp", "..rrW######Wrrp",
        "...rSS####SSrp", "....prrrrrrrp"});
    if (shaman) {
        stamp(img, 12, 5, {"....Y", "...oYo", "Y.oYFYo.Y", "ooooWoooo", ".ggoFogg", "...gog", "....o"});
    }
}

void mine(Image &img) {
    stamp(img, 1, 5, {
        "...........SSSSss", ".........SWWSSSSsss", "........SWSSSssSSssk", ".......sSSSSsksSSsssk",
        ".....SWWSSSsskssssssss", "....SWSssSSksSSSSSSsssk", "....SSsskssSSsssSSsssssk", "...SSsskksSsskksSSsskssk",
        "..SSSsskSSSsssssssssksss", "..Sssssssskskkkkkkskksssk", "..SSssskkk#########kkkssk", ".SSsssk#############kksssk",
        ".sssssk#############kksssk", ".ssskk###############kkssk", ".SSskk###############kksssk", ".ssskk###############kksssk",
        "sssksk###############kkssssk", "sssskk###############kksssssk", "sskkk#################kkksssk", "kkk#####################kkkks"});
    stamp(img, 5, 10, {
        ".......oYYYYog", "....oooYYooogogg", ".ooooggoggggggooog", "oYYoggggttttgggggoog", "gggttttttttttttttggg",
        ".got.ggt......gt.got", ".gotgt.........tggot", ".gggt...........tggt", ".ggt.............ggt", ".got.............got",
        ".got.............got", ".got.............got", ".ggt.............ggt", ".ggt.............ggt", ".ttt.............ttt"});
    stamp(img, 8, 19, {
        "....WY", "...YWWo...YY", "...YYog..YWYo", "YY.ooog.YYYog", "WYogoog.Yoog.Yoo", "oogggoogooggYWWYg",
        "gggggttggggtoooog", "SSSSSSSSSSSSSSSSS", ".gggoggggggggggt", ".gttttttttttttgt", "..kkkkkkkkkkkkk"});
    for (int x : {4, 26}) stamp(img, x - 2, 22, {"..Y", ".YWY", "YYWoo", "Yooog", "ooggg", ".ggt"});
    stamp(img, 21, 2, {"..W", "..Y", "WYWWY", "..Y", "..W"});
}

void canopy(Image &img) {
    auto fir = [&](int x, int base, int width) {
        ImageDrawRectangle(&img, x - 1, base - 5, 3, 6, rgb(0x121f2a));
        ImageDrawRectangle(&img, x - 1, base - 4, 1, 4, rgb(0x653936));
        for (int tier = 0; tier < 3; ++tier) {
            const int radius = width - 2 * tier;
            const int bottom = base - 3 - tier * (width / 2 + 1);
            for (int u = -radius; u <= radius; ++u) {
                int distance = std::abs(u);
                int y = bottom - radius - 3 + distance + distance / 2;
                int end = bottom - distance / 3 + (distance / 2) % 2;
                if (y > end) y = end;
                ImageDrawLine(&img, x + u, y - 1, x + u, end + 1, rgb(0x121f2a));
                ImageDrawLine(&img, x + u, y, x + u, end, rgb(u < 0 ? 0x175047 : 0x133337));
                int light = std::min(end, y + 1 + (distance / 2) % 3);
                ImageDrawLine(&img, x + u, y, x + u, light, rgb(u <= 0 ? 0x35976c : 0x1d7059));
                if (u <= 0 && distance % 3 != 1 && tier > 0)
                    ImageDrawPixel(&img, x + u, y, rgb(0x80cd85));
            }
        }
    };
    fir(8, 23, 8);
    fir(23, 25, 8);
    fir(14, 30, 10);
}

void cliff(Image &img) {
    stamp(img, 1, 2, {
        "..............WW", ".............WWWS", "............WWWWSS", "............WWWWSS",
        "...........WWWWWWSS", "..........WWWWWSSSS", ".........WWWWWSWSSSS", ".........WWWWSSWWSSSS",
        "........WWWWSSsSWWSSS", "........WWSWSssSWWSSSS", ".......WWSWWsskssWSsSS", "......WSSSWSSskssSsssSS",
        "......SSSWSSskkksssskssS", ".....SSsSWSSskkkskssskss", ".....SssSSSsskkkkskssskss", "....SSssSSsskkskkskssskss",
        "...SSssSSSsskksskkskssksks", "...SsskSSSsskksskkkkskksks", "..SSskSSSsskkkskkkskkkksks", "..SsskSSsskkkskkkkskkkkskkk",
        ".SSskSSSsskkkskkkkskskksskk", ".SssSSSsskkkskkkkskksskkkskk", ".sssSSsskkskskkkkskkkskkkskk", "ssksSsskksskkkkkskkkkskkkkksk",
        "sksssskkskkkkkkkskkkkkskkkkkk", "kkssskkskkkkkkkskkkkkkkkkkkkk", "kkkskkkkkkkkkkkkkkkkkkkkkkkkk", "..kkkkkkkkkkkkkkkkkkkkkkk"});
    stamp(img, 1, 19, {
        ".....SS", "....SSSs", "...SSSss", "...SSssk", "..SSSsskk", "..SSssksk",
        ".SSsskkksk", "SSsskkkksk", "Ssskkkskkk", "ssskkkskkk", "kkkkkkkkkk"});
    stamp(img, 22, 23, {"...Ss", "..SSss", ".SSsskk", ".Sssksk", "Ssskkksk", "sskkkkkk", "kkkkkkkk"});
}

void pine(Image &img, int x, int y, int size) {
    ImageDrawRectangle(&img, x - 1, y - 5, 3, 6, rgb(0x19202b));
    for (int h = 0; h < size; ++h) {
        const int w = (h + h % (size / 3)) / 3;
        int row = y - size + h - 2;
        ImageDrawLine(&img, x - w - 1, row, x + w + 1, row, rgb(0x152e30));
        ImageDrawLine(&img, x - w, row, x, row, rgb(h % 5 == 0 ? 0x44835c : 0x27614c));
    }
}

// The two keeps share masonry courses and the footprint of the four towers.
// Draw at the final texture resolution to keep arrow slits one pixel wide.
struct Fortress {
    Image &img;
    bool dark;
    unsigned ink = dark ? 0x160f2b : 0x282239;
    unsigned deep = dark ? 0x282143 : 0x5f627d;
    unsigned shade = dark ? 0x383366 : 0x8895ad;
    unsigned stone = dark ? 0x4d4c87 : 0xb4c1cb;
    unsigned light = dark ? 0x7072b7 : 0xe4e5d8;
    unsigned white = dark ? 0x98a6db : 0xfff6dc;
    unsigned trim = dark ? 0xa564e4 : 0xe78b30;
    unsigned gold = dark ? 0xff83e9 : 0xffdd62;

    void box(int x, int y, int w, int h, unsigned fill) {
        ImageDrawRectangle(&img, x, y, w, h, rgb(fill));
    }

    void masonry(int x, int y, int w, int h) {
        box(x - 1, y - 1, w + 2, h + 2, ink);
        box(x, y, w, h, stone);
        for (int v = 0; v < h; v += 4) {
            for (int u = 0; u < w; ++u) {
                int col = u + (v % 8 ? 4 : 0);
                bool shadow = u >= w - 4 || v + 4 >= h;
                if (col % 8 != 0) {
                    unsigned c = (col / 8 + v / 4) % 3 ? light : stone;
                    box(x + u, y + v, 1, std::min(3, h - v), shadow ? shade : c);
                    if (u < 3) box(x + u, y + v, 1, 1, white);
                }
            }
        }
        box(x, y, w, 2, shade);
        box(x + w - 2, y, 2, h, deep);
        box(x, y + h - 2, w, 2, deep);
    }

    void merlon(int x, int y) {
        box(x - 1, y - 1, 7, 7, ink);
        box(x, y, 5, 2, white);
        box(x, y + 2, 5, 4, stone);
        box(x, y + 2, 3, 3, light);
        box(x + 4, y + 2, 1, 4, shade);
        if (dark) {
            for (int j = 0; j < 8; ++j) {
                int r = j / 3;
                box(x + 1 - r, y + j - 8, 2 * r + 3, 1, ink);
                box(x + 2 - r, y + j - 8, r + 1, 1, j < 2 ? gold : light);
            }
        }
    }

    void slit(int x, int y) {
        box(x - 2, y, 5, 10, shade);
        box(x - 2, y + 1, 4, 8, ink);
        box(x - 1, y, 2, 8, ink);
        box(x - 1, y + 3, 2, 5, dark ? 0xdc32ea : 0xe3762b);
        box(x - 1, y + 5, 1, 3, dark ? 0xffb6fe : 0xffef8f);
        box(x - 2, y + 10, 5, 1, white);
    }

    void roof(int cx, int y, int w, int h) {
        for (int j = 0; j < h; ++j) {
            int r = 1 + (w - 1) * (dark ? j * (j + h) : j) / (dark ? 2 * h * h : h);
            int ridge = r / 2;
            int edge = r < 3 ? 1 : 2;
            box(cx - r - edge, y + j, 2 * (r + edge), 2, ink);
            box(cx - r, y + j, 2 * r, 1, dark ? 0x382266 : 0x1c437f);
            box(cx - r, y + j, r + ridge, 1, dark ? 0x643791 : 0x217cc5);
            box(cx - r, y + j, r - ridge, 1, dark ? 0x945bc3 : 0x4ab9ec);
            box(cx - ridge - 1, y + j, 1, 1, dark ? 0xfb85ef : 0x9ef9ff);
            if (r > 1 && j % 5 == 4) box(cx - r + 1, y + j, 2 * r - 2, 1, dark ? 0x482575 : 0x275aa2);
        }
        if (dark) {
            box(cx - 1, y - 1, 2, 3, gold);
            box(cx - 2, y + 2, 4, 1, trim);
        }
        box(cx - w - 1, y + h, 2 * w + 2, 4, ink);
        box(cx - w, y + h + 1, 2 * w, 2, trim);
        box(cx - w, y + h + 1, 2 * w - 5, 1, gold);
    }

    void tower(int x, int y, bool front) {
        masonry(x - 10, y + 12, 20, 24);
        masonry(x - 11, y + 33, 22, 5);
        box(x - 12, y + 32, 24, 2, deep);
        box(x - 11, y + 33, 22, 1, light);
        // Crenellations on both lips of a walkable parapet.
        box(x - 12, y + 2, 24, 16, ink);
        box(x - 11, y + 3, 22, 13, shade);
        for (int dx : {-10, -2, 6}) merlon(x + dx, y);
        box(x - 9, y + 6, 18, 6, deep);
        for (int dx : {-11, 6}) merlon(x + dx, y + 5);
        box(x - 12, y + 13, 24, 4, ink);
        box(x - 11, y + 14, 22, 2, light);
        for (int dx : {-10, -2, 6}) merlon(x + dx, y + 9);
        box(x - 11, y + 15, 22, 1, trim);
        box(x - 11, y + 15, 12, 1, gold);
        if (dark) roof(x, y - 11, 8, 17);
        for (int dx : {-6, 5}) slit(x + dx, y + 19);
        if (front && !dark) {
            stamp(img, x - 3, y + 17, {
                "YYooooo", "BBCCCCc", "BCCYCCc", "BCYYYcc", "BCCYccc",
                "BCCYccc", "BCCYccc", "BCCYccc", "BCCYccc", "BCCYccc",
                "BCCCCcc", "CCCCccb", "CCCcccb", "CCccbbb", "coooggc",
                ".cogob", "..cob", "...b"});
        } else if (front) {
            flame(x, y + 25);
        }
    }

    void flame(int x, int y) {
        constexpr std::string_view fire[] = {
            "....1..", "...11..", "...12..", ".1.121.", ".12121.", ".122121",
            "1222321", "1223321", "1233321", ".23332.", "..232.."};
        for (int v = 0; v < 11; ++v) {
            for (int u = 0; u < 7; ++u) {
                char c = fire[v][u];
                if (c == '.') continue;
                unsigned color = dark ? (c == '1' ? 0xb52add : c == '2' ? 0xff61e6 : 0xffddfc)
                                      : (c == '1' ? 0xcb4926 : c == '2' ? 0xff9926 : 0xfff37f);
                box(x + u - 3, y + v - 10, 1, 1, color);
            }
        }
        box(x - 4, y, 9, 3, ink);
        box(x - 3, y, 7, 1, trim);
        box(x - 2, y + 3, 5, 2, ink);
        box(x - 1, y + 4, 3, 4, ink);
    }

    void gate() {
        masonry(19, 61, 58, 29);
        box(19, 63, 58, 4, deep);
        box(19, 64, 58, 1, light);
        for (int x = 25; x < 70; x += 8) merlon(x, 58);
        for (int x : {29, 66}) flame(x, 77);
        // A round arch for the oak doors, a vaulted opening for the rift.
        for (int v = 0; v < 30; ++v) {
            int r = dark ? std::min(14, v + 1) : (v < 14 ? int(std::sqrt(196 - (13 - v) * (13 - v))) : 14);
            int y = 62 + v;
            box(47 - r, y, 2 * r + 2, 1, ink);
            for (int u = -r; u < r; ++u) {
                int d = r - (u < 0 ? -1 - u : u);
                unsigned c = deep;
                if (d <= 4) c = (v % 5 == 4) ? deep : (u < 0 ? white : stone);
                else if (d == 5) c = ink;
                else if (!dark) {
                    c = (u + 12) % 3 == 0 ? 0x5c3034 : ((u + 12) % 3 == 1) ? 0xbc6434 : 0x924531;
                    if (v == 14 || v == 23 || u == -1 || u == 0) c = ink;
                    if (v == 15 || v == 24) c = (u % 3 == 0) ? trim : deep;
                } else {
                    if (d == 6) c = 0x932acf;
                    else if (d == 7) c = 0xff99e8;
                    else if (d == 8) c = 0xe856fc;
                    else if (d < 11 || v > 26) c = 0x901ed6;
                    else c = 0x4c118d;
                }
                box(48 + u, y, 1, 1, c);
            }
        }
        if (dark) {
            for (int i = -5; i <= 5; ++i) {
                int w = (5 - std::abs(i)) / 2;
                box(47 - w, 82 + i, 2 * w + 2, 1, 0xff72fe);
                if (w) box(47 - w + 1, 82 + i, 2 * w, 1, 0xffdcff);
            }
        } else {
            for (int x : {44, 51}) stamp(img, x - 1, 81, {"oYo", "o.o", "ogo"});
            stamp(img, 42, 55, {
                "YYooooooooog", "YBBCCCCCCcco", "oBCYYCCYYcco", "oBCYYCCYYcco",
                "oBCYYYYYYcco", "oBCYYYYYYcco", "oBCCYYYYccco", ".oCCcYYccco",
                ".oCCCYYccco", "..oCCCCcco", "...ooccoo", ".....gg"});
        }
        for (int i = 0; i < 2; ++i) {
            int w = 12 + 3 * i;
            box(47 - w, 90 + 2 * i, 2 * w + 2, 3, ink);
            box(48 - w, 90 + 2 * i, 2 * w, 1, light);
            box(48 - w, 91 + 2 * i, 2 * w, 1, shade);
        }
    }

    void draw() {
        ImageResizeCanvas(&img, 96, 96, 0, 0, BLANK);
        masonry(8, 25, 80, 55);
        box(15, 28, 66, 45, deep);
        for (int x : {8, 83})
            for (int y : {43, 50, 57}) merlon(x, y);
        for (int x : {16, 80}) tower(x, 15, false);
        masonry(30, 36, 36, 26);
        for (int x : {36, 47, 59}) slit(x, 44);
        if (dark) {
            roof(36, 12, 10, 22);
            roof(60, 12, 10, 22);
            roof(48, 2, 15, 34);
        } else {
            for (int x : {15, 79}) {
                stamp(img, x, 5, {
                    "Y", "oBBCCCCC", "oBCCCcccbb", "oBCYYCCCc", "oCCYYCCc", "oCCCCCccc",
                    "ocbbbbbccb", "o", "o", "o"});
            }
            stamp(img, 46, 1, {
                ".Y", "YoogBBBBBBBBCC", ".ogBBCCCCCCCCcccccBBBCC", ".ogBCCYYYCCCCccCCCCCcccc",
                ".ogBCYYYYYCCCccCCCCCccb", ".ogBCCYYYCCCCccCCCCccb", ".ogCCCYYYCCCcccCCCCcb",
                ".ogCCCCYCCCCcccCCCcccb", ".ogCCCCCCCcccbbcccccbbb", ".ogcccbbbbbb...bbbbbbbbb",
                ".og", ".og", ".og", ".og", ".ot"});
            roof(48, 15, 21, 21);
        }
        gate();
        for (int x : {13, 83}) tower(x, 54, true);
    }
};

void keep(Image &img) { Fortress{img, false}.draw(); }
void portal(Image &img) { Fortress{img, true}.draw(); }
} // namespace

Image makePlaceholder(std::string_view key) {
    if(key.starts_with("cover.")){
        Image img=GenImageColor(32,32,BLANK);
        if(key=="cover.bush"){
            for(int i:{1,0,2}){
                int x=8+i*8,y=i==1?13:19;
                ImageDrawCircle(&img,x,y,7,rgb(0x173d37));
                ImageDrawCircle(&img,x-1,y-2,5,rgb(0x417446));
                ImageDrawRectangle(&img,x-3,y-6,4,2,rgb(0xa0bd55));
                ImageDrawRectangle(&img,x+2,y-2,2,2,rgb(0xe88b4f));
            }
        }else if(key=="cover.rock"){
            for(int i=0;i<3;++i){
                int x=5+i*7,y=9+i*5;
                stamp(img,x,y,{"...SSSSS","..WSSSSSs",".SSSsssssS","SSsssssSSsk","SsssssSsskk","sssssSskkkk","sssssskkk","kkkkkkk"});
            }
        }else{
            for(int i=0;i<3;++i)
                for(int j=0;j<3-i;++j) stamp(img,4+i*8,20-j*6,{"SSSSSSS","Ssssssk","ssssssk","ssksssk","kkkkkkk"});
            ImageDrawRectangle(&img,4,8,8,2,rgb(0x9bad59));
        }
        return img;
    }
    if (key.starts_with("unit.") || key.starts_with("monster.") || key == "node.mine" ||
        key == "tile.forest.canopy" || key == "tile.mountain.cliff") {
        Image img = GenImageColor(32, 32, BLANK);
        if (key == "unit.sword" || key == "unit.archer" || key == "unit.miner")
            soldier(img, key);
        else if (key == "monster.grunt" || key == "monster.shaman")
            fiend(img, key == "monster.shaman");
        else if (key == "node.mine")
            mine(img);
        else if (key == "tile.forest.canopy")
            canopy(img);
        else if (key == "tile.mountain.cliff")
            cliff(img);
        else
            ImageDrawRectangle(&img, 4, 4, 24, 24, MAGENTA);
        return img;
    }
    const bool lake = key == "tile.lake";
    const bool building = key.starts_with("building.");
    Image img = GenImageColor(32, 32, building ? BLANK : rgb(lake ? 0x20516f : 0x405743));
    if (building) {
        if (key == "building.keep")
            keep(img);
        else if (key == "building.portal")
            portal(img);
        else
            ImageDrawRectangle(&img, 4, 4, 24, 24, MAGENTA);
        ImageResizeNN(&img, 96, 96);
        return img;
    }
    for (int i = 0; i < 49; ++i) {
        int x = (i * 17 + i * i * 3) % 32, y = (i * 7 + 3) % 32;
        ImageDrawRectangle(&img, x, y, lake ? 3 + i % 5 : 1 + i % 3, 1,
                           rgb(lake ? (i % 4 ? 0x24617a : 0x68bbbe) : (i % 3 ? 0x344338 : 0x798552)));
    }
    if (key == "tile.forest") {
        pine(img, 7, 20, 15);
        pine(img, 23, 24, 18);
        pine(img, 13, 31, 21);
    } else if (key == "tile.mountain") {
        for (int i = 0; i < 26; ++i) {
            const int w = (i + 1) / 2, x = 16 - i / 7;
            ImageDrawLine(&img, 15 - w, i + 3, 17 + w, i + 3, rgb(0x212337));
            ImageDrawLine(&img, 16 - w, i + 3, 16 + w, i + 3, rgb(i < 7 ? 0x9092a3 : 0x393850));
            ImageDrawLine(&img, 16 - w, i + 3, x + i % 3, i + 3, rgb(i < 9 ? 0xd3d5ce : 0x787992));
            if (i > 12) ImageDrawPixel(&img, x - i / 4, i + 3, rgb(0xaca6ac));
        }
    } else if (!lake && key != "tile.plains") {
        ImageDrawRectangle(&img, 0, 0, 16, 16, MAGENTA);
        ImageDrawRectangle(&img, 16, 16, 16, 16, MAGENTA);
    }
    return img;
}
} // namespace kingdom
