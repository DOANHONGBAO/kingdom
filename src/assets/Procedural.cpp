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

void keep(Image &img) {
    ImageResizeCanvas(&img, 48, 48, 0, 0, BLANK);
    stamp(img, 22, 1, {
        ".Y", "YoogBBBBBCC", ".ogBCCCCCccCCCBCBB", ".ogCCYYCCccCCCcccccc",
        ".ogCYYYCCccCCCcccc", ".ogCCYYCcccccCccc", ".ogCCCCCcbbcccccCCC",
        ".ogccbbb...bbbccccc", ".ot.............bbb", ".ot"});
    stamp(img, 14, 10, {
        ".........Y", "........ogo", "........BCc", ".......BBCcb", "......BBCbccb",
        "......BCBCCcb", ".....BCBCCCccb", ".....BCCbccbcb", "....BCBCCbccbcb",
        "...BCBCCbccbcccb", "..BCBCCbccbccbccb", ".BCBCCbccbccbccbcb",
        "oYYoooooooooooogggg", ".SSWWWWSSSSSSSsss", "..sSsssssssssssk",
        "..WSSSSSWWSSssss", "..WS##SS##SS##ss", "..WS#oSS#YSS#oss", "..WS#YSS#YSS#Yss",
        "..SS##SS##SS##ss", "..SWWSSSSSSSssss", "..SSSSSSSsssssss", "..ssssssssssssss"});
    for (int x : {2, 31}) {
        stamp(img, x, 15, {
            ".......Y", "......oYo", ".......g", ".......B", "......BCC", ".....BBCCc",
            ".....BCBcc", "....BCBCccb", "...BCBCcbccb", "...BCCbccbcb", "..BCBCcbccbcc",
            ".BCBCcbccbcccb", "BCBCcbccbccbccb", "oYYoooooooooggg",
            ".WSSWWSSSSSsss", "..Ssssssssssk", "..WWSSSSSSsss", "..WSWS###Ssss",
            "..WSSS#YoSsss", "..WSWS#YoSSss", "..WSSS#ooSsss", "..SSSS###Ssss",
            "..WSWWSSSSsss", "..SssSSSWSSss", "..WWSSSSSSsss", ".WSSSSSSSSssss",
            ".oYYoooooooggg", ".SSSSSSSSsssss", "SSSssssssskkkkk", "ssskkkkkkkkkkkk"});
        stamp(img, x + 3, 38, {"Cccc", "CYYc", "CYYc", "CCcb", "C..b"});
    }
    // Gatehouse, portcullis and two braziers.
    stamp(img, 11, 30, {
        "WWW..WWW.........WWW..WWW", "WSS..WSS.........WSS..WSS",
        "WSSSSWSSSooYYYooSSWSSSWSS", "sssssssssggooogggssssssss",
        "SWWSSSSWWSSSSSSSWWSSSSSSs", "SSSWSsSSSWWWWWSSSSsSSSsss",
        "SWSSSSSSWW#####SSSSSSSSss", "SFFSsSSWS#g#g#g#SSSsSFFSs",
        "SYYSsSWS#g#g#g#g#SSsSYYSs", "SooSSSWS#########SSSSooSs",
        "SggSSSWS#tgg#ggt#SSSSggSs", "SSSSsSWS#ggt#ggg#SSsSSSss",
        "SSWSSSWS#ogo#ogo#SSSSSSss", "ssssssSs#tgt#tgt#Ssssssss",
        "kkkkkkkk#ttt#ttt#kkkkkkkk"});
    stamp(img, 20, 29, {"Yooooog", "oCBBBcg", "oCCYccg", ".oYYYo", "..oYo", "...g"});
    stamp(img, 16, 44, {".WWWSWWSSSSSss", "SSSSSSSSSSSssss", "sssksssksssksss"});
}

