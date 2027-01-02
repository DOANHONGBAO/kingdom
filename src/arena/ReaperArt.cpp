#include "arena/Art.hpp"
#include <algorithm>
#include <cmath>

namespace arena {
void Art::reaperSky(const Run &r,float t) const {
    using R=Run::Reaper;
    using P=R::Path;
    const auto &q=r.reaper;
    const Enemy *e=r.boss();
    if (!e || r.bossOf(*e).style!=Style::Scythe) return;
    const int frame=int(t*12);
    const Color ember=rgb(0xff6440), bone=rgb(0xffedc7), night=rgb(0x1b0b32);
    auto ray=[&](Vector2 a,Vector2 b,float width) {
        DrawLineEx(a,b,width+4,Fade(night,.65f));
        DrawLineEx(a,b,width,Fade(ember,.33f));
        DrawLineEx(a,b,2,Fade(bone,.84f));
        for (float side:{-.5f,.5f}) {
            const float f=side*width/std::max(1.f,std::hypot(b.x-a.x,b.y-a.y));
            const float x=(a.y-b.y)*f,y=(b.x-a.x)*f;
            DrawLineEx({a.x+x,a.y+y},{b.x+x,b.y+y},2,ember);
        }
    };
    if (q.move==R::Blink && e->veil>0) {
        draw("deathmist",{e->x,e->y-71},262,frame,false,Fade(BLACK,e->veil));
        for (int i=0;i<3;++i) {
            const Vec p=q.shades[i];
            draw("deathmist",{p.x,p.y-63},177,frame,false,Fade(WHITE,.86f));
            DrawEllipseLines(int(p.x),int(p.y+12),46,12,ember);
            if (!i && e->veil<=.45f)
                for (int side:{-1,1}) {
                    const int x=int(p.x)+side*12,y=int(p.y-80);
                    DrawCircleGradient(x,y,22,RED,BLANK);
                    DrawEllipse(x,y,9,5,RED);
                    DrawEllipse(x,y,5,2,bone);
                }
        }
    }
    for (const auto &f:q.fans) if (f.count!=8 || f.wait<=.56f)
        for (int i=0;i<f.count;++i) {
            const float a=f.angle+(i-(f.count-1)*.5f)*f.step;
            const float offset=f.count==5 ? 105.f : 0.f;
            Vector2 from{f.origin.x+offset*std::cos(a),f.origin.y+offset*std::sin(a)};
            const float len=f.count==8 ? 115 : 150;
            DrawCircleV(from,4,bone);
            DrawLineEx(from,{from.x+len*std::cos(a),from.y+len*std::sin(a)},3,Fade(ember,.82f));
        }
    for (const auto &s:r.shots) if (s.soul) {
        const float fade=std::clamp((std::abs(s.age-.97f)-.3f)/.13f,0.f,1.f);
        draw("deathsoul",{s.x,s.y},58,frame,s.vx<0,Fade(WHITE,r.dark>0 ? 1.f : .28f+.72f*fade));
    }
    if (q.skill==R::Night) draw("deathnight",{e->x,e->y-68},82,frame,false,Fade(WHITE,.8f));
    if (q.skill==R::Copies && e->veil<=0)
        draw("deathcopy",{e->x,e->y+57},122,frame,false,Fade(WHITE,.75f));
    for (const auto &h:r.havens) draw("deathdoom",{h.x,h.y},213,frame);
    for (const auto &s:r.swings) {
        const bool full=s.half>3;
        if (!full) {
            const float a=(s.angle-s.half)*RAD2DEG,b=(s.angle+s.half)*RAD2DEG;
            DrawRing({s.x,s.y},s.reach-5,s.reach,a,b,60,ember);
            for (float edge:{s.angle-s.half,s.angle+s.half})
                DrawLineEx({s.x,s.y},{s.x+s.reach*std::cos(edge),s.y+s.reach*std::sin(edge)},3,ember);
        }
        draw(full ? "deathsweep" : "deathcut",{s.x,s.y},full ? 2*s.reach : 95,frame,false,Fade(WHITE,.7f));
    }
    if (q.skill==R::Hunt && std::none_of(q.paths.begin(),q.paths.end(),[](auto &p){return p.kind==P::Chase;}))
        draw("deathhunt",{q.blade.x,q.blade.y},94,frame);
    for (const auto &p:q.paths) {
        auto pos=[&](float age) { const auto a=p.at(age); return Vector2{a.x,a.y}; };
        const Vector2 a=pos(0), b=pos(p.duration), at=pos(p.age);
        const bool warn=p.age<0;
        if (p.kind==P::Loop) {
            for (int i=std::max(0,int(60*p.age/p.duration));i<60;++i) {
                const auto u=pos(p.duration*i/60),v=pos(p.duration*(i+1)/60);
                DrawLineEx(u,v,6,Fade(night,warn ? .64f : .34f));
                DrawLineEx(u,v,2,Fade(ember,warn ? .95f : .47f));
            }
            if (warn) continue;
            for (int j=4;j>0;--j)
                draw("deathloop",pos(p.age-.034f*j),91,frame-j,false,Fade(night,.52f-.1f*j));
            draw("deathloop",at,91,frame);
        } else if (p.kind==P::Mill) {
            DrawCircleV(a,150,Fade(ember,.14f));
            DrawRing(a,146,150,0,360,64,ember);
            DrawRing(a,142,144,0,360,64,bone);
            draw("deathmill",a,300,frame,false,Fade(WHITE,warn ? .42f : 1.f));
        } else if (p.kind==P::Crescent) {
            if (warn) ray(a,b,12);
            const auto it=images.find("deathmoon");
            if (it==images.end()) continue;
            auto [tex,n]=it->second;
            const float w=float(tex.width)/n;
            DrawTexturePro(tex,{w*(frame%n),0,w,float(tex.height)},{at.x,at.y,256,256},{128,128},
                           RAD2DEG*std::atan2(p.dir.y,p.dir.x),Fade(WHITE,warn ? .6f : 1.f));
        } else {
            if (warn && (p.kind!=P::Echo || p.age>=-.6f)) ray(a,b,2*p.radius);
            if (p.kind==P::Chase || p.kind==P::Recall) draw("deathhunt",at,96,frame);
            else if (p.kind==P::Echo || !warn)
                draw("deathecho",{at.x,at.y-52},162,frame,p.dir.x<0,Fade(WHITE,warn ? .44f : .86f));
        }
    }
}
} // namespace arena
