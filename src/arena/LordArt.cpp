// The bosses act out what they do: a stride, two kinds of attack, a rush, exhaustion and a roar.
// Their sheets are large, so only those of the bosses on the field are kept in memory.
#include "arena/Art.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <set>

namespace arena {
namespace {
enum Row { Move, Blow, Call, Rushing, Rest };
struct Cell {
    int row, frame;
};
// What the boss is doing, as one cell of its sheet.
Cell act(const Run &r, const Enemy &e) {
    const int row = e.bodily ? Blow : Call;
    if (e.role) // Decoys and the second body only walk and charge.
        return e.cast > 0 ? Cell{Rushing, std::clamp(int(3 * (1 - e.cast / Run::chargeCast)), 0, 2)}
               : e.charge > 0 ? Cell{Rushing, 3 + int(e.age * 14) % 5} : Cell{Move, int(e.age * 8) % 8};
    if (e.shift > 0) return {Rest, 4 + int(e.age * 12) % 4};
    if (e.tired > 0 || e.daze > 0) return {Rest, int(e.age * 5) % 4};
    if ((r.dragon.move==Run::Dragon::Dive || r.dragon.move==Run::Dragon::Fly) &&
        r.dragon.shadow==(e.role==Enemy::ShadowDragon))
        return {Rushing,e.tell>0 ? 1 : 3+int(e.age*16)%5};
    if (r.sand.move==Run::Scorpion::Crab) return {Rushing,e.tell>0 ? 1 : 3+int(e.age*15)%5};
    if (r.reaper.move==Run::Reaper::Dash) return {Rushing,e.tell>0 ? std::clamp(int(3*(1-e.tell/e.tellSpan)),0,2) : 3+int(e.age*14)%5};
    if (e.cast > 0) return {Rushing, std::clamp(int(3 * (1 - e.cast / Run::rushCast)), 0, 2)};
    if (e.charge > 0) return {Rushing, 3 + int(e.age * 14) % 5};
    if (e.hop > 0) return {Blow, e.hop < .14f ? 5 : 4}; // Falls with the blow ready.
    if (r.sea.active(Skill::Trident))
        return {Blow, r.sea.spearAge < r.sea.wind ? 4 : r.sea.spearAge < r.sea.tether() ? 6 : 7};
    if (r.sea.active(Skill::Spiral) || r.sea.active(Skill::Flood) || r.sea.active(Skill::Maelstrom))
        return {Call, 3 + int(e.age*8)%2};
    if (e.guard > 0) return {Call, 3 + int(e.age * 6) % 2};
    if (e.tell > 0) { // The wind-up ends when the last sign shows, however long it holds the pose.
        const float k = (e.tellSpan - e.tell) / std::max(.1f, e.tellSpan - .25f);
        return {row, k < 1 ? int(3 * k) : 3 + int(e.age * 16) % 2};
    }
    if (e.swing > 0) return {Blow, std::min(4, int(5 * (1 - e.swing / e.swingSpan)))};
    if (e.strike > 0) {
        const float gone = e.strikeSpan - e.strike;
        const bool again = gone > .3f && std::fmod(gone, .6f) < .15f; // A long attack keeps striking.
        return {row, gone < .12f || again ? 5 : e.strike < .15f ? 7 : 6};
    }
    const float pace = r.bossOf(e).speed / 11;
    return {Move, int(e.age * pace) % 8};
}
} // namespace

// Eye sockets relative to the sole, sampled from death_pose in draw_lords.py.
// Night permits only movement and the throw. Follow its backswing and follow-through.
void Art::reaperEyes(const Run &r,const Enemy &e) const {
    struct Eyes { Vec left, right; };
    constexpr Eyes sockets[][8]{
        {{{3,-126},{17,-125}},{{4,-123},{18,-122}},{{4,-122},{18,-121}},{{4,-125},{18,-124}},
         {{3,-129},{17,-128}},{{3,-132},{17,-131}},{{2,-132},{16,-131}},{{3,-130},{17,-129}}},
        {{{0,-129},{14,-129}},{{-9,-136},{5,-137}},{{-14,-140},{0,-141}},{{-15,-140},{-1,-142}},
         {{-15,-140},{-1,-142}},{{43,-105},{57,-101}},{{39,-107},{53,-104}},{{21,-117},{35,-115}}}
    };
    const Cell pose=act(r,e);
    const auto &eyes=sockets[pose.row==Blow][pose.frame];
    const float foot=e.y+std::min(84.f,foeHeight(r,e)*.36f);
    for (Vec eye:{eyes.left,eyes.right}) {
        const int x=int(e.x+(e.faceLeft ? -2 : 2)*eye.x), y=int(foot+2*eye.y);
        DrawCircleGradient(x,y,14,Fade(rgb(0xef425b),.7f),BLANK);
        DrawEllipse(x,y,6,4,rgb(0xff4055));
        DrawEllipse(x,y,3,2,rgb(0xffeee2));
    }
}

void Art::summon(const Run &r) {
    std::set<std::string> here;
    for (const auto &e : r.enemies)
        if (e.kind == Kind::Boss || e.role == Enemy::Second) {
            here.insert(foeKey(r, e));
            if (e.kind == Kind::Boss && !r.bossOf(e).twin.empty()) here.insert(r.bossOf(e).twin);
        }
    if (here.empty()) return; // They stay until another boss comes, for a second try.
    std::erase_if(lords, [&](auto &entry) {
        if (here.contains(entry.first)) return false;
        for (auto &tex : entry.second)
            UnloadTexture(tex);
        return true;
    });
    for (const auto &key : here) {
        if (lords.contains(key) || !drawn(key)) continue;
        std::vector<Texture2D> sheets;
        for (int wounds = 0;; ++wounds) {
            std::ifstream f(lordDir / (key + "w" + std::to_string(wounds) + ".png"), std::ios::binary);
            if (!f) break;
            const std::vector<unsigned char> data{std::istreambuf_iterator<char>(f), {}};
            Image image = LoadImageFromMemory(".png", data.data(), int(data.size()));
            if (!image.data) break;
            Texture2D tex = LoadTextureFromImage(image);
            UnloadImage(image);
            if (!tex.id) break;
            SetTextureFilter(tex, TEXTURE_FILTER_POINT);
            sheets.push_back(tex);
        }
        if (!sheets.empty()) lords.emplace(key, std::move(sheets));
    }
}

void Art::lord(const std::string &key, const Run &r, const Enemy &e, Vector2 feet, float zoom, float squash, Color tint) const {
    if (key=="boss8") {
        using S=Run::Slime;
        const auto &s=r.slime;
        if (s.move==S::Split && s.age>=s.tell) {
            draw("jellyleft",{e.x,e.y},302,int(e.age*9),e.faceLeft,tint);
            return;
        }
        if (s.move==S::Slide || s.move==S::Press || s.move==S::Stretch) {
            const int frame=std::clamp(int(4*s.age/s.tell),0,3);
            const float rise=s.move==S::Press ? std::max(0.f,std::sin(PI*(s.tell-s.age)/.3f))*(s.tell-s.age<.3f ? 120 : 0) : 0;
            draw(s.move==S::Stretch ? "jellylong" : "jellyflat",{e.x,e.y-rise},432,frame,e.faceLeft,tint);
            return;
        }
        if (s.previous==S::Stretch && e.tired>0) feet.x+=std::sin(e.age*63)*8*e.tired;
    }
    if (!e.role && r.sand.tail>0 && !r.sand.diving && has("scarabbody")) {
        draw("scarabbody",{feet.x,feet.y-89*zoom},206*zoom,int(e.age*12),e.faceLeft,tint);
        return;
    }
    const auto &q=r.queen;
    if (!e.role && (q.passes || q.rise>0) && has("seafin")) {
        if (q.rise>0)
            draw("searise",{e.x,e.y-90},300,std::clamp(int(4*(1-q.rise/.26f)),0,3),e.faceLeft,tint);
        else if (q.warning>.19f && (q.wind>.6f))
            draw("seadive",{e.x,e.y-90},300,std::clamp(int((.45f-q.warning)*16),0,3),e.faceLeft,tint);
        else draw("seafin",{e.x,e.y-18},126,int(e.age*18),q.end.x<q.start.x,tint);
        return;
    }
    if (r.queen.slide>0 && !e.role && has("seaslide")) {
        const float angle=r.queen.angle+r.queen.turn*(1-r.queen.slide/.8f);
        draw("seaslide",{feet.x,feet.y-118},360,int(e.age*15),std::sin(angle)*r.queen.turn>0,tint);
        return;
    }
    if (!e.role && r.reaper.skill==Run::Reaper::Hunt && has("deathfree")) {
        const bool casting=e.tell>0 || e.strike>0;
        const int frame=e.tell>0 ? int(5*(1-e.tell/e.tellSpan)) :
                        e.strike>0 ? 5+int(3*(1-e.strike/e.strikeSpan)) : int(e.age*8);
        draw(casting ? "deathcall" : "deathfree",{feet.x,feet.y-104*zoom},232*zoom,frame,e.faceLeft,tint);
        return;
    }
    const auto &sheets = lords.at(key);
    // Each health bar lost shows. Copies and the second body look like their lord.
    const Enemy *self = e.role ? r.boss() : &e;
    const int bars = self ? int(r.bossOf(*self).phases.size()) : 1, worn = self ? self->wrath * int(sheets.size()) / std::max(1, bars) : 0;
    const Texture2D &tex = sheets[std::size_t(std::clamp(worn, 0, int(sheets.size()) - 1))];
    const Cell cell = act(r, e);
    const bool filling = !e.role && (r.queen.move==Run::Queen::Jet || r.queen.move==Run::Queen::Bubbles);
    const float w = float(tex.width) / lordCols, h = float(tex.height) / lordRows;
    if (key=="boss5" && r.sun.move==Run::BlackSun::Glide && e.strike>0) {
        DrawTexturePro(tex,{w*cell.frame,h*cell.row,e.faceLeft ? -w : w,h},
                       {feet.x,feet.y,w*zoom,h*zoom*squash},{w*zoom/2,(h-lordSole)*zoom*squash},
                       r.sun.zones.front().turn>0 ? 19.f : -19.f,tint);
        return;
    }
    if (r.sand.diving && !e.role) {
        const float age=r.sand.age*r.sand.pace;
        const float span=r.sand.move==Run::Scorpion::Shift ? 1.5f : r.sand.duration*r.sand.pace;
        const float amount=std::clamp(std::min(age,span-age)/.4f,0.f,1.f);
        const float visible=(h-lordSole)*(1-amount);
        if (visible>1) {
            Texture2D sheet=tex;
            float col=float(cell.frame), row=float(cell.row);
            if (r.sand.tail>0 && has("scarabbody")) {
                sheet=images.at("scarabbody").tex;
                row=0;
            }
            DrawTexturePro(sheet,{w*col,h*row,e.faceLeft ? -w : w,visible},
                           {feet.x-w*zoom/2,e.y+52-visible*zoom,w*zoom,visible*zoom},{},0,tint);
        }
        draw("scarmound",{e.x,e.y-9},198,int(e.age*15));
        return;
    }
    DrawTexturePro(tex, {w * float(cell.frame), h * float(cell.row), e.faceLeft ? -w : w, h},
                   {std::round(feet.x - w * zoom / 2), std::round(feet.y - (h - lordSole) * zoom * squash), w * zoom, h * zoom * squash}, {}, 0, tint);
    if (filling) {
        const float k=std::clamp(1-e.tell/e.tellSpan,0.f,1.f);
        for (int side:{-1,1}) {
            const int x=int(feet.x+(e.faceLeft ? -1 : 1)*(10-6*k)+side*29);
            const int y=int(feet.y-213-40*k);
            DrawCircleGradient(x,y,24,Fade(Color{127,255,241,255},.65f+.35f*k),BLANK);
            DrawCircle(x,y,5+5*k,Color{205,255,253,255});
        }
    }
}
} // namespace arena
