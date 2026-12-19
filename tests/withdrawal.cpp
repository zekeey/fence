// The same thrust cleared four ways: left alone, a key, the wheel, a step.
#include "scenes.hpp"
#include <cassert>
#include <cstdio>
using namespace misura;

enum Response{Wait,KeyPull,WheelPull,MoveAway};
struct Outcome{int contact=0,cleared=0,marks=0;double speed=0,depth=0;int duration()const{return cleared-contact;}};

static Outcome play(int slot,int weighted,Action action,Response response){
 auto cfg=blank(1.90);cfg.style=weighted;
 Tape tape(cfg);auto& s=tape.state;auto& f=s.players[slot];
 int other=1-slot;Outcome run;
 // A blade held in the wound can take some seconds to work loose by itself.
 for(int t=1;t<=1800;t++){
  Trace row{t};
  if(t==1){row.aim(other,.74,.57);row.aim(slot,.098,-.127);}
  if(t==35&&action==Prepared)row.tap(slot,Pull);
  if(t==154)row.tap(slot,action==Lunge?Leap:Push);
  if(run.contact&&!run.cleared&&t==run.contact+16){
   assert(f.lodged());
   if(response==KeyPull)row.tap(slot,Pull);
   if(response==WheelPull)row.key(slot,Pull,1.,0.,1);
   if(response==MoveAway)row.key(slot,Back);
  }
  auto frame=tape.advance(row.cmds);
  for(auto& h:frame.hits)if(h.attacker==slot&&h.kind>=Injury::Point){
   assert(!run.contact||h.region!=tape.marks[0].hit.region);
   if(!run.contact){run.contact=t;run.speed=h.speed;}
  }
  auto& out=s.opening[other];
  if(out.tick==t&&out.id==1){run.cleared=t;run.depth=out.depth;break;}
  auto gap=measure_overlap(s);assert(max(gap.opposing,gap.self)<.00001);
 }
 assert(run.contact>154&&run.cleared>run.contact+16);
 assert(!f.preparing()&&f.serial==1);
 assert(tape.restore(run.cleared-1).players[slot].engaged());
 assert(tape.restore(run.cleared).opening[other].id==1);
 return run;
}

int main(){
 puts("Handling Input     speed   automatic      pull   step back   (ms from entry to clear)");
 for(int weighted:{0,1})for(auto action:{Quick,Prepared,Lunge}){
  Outcome result[4];
  for(auto response:{Wait,KeyPull,WheelPull,MoveAway}){
   auto first=play(0,weighted,action,response),second=play(1,weighted,action,response);
   if(first.cleared!=second.cleared)fprintf(stderr,"%d %d against %d\n",int(response),first.cleared,second.cleared);
   // Left alone, the two sides drift apart a little over the seconds the
   // blade takes to work loose: allow 8% of that time.
   int allowed=response==Wait?max(24,int(.08*first.duration())):3;
   assert(std::abs(first.cleared-second.cleared)<=allowed&&first.contact==second.contact);
   result[response]=first;
  }
  assert(result[WheelPull].cleared==result[KeyPull].cleared);
  assert(result[KeyPull].duration()<result[Wait].duration());
  printf("%-8s %-8s  %4.2f   %7.0f   %7.0f   %7.0f     %.0f cm deep\n",weighted?"Weighted":"Standard",
         action==Quick?"Quick":action==Lunge?"Lunge":"Prepared",result[Wait].speed,result[Wait].duration()/.24,
         result[KeyPull].duration()/.24,result[MoveAway].duration()/.24,result[Wait].depth*100);
 }
 puts("PASS a pull clears sooner, key and wheel agree, both slots match within 3 ticks, or 8% when left alone");
}
