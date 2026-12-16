#include "scenes.hpp"
#include <cstdio>
#include <cstdlib>
using namespace misura;
int main(int argc,char**argv){
 int begin=argc>1?std::atoi(argv[1]):0,end=argc>2?std::atoi(argv[2]):100;
 puts("seed,mode,ticks,hits,contacts,bound,falls,recoveries,reason,winner,lowest,highest,overlap,air_ticks,settled_chest");
 for(int k=begin;k<end;k++)for(int m=0;m<5;m++){
  Settings cfg=blank(5.85);
  cfg.seed=34000+k;cfg.levels[0]=cfg.levels[1]=2;
  int player=m==2?1:0;
  bool manual=m==1||m==2;
  if(manual)cfg.levels[player]=0;
  cfg.armour=cfg.style=m==3;cfg.contest=m!=4;
  State s(cfg);
  int folded=0,recovered=0,bound=0,flight[2]={},air=0;
  double peak=0,low=2.,overlap=0,rest=0;
  bool was[2]={};
  for(int t=1;t<=108000&&(s.finish<0||s.tick-s.finish<840);++t){
   Trace row{t};
   if(manual&&t==1)row.key(player,Forward);
   auto old=s.score;
   step(s,row.cmds);
   bound+=s.bind_age>0;
   for(int i:{0,1}){
    auto&x=s.players[i].rig.joints;auto&d=s.players[i].dynamics;
    auto fail=[&](const char*msg){
     fprintf(stderr,"%s seed %u mode %d slot %d tick %d\n",msg,cfg.seed,m,i,t);std::exit(1);
    };
    if(s.pause||s.round!=1||s.score.hp[i]>old.hp[i])fail("reset on contact");
    if((s.finish>=0)!=(s.score.hp[0]<=0||s.score.hp[1]<=0))fail("result without death");
    for(int n=0;n<N;n++){
     if(!std::isfinite(x[n].sq())||x[n].y<physics::radius[n]-1e-7)fail("invalid position or ground contact");
    }
    if(s.finish<0){
     low=min(low,x[0].y);peak=max(peak,x[0].y);
     if(d.down&&!was[i])folded++;
     if(!d.down&&was[i])recovered++;
     was[i]=d.down;
     flight[i]=d.support||x[0].y<.69?0:flight[i]+1;
     air=max(air,flight[i]);
     Shape item=shape(x,steel);
     for(auto&target:body(s.players[1-i]))overlap=max(overlap,-distance(item,target).d);
     overlap=max(overlap,-s.clearance);
     if(x[0].y>1.25||flight[i]>125)fail("unsupported stance");
    }else if(s.score.hp[i]<=0)rest=x[1].y;
   }
  }
  printf("%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.6f,%.6f,%.8f,%d,%.4f\n",
   cfg.seed,m,s.finish,s.seq,s.cues,bound,folded,recovered,int(s.score.verdict.reason),s.score.verdict.winner,low,peak,overlap,air,rest);
  fflush(stdout);
 }
}
