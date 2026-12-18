// Measure how long a lasting contact takes to clear in ordinary AI duels,
// with and without an extra early pull. The AI also pulls on its own. This is a study, not part of tools/test.sh.
//   c++ -std=c++17 -O3 -ffp-contract=off tests/pull_study.cpp -o build/pull_study
#include "scenes.hpp"
#include <algorithm>
#include <cstdio>
#include <vector>
using namespace misura;

int main(){
 constexpr int wait=48;
 for(bool pull:{false,true}){
  std::vector<int> after;int requests=0,unfinished=0;
  for(int k=0;k<300;k++)for(int loadout:{0,1}){
   Settings cfg=blank(5.85);cfg.seed=34000+k;
   cfg.levels[0]=cfg.levels[1]=2;cfg.style=cfg.armour=loadout;
   State s(cfg);bool asked[2]={};
   for(int t=1;t<108000&&s.finish<0;t++){
    int start[2];
    for(int i:{0,1}){
     auto& f=s.players[i];auto& e=f.held();
     bool in=f.engaged();
     start[i]=in?e.start:-1;
     if(!in){asked[i]=false;continue;}
     bool able=!f.dynamics.down&&!f.dynamics.stunned&&f.ready_hand();
     if(asked[i]||!f.lodged()||t-e.start<wait||!able)continue;
     asked[i]=true;requests++;
     if(pull){f.input({i,t,0,s.seq,Pull,1});f.input({i,t,1,s.seq,Pull,0});}
    }
    step(s);
    for(int i:{0,1})if(asked[i]){
     if(start[i]>=0&&!s.players[i].engaged())after.push_back(s.tick-start[i]-wait);
     else if(s.finish>=0)unfinished++;
    }
   }
  }
  std::sort(after.begin(),after.end());
  auto at=[&](double q){return after[size_t(q*(after.size()-1))]/.24;};
  std::printf("%-9s contacts %d, cleared %zu, duel ended first %d, ms p50 %.0f p90 %.0f p95 %.0f p99 %.0f max %.0f\n",
              pull?"Pull":"Automatic",requests,after.size(),unfinished,at(.5),at(.9),at(.95),at(.99),at(1));
 }
}
