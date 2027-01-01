// How often simple walkers are hit by a boss: no dodging, endless health, the boss held inside one bar.
#include "../tests/Pilot.hpp"
#include <cstdio>
#include <cmath>
#include <map>
using namespace arena;
int main(int c,char**v){
  const int stage=atoi(v[2]), room=atoi(v[3]), bars=atoi(v[4]);
  const char*names[]={"dung yen","vong 180","vong 300","vong 430","mep san","lui thang","may ne","may ne tre .25s"};
  for(int s=0;s<8;++s){ printf("%-16s",names[s]);
   for(int bar=0;bar<bars;++bar){ int hits=0; float secs=0,gap=0; int n=0;
    for(unsigned seed=1;seed<=6;++seed){
      Run r(v[1],seed*71); r.progress.heroes={3,4,5,6}; r.progress.stage=stage; r.progress.bestRoom=room-1; r.setHero(1);
      if(!r.resume({},room)) return 1;
      pilot::Move m,next;
      for(int t=0;t<60*40 && r.phase==Phase::Playing;++t){
        std::erase_if(r.enemies,[](auto&e){return e.kind!=Kind::Boss && e.role==Enemy::Plain;}); Enemy*b=nullptr; for(auto&e:r.enemies) if(e.kind==Kind::Boss) b=&e;
        if(!b) break;
        b->hp=b->maxHp*(1-(bar+.3f)/bars);
        r.player.damage=0; r.player.hp=r.player.maxHp=1000; r.player.shield=0;
        float x=0,y=0; bool dash=false; auto&p=r.player;
        auto circle=[&](float cx,float cy,float R){ float dx=p.x-cx,dy=p.y-cy,d=std::max(1.f,std::hypot(dx,dy)),in=std::clamp((R-d)/60,-1.f,1.f);
          x=-dy/d+dx/d*in; y=dx/d+dy/d*in; float l=std::hypot(x,y); x/=l;y/=l; };
        if(s==1||s==2||s==3) circle(b->x,b->y,s==1?180:s==2?300:430);
        if(s==4) circle(r.arena.x,r.arena.y,r.arena.radius-60);
        if(s==5){ float dx=p.x-b->x,dy=p.y-b->y,d=std::max(1.f,std::hypot(dx,dy)); x=dx/d;y=dy/d; }
        if(s==6){ if(t%4==0) m=pilot::dodge(r); x=m.dx;y=m.dy;dash=m.dash; }
        if(s==7){ if(t%15==0) m=next,next=pilot::dodge(r); x=m.dx;y=m.dy;dash=m.dash; }
        gap+=std::hypot(p.x-b->x,p.y-b->y); r.tick(x,y,dash);
        if(r.player.hp<999.5f && r.player.hp<1000) ++hits;
        ++n; secs+=1/60.f;
      } }
    printf("  thanh %d: %4.1f don/phut (cach %3.0f)",bar+1,hits*60/secs,gap/n);
   } printf("\n"); fflush(stdout);}
}
