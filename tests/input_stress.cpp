#include "injury_audit.hpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <random>
using namespace misura;

// Stress the actual tick loop with independent bursts of simultaneous
// commands, tight starting distances and changes of muscle control.
int main(int argc,char** argv){
 int count=argc>1?std::atoi(argv[1]):60;
 assert(count>0);
 double overlap=0,self=0,grip_gap=0,fastest=0;
 int longest=0,air_seed=0,air_tick=0,air_slot=0,longest_driven=0;
 for(int seed=3000;seed<3000+count;seed++){
  std::mt19937 gen(seed);
  auto random=[&](){return double(gen())/gen.max();};
  Settings cfg=blank(seed%3==0?1.4:1.4+random()*2.6);
  cfg.armour=seed%2;cfg.style=(seed>>1)%2;
  State s(cfg);InjuryAudit audit;
  int air[2]={},driven[2]={};
  assert(measure_overlap(s).opposing==0.);
  for(int t=1;t<=4000;t++){
   Trace row{t};
   for(int i:{0,1}){
    if(t%19==1){
     int roll=gen()%11;
     if(roll<4)row.key(i,1+roll,gen()%2);
     else if(roll<7)row.tap(i,gen()%3+6);
     else if(roll==7){row.key(i,Clear);row.key(i,Forward);}
     else if(roll==8)row.key(i,Fine,gen()%2);
     else if(roll==9&&seed%4==0)row.key(i,Release);
    }
    if(t%8==1&&gen()%2){
     // Sequence the draws explicitly so the trace is compiler-independent.
     double y=random()*2.-1.;
     double x=random()*2.-1.;
     row.key(i,Motion,x,y);
    }
   }
   auto old=s.score;
   auto frame=step(s,row.cmds);
   audit.check(s,old,frame);
   bool hit[2][6]={};
   for(auto& h:frame.hits){
    assert(!hit[h.attacker][h.region]&&h.time>=0&&h.time<=1.);
    hit[h.attacker][h.region]=true;
   }
   for(int i:{0,1}){
    auto& f=s.players[i];auto& d=f.dynamics;auto& x=f.rig.joints;
    for(int a=0;a<N;a++){
     assert(std::isfinite(x[a].sq())&&std::isfinite(d.velocity[a].sq()));
     assert(x[a].y>=physics::radius[a]-1e-8);
     fastest=max(fastest,d.velocity[a].len());
    }
    if(d.attached){
     V palm=mix(x[Butt],x[Tip],palm_at(f.grip,d.holding));
     grip_gap=max(grip_gap,(x[4+d.holding*6]-palm).len());
    }
    // Standing on a blade or guard, 14 to 32 mm thick, is not flight.
    double sole=1e9;
    for(int a:physics::feet)sole=min(sole,x[a].y-physics::radius[a]);
    bool standing=sole>.010&&sole<.034;
    air[i]=x[0].y>=.69&&!d.support&&!standing?air[i]+1:0;
    if(air[i]>longest){
     longest=air[i];air_seed=seed;air_tick=t;air_slot=i;
    }
    driven[i]=air[i]&&!d.limp&&!d.down&&d.control>.82?driven[i]+1:0;
    longest_driven=max(longest_driven,driven[i]);
   }
   auto gaps=measure_overlap(s);
   overlap=max(overlap,gaps.opposing);
   self=max(self,gaps.self);
   if(max(overlap,self)>.00001||grip_gap>.006||longest>60){
    fprintf(stderr,"seed %d tick %d, overlap %.6f mm, self %.6f mm, grip %.3f mm, unsupported %d ticks\n",
            seed,t,1000*overlap,1000*self,1000*grip_gap,longest);
    return 1;
   }
  }
 }
 printf("PASS %d dual-input runs of 4000 ticks, seeds 3000-%d\n",count,2999+count);
 printf("Maxima: opposing overlap %.6f mm, self overlap %.6f mm, grip error %.3f mm, unsupported %d ticks, speed %.2f m/s\n",
        1000*overlap,1000*self,1000*grip_gap,longest,fastest);
 if(longest)printf("Longest unsupported interval ends at seed %d slot %d tick %d\n",air_seed,air_slot,air_tick);
 printf("Longest unsupported interval while upright with control above 82 percent, %d ticks\n",longest_driven);
}
