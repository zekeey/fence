#include "scenes.hpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
using namespace misura;

// Reproduce holding Advance against the Rival on every restart. Seed 34009
// previously lifted player 1 by 1.100696 m on tick 6923.
static void pressure(int player,bool continuous){
 int ticks=0,bound=0,matches=0;
 double lift=0,hand=0;
 for(unsigned seed=34000;seed<34100;++seed){
  auto cfg=blank(5.85);
  cfg.levels[1-player]=2;
  cfg.seed=seed;
  cfg.continuous=continuous;
  cfg.armour=continuous && seed%2;
  State s(cfg);
  while(s.finish<0&&s.tick<36000){
   Trace input{s.tick+1};
   if(s.age==1)input.key(player,Forward);
   step(s,input.cmds);
   ++ticks;
   if(s.bind_age)++bound;
   for(int i:{0,1}){
    const auto &p=s.players[i];
    double l=p.rig.joints[7].y,r=p.rig.joints[13].y;
    if(p.pos.y!=0||p.vel.y!=0||min(l,r)!=ankle_height||
       !(max(l,r)<=ankle_height+.052001)||s.stalls||
       !(body_gap(p.actual,body(s.players[1-i]))>=-1e-7)){
     std::fprintf(stderr,"grounding failure seed %u player %d continuous %d tick %d slot %d y %g vy %g feet %g %g stalls %d\n",
                  seed,player,continuous,s.tick,i,p.pos.y,p.vel.y,l,r,s.stalls);
     std::abort();
    }
    lift=max(lift,max(l,r)-ankle_height);
    hand=max(hand,std::abs(p.actual.p.y-p.request.p.y));
   }
   if(!continuous&&player==0&&seed==34009&&s.tick==6923)
    std::printf("Seed 34009 tick 6923 opponent height %.6f m\n",s.players[1].pos.y);
  }
  assert(s.finish>=0);
  ++matches;
 }
 // Keep real steps, prolonged contact and vertical wrist deflection.
 assert(lift>.04&&hand>.05&&bound>10000);
 std::printf("PASS %s slot %d, %d games, %d ticks, %d bound, zero vertical drift, grounded support foot, no overlaps or stalls\n",
             continuous?"continuous":"points",player,matches,ticks,bound);
}
int main(){
 pressure(0,false);
 pressure(1,false);
 pressure(0,true);
}
