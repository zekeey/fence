#include "scenes.hpp"
#include <cstdio>
#include <random>
#include <cassert>
using namespace misura;
struct Run {bool blocked;int winner;double travel;};
Run run(State s,int i,int reaction,int late){
 V start;bool blocked=false;double travelled=0;
 for(int t=s.tick+1;t<=455;t++){
  Trace input{t};
  if(t==reaction)start=s.players[1-i].pos;
  if(t==reaction+late){
   travelled=(s.players[1-i].pos-start).len();
   input.aim(i,-.105,0.);
  }
  step(s,input.cmds);
  auto&f=s.players[1-i];
  if(f.intercepted>0&&f.stopped&&s.bind_age)blocked=true;
 }
 return {blocked&&s.score.hp[i]==100,s.score.hp[i]<100?1-i:s.score.hp[1-i]<100?i:-1,travelled};
}
int main(){
 std::mt19937 rng(21823);
 puts("defender,delay_ms,jitter_ms,trials,base_blocks,delayed_blocks,retained,block_changed,damaged_side_changed,mean_travel_m");
 for(int i:{0,1}){
  // The historical trace yielded zero blocks at every delay. Use the
  // repeatable tutorial approach and sample both sides of first contact.
  auto cfg=blank(3.45);cfg.levels[1-i]=4;
  State s(cfg);
  while(s.tick<169)step(s);
  for(int delay:{0,40,80,120})for(int jitter:{0,12}){
   int ok=0,b=0,retained=0,changed=0,outcome=0;double dist=0;
   for(int reaction=170;reaction<230;reaction++){
    auto base=run(s,i,reaction,0);
    int wait=std::max(0,delay+(jitter?int(rng()%25)-12:0));
    auto x=run(s,i,reaction,int(std::round(wait*.24)));
    ok+=x.blocked;b+=base.blocked;retained+=x.blocked&&base.blocked;
    changed+=x.blocked!=base.blocked;outcome+=x.winner!=base.winner;dist+=x.travel;
   }
   assert(b>0&&b<60);
   if(delay==0&&jitter==0)assert(changed==0&&outcome==0&&dist==0);
   printf("%d,%d,%d,60,%d,%d,%d,%d,%d,%.6f\n",i,delay,jitter,b,ok,retained,changed,outcome,dist/60);
  }
 }
}
