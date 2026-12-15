#include "../native/simulation.hpp"
#include <cstdio>
#include <cassert>
using namespace misura;
int main(){
 for(int i=0;i<2;i++){
  Score a;a.wins[i]=2;
  std::array<Damage,2>d{};d[1-i].amount=5;
  assert(a.apply(d).reason==Points&&a.wins[i]==3);
  Score b;b.wins[i]=1;b.wins[1-i]=2;b.hp[1-i]=40;d[1-i].amount=40;
  assert(b.apply(d).reason==Death&&b.verdict.winner==i&&b.wins[i]==1);
  assert(b.apply(d).winner==i&&b.wins[i]==1);
  Score c;d[i].amount=24;
  assert(c.apply(d).reason==Double&&c.hp[i]==100&&c.hp[1-i]==100);
  c.verdict={};c.hp[i]=5;assert(c.apply(d).winner==1-i);
  Score e;e.hp[0]=e.hp[1]=4;assert(e.apply(d).reason==Mutual);
  for(int age:{83,84,85,215,216,217}){
   State s;s.cfg.levels[1]=0;step(s,{{i,1,0,0,Pull,1}});
   while(s.tick<age)step(s);
   step(s,{{i,age+1,0,1,Push,1}});
   auto&f=s.players[i];bool full=age>=84&&age<216;
   assert(f.act==(full?Prepared:Quick)&&f.stamina==(full?65:75));
  }
 }
 printf("result priority and threshold tests passed\n");
 Settings cfg;cfg.levels[0]=cfg.levels[1]=2;
 for(int k=0;k<4;k++){
  cfg.seed=1000+k;State s(cfg);int binds=0;
  while(s.finish<0&&s.tick<240*75){
   auto fr=step(s);binds+=s.bind_age>0;
   for(auto h:fr.hits)printf(" %.2fs %d %d %.0f",s.tick/240.,h.attacker,h.move,h.amount);
   assert(s.clearance>=-1e-7);
  }
  printf(" => %.2f s, %d:%d, result %d, cues %d, bind %d, stalls %d\n",s.tick/240.,s.score.wins[0],s.score.wins[1],s.score.verdict.reason,s.cues,binds,s.stalls);
 }
}
