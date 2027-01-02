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
    else if (e.cooldown < .92f && e.cooldown > .33f) frame = 10 + int((.92f-e.cooldown)*8);
    draw("seaarm", {e.x+(left ? -34.f : 34.f), e.y-56}, 180, frame, left, e.flash>0 ? Color{255,178,168,255} : WHITE);
}

void Art::seaFloor(const Run &r, float t) const {
    const auto &s = r.sea;
    const auto &a = r.arena;
    const int beat = int(s.age*12);
    const auto &q=r.queen;
    const Color warning{255,83,39,255};
    for (const auto &w:q.wake)
        draw("seawake",{w.at.x,w.at.y},62,int(t*12),false,Fade(WHITE,std::min(.82f,w.life*2)));
    if (q.warning>0 && q.passes && q.delay<=0 && has("sealane")) {
        const auto tex=images.at("sealane").tex;
        const float angle=std::atan2(q.end.y-q.start.y,q.end.x-q.start.x);
        const float length=q.length();
        DrawLineEx({q.start.x,q.start.y},{q.end.x,q.end.y},110,Fade(warning,.16f));
        for (float d=0;d<length;d+=192) {
            float w=std::min(192.f,length-d);
            DrawTexturePro(tex,{96.f*(int(t*18)%8),0,w/2,54},
                           {q.start.x+d*std::cos(angle),q.start.y+d*std::sin(angle),w,120},
                           {0,60},angle*RAD2DEG,WHITE);
        }
        float u=1-q.warning/q.wind;
        draw("seafin",{q.start.x+(q.end.x-q.start.x)*u,q.start.y+(q.end.y-q.start.y)*u},
             68,int(t*20),q.end.x<q.start.x);
    }
    if (q.passes && q.travel>0)
        for (int j=1;j<6;++j) {
            auto at=q.fin(-.045f*j);
            draw("seawake",{at.x,at.y},78-j*6,int(t*16)+j,false,Fade(WHITE,1-j*.15f));
        }
    if (s.active(Skill::Spiral) && s.age<s.wind) {
        const int rays=s.shifting ? 8 : r.boss() && r.boss()->wrath==2 ? 6 : 5;
        for (int i=0;i<rays;++i) {
            float angle=s.curl+i*6.283185f/rays;
            dash({s.origin.x,s.origin.y},{s.origin.x+330*std::cos(angle),s.origin.y+330*std::sin(angle)},4,warning);
        }
    }
    if (s.active(Skill::Rain) && s.age<s.launch) {
        for (int j=0;j<Run::Sea::columns;++j) {
            float angle=s.column(j);
            Vector2 at{s.rainCenter.x+340*std::cos(angle),s.rainCenter.y+340*std::sin(angle)};
            if (std::hypot(at.x-a.x,at.y-a.y)>a.radius+8) continue;
            DrawRing(at,12,15,0,360,16,warning);
            draw("seacolumn",{at.x,at.y-5},32-14*(s.launch-s.age),beat+j);
        }
    }
    if (q.move==Run::Queen::Slide) {
        Vector2 last{};
        for (int j=0;j<=36;++j) {
            auto v=q.onArc(j*.8f/36);
            const float dx=v.x-a.x,dy=v.y-a.y;
            float k=std::min(1.f,(a.radius-50)/std::max(1.f,std::hypot(dx,dy)));
            Vector2 point{a.x+dx*k,a.y+dy*k};
            if (j) {
                DrawLineEx(last,point,100,Fade(warning,.17f));
                dash(last,point,5,warning);
            }
            if (j%6==0) draw("seaspray",point,34,int(t*14)+j/6);
            last=point;
        }
    }
    if (q.move==Run::Queen::Jet && r.boss()) {
        Vector2 start{r.boss()->x,r.boss()->y};
        Vector2 end{start.x+(2*a.radius)*std::cos(q.angle),start.y+(2*a.radius)*std::sin(q.angle)};
        DrawLineEx(start,end,24,Fade(surf,.32f));
        DrawLineEx(start,end,4,warning);
        DrawLineEx(start,end,2,foam);
    }
    if (s.active(Skill::Arms) && s.age<s.wind)
        for (auto p:s.sites) {
            draw("seaspray",{p.x,p.y-10},72,beat);
            DrawRing({p.x,p.y},27,30,0,360,24,warning);
        }
    if (s.active(Skill::Tide)) for (int i=0;i<s.walls;++i) {
        const float x=s.wall(0,i),gate=s.gate(i),dir=i%2 ? -s.direction : s.direction;
        const float age=s.age-i*Run::Sea::interval;
        if (age<0 || std::abs(x-a.x)>a.radius) continue;
        for (int sign:{-1,1}) {
            const float y=gate+sign*Run::Sea::gapHalf;
            if (age<s.wind) dash({x,y},{x+dir*180,y},3,warning);
            const float extent=std::sqrt(std::max(0.f,a.radius*a.radius-(x-a.x)*(x-a.x)));
            for (float dy=64; sign*(y-a.y)+dy-64 < extent; dy+=128)
                draw("seawave",{x-14*dir,y+sign*dy},128,beat,dir<0);
        }
    }
    if (s.active(Skill::Maelstrom)) {
        draw("seamaelstrom",{s.origin.x,s.origin.y},720,beat);
        DrawRing({s.origin.x,s.origin.y},87,90,0,360,64,s.age<s.wind?warning:foam);
    }
    if (s.active(Skill::Trident)) {
        Vector2 start{s.origin.x,s.origin.y},end{s.tip.x,s.tip.y};
        if (s.spearAge>=s.wind) {
            if (s.spearAge<s.tether()) DrawLineEx(start,end,100,Fade(warning,.22f));
            dash(start,end,5,s.spearAge<s.tether() ? warning : foam);
        }
        if (s.spearAge<s.wind) DrawRing(end,58,62,0,360,32,warning);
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
            draw("searock",{x,y},240,sinking ? 4+int(progress*4) : beat%4);
            DrawRing({x,y},radius-3,radius,0,360,64,sinking?amber:surf);
            if (sinking) DrawRing({x,y},radius-8,radius-5,-90,270-360*progress,64,foam);
        }
    }
}

