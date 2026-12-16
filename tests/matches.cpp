#include "../native/simulation.hpp"
#include <cstdio>
#include <cstdlib>
using namespace misura;
int main(int argc,char**argv){
 int begin=argc>1?std::atoi(argv[1]):0, end=argc>2?std::atoi(argv[2]):100;
 for(int i=begin;i<end;i++)for(int mode:{1,0}){
  Settings c;c.seed=34000+i;c.levels[0]=c.levels[1]=2;c.contest=mode;
  State s(c);
  int rounds=0,moving=0,active=0,doubles=0,counts[5]={},elapsed=0;
  int beginCues=0,resets=0;bool moved=false;
  V start;
  while(s.tick<240*150&&s.finish<0){
   if(!s.pause){
    ++active;elapsed++;
    auto f=step(s);
    for(int slot:{0,1}){
     const auto&p=s.players[slot];
     if(p.pos.y!=0||p.vel.y!=0||min(p.rig.joints[7].y,p.rig.joints[13].y)!=ankle_height){
      fprintf(stderr,"lost ground seed %u mode %d tick %d slot %d\n",c.seed,mode,s.tick,slot);
      return 1;
     }
     double clearance=body_gap(s.players[slot].actual,body(s.players[1-slot]));
     if(clearance< -1e-7){
      fprintf(stderr,"overlap seed %u mode %d tick %d slot %d gap %.10f\n",c.seed,mode,s.tick,slot,clearance);
      return 1;
     }
    }
    if(s.onset)start=s.crossing;
    if(s.bind_age>=36&&(s.crossing-start).len()>.022)moved=true;
    for(auto&x:s.players)if(x.launch==s.tick)counts[x.act]++;
    if(!f.hits.empty()){
     rounds++;moving+=moved;doubles+=s.score.verdict.reason==Double;
     printf("round,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",c.seed,mode,rounds,elapsed,moved,s.cues-beginCues,counts[1],counts[2],counts[3],counts[4],s.score.verdict.reason,s.score.verdict.winner,s.stalls,s.tick);
     moved=false;elapsed=0;beginCues=s.cues;resets++;
    }
   }else step(s);
  }
  printf("match,%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",c.seed,mode,rounds,active,moving,s.cues,counts[1],counts[2],counts[3],counts[4],s.score.verdict.reason,s.score.verdict.winner,s.stalls,s.tick);
  fflush(stdout);
 }
}
