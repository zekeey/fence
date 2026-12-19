// Duels between computer players of different strength, each pairing played
// from both slots. Usage: skill <strong> <weak> <first seed> <end seed> [arms]
#include "scenes.hpp"
#include <cstdio>
#include <cstdlib>
using namespace misura;
int main(int argc,char**argv){
 int strong=argc>1?std::atoi(argv[1]):3,weak=argc>2?std::atoi(argv[2]):1;
 int begin=argc>3?std::atoi(argv[3]):0,end=argc>4?std::atoi(argv[4]):20;
 int arms=argc>5?std::atoi(argv[5]):0;
 std::puts("seed,slot,winner,reason,ticks,first,hits_strong,hits_weak,wounds_strong,wounds_weak");
 for(int k=begin;k<end;k++)for(int slot:{0,1}){
  Settings cfg=blank(5.85);
  cfg.seed=50000+k;cfg.levels[slot]=strong;cfg.levels[1-slot]=weak;cfg.arms=arms;
  State s(cfg);
  int first=-1,hits[2]={},wounds[2]={};
  for(int t=1;t<=108000&&s.finish<0;++t){
   auto frame=step(s);
   for(auto&h:frame.hits){
    int who=h.attacker==slot?0:1;
    ++hits[who];
    if(h.kind!=Injury::Scratch){++wounds[who];if(first<0)first=who;}
   }
  }
  auto&v=s.score.verdict;
  // 0 the stronger player won, 1 the weaker, -1 neither.
  int winner=v.winner<0?-1:v.winner==slot?0:1;
  std::printf("%u,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",cfg.seed,slot,winner,int(v.reason),s.tick,first,
              hits[0],hits[1],wounds[0],wounds[1]);
  std::fflush(stdout);
 }
}
