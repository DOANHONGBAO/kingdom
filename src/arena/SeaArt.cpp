#include "arena/Art.hpp"
#include <algorithm>
#include <cmath>

namespace arena {
namespace {
constexpr Color ink{9,13,38,255}, deep{22,48,95,255}, surf{56,220,214,255},
                foam{201,255,237,255}, amber{255,181,61,255};
void dash(Vector2 a, Vector2 b, float w, Color col) {
    DrawLineEx(a,b,w+4,ink);
    DrawLineEx(a,b,w,col);
}
}

void Art::seaArm(const Enemy &e, float t) const {
    const bool left = e.heading.x < 0;
    int frame = 4 + int(t*9)%6;
    if (e.age < .28f) frame = int(e.age*14);
    else if (e.cooldown < .93f && e.cooldown > .48f) frame = 10 + int((.93f-e.cooldown)*11);
    draw("seaarm", {e.x+(left ? -34.f : 34.f), e.y-56}, 180, frame, left, e.flash>0 ? Color{255,178,168,255} : WHITE);
}

void Art::seaFloor(const Run &r, float t) const {
    const auto &s = r.sea;
    const auto &a = r.arena;
    const int beat = int(s.age*12);
    if (s.active(Skill::Arms) && s.age<.72f)
        for (auto p:s.sites) draw("seaspray",{p.x,p.y-10},72,beat);
    if (s.active(Skill::Tide)) {
        const float x=s.wall(), gate=s.gap;
        const float from=a.x-a.radius,to=a.x+a.radius;
        for (int sign:{-1,1}) {
            const float y=gate+sign*Run::Sea::gapHalf;
            dash({from,y},{to,y},2,surf);
            for (float k=from;k<to;k+=70)
                DrawTriangle({k,y+sign*16},{k-7*sign,y+sign*28},{k+7*sign,y+sign*28},foam);
            // Tile outwards from the exact edges of the gate. The crest tracks the hit line.
            const float extent=std::sqrt(std::max(0.f,a.radius*a.radius-(x-a.x)*(x-a.x)));
            for (float dy=64; sign*(y-a.y)+dy-64 < extent; dy+=128)
                draw("seawave",{x-14*s.direction,y+sign*dy},128,beat,s.direction<0);
        }
    }
    if (s.active(Skill::Maelstrom)) {
        draw("seamaelstrom",{s.origin.x,s.origin.y},720,beat);
        DrawRing({s.origin.x,s.origin.y},87,90,0,360,64,s.age<.65f?amber:foam);
    }
    if (s.active(Skill::Trident)) {
        Vector2 start{s.origin.x,s.origin.y},end{s.tip.x,s.tip.y};
        DrawLineEx(start,end,50+2*r.player.radius,Fade(s.age<1.6f?surf:foam,.31f));
        dash(start,end,s.age<1.61f?3:11,s.age<1.61f?amber:foam);
        DrawRing(end,58,62,0,360,32,s.age<.68f?amber:surf);
    }
    if (s.active(Skill::Flood)) {
        const float progress=std::fmod(s.age,Run::Sea::pulse)/Run::Sea::pulse;
        DrawCircleV({a.x,a.y},a.radius,Fade(deep,.46f+.24f*progress));
        for (int j=0;j<24;++j) {
            float angle=2.4f*j+t*.06f,dist=(a.radius-60)*std::sqrt(j/24.f);
            draw("seaspray",{a.x+dist*std::cos(angle),a.y+dist*std::sin(angle)},55,beat+j,false,Fade(WHITE,.4f));
        }
        for (int j=s.sunk();j<3;++j) {
            auto [x,y]=s.sites[j];
            const float radius=Run::Sea::island;
            const bool sinking=j==s.sunk();
            draw("searock",{x,y},240,sinking ? 4+int(progress*5) : beat%4);
            DrawRing({x,y},radius-3,radius,0,360,64,sinking?amber:surf);
            if (sinking) DrawRing({x,y},radius-8,radius-5,-90,270-360*progress,64,foam);
        }
    }
}

void Art::seaSpray(const Run &r,float t) const {
    const auto &s=r.sea;
    if (s.active(Skill::Trident) && has("seaspear")) {
        const float k=std::clamp(std::min(s.age/.68f,(1.96f-s.age)/.35f),0.f,1.f);
        const float dx=s.tip.x-s.origin.x,dy=s.tip.y-s.origin.y;
        const auto tex=images.at("seaspear").tex;
        DrawTexturePro(tex,{96.f*(int(t*12)%4),0,96,44},
                       {s.origin.x+dx*k,s.origin.y+dy*k-200*k*(1-k),192,88},
                       {188,44},k==1 ? 105.f : RAD2DEG*std::atan2(dy,dx),WHITE);
    }
    for (const auto &fx:r.effects)
        if (!fx.hostile && fx.style==Style::Abyss && fx.duration>0)
            draw("seaarm",{fx.x+34,fx.y-56},180,15+std::clamp(int(5*(1-fx.remaining/fx.duration)),0,4));
    for (const auto &w:r.swings)
        if (w.style==Style::Abyss && w.half>3)
            for (int j=0;j<6;++j) {
                float a=j*PI/3+t;
                draw("seaarm",{w.x+136*std::cos(a),w.y+118*std::sin(a)-48},160,
                     std::min(12,int(13*(1-w.remaining/w.duration))),std::cos(a)<0);
            }
}
} // namespace arena
