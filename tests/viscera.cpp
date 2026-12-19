// An opened trunk: a hard cut from a long blade opens it, the bowel comes
// out link by link and lies on the floor, the same tick always gives the
// same picture, and it costs next to nothing.
#include "scenes.hpp"
#include "../native/bridge/session.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
using namespace misura;
int main(){
 int failed=0;
 auto check=[&](bool ok,const char* what){printf("%s %s\n",ok?"PASS":"FAIL",what);failed+=!ok;};
 // Master duels until one opens a belly.
 int opened=0,bellies=0,chests=0,seed=-1,tick=-1,victim=-1;
 for(int k=0;k<400&&seed<0;k++){
  Settings cfg=blank(5.85);cfg.seed=90000+k;cfg.levels[0]=cfg.levels[1]=3;
  State s(cfg);
  for(int t=1;t<=24000&&(s.finish<0||s.tick-s.finish<480);t++){
   step(s);
   for(int i:{0,1})for(auto& g:s.viscera[i].gashes)if(g.tick==s.tick){
    opened++;bellies+=g.kind==0;chests+=g.kind==2;
    if(g.kind==0&&seed<0){seed=cfg.seed;tick=s.tick;victim=i;}
   }
  }
 }
 printf("%d trunks opened in the duels searched, %d bellies, %d chests\n",opened,bellies,chests);
 check(seed>=0,"a hard cut opens a belly");
 if(seed<0){printf("Checks failed %d\n",failed);return 1;}
 Settings cfg=blank(5.85);cfg.seed=seed;cfg.levels[0]=cfg.levels[1]=3;
 Tape tape(cfg);
 double longest=0;int most=0;bool kept=true,floor=true;
 auto t0=std::chrono::steady_clock::now();
 while(tape.state.tick<tick+1440&&tape.duration()<30000){
  tape.advance();
  for(auto& u:tape.state.viscera[victim].guts){
   most=max(most,u.out);
   for(int k=1;k<u.out;k++){
    double len=(u.x[k]-u.x[k-1]).len();longest=max(longest,len);
    if(len>Gut::link*1.25)kept=false;
    if(k<u.out-1&&u.x[k].y<Gut::radius-1e-9)floor=false;
   }
  }
 }
 double total=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
 printf("seed %d: belly opened at tick %d, a loop of %d links six seconds later, longest link %.1f cm\n",seed,tick,most,longest*100);
 check(most>=12,"the bowel comes out");
 check(kept,"its links keep their length");
 check(floor,"it lies on the floor, not in it");
 // Seek back and forward: the same tick, the same bowel.
 State a=tape.restore(tick+600),b=tape.restore(tick+600);
 bool same=a.viscera[victim].guts.size()==b.viscera[victim].guts.size();
 for(size_t k=0;same&&k<a.viscera[victim].guts.size();k++){
  auto& p=a.viscera[victim].guts[k];auto& q=b.viscera[victim].guts[k];
  same=p.out==q.out;for(int n=0;same&&n<p.out;n++)same=(p.x[n]-q.x[n]).sq()==0.;
 }
 State live=tape.state;State replay=tape.restore(tape.state.tick);
 for(size_t k=0;same&&k<live.viscera[victim].guts.size();k++)
  for(int n=0;n<live.viscera[victim].guts[k].out;n++)same=same&&(live.viscera[victim].guts[k].x[n]-replay.viscera[victim].guts[k].x[n]).sq()==0.;
 check(same,"a seek and a replay give the same bowel");
 // What it costs: the bowel alone, many times over.
 Viscera v=tape.state.viscera[victim];const Fighter& f=tape.state.players[victim];
 auto t1=std::chrono::steady_clock::now();
 for(int k=0;k<24000;k++)viscera::step(v,f,tape.state.tick+k);
 double each=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t1).count()/24000;
 printf("duel played at %.0f ticks a second; the bowel takes %.2f microseconds a tick\n",tape.duration()/total,each);
 check(each<20.,"it costs next to nothing");
 printf("Checks failed %d\n",failed);
 return failed?1:0;
}
