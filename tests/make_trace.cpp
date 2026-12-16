#include "scenes.hpp"
#include "../native/bridge/session.hpp"
#include <fstream>
#include <cassert>
using namespace misura;
int main(){
 for(int mode=0;mode<2;mode++){
  auto c=blank(mode?1.93:3.92);
  if(mode)c.scenario=2;
  Session session;session.tape=Tape(c);auto&s=session.tape.state;
  for(int n=1;n<=(mode?500:1370);++n){
   auto f=session.tape.advance(mode?finish(n):exchange(n));
   if(!mode&&n==413)assert(s.players[0].stopped);
   if(!mode&&n==589)assert(s.players[0].preparing());
   if(!mode&&n==590)assert(!s.players[0].preparing()&&s.players[0].feint==590);
   if(!mode&&n==690)assert(s.players[0].checked==687);
   if(!mode&&n==831)assert(s.players[1].stopped);
   for(auto h:f.hits)printf("event %d tick %d part %d amount %.0f\n",mode,n,h.bone,h.amount);
  }
  assert(s.score.wins[0]==mode&&s.score.wins[1]==1+mode);
  if(mode)assert(s.finish>0&&s.score.verdict.winner==0);
  std::ofstream(mode?"docs/checks/behind.misura":"game/training/exchange.misura")<<session.run("T");
 }
}
