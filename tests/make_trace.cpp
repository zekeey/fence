#include "scenes.hpp"
#include "../native/bridge/session.hpp"
#include <fstream>
#include <cassert>
using namespace misura;
int main(){
 Settings cfg;
 cfg.levels[0]=cfg.levels[1]=2;
 cfg.seed=34086;
 Session session;
 session.tape=Tape(cfg); auto&s=session.tape.state;
 int down=-1,rise=-1,first=-1;
 bool fallen[2]={},joined[2]={},armed[2]={true,true};int freed[2]={-1000,-1000};
 while(s.tick<18000&&(s.finish<0||s.tick-s.finish<840)){
  auto f=session.tape.advance();
  if(s.onset&&first<0)first=s.tick;
  static constexpr const char* names[]={"cut","scratch","pierced","severed"};
  for(auto& h:f.hits)
   printf("tick %d event %d recipient %d %s part %d loss %.2f VP rate +%.3f/s%s\n",
          s.tick,h.id,1-h.attacker,names[int(h.kind)],h.region,h.amount,h.rate,h.disabled?" limb failing":"");
  for(int i:{0,1}){
   auto& o=s.opening[i];
   if(o.tick==s.tick)
    printf("tick %d event %d %s after %d ticks, rate +%.3f/s, total %.3f/s\n",
           s.tick,o.id,o.through?"withdrawn, right through,":"withdrawn",o.duration,o.increase,s.score.bleed[i]);
  }
  for(int i:{0,1})if(s.reached[i].organ>=0)
   printf("tick %d recipient %d %s, vigour %.2f\n",s.tick,i,organ_names[s.reached[i].organ],s.players[i].vitals.vigor);
  for(int i:{0,1}){
   auto& p=s.players[i];
   if(p.dynamics.paired!=joined[i]){joined[i]=p.dynamics.paired;printf("tick %d player %d %s\n",s.tick,i,joined[i]?"puts both hands to the sword":"lets go with one hand");}
   if(p.freed>freed[i]){freed[i]=p.freed;printf("tick %d player %d breaks free%s\n",s.tick,i,s.players[1-i].dynamics.attached?"":", the other loses the sword");}
  }
  for(int i:{0,1}){bool a=s.players[i].dynamics.attached;if(a&&!armed[i])printf("tick %d player %d picks the sword up again\n",s.tick,i);armed[i]=a;}
  if(s.finish<0)for(int i:{0,1}){
   auto&d=s.players[i].dynamics;
   if(fallen[i]!=d.down){
    printf("tick %d player %d %s, sole load %.1f N, vertical speed %+.3f m/s\n",
           s.tick,i,d.down?"down":"upright",d.sole_load,d.velocity_cm.y);
    fallen[i]=d.down;
   }
   if(down<0&&d.down)down=i;
   if(i==down&&!d.down&&rise<0)rise=s.tick;
  }
 }
 assert(first>0&&rise>first&&rise<s.finish&&s.score.verdict.reason==Loss);
 assert(session.tape.marks.size()>1);
 printf("First crossing %d. Player %d recovered at %d. Death %d. End %d.\n",first,down,rise,s.finish,s.tick);
 std::ofstream("game/training/exchange.misura")<<session.run("T");
}
