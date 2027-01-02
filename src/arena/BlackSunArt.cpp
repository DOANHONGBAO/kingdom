#include "arena/Art.hpp"
#include <algorithm>
#include <cmath>

namespace arena {
void Art::sunSky(const Run &r,float t,bool air) const {
    using S=Run::BlackSun;
    const auto &q=r.sun;
    const auto *boss=r.boss();
    if (!boss || r.bossOf(*boss).style!=Style::Sun) return;
    const Vec b{boss->x,boss->y};
    const float age=q.age-q.tell;
    const Color ink=rgb(0x24091d), red=rgb(0xff1230);
    auto along=[](Vec p,float a,float d){return Vec{p.x+d*std::cos(a),p.y+d*std::sin(a)};};
    auto stamp=[&](const char *name,Vec p,float size,float angle=0,float alpha=1.f) {
        if (!has(name)) return;
        const auto &[tex,n]=images.at(name);
        const float w=float(tex.width)/n;
        DrawTexturePro(tex,{w*(int(t*15)%n),0,w,float(tex.height)},
                       {p.x,p.y,size,size},{size/2,size/2},angle*RAD2DEG,Fade(WHITE,alpha));
    };
    auto mark=[&](Vec p,float radius,float alpha,bool burn=false) {
        DrawCircleV({p.x,p.y},radius,Fade(red,.25f*alpha));
        DrawRing({p.x,p.y},radius-6,radius+3,0,360,80,Fade(ink,alpha));
        DrawRing({p.x,p.y},radius-4,radius+1,0,360,80,Fade(burn ? GOLD : red,alpha));
        stamp(burn ? "solcrown" : "solseal",p,radius*2.1f,t*.4f,.8f*alpha);
    };
    if (!air) {
        if (q.exposed) stamp("solstar",{b.x,b.y-70},94+9*std::sin(12*t),t);
        if (q.move==S::Eclipse && !r.havens.empty() && age>=1.1f && age<1.7f) {
            const auto &h=r.havens.front();
            stamp("solarrow",along({h.x,h.y},q.direction,85),68,q.direction);
        }
        if (q.move==S::Core && age<1) {
            for (int i=0;i<20;++i) stamp("solorb",along(b,i*PI/10+age,65+410*std::min(1.f,1-age)),68,0,age<0 ? .35f : .72f);
        }
        if (q.move==S::Pulse && age>.13f && age<.5f)
            stamp("solcrown",b,420*(.5f-age)/.37f,t,.7f);
        int i=0;
        for (const auto &m:r.enemies) if (m.role==Enemy::Satellite) {
            bool flash=false;
            for (const auto &v:q.zones) if (v.index==i && (v.kind==S::Dive || v.kind==S::Return)) {
                if (v.wait>0 && (v.kind==S::Dive || v.wait<=.4f)) flash=true;
                if (v.wait<=0 && v.wait+v.duration>=0) {
                    mark(v.point(),v.radius,.92f,true);
                    for (int j=1;j<6;++j) stamp("solfire",v.point(-.026f*j),80-8.f*j,v.angle,.72f-.11f*j);
                }
            }
            stamp("solmoon",{m.x,m.y},88,t);
            if (m.flash>0 || (flash && int(18*t)%2)) DrawCircleV({m.x,m.y},24,Fade(WHITE,.84f));
            ++i;
        }
    }
    for (const auto &v:q.zones) {
        const float w=v.wait, alpha=w>.5f ? .46f : .98f;
        if (w+v.duration<0) continue;
        const Vec p=v.at;
        if (v.kind==S::Rings || v.kind==S::Orbit || v.kind==S::Core) {
            if (air!=(w<=0) || (v.kind==S::Core && w>.44f)) continue;
            const int count=v.kind==S::Orbit ? 6 : v.kind==S::Core ? 20 : 16;
            for (int i=0;i<count;++i) {
                const Vec at=v.point(0,i);
                if (w>0) {
                    mark(at,v.radius,alpha);
                    if (i%4==0) {
                        const Vec to=v.point(w+.2f,i);
                        stamp("solarrow",to,38,std::atan2(to.y-at.y,to.x-at.x),alpha);
                    }
                } else {
                    if (v.kind!=S::Rings)
                        for (int j=1;j<=4;++j) stamp("solfire",v.point(-.035f*j,i),46-6.f*j,0,.68f-.12f*j);
                    stamp("solorb",at,68,t);
                }
            }
            continue;
        }
        if (air) {
            if (v.kind==S::Spears && w<=0) stamp("solspear",v.point(),98,v.angle);
            continue;
        }
        switch (v.kind) {
        case S::Dive: case S::Return: case S::Spears:
            if (w>0 && (v.kind!=S::Return || w<=.4f) && (v.kind!=S::Spears || !v.index)) {
                const auto end=v.point(w+v.duration);
                DrawLineEx({p.x,p.y},{end.x,end.y},2*v.radius,Fade(red,.19f*alpha));
                mark(p,v.radius,alpha);
                mark(end,v.radius,alpha);
                for (int side:{-1,1}) {
                    const auto a=along(p,v.angle+side*PI/2,v.radius), d=along(end,v.angle+side*PI/2,v.radius);
                    DrawLineEx({a.x,a.y},{d.x,d.y},8,Fade(ink,alpha));
                    DrawLineEx({a.x,a.y},{d.x,d.y},4,Fade(red,alpha));
                }
                for (float d=44;d<v.length;d+=80) stamp("solarrow",along(p,v.angle,d),46,v.angle,alpha);
                if (v.kind==S::Dive && v.radius<70) mark(end,70,alpha);
            }
            break;
        case S::Impact: if (w<=0) stamp("solcrown",p,158); break;
        case S::Pulse: case S::Shift:
            if (w<=.91f && !(v.kind==S::Pulse && v.radius==300 && w>.71f)) mark(p,v.radius,alpha,w<=0);
            break;
        case S::Whip:
            if (w>.36f && v.index) break;
            if (w>0) {
                const float a=RAD2DEG*std::min(v.angle,v.angle+v.turn);
                DrawRing({p.x,p.y},1,480,a,a+110,60,Fade(red,.21f*alpha));
                DrawRing({p.x,p.y},475,484,a,a+110,60,Fade(red,alpha));
                for (int j=0;j<7;++j)
                    stamp("solarrow",along(p,v.angle+v.turn*j/6,448),48,v.angle+v.turn*j/6+std::copysign(PI/2,v.turn),alpha);
            }
            for (int j=1;j<=24;++j) stamp("solfire",v.point(0,j),64,v.angle,w>0 ? alpha*.61f : 1);
            break;
        case S::Glide:
            if (w>0) {
                const float a=RAD2DEG*std::min(v.angle,v.angle+v.turn);
                DrawRing({p.x,p.y},430-v.radius,430+v.radius,a,a+120,64,Fade(red,.28f*alpha));
                for (int side:{-1,1}) DrawRing({p.x,p.y},427+side*v.radius,433+side*v.radius,a,a+120,64,Fade(red,alpha));
                for (int i=0;i<12;++i) stamp("solarrow",v.point(w+v.duration*i/12),62,v.angle+v.turn*i/12+std::copysign(PI/2,v.turn),alpha);
            } else stamp("solcrown",v.point(),186,t);
            break;
        case S::Ember: if (w<=0) stamp("solfire",p,92,t); break;
        case S::Star: {
            const bool blink=age>=.3f*v.index && age<.3f*(v.index+1);
            mark(p,v.radius,blink ? 1 : alpha,w<=0);
            stamp("solstar",p,blink || w<=0 ? 156 : 76,0,blink || w<.5f ? 1 : .6f);
            break;
        }
        default: break;
        }
    }
}
}
