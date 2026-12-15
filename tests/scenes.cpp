#include "scenes.hpp"
#include <cstdio>
using namespace misura;
int main(){
 for(int i=0;i<2;i++)for(int end:{0,1}){
  auto c=blank(end?1.93:3.92);
  if(end)c.scenario=2-i;
  Tape sim(c);
  for(int t=1;t<1450;t++){
   auto f=sim.advance(end?finish(t,i):exchange(t,i));
   auto&s=sim.state;
   if(s.onset||s.separation||!f.hits.empty()||t%100==0||s.players[i].launch==t||s.players[1-i].launch==t||s.players[i].blocked==t&&s.players[i].launch+1==t){
    auto&x=s.players[i];
    printf("%d d=%.2f g=%.4f bind=%d  %d%s v %d%s  hp %.0f:%.0f  st %.1f  hits %d\n",t,(x.pos-s.players[1-i].pos).len(),s.clearance,s.bind_age,x.act,x.stopped?"*":"",s.players[1-i].act,s.players[1-i].stopped?"*":"",s.score.hp[i],s.score.hp[1-i],x.stamina,int(f.hits.size()));
   }
   if(s.finish>=0||s.pause){printf("verdict %d winner %d\n",s.score.verdict.reason,s.score.verdict.winner);break;}
   if(end&&t>275)break;
  }
 }
}
