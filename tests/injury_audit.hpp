#pragma once
#include "scenes.hpp"
#include <cstdio>
#include <cstdlib>

namespace misura {
// Count openings separately from impacts. Reconstruct each player's
// health and accumulated loss independently on every tick, even on death.
struct InjuryAudit{
 int cuts=0,scratches=0,points=0,critical=0,arms=0,legs=0;
 int embedded=0,withdrawals=0,longest=0,last_id[2]={};
 double deepest=0.;
 void check(const State& s,const Score& old,const Frame& frame){
  for(int i:{0,1}){
   auto fail=[&](const char* why){
    std::fprintf(stderr,"%s, seed %u tick %d slot %d\n",why,s.cfg.seed,s.tick,i);
    std::exit(1);
   };
   double hp=old.hp[i],rate=old.bleed[i];
   if(!old.verdict.final())hp-=rate*dt;
   int count=0;
   for(auto& h:frame.hits)if(h.attacker==1-i){
    if(++count>1||old.verdict.final()||h.region!=region(h.bone)||h.time<0||h.time>1)fail("invalid hit");
    switch(h.kind){
     case Injury::Scratch:
      if(h.amount>=hp||h.rate||h.extra||h.disabled||s.score.condition[i][h.region]!=old.condition[i][h.region])
       fail("scratch caused persistent injury");
      scratches++;break;
     case Injury::Cut:cuts++;break;
     case Injury::Point:
      if(!h.endpoint||h.rate<=0||h.extra<=0)fail("ungraded point");
      points++;break;
     case Injury::Critical:
      if(!h.endpoint||!core_sensor(h.bone,h.along)||s.score.hp[i]>0)fail("critical without core contact");
      critical++;break;
    }
    if(h.disabled){
     if(h.region<2||s.score.condition[i][h.region]>0||!s.players[i].disabled(h.region))fail("missing impairment");
     if(h.region<4)arms++;else legs++;
    }
    hp-=h.amount;rate+=h.rate;
   }
   auto& o=s.opening[i];
   if(o.tick==s.tick){
    if(o.id<=last_id[i]||o.increase<=0||o.depth<=.0001||s.finish>=0)fail("invalid withdrawal");
    last_id[i]=o.id;
    rate+=o.increase;withdrawals++;
   }
   if(std::abs(max(0.,hp)-s.score.hp[i])>1e-7||std::abs(rate-s.score.bleed[i])>1e-7)
    fail("health or loss mismatch");
   auto& e=s.players[1-i].engagement;
   if(e.active()){
    if(e.link>=steel||e.depth>e.allowance+.00001||e.allowance>surfaces[e.link].r*.51)fail("entry outside allowance");
    deepest=max(deepest,e.depth);
    if(e.depth>.0001&&s.finish<0){embedded++;longest=max(longest,s.tick-e.start);}
   }
  }
 }
};
}
