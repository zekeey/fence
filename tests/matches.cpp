#include "injury_audit.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace misura;
int main(int argc,char**argv){
 int begin=argc>1?std::atoi(argv[1]):0,end=argc>2?std::atoi(argv[2]):100;
 bool setups=argc>3&&!std::strcmp(argv[3],"--setups");
 if(setups)std::printf("gap,level,reinforced,weighted,slot,advance,");
 puts("seed,mode,ticks,hits,contacts,bound,falls,recoveries,reason,winner,lowest,highest,overlap,air_ticks,settled_chest,sole_gap,grip_gap,settling_overlap,self_overlap,body_air_ticks,body_gap,rising_ticks,rising_gap,cuts,scratches,points,critical,arm_losses,leg_losses,embedded_ticks,withdrawals,max_hold_age,max_entry");
 for(int k=begin;k<end;k++)for(int m=0;m<(setups?4:5);m++){
  Settings cfg=blank(5.85);
  cfg.seed=34000+k;cfg.levels[0]=cfg.levels[1]=2;
  int player=m==2?1:0;
  bool advance=m==1||m==2;
  if(advance)cfg.levels[player]=0;
  cfg.armour=cfg.style=m==3;cfg.contest=m!=4;
  if(setups){
   // Ten Practice distances plus the standard opening. Test a still
   // player and a held advance in each slot against each difficulty.
   int gap=k%11,loadout=k/11%4;
   cfg.gap=gap==10?5.85:1.75+.5*gap;
   cfg.seed=36000+k/132;
   cfg.armour=loadout&1;cfg.style=loadout>>1;
   player=m%2;advance=m>=2;
   cfg.levels[player]=0;cfg.levels[1-player]=1+k/44%3;
  }
  State s(cfg);InjuryAudit audit;
  int folded=0,recovered=0,bound=0,flight[2]={},air=0;
  int ungrounded[2]={},body_air=0,rising[2]={},rise_air=0;
  double body_gap=0,rise_gap=0;
  double peak=0,low=2.,overlap=0,rest=0,sole_gap=0,grip_gap=0,settling=0,self=0;
  bool was[2]={};
  for(int t=1;t<=108000&&(s.finish<0||s.tick-s.finish<840);++t){
   Trace row{t};
   if(advance&&t==1)row.key(player,Forward);
   auto old=s.score;
   auto frame=step(s,row.cmds);
   audit.check(s,old,frame);
   bound+=s.bind_age>0;
   auto residual=measure_overlap(s);
   if(s.finish<0)overlap=max(overlap,residual.opposing);
   else settling=max(settling,residual.opposing);
   self=max(self,residual.self);
   if(max(residual.opposing,residual.self)>.00001){
    fprintf(stderr,"Overlap at case %d seed %u mode %d tick %d, opposing %.6f mm, self %.6f mm\n",
            k,cfg.seed,m,t,residual.opposing*1000,residual.self*1000);
    return 1;
   }
   for(int i:{0,1}){
    auto&x=s.players[i].rig.joints;auto&d=s.players[i].dynamics;
    auto fail=[&](const char*msg){
     fprintf(stderr,"%s case %d seed %u mode %d slot %d tick %d\n",msg,k,cfg.seed,m,i,t);std::exit(1);
    };
    if(s.pause||s.round!=1||s.score.hp[i]>old.hp[i])fail("reset on contact");
    if((s.finish>=0)!=(s.score.hp[0]<=0||s.score.hp[1]<=0))fail("result without death");
    for(int n=0;n<N;n++){
     if(!std::isfinite(x[n].sq())||x[n].y<physics::radius[n]-1e-7){fprintf(stderr,"point %d height %.9f floor %.4f down %d kneel %.2f paired %d attached %d limp %d\n",n,x[n].y,physics::radius[n],d.down,d.kneel,d.paired,d.attached,d.limp);fail("invalid position or ground contact");}
    }
    if(s.finish<0){
     low=min(low,x[0].y);peak=max(peak,x[0].y);
     if(d.down&&!was[i])folded++;
     if(!d.down&&was[i]){
      if(!d.support||d.sole_load<=0||std::abs(d.velocity_cm.y)>=.62)fail("unloaded recovery");
      recovered++;
     }
     was[i]=d.down;
     double gap=1e9;
     for(int a:physics::feet)gap=min(gap,x[a].y-physics::radius[a]);
     // A low blade or guard is 14 to 32 mm thick. Standing on one is not flight.
     bool standing=d.support||(gap<.034&&gap>.010);
     flight[i]=standing||x[0].y<.69?0:flight[i]+1;
     air=max(air,flight[i]);
     if(x[0].y>=.69)sole_gap=max(sole_gap,gap);
     // Also catch a launch from a low crouch. Track unpowered falls in
     // the whole-body sample and powered upward recoveries separately.
     double clearance=body_clearance(s.players[i]);
     bool ascending=d.down&&d.control>0&&d.velocity_cm.y>0;
     ungrounded[i]=clearance>.003?ungrounded[i]+1:0;
     rising[i]=ascending&&clearance>.003?rising[i]+1:0;
     body_air=max(body_air,ungrounded[i]);
     body_gap=max(body_gap,clearance);
     rise_air=max(rise_air,rising[i]);
     if(ascending)rise_gap=max(rise_gap,clearance);
     if(d.attached){
      double palm=palm_at(s.players[i].grip,d.holding);
      // A sword taken off the floor is drawn into the palm over a quarter second.
      if(d.closing>.06)fail("loose hold");
      grip_gap=max(grip_gap,(x[4+6*d.holding]-mix(x[Butt],x[Tip],palm)).len()-d.closing);
     }
     // A jammed sword can strain the grip for an instant.
     if(grip_gap>.012)fail("detached hand");
     // Joined by a blade, one may stand on the other or hang from him.
     bool joined=s.players[0].lodged()||s.players[1].lodged();
     if(x[0].y>1.10||flight[i]>(joined?240:60))fail("unsupported stance");
    }else if(s.score.hp[i]<=0){
     if(s.tick>s.finish&&(!d.limp||d.attached))fail("control after death");
     if(s.tick-s.finish==840)rest=max(rest,x[1].y);
    }
   }
  }
  if(s.finish<0||s.tick!=s.finish+840){
   fprintf(stderr,"Incomplete duel or settling interval, case %d seed %u mode %d\n",k,cfg.seed,m);
   return 1;
  }
  if(setups)std::printf("%.2f,%d,%d,%d,%d,%d,",cfg.gap,cfg.levels[1-player],cfg.armour,cfg.style,player,int(advance));
  printf("%u,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.6f,%.6f,%.9f,%d,%.4f,%.6f,%.6f,%.9f,%.9f,%d,%.6f,%d,%.6f",
   cfg.seed,m,s.finish,s.seq,s.cues,bound,folded,recovered,int(s.score.verdict.reason),s.score.verdict.winner,low,peak,overlap,air,rest,sole_gap,grip_gap,settling,self,body_air,body_gap,rise_air,rise_gap);
  printf(",%d,%d,%d,%d,%d,%d,%d,%d,%d,%.6f\n",audit.cuts,audit.scratches,audit.points,audit.critical,
         audit.arms,audit.legs,audit.embedded,audit.withdrawals,audit.longest,audit.deepest);
  fflush(stdout);
 }
}
