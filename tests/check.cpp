#include "../native/simulation.hpp"
#include <cstdio>
#include <cassert>
using namespace misura;
int main(){
 for(int i:{0,1}){
  Score a;
  std::array<Damage,2>d{};d[1-i].amount=20;
  for(int t=0;t<4;t++){assert(!a.apply(d).final());assert(a.hp[1-i]==80-20*t);}
  assert(a.apply(d).reason==Death&&a.verdict.winner==i);
  Score c;d[i].amount=24;
  assert(c.apply(d).reason==Live&&c.hp[i]==76&&c.hp[1-i]==80);
  c.hp[i]=5;assert(c.apply(d).winner==1-i);
  Score e;e.hp[0]=e.hp[1]=4;assert(e.apply(d).reason==Mutual);
  for(int age:{83,84,85,215,216,217}){
   State s;s.cfg.levels[1]=0;step(s,{{i,1,0,0,Pull,1}});
   while(s.tick<age)step(s);
   step(s,{{i,age+1,0,1,Push,1}});
   auto&f=s.players[i];bool full=age>=84&&age<216;
   assert(f.act==(full?Prepared:Quick)&&f.stamina==(full?65:75));
  }
 }
 puts("PASS nonlethal hits continue, simultaneous damage, lethal priority and draw thresholds");
}
