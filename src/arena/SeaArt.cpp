#include "SeaArt.hpp"
#include <raylib.h>
#include <algorithm>
#include <cmath>

namespace arena {
namespace {
constexpr Color ink{9,13,38,255}, deep{22,48,95,255}, teal{19,132,151,255}, surf{56,220,214,255},
                foam{201,255,237,255}, violet{171,98,230,255}, amber{255,181,61,255};
Vector2 pixel(float x,float y) { return {2*std::round(x*.5f),2*std::round(y*.5f)}; }
void dash(Vector2 a, Vector2 b, float w, Color col) {
    DrawLineEx(a,b,w+4,ink);
    DrawLineEx(a,b,w,col);
}
void ripple(float x, float y, float radius, float t) {
    DrawEllipse(int(x),int(y),radius,radius*.34f,Fade(deep,.8f));
    for (int j=0;j<20;++j) {
        float a=j*.31416f+t*1.4f;
        Vector2 p=pixel(x+radius*std::cos(a),y+.34f*radius*std::sin(a));
        DrawRectangle(int(p.x)-4,int(p.y),8,3,j%3 ? surf : foam);
    }
}
void arm(float x,float y,float t,float rise,float snap,float side) {
    for (int i=0;i<=25;++i) {
        const float u=i/25.f, w=16-13*u;
        const float bend=std::sin(5*u+t*2)*13 + u*u*40;
        Vector2 p=pixel(x+side*(bend*rise+snap*u*69), y-rise*(u*135-49*u*u*u*u)*(1-snap*.74f));
        DrawRectangle(int(p.x-w)-2,int(p.y-w)-2,int(2*w)+5,int(2*w)+5,ink);
        DrawRectangle(int(p.x-w),int(p.y-w),int(2*w)+1,int(2*w)+1,deep);
        DrawRectangle(int(p.x-w),int(p.y-w),int(w*.7f)+1,int(2*w),teal);
        DrawRectangle(int(p.x-w),int(p.y-w),3,int(w),surf);
        if (i%3==0) {
            DrawCircleV({p.x+side*w*.42f,p.y},w*.54f,violet);
            DrawCircleV({p.x+side*w*.42f,p.y},w*.29f,ink);
        }
    }
}
void spear(Vector2 head, float a) {
    auto at=[&](float along,float offset) {
        return pixel(head.x+along*std::cos(a)-offset*std::sin(a),head.y+along*std::sin(a)+offset*std::cos(a));
    };
    dash(at(-79,0),at(-16,0),6,teal);
    dash(at(-29,-14),at(-29,14),5,amber);
    for (int i=-1;i<=1;++i) {
        float h=i ? -9.f : 0;
        dash(at(-29,14*i),at(h,14*i),4,amber);
        DrawLineEx(at(-20,14*i),at(h,14*i),2,foam);
    }
    DrawPoly(at(-29,0),4,7,0,surf);
}
}
void seaArm(const Enemy &e,float t) {
    const float snap=std::max(0.f,1-std::abs(e.cooldown-.64f)*6);
    ripple(e.x,e.y+10,37,t);
    arm(e.x,e.y+11,t,std::clamp(e.age*5,0.f,1.f),snap,e.heading.x<0 ? -1.f : 1.f);
    if (e.flash>0) DrawRing({e.x,e.y},21,25,0,360,20,foam);
}
void seaFloor(const Run &r,float t) {
    const auto &s=r.sea;
    if (s.span<=0) return;
    const auto &a=r.arena;
    if (s.active(Skill::Arms) && s.age<.72f)
        for (auto p:s.sites) ripple(p.x,p.y,48-s.age*25,t);
    if (s.active(Skill::Tide)) {
        const float x=s.wall(), gate=s.gap;
        const float from=a.x-a.radius,to=a.x+a.radius;
        for (int sign:{-1,1}) {
            const float y=gate+sign*Run::Sea::gapHalf;
            dash({from,y},{to,y},2,surf);
            for (float k=from;k<to;k+=70) {
                DrawTriangle({k,y+sign*16},{k-7*sign,y+sign*28},{k+7*sign,y+sign*28},foam);
            }
        }
        for (float y=a.y-a.radius;y<a.y+a.radius;y+=8) {
            if (std::abs(y-gate)<Run::Sea::gapHalf || std::hypot(x-a.x,y-a.y)>a.radius+8) continue;
            float offset=5*std::sin(y*.077f+t*8);
            DrawRectangle(int(x)-23,int(y),46,8,ink);
            DrawRectangle(int(x)-20,int(y),40,8,deep);
            DrawRectangle(int(x+offset)-13,int(y),26,8,teal);
            DrawRectangle(int(x+offset)-4,int(y),12,8,surf);
            DrawRectangle(int(x+offset*2),int(y),6,6,foam);
            DrawRectangle(int(x-36*s.direction+offset*2),int(y),4,4,surf);
        }
    }
    if (s.active(Skill::Maelstrom)) {
        for (int j=0;j<6;++j) {
            for (int i=0;i<49;++i) {
                float a0=j*PI/3 + i*.058f - t*3, distance=88+i*7;
                auto p=pixel(s.origin.x+distance*std::cos(a0),s.origin.y+distance*std::sin(a0));
                DrawRectangle(int(p.x),int(p.y),i<20?10:6,5,Fade(i%5?surf:foam,.76f));
            }
        }
        DrawRing({s.origin.x,s.origin.y},86,90,0,360,64,s.age<.65f?amber:violet);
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
        for (int j=0;j<300;++j) {
            float angle=2.4f*j+t*.18f,dist=a.radius*std::sqrt(j/300.f);
            DrawRectangle(int(a.x+dist*std::cos(angle)),int(a.y+dist*std::sin(angle)),12,3,Fade(surf,.52f));
        }
        for (int j=s.sunk();j<3;++j) {
            auto [x,y]=s.sites[j];
            const float radius=Run::Sea::island;
            DrawCircleV({x,y},radius,ink);
            DrawCircleV({x,y},radius-5,{108,79,60,255});
            for (int k=0;k<34;++k) {
                float h=std::sqrt(k/34.f)*(radius-18);
                DrawPoly(pixel(x+h*std::cos(k*2.4f),y+h*std::sin(k*2.4f)),6,13,k*17.f,
                         k%2?Color{140,107,78,255}:Color{86,63,57,255});
            }
            const bool sinking=j==s.sunk();
            DrawRing({x,y},radius-5,radius,0,360,48,sinking?amber:surf);
            DrawRing({x,y},radius-11,radius-7,-90,270-360*progress,48,foam);
            if (sinking) for (int k=0;k<15;++k)
                DrawCircleLines(int(x+60*std::sin(k*4.f)),int(y+54-std::fmod(t*75+k*17,113.f)),3+k%5,foam);
        }
    }
}
void seaSpray(const Run &r,float t) {
    const auto &s=r.sea;
    if (s.active(Skill::Trident)) {
        const float k=std::clamp(std::min(s.age/.68f,(s.span-s.age)/.35f),0.f,1.f);
        const float dx=s.tip.x-s.origin.x,dy=s.tip.y-s.origin.y;
        spear({s.origin.x+dx*k,s.origin.y+dy*k-200*k*(1-k)},k==1 ? 1.83f : std::atan2(dy,dx));
    }
    for (const auto &w:r.swings)
        if (w.style==Style::Abyss && w.half>3)
            for (int j=0;j<6;++j) {
                float a=j*PI/3+t;
                arm(w.x+118*std::cos(a),w.y+118*std::sin(a),t,1-w.remaining/w.duration,0,std::cos(a)<0?-1:1);
            }
}
} // namespace arena
