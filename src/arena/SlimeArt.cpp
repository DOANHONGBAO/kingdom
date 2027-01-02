#include "arena/Art.hpp"
#include "arena/Slime.hpp"
#include <algorithm>
#include <cmath>

namespace arena {
void Art::slimeSky(const Run &r,float t,bool air) const {
    using S=Run::Slime;
    const auto &q=r.slime;
    if (q.zones.empty()) return;
    const int frame=int(t*14);
    auto along=[](Vec p,float a,float l){return Vec{p.x+l*std::cos(a),p.y+l*std::sin(a)};};
    auto stamp=[&](const char *name,Vec p,float size,float angle,float alpha=1.f,int cell=-1) {
        if (!has(name)) return;
        const auto &[tex,n]=images.at(name);
        const float w=float(tex.width)/n;
        DrawTexturePro(tex,{w*((cell<0 ? frame : cell)%n),0,w,float(tex.height)},
            {p.x,p.y,size,size},{size/2,size/2},angle*RAD2DEG,Fade(WHITE,alpha));
    };
    const Color red=rgb(0xf71137), ink=rgb(0x370d37);
    auto mark=[&](Vec p,float radius,float alpha) {
        DrawCircleV({p.x,p.y},radius,Fade(red,.23f*alpha));
        DrawRing({p.x,p.y},radius-6,radius+2,0,360,64,Fade(ink,alpha));
        DrawRing({p.x,p.y},radius-4,radius,0,360,64,Fade(red,alpha));
        stamp("jellyseal",p,2*radius,0,alpha*.7f);
    };
    for (const auto &v:q.zones) {
        const auto p=v.at;
        const float a=v.angle, w=v.wait, alpha=w>.5f ? .35f : .93f;
        if (air) {
            if (v.kind==S::Drop && w<=.55f) {
                const float u=std::max(0.f,w/.55f);
                auto at=along(p,a,-120*u);
                at.y-=85*std::sin(PI*u);
                stamp("jellydrop",at,84,0,1,int(u*8));
            }
            if ((v.kind==S::Gem || v.kind==S::Pass) && w<=0)
                stamp("jellygem",v.point(),98-12.f*v.depth,a+.16f*std::sin(t*17));
            continue;
        }
        switch (v.kind) {
        case S::Trail: stamp("jellytrail",p,92,0,.42f*(v.duration+w)); break;
        case S::Gem: {
            const auto pos=v.point();
            const auto hit=slimeTrace(r,pos,a,v.radius);
            if (w>0) {
                for (float d=75;d<std::min(315.f,hit.length);d+=61)
                    stamp("jellyarrow",along(p,a,d),47,a,alpha);
            } else if (hit.length<=90 && hit.length<300*(w+v.duration))
                stamp("jellyburst",along(pos,a,hit.length),105,a);
            break;
        }
        case S::Drop:
            if (w<=.55f || (q.age<q.tell && w<=q.tell-q.age+.56f)) mark(p,v.radius,alpha);
            break;
        case S::Ring: {
            const float rad=330+260*std::min(w,0.f)/v.duration;
            const float start=a*RAD2DEG+24;
            DrawRing({p.x,p.y},rad-18,rad+18,start,start+312,96,Fade(red,.43f*alpha));
            for (int i=0;i<32;++i) {
                const float b=(start+5+i*9.75f)*DEG2RAD;
                stamp("jellyspike",along(p,b,rad),std::min(60.f,rad*.29f),b+PI,alpha);
            }
            for (int side:{-1,1}) {
                const Vec at=along(p,a+side*24*DEG2RAD,rad);
                DrawCircleV({at.x,at.y},10,ink);
                DrawCircleV({at.x,at.y},7,rgb(0x38ffab));
            }
            const auto exit=along(p,a,rad);
            DrawCircleV({exit.x,exit.y},24,ink);
            DrawCircleV({exit.x,exit.y},21,rgb(0x38ffab));
            stamp("jellyarrow",exit,40,a);
            break;
        }
        case S::Pass: case S::Slide: case S::Stretch: {
            if (v.kind==S::Pass && (w<=0 || !r.boss() || w>(r.boss()->wrath ? .55f : .65f))) break; // No boss is left in its death scene.
            const Vec end=along(p,a,v.length);
            const float fade=v.kind==S::Pass ? alpha : q.age>q.tell ? .36f : q.tell-q.age>.5f ? .35f : .93f;
            DrawLineEx({p.x,p.y},{end.x,end.y},2*v.radius,Fade(red,fade*.31f));
            for (int side:{-1,1}) {
                const Vec start=along(p,a+side*PI/2,v.radius), stop=along(end,a+side*PI/2,v.radius);
                DrawLineEx({start.x,start.y},{stop.x,stop.y},8,Fade(ink,fade));
                DrawLineEx({start.x,start.y},{stop.x,stop.y},4,Fade(red,fade));
            }
            for (float d=40;d<v.length;d+=90) stamp("jellyarrow",along(p,a,d),48,a,fade);
            if (v.kind!=S::Pass && !v.depth) mark(p,v.radius,fade*.72f);
            mark(end,v.radius,fade);
            if (w<=0 && v.kind!=S::Pass) {
                const auto at=v.point();
                DrawRing({at.x,at.y},v.radius-9,v.radius,0,360,72,Fade(red,.86f));
                for (int i=0;i<10;++i) {
                    const float b=a+2*PI*i/10;
                    stamp("jellyspike",along(at,b,v.radius-17),49,b);
                }
            }
            break;
        }
        case S::Mirrors: case S::Press: case S::Shift:
            mark(p,v.radius,alpha);
            if (w<=0) stamp("jellyburst",p,v.radius*2,0,1,int(-w*48));
            break;
        default: break;
        }
    }
}
}
