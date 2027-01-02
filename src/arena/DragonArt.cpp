#include "arena/Art.hpp"
#include <algorithm>
#include <cmath>

namespace arena {
void Art::dragonSky(const Run &r,float t) const {
    using D=Run::Dragon;
    const auto &q=r.dragon;
    const auto *e=r.boss();
    if (!e || r.bossOf(*e).style!=Style::Frost) return;
    const int frame=int(t*14);
    auto along=[](Vec p,float a,float l) { return Vec{p.x+l*std::cos(a),p.y+l*std::sin(a)}; };
    auto sprite=[&](const char *key,Vec p,float size,float a,float alpha=1.f,int cell=-1) {
        if (!has(key)) return;
        const auto &[tex,n]=images.at(key);
        const float w=float(tex.width)/n;
        DrawTexturePro(tex,{w*((cell<0 ? frame : cell)%n),0,w,float(tex.height)},
                       {p.x,p.y,size,size},{size/2,size/2},a*RAD2DEG,Fade(WHITE,alpha));
    };
    const Color cold=rgb(0x5aeaff);
    for (const auto &v:q.zones) {
        if (v.kind!=D::Ice) continue;
        if (v.half>0) {
            const auto p=along(v.at,v.angle,400);
            sprite("wyrmice",p,390,v.angle,.14f);
        } else for (float l=0;l<v.length;l+=70) {
            const Vec p=along(v.at,v.angle,l);
            DrawCircleV({p.x,p.y},v.radius,Fade(cold,.15f));
            sprite("wyrmice",p,108,v.angle,.65f);
        }
    }
    if (q.move==D::Gale || q.storm>0) {
        const float a=q.windAngle+(q.storm>0 && q.storm<=3.7f ? PI : 0);
        for (int j=-4;j<=4;++j) {
            const Vec p=along({r.player.x,r.player.y},a+PI/2,j*94.f);
            for (int i=-2;i<=2;++i)
                sprite("wyrmmist",along(p,a,240*(i+std::fmod(t,1.f))),110,a,.45f);
            if (q.move==D::Gale || (q.storm<3.7f && q.storm>3))
                sprite("wyrmarrow",along(p,a,-210),56,a);
        }
    }
    for (const auto &v:q.zones) {
        if (v.kind==D::Ice) continue;
        const bool warn=v.wait>0;
        const float alpha=v.wait>.5f ? .38f : 1;
        const Color c=warn ? Fade(rgb(0xff392e),alpha) : cold;
        const Vector2 o{v.at.x,v.at.y};
        if (v.kind==D::Hover || v.kind==D::Shift) {
            Vec p=v.point(0);
            if (warn && v.kind==D::Hover) p=along(q.origin,std::atan2(p.y-q.origin.y,p.x-q.origin.x),
                std::hypot(p.x-q.origin.x,p.y-q.origin.y)*std::min(1.f,q.age/.4f));
            DrawCircleV({p.x,p.y},19,Fade(rgb(0x1a1230),.5f));
            sprite("wyrmshard",p,64,warn ? t*5 : v.angle);
            if (warn && v.wait<.3f) sprite("wyrmeye",p,42,0);
            continue;
        }
        if (v.kind==D::Dive || v.kind==D::Fly || v.kind==D::Snow) {
            if (!warn) {
                if (v.kind!=D::Snow) sprite("wyrmmist",v.point(0),v.radius*2,v.angle);
                continue;
            }
            const float length=v.kind==D::Snow ? 160 : v.length;
            const Vec end=along(v.at,v.angle,length);
            DrawLineEx(o,{end.x,end.y},2*v.radius,Fade(c,.18f*alpha));
            for (int side:{-1,1}) {
                Vec a=along(v.at,v.angle+PI/2,side*v.radius),b=along(end,v.angle+PI/2,side*v.radius);
                DrawLineEx({a.x,a.y},{b.x,b.y},5,Fade(BLACK,.55f*alpha));
                DrawLineEx({a.x,a.y},{b.x,b.y},3,c);
            }
            for (float l=42;l<length;l+=85) sprite("wyrmarrow",along(v.at,v.angle,l),54,v.angle,alpha);
        } else if (v.half>0) {
            const float a=v.angle+(v.kind==D::Breath ? 130*DEG2RAD*std::max(0.f,-v.wait)/v.duration : 0);
            const float lo=(a-v.half)*RAD2DEG,hi=(a+v.half)*RAD2DEG;
            DrawCircleSector(o,v.radius,lo,hi,44,Fade(c,.22f*alpha));
            DrawRing(o,v.radius-4,v.radius,lo,hi,44,c);
            for (float angle:{a-v.half,a+v.half}) {
                Vec b=along(v.at,angle,v.radius);
                DrawLineEx(o,{b.x,b.y},3,c);
            }
            if (warn && v.kind==D::Breath) {
                for (int i=1;i<=6;++i) {
                    const float u=a+i*20*DEG2RAD;
                    sprite("wyrmarrow",along(v.at,u,370),46,u+PI/2,alpha);
                }
            } else if (!warn && v.kind==D::Breath) {
                for (int j=-2;j<=2;++j) for (int i=0;i<8;++i) {
                    const float u=a+j*.11f,l=72*(i+std::fmod(t*4,1.f));
                    sprite("wyrmmist",along(v.at,u,l),55+l*.17f,u,.78f);
                }
            } else if (!warn) {
                for (int j=0;j<8;++j) {
                    const float u=a-v.half+j*.4f;
                    sprite("wyrmtail",along(v.at,u,210),105,u+PI/2);
                }
            }
        } else if (warn) {
            DrawCircleV(o,v.radius,Fade(c,.18f*alpha));
            DrawRing(o,v.radius-3,v.radius,0,360,36,c);
            sprite("wyrmarrow",v.at,30,v.angle,alpha);
        } else if (v.kind==D::Spikes)
            sprite("wyrmspike",{v.at.x,v.at.y-26},100,0,1,int(-v.wait*44));
        else sprite("wyrmburst",v.at,2*v.radius,0);
    }
    if (q.move==D::Hover && e->tell>0 && e->tell<.3f)
        sprite("wyrmeye",{e->x+(e->faceLeft ? -40 : 40),e->y-53},76,0);
    if (q.move==D::Shift && q.age<1.3f && !q.zones.empty()) {
        const float a=(q.zones.front().angle-PI)*RAD2DEG;
        DrawRing({r.arena.x,r.arena.y},308,323,a-80,a,32,Fade(cold,.85f));
    }
}
} // namespace arena
