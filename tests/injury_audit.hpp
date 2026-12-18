#pragma once
#include "scenes.hpp"
#include <cstdio>
#include <cstdlib>
#include <set>

namespace misura {
// Count openings separately from impacts. Reconstruct each player's
// health and accumulated loss independently on every tick, even on death.
struct InjuryAudit{
 int cuts=0,scratches=0,points=0,critical=0,arms=0,legs=0;
 int embedded=0,withdrawals=0,longest=0;
 std::set<int> closed;
 double deepest=0.;
 int organ[Organs]={};
 int severed=0;
 void check(const State& s,const Score& old,const Frame& frame){
  for(int i:{0,1}){
   auto fail=[&](const char* why){
    std::fprintf(stderr,"%s, seed %u tick %d slot %d\n",why,s.cfg.seed,s.tick,i);
    std::exit(1);
   };
   double hp=old.hp[i],rate=old.bleed[i];
   if(!old.verdict.final())hp-=rate*dt*s.players[i].vitals.clot;
   int count=0;
   for(auto& h:frame.hits)if(h.attacker==1-i){
    if(++count>4||old.verdict.final()||(h.region!=region(h.bone)&&h.kind!=Injury::Sever)||h.time<0||h.time>1)fail("invalid hit");
    switch(h.kind){
     case Injury::Scratch:
      if((h.amount>0&&h.amount>=hp)||h.rate||h.extra||h.disabled||(frame.hits.size()==1&&!s.players[1-i].lodged()&&s.score.condition[i][h.region]!=old.condition[i][h.region]))
       fail("scratch caused persistent injury");
      scratches++;break;
     case Injury::Cut:cuts++;break;
     case Injury::Sever:
      if(!s.players[1-i].weapon().slice||!s.players[i].lost[h.region].level||(h.region<2&&s.finish!=s.tick))fail("impossible cut");
      severed++;break;
     case Injury::Point:
      if(!h.endpoint||h.rate<=0||h.extra<=0)fail("ungraded point");
      points++;break;
    }
    if(h.disabled){
     if(h.region<2||s.score.condition[i][h.region]>0)fail("missing impairment");
     if(h.region<4)arms++;else legs++;
    }
    hp-=h.amount;rate+=h.rate;
   }
   auto& n=s.reached[i];
   if(n.loss<0||(n.loss>0&&(old.verdict.final()||(!s.players[1-i].engaged()&&!s.players[1-i].weapon().sabre))))fail("organ harmed without a blade");
   rate+=n.loss;if(n.organ>=0){critical++;organ[n.organ]++;}
   auto& o=s.opening[i];
   if(o.tick==s.tick){
    if(!closed.insert(o.id).second||o.increase<=0||o.depth<=.0001||s.finish>=0)fail("invalid withdrawal");
        rate+=o.increase;withdrawals++;
   }
   if(std::abs(max(0.,hp)-s.score.hp[i])>1e-7||std::abs(rate-s.score.bleed[i])>1e-7)
    fail("health or loss mismatch");
   // Strength only ever drains, at a bounded rate.
   for(int k=0;k<6;k++){
    double drop=old.function[i][k]-s.score.function[i][k];
    auto& harm=s.players[i].vitals.harm;
    if(k>=2&&s.players[i].lost[k].level)continue;
    if(k>=2&&(harm[LowCord]>=.35||(k>=4&&harm[BackCord]>=.35)))continue;
    if(drop<0||drop>tune.fade*1.35*dt+1e-9)fail("limb lost strength at once");
   }
   for(auto& e:s.players[1-i].passages)if(e.active()){
    if(!e.id&&s.finish<0)fail("entry without a wound");
    if(e.link>=steel||region(e.link)!=e.part||e.depth>length)fail("invalid passage");
    deepest=max(deepest,e.depth);
    if(e.lodged()&&s.finish<0){embedded++;longest=max(longest,s.tick-e.start);}
   }
  }
 }
};
}