void portal(Image &img) {
    ImageResizeCanvas(&img, 48, 48, 0, 0, BLANK);
    // Paired horns curve around a pointed arch. Reflecting the same contour
    // keeps the two side pillars aligned to the vertical slit in the gate.
    auto mirrored = [&](int x, int y, Rows rows) {
        stamp(img, x, y, rows);
        int edge = x;
        for (auto row : rows) edge = std::max(edge, x + static_cast<int>(row.size()));
        for (int u = x - 1; u <= edge; ++u) {
            for (int v = y - 1; v <= y + static_cast<int>(rows.size()); ++v) {
                Color pixel = GetImageColor(img, u, v);
                if (pixel.a) ImageDrawPixel(&img, 47 - u, v, pixel);
            }
        }
    };
    mirrored(1, 2, {
        "....F", "....Fs", "....Fsk", "....Vsk", "....Vskk", "....vVkk", ".....Vskk",
        ".....VvkkkF", ".....vVvkkkF", "......VvvkkkF", "......vVvkkkkF", ".......vVvkkkkRF",
        "........vVvkkkkrRF", ".........vVvkkkkrRF", "..........vVvkkkkrR", "...........vVvkkkkr",
        "...........vVvkkkk", "............vVvkkk", ".............vvkk"});
    // Volcanic rock, incandescent rim, then the shaded interior.
    for (int y = 10; y < 42; ++y) {
        const int width = std::min(17, 2 + (y - 10) * 4 / 3);
        for (int x = 24 - width; x < 24 + width; ++x) {
            const int dx = x < 24 ? 23 - x : x - 24;
            const int depth = width - dx;
            const int fracture = (dx + y / 3) % 5;
            unsigned color = 0x270e26;
            if (depth == 1) color = 0x100e20;
            else if (depth < 6) color = fracture == 0 ? 0x613157 : 0x341f41;
            else if (depth == 6) color = 0x9d264a;
            else if (depth == 7) color = 0xff3257;
            else if (depth == 8) color = fracture < 2 ? 0xffdc7b : 0xff8452;
            else if (depth == 9) color = 0xee344e;
            else if (depth == 10 || y >= 39) color = 0xa91c46;
            else if (depth == 11 || y >= 37) color = 0x640f3a;
            ImageDrawPixel(&img, x, y, rgb(color));
        }
    }
    stamp(img, 18, 6, {
        "..s......s", "..sk....sk", "..Vv.oo.vV", "..vvoYYovv", "VVvoYWWYovVV", ".vvrFYYFrvv",
        ".vvvRFFRvvv", "..vvvRRvvv", "...svvvvs", "...s####s", "....s##s", "....s..s"});
    stamp(img, 17, 23, {
        "......FF", ".....FRRF", "....FRrrRF", "..RFFroorpFF", "RRFFro##orFFRR",
        ".RFooY##YooFR", "..oYYW##WYYo", ".RFooY##YooFR", "RRFFro##orFFRR",
        "..RFFroorpFF", "....FRrrRF", ".....FRRF", "......FF"});
    mirrored(1, 15, {
        "R", "RF", "vFR", "vVRk", "vVVkR", ".VvkkF", ".vVvkkR", ".vVvkkkR",
        "..VvkkkkF", "..vVvkkrRF", "..vVvkkkrRF", "...vVvkkkrRF", "...sVvkvkkRF",
        "...sVvkkvkrF", "..sVVvkkVvkrF", "..vVvkkkVvkrF", "..vvkkkRvkkRF", ".svvkkRFvkkRF",
        ".sVvkkFRvkkRF", ".svkkFRvkkRF", "sVvkkRvkkrRF", "svkkkkvkkRF", "VvkkkvvkkRF",
        "vvkkkvvkrRF", "vkkkvvvkrRF", "kkkvvvvkrRF", "kkvvvvvkrRF"});
    stamp(img, 10, 39, {
        "...rRFFoFFFoFFFFoFFFRFFRr", "..rRRFFRRFoRRFFRRFRFFRFRrr", ".vvrRRrrrRRRRrrrRRrrRrrRrvv",
        "vvvvvvvrrrvvvvvrrrvvvvrrvvvv", "kkkkkkkkrkkkkkkkrkkkkkrkkkkk"});
    for (int i = 0; i < 2; ++i) {
        int x = 7 - 4 * i, y = 43 + 2 * i;
        ImageDrawRectangle(&img, x - 1, y, 50 - 2 * x, 3, rgb(0x110c21));
        ImageDrawRectangle(&img, x, y, 48 - 2 * x, 1, rgb(i ? 0x673552 : 0xa13b58));
        for (int j = x + 4; j < 48 - x; j += 7)
            ImageDrawPixel(&img, j, y, rgb(0x29172d));
    }
}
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
