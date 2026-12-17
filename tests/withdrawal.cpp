// This probe runs against both the previous release and the current rules.
// The same two bodies and inputs are used for automatic and deliberate returns.
#include "scenes.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace misura;

enum Response{Wait,KeyPull,WheelPull,MoveAway};
struct Outcome{
 int contact=0,cleared=0;
 double speed=0,rate=0;
 int duration()const{return cleared-contact;}
};
static Outcome play(int slot,int weighted,Action action,Response response){
 auto cfg=blank(1.90);
 cfg.style=weighted;
 Tape tape(cfg);auto& s=tape.state;
 auto& f=s.players[slot];
 int other=1-slot,withdrawals=0;
 Outcome run;
 for(int t=1;t<=550;t++){
  Trace row{t};
  if(t==1){row.aim(other,.74,.57);row.aim(slot,.098,-.127);}
  if(t==35&&action==Prepared)row.tap(slot,Pull);
  if(t==154)row.tap(slot,Push);
  if(run.contact&&t==run.contact+16){
   assert(f.engagement.active());
   if(response==KeyPull)row.tap(slot,Pull);
   if(response==WheelPull)row.key(slot,Pull,1.,0.,1);
   if(response==MoveAway)row.key(slot,Back);
  }
  auto frame=tape.advance(row.cmds);
  if(!frame.hits.empty()){
   assert(!run.contact&&frame.hits.size()==1);
   auto& hit=frame.hits.front();
   assert(hit.kind==Injury::Point&&hit.attacker==slot&&hit.move==action);
   run.contact=t;run.speed=hit.speed;run.rate=hit.rate+hit.extra;
  }
  auto& exit=s.opening[other];
  if(exit.tick==t){
   ++withdrawals;
   assert(exit.id==1&&exit.depth>.01&&!f.engagement.active());
   assert(std::abs(s.score.bleed[other]-run.rate)<1.e-8);
   run.cleared=t;
  }
  auto gap=measure_overlap(s);
  assert(max(gap.opposing,gap.self)<.00001);
  assert(s.finish<0&&f.dynamics.attached);
 }
 assert(run.contact>154&&run.duration()>16&&withdrawals==1);
 assert(tape.marks.size()==1&&tape.marks[0].opened.tick==run.cleared);
 assert(!f.preparing()&&f.act==Idle&&f.serial==1);
 auto before=tape.restore(run.cleared-1);
 assert(before.players[slot].engagement.active()&&before.score.bleed[other]<run.rate);
 auto replay=tape.restore(run.cleared);
 assert(!replay.players[slot].engagement.active()&&replay.opening[other].id==1);
 return run;
}

#if !defined(MISURA_BASELINE)
static void resistance(){
 for(int heavy:{0,1})for(int slot:{0,1})for(int mode=0;mode<6;mode++){
  auto cfg=blank(6.);cfg.style=heavy;
  State s(cfg);
  physics::BodyState a(s.players[slot]),b(s.players[1-slot]);
  int link=3;auto l=surfaces[link];
  // An isolated synthetic pair in free space. The moving link carries the
  // reaction at the closest point. Translation shared by both is irrelevant.
  b.x[l.a]={0.,1.,0.};b.x[l.b]={0.,2.,0.};
  a.x[Tip]={surfaces[steel].r+l.r-(mode==4?-.01:.02),1.35,0.};
  a.old=a.x;b.old=b.x;
  a.f.engagement={link,1,1,.03,.02,.02,.3};
  if(mode==3)a.f.engagement={};
  if(mode==5)a.d.attached=false;
  for(auto& p:b.x)p.z+=.01;
  a.x[Tip].z+=.01;
  a.x[Tip].x+=mode==1?-.002:mode==2?0.:.002;
  Points ax=a.x,bx=b.x;
  physics::ExitDrag drag;
  drag.prepare(a,b,dt,10);
  for(int pass=0;pass<10;pass++)drag.solve(a,b);
  V total{};
  for(int n=0;n<N;n++)
   total=total+(a.x[n]-ax[n])*a.mass[n]+(b.x[n]-bx[n])*b.mass[n];
  assert(total.len()<1.e-12);
  double impulse=(ax[Tip]-a.x[Tip]).len()*a.mass[Tip]/dt;
  if(!mode){
   assert(impulse>0&&impulse<=tune.exit_force*dt+1.e-10);
   auto reaction=physics::Patch::mix_at(b.x,l,.35)-physics::Patch::mix_at(bx,l,.35);
   double exit_speed=(a.x[Tip].x-a.old[Tip].x-reaction.x)/dt;
   assert(exit_speed>=-1.e-10&&exit_speed<.002/dt);
  }else assert(impulse<1.e-12);
 }
}
#endif

int main(){
#if !defined(MISURA_BASELINE)
 resistance();
#endif
 for(int weighted:{0,1})for(auto action:{Quick,Prepared}){
  Outcome result[4];
  for(auto response:{Wait,KeyPull,WheelPull,MoveAway}){
   auto first=play(0,weighted,action,response);
   auto second=play(1,weighted,action,response);
   assert(first.cleared==second.cleared&&first.contact==second.contact);
   assert(std::abs(first.speed-second.speed)<1.e-7);
   result[response]=first;
  }
  auto& wait=result[Wait];auto& pull=result[KeyPull];
  assert(result[WheelPull].cleared==pull.cleared);
#if !defined(MISURA_BASELINE)
  assert(pull.duration()>24&&pull.cleared+15<wait.cleared);
  assert(result[MoveAway].cleared<wait.cleared);
#endif
  printf("%s %s %.3f %d %d %d\n",weighted?"Weighted":"Standard",
         action==Quick?"Quick":"Prepared",wait.speed,wait.duration(),
         pull.duration(),result[MoveAway].duration());
 }
}
