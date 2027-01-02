#include "arena/Art.hpp"
#include <algorithm>
#include <cmath>

namespace arena {
void Art::scorpionSky(const Run &r,float t) const {
    using S=Run::Scorpion;
    const Enemy *e=r.boss();
    if (!e || r.bossOf(*e).style!=Style::Sand) return;
    const auto &q=r.sand;
    const int frame=int(t*14);
    const Color red=rgb(0xff5425), hot=rgb(0xffef9a), ink=rgb(0x390e18);
    auto sprite=[&](const char *key,Vec pos,float height,float angle,int i,float alpha=1.f) {
        if (!has(key)) return;
        const auto &[tex,n]=images.at(key);
        const float w=float(tex.width)/n,h=float(tex.height),width=height*w/h;
        DrawTexturePro(tex,{w*(i%n),0,w,h},{pos.x,pos.y,width,height},{width/2,height/2},
                       angle*RAD2DEG,Fade(WHITE,alpha));
    };
    auto line=[&](Vec a,Vec b,float wide,float alpha=1.f) {
        const float u=b.x-a.x,v=b.y-a.y,k=wide/std::max(1.f,std::hypot(u,v));
        DrawLineEx({a.x,a.y},{b.x,b.y},wide*2,Fade(red,.21f*alpha));
        for (float side:{-k,k}) {
            Vector2 x{a.x-v*side,a.y+u*side},y{b.x-v*side,b.y+u*side};
            DrawLineEx(x,y,5,Fade(ink,.8f*alpha));
            DrawLineEx(x,y,3,Fade(red,alpha));
        }
        for (int i=0;i<5;++i) {
            float f=std::fmod(.2f*i+t*.54f,1.f);
            DrawLineEx({a.x+u*f,a.y+v*f},{a.x+u*(f+.04f),a.y+v*(f+.04f)},3,Fade(hot,alpha));
        }
    };
    auto ring=[&](Vec a,float radius,float amount) {
        Vector2 c{a.x,a.y};
        DrawCircleV(c,radius,Fade(red,.16f));
        DrawRing(c,radius-4,radius+3,0,360,48,ink);
        DrawRing(c,radius-3,radius+1,0,360,48,red);
        DrawRing(c,radius-2,radius,-90,360*amount-90,48,hot);
    };
    if (q.move==S::Needles && e->tell>0) {
        const int half=std::hypot(e->x-r.player.x,e->y-r.player.y)>330 ? 2 : 1;
        for (int i=-half;i<=half;++i)
            sprite("scarneedle",{e->x+(e->faceLeft ? 96.f : -96.f)+i*25,e->y-220.f},
                   74,PI*.5f+i*.35f,frame);
    }
    if (q.move==S::Crab) {
        if (q.age<q.crabTell+.45f/q.pace) line(q.start,q.elbow,e->radius);
        line(q.elbow,q.end,e->radius);
        if (e->tell<=0) draw("scardust",{e->x,e->y+18},159,frame);
    }
    if (e->armor>0 && !q.diving) draw("scarshell",{e->x,e->y-50},260,frame,false,Fade(WHITE,.7f));
    for (const auto &v:q.traces) {
        const Vec a=v.from,b=v.to;
        const float f=std::clamp(1-v.wait/v.span,0.f,1.f);
        const bool ready=v.wait<=0;
        const float fade=std::clamp(1+v.wait/.26f,0.f,1.f);
        switch (v.kind) {
        case S::Needles:
            for (int i=0;i<4;++i) {
                const float angle=i*PI*.5f;
                Vec end{a.x+190*std::cos(angle),a.y+190*std::sin(angle)};
                if (ready) {
                    for (int j=0;j<3;++j)
                        sprite("scarray",{a.x+(end.x-a.x)*(j+.5f)/3,a.y+(end.y-a.y)*(j+.5f)/3},79,angle,frame+j,fade);
                } else line(a,end,18,v.wait>.5f ? .24f : 1.f);
            }
            if (!ready) {
                DrawCircleGradient(int(a.x),int(a.y),47,Fade(hot,f),BLANK);
                sprite("scarneedle",{a.x+2*std::sin(49*t),a.y-28},74,1.38f,frame);
            }
            break;
        case S::Sting:
            if (!ready) line(a,b,25);
            else {
                const float angle=std::atan2(b.y-a.y,b.x-a.x);
                for (float k:{.2f,.5f,.8f})
                    sprite("scarsting",{a.x+(b.x-a.x)*k,a.y+(b.y-a.y)*k},116,angle,frame,fade);
            }
            break;
        case S::Claws:
            for (float sign:{-1.f,1.f}) {
                const float k=sign*(.5f+.42f*(1-f));
                sprite("scarclaw",{(a.x+b.x)/2+(a.x-b.x)*k,(a.y+b.y)/2+(a.y-b.y)*k},
                       195,std::atan2((b.y-a.y)*sign,(b.x-a.x)*sign),int(f*7),.83f*fade);
            }
            break;
        case S::Sink:
            if (v.radius<100) {
                if (!ready) line(a,b,v.radius);
                else {
                    float u=-v.wait/.85f;
                    draw("scardust",{a.x+(b.x-a.x)*u,a.y+(b.y-a.y)*u},146,frame);
                }
                break;
            }
            draw("scarwhirl",{a.x,a.y},282,frame,false,Fade(WHITE,.74f*fade));
            [[fallthrough]];
        default:
            if (v.wait>.8f && v.kind==S::Forest) break;
            if (!ready) ring(a,v.radius,f);
            else if (v.kind!=S::Forest) draw("scarburst",{a.x,a.y},v.radius*2.2f,frame,false,Fade(WHITE,fade*.7f));
            if (v.kind==S::Balls) {
                if (ready) draw("scarmound",{a.x,a.y-24},154,frame,false,Fade(WHITE,.52f));
                else {
                    DrawEllipse(int(a.x),int(a.y),29,11,Fade(BLACK,.7f));
                    draw("scarball",{b.x+(a.x-b.x)*f,b.y+(a.y-b.y)*f-185*std::sin(PI*f)},75,frame);
                }
            }
            break;
        }
    }
    for (const auto &s:r.shots) if (s.needle)
        sprite("scarneedle",{s.x,s.y},74,std::atan2(s.vy,s.vx),frame);
}
} // namespace arena