void Art::seaSpray(const Run &r,float t) const {
    const auto &s=r.sea;
    const auto &q=r.queen;
    // Lay the halo under the bright core and under the hero, even in dense coils.
    for (const auto &shot:r.shots)
        if (shot.water!=Water::None)
            DrawCircleGradient(int(shot.x),int(shot.y),shot.water==Water::Coil ? 24.f : 31.f,{244,29,52,172},BLANK);
    for (const auto &shot:r.shots) {
        if (shot.water==Water::None) continue;
        const float x=shot.x,y=shot.y;
        const int frame=int(shot.age*15);
        if (shot.water==Water::Bubble) {
            const float tremor=shot.age>1.8f ? 3*std::sin(shot.age*86) : 0;
            draw("seabubble",{x+tremor,y},shot.radius*2.2f,frame);
            continue;
        }
        if (shot.water==Water::Column) {
            draw("seacolumn",{x,y-8},42,frame);
            continue;
        }
        const bool coil=shot.water==Water::Coil || shot.water==Water::Drop;
        const bool eel=shot.water==Water::Eel;
        const char *name=coil ? "seacoil" : eel ? "seaeel" : "seajet";
        if (!has(name)) continue;
        const auto [tex,n]=images.at(name);
        const float w=float(tex.width)/n,h=float(tex.height);
        const float turn=std::atan2(shot.vy,shot.vx)+(eel ? std::atan2(Run::flight(shot.style,shot.age).y,std::hypot(shot.vx,shot.vy)) : 0);
        const float z=shot.water==Water::Drop ? .9f : eel ? 1.4f : 1.f;
        DrawTexturePro(tex,{w*(frame%n),0,w,h},{x,y,w*z,h*z},{w*z/2,h*z/2},turn*RAD2DEG,WHITE);
    }
    if (s.active(Skill::Trident) && has("seaspear")) {
        const float k=std::min(1.f,s.spearAge/s.wind),u=k;
        Vec from=s.origin,to=s.tip;
        const float dx=to.x-from.x,dy=to.y-from.y;
        const auto tex=images.at("seaspear").tex;
        DrawTexturePro(tex,{96.f*(int(t*12)%8),0,96,44},
                       {from.x+dx*u,from.y+dy*u-(s.spearAge<s.wind ? 200*k*(1-k) : 0),192,88},
                       {188,44},k==1 ? 105.f : RAD2DEG*std::atan2(dy,dx),WHITE);
    }
    for (const auto &fx:r.effects)
        if (!fx.hostile && fx.style==Style::Abyss && fx.duration>0)
            draw("seaarm",{fx.x+34,fx.y-56},180,15+std::clamp(int(5*(1-fx.remaining/fx.duration)),0,4));
    for (const auto &w:r.swings)
        if (w.style==Style::Abyss && w.half>3)
            for (int j=0;j<6;++j) {
                float a=j*PI/3+t;
                draw("sealash",{w.x+136*std::cos(a),w.y+118*std::sin(a)-48},160,
                     std::min(7,int(8*(1-w.remaining/w.duration))),std::cos(a)<0);
            }
}
} // namespace arena
