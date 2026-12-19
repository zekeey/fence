// Makes the bundled example: two Rival controllers whose duel tells the
// whole story the game shows off. Searches seeds from 34086 until one does,
// writes its recording and the ticks of each moment, which the injuries
// scenario in verification.gd checks, and prints its event log.
#include "scenes.hpp"
#include "../native/bridge/session.hpp"
#include <fstream>
#include <cassert>
#include <map>
#include <string>
using namespace misura;
// Each moment the example shows off, where it first happens and who it
// happens to. The order does not matter. `who` is the fighter the injuries
// scenario looks at for that moment.
struct Story{
 std::map<std::string,int> at,who;
 bool whole()const{
  for(auto k:{"before","lodged","opened","drive","freed","scratch","reach","picked","first_up","recovered","kneel","out","finish"})
   if(!at.count(k))return false;
  return true;
 }
};
static Story tell(unsigned seed,bool log,Session& session){
 Settings cfg;
 cfg.levels[0]=cfg.levels[1]=2;
 cfg.seed=seed;
 session.tape=Tape(cfg);auto&s=session.tape.state;
 Story st;
 auto mark=[&](const char* k,int i){if(!st.at.count(k)){st.at[k]=s.tick;st.who[k]=i;}};
 auto seen=[&](const char* k){return st.at.count(k)>0;};
 int down=-1,rise=-1,first=-1,fetcher=-1;
 bool fallen[2]={},joined[2]={},armed[2]={true,true};int freed[2]={-1000,-1000};
 while(s.tick<18000&&(s.finish<0||s.tick-s.finish<840)){
  auto f=session.tape.advance();
  if(s.onset&&first<0)first=s.tick;
  auto& marks=session.tape.marks;
  // The first wound: a point lodged in a lung, alone, then pulled out right through.
  if(marks.size()==1&&!seen("lodged")&&s.tick>=marks[0].tick+24){
   int b=marks[0].hit.attacker;auto& e=s.players[b].held();
   if(e.lodged()&&(e.organ==LungR||e.organ==LungL)&&marks[0].opened.tick<0&&e.depth>0){
    mark("lodged",1-b);st.at["before"]=max(1,marks[0].tick-60);st.who["before"]=1-b;st.at["organ"]=e.organ;
   }
  }
  if(seen("lodged")&&!seen("opened")&&marks.size()==1&&marks[0].opened.tick==s.tick&&marks[0].opened.through)mark("opened",st.who["lodged"]);
  for(int i:{0,1}){
   auto& me=s.players[i];auto& you=s.players[1-i];
   // Both hands on the sword, driving it into someone on his knees.
   if(me.brace>=.9&&me.dynamics.paired&&me.dynamics.slack<=0.&&you.driven&&you.dynamics.kneel>=.9&&you.rig.joints[1].y<1.05&&you.rig.joints[1].y>.6)mark("drive",i);
   // Twisting free; the other loses his sword.
   if(you.freed==s.tick-1&&!me.dynamics.attached&&me.dynamics.down&&you.vitals.vigor>=.5)mark("freed",i);
   if(!me.dynamics.attached&&me.near_sword&&me.fetching&&!seen("reach")){mark("reach",i);fetcher=i;}
   if(i==fetcher&&seen("reach")&&me.dynamics.attached&&me.ready_hand()&&me.dynamics.down)mark("picked",i);
   if(seen("freed")&&!you.dynamics.down&&me.dynamics.down)mark("first_up",i);
   if(seen("picked")&&!me.dynamics.down&&!you.dynamics.down&&!seen("recovered")){
    int weak=-1;for(int k=2;k<6;k++)if(s.score.function[i][k]<75.&&(weak<0||s.score.function[i][k]<s.score.function[i][weak]))weak=k;
    if(weak>=0){mark("recovered",i);st.at["limb"]=weak;}
   }
   if(me.dynamics.kneel>=.9&&!me.vitals.out&&s.finish<0&&!me.dynamics.limp&&s.tick>2400)mark("kneel",i);
   if(me.vitals.out&&me.dynamics.limp&&s.finish<0)mark("out",i);
  }
  if(!marks.empty()&&marks.back().tick==s.tick&&marks.back().hit.kind==Injury::Scratch&&marks.back().hit.rate==0)mark("scratch",1-marks.back().hit.attacker);
  if(s.finish==s.tick&&s.score.verdict.reason==Loss)mark("finish",s.score.verdict.winner);
  if(!log)continue;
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
 if(log)printf("First crossing %d. Player %d recovered at %d. Death %d. End %d.\n",first,down,rise,s.finish,s.tick);
 return st;
}
int main(){
 unsigned seed=34086;
 for(;seed<40000;seed++){Session trial;if(tell(seed,false,trial).whole())break;}
 assert(seed<40000);
 Session session;
 Story st=tell(seed,true,session);
 assert(st.whole()&&session.tape.marks.size()>1);
 printf("Seed %u.",seed);
 for(auto& [k,t]:st.at)printf(" %s %d%s",k.c_str(),t,st.who.count(k)?(st.who[k]?"(1)":"(0)"):"");
 printf("\n");
 std::ofstream("game/training/exchange.misura")<<session.run("T");
 std::ofstream ticks("game/training/exchange.ticks");
 ticks<<"seed "<<seed<<"\n";
 for(auto& [k,t]:st.at)ticks<<k<<" "<<t<<" "<<(st.who.count(k)?st.who[k]:-1)<<"\n";
}
