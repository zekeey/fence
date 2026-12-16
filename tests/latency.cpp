#include "scenes.hpp"
#include <cstdio>
#include <random>
#include <map>
using namespace misura;
struct Run {bool blocked;int winner;double travel;};
Run run(State s,int i,int reaction,int late){
 V start;bool blocked=false;double travelled=0;
 for(int t=s.tick+1;t<=941;t++){
  Trace input{t};
  if(t==reaction)start=s.players[1-i].pos;
  if(t==reaction+late){
   travelled=(s.players[1-i].pos-start).len();
   input.aim(i,-.02,-.18);
  }
  if(t==790)input.key(1-i,Forward);
  if(t==815)input.tap(1-i,Push);
  if(t==829)input.key(1-i,Forward,0);
  step(s,input.cmds);
  auto&f=s.players[1-i];
  if(f.launch==815&&f.stopped&&s.bind_age)blocked=true;
 }
 return {blocked,s.score.hp[i]<100?1-i:s.score.hp[1-i]<100?i:-1,travelled};
}
int main(){
 std::mt19937 rng(21823);
 puts("defender,delay_ms,jitter_ms,trials,base_blocks,delayed_blocks,retained,block_changed,damaged_side_changed,mean_travel_m");
 for(int i:{0,1}){
  State s(blank(3.92));
  for(int t=1;t<=774;t++)step(s,exchange(t,i));
  for(int delay:{0,40,80,120})for(int jitter:{0,12}){
   int ok=0,b=0,retained=0,changed=0,outcome=0;double dist=0;
   for(int reaction=775;reaction<835;reaction++){
    auto base=run(s,i,reaction,0);
    int wait=std::max(0,delay+(jitter?int(rng()%25)-12:0));
    auto x=run(s,i,reaction,int(std::round(wait*.24)));
    ok+=x.blocked;b+=base.blocked;retained+=x.blocked&&base.blocked;
    changed+=x.blocked!=base.blocked;outcome+=x.winner!=base.winner;dist+=x.travel;
   }
   printf("%d,%d,%d,60,%d,%d,%d,%d,%d,%.6f\n",i,delay,jitter,b,ok,retained,changed,outcome,dist/60);
  }
 }
}
