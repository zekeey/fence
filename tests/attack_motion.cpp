// Build this one probe against either revision with tools/attack_motion.sh.
// Measure the solved motion from identical commands, without a collision.
#include <scenes.hpp>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace misura;

struct Sample {
 double peak=0,travel=0;
 int ticks=0;
};

static Sample measure(int slot,int weighted,Action action){
 constexpr int launch=241;
 constexpr int duration=240;
 auto cfg=blank(7.);
 cfg.style=weighted;
 Tape tape(cfg);
 auto& state=tape.state;
 auto& f=state.players[slot];
 // Fine steering and a swipe request the same lateral displacement.
 // Other commands move forward. Preparation happens before the timer.
 bool lateral=action==Swipe||action==Idle;
 V start,axis;
 std::array<double,duration> distance{},speed{};
 std::array<V,duration> positions{};
 Sample sample;
 for(int t=1;t<launch+duration;t++){
  Trace input{t};
  V previous=f.rig.joints[Tip];
  if(t==launch-120&&action==Prepared)input.tap(slot,Pull);
  if(t==launch){
   start=previous;
   axis=lateral?f.side():f.front();
   if(action==Idle)input.aim(slot,.48,0.);
   else if(action==Swipe)input.key(slot,Motion,.48);
   else input.tap(slot,action==Lunge?Leap:Push);
  }
  auto frame=tape.advance(input.cmds);
  assert(state.finish<0&&!state.bind_age&&frame.hits.empty()&&!state.touch_count);
  if(t==launch)assert(f.act==action);
  for(auto& player:state.players){
   const auto& d=player.dynamics;
   auto& x=player.rig.joints;
   assert(d.attached&&!d.down&&d.support);
   assert((x[4+6*d.holding]-mix(x[Butt],x[Tip],palm_at(player.grip,d.holding))).len()<.003);
   for(int a=0;a<N;a++){
    assert(std::isfinite(x[a].sq())&&std::isfinite(d.velocity[a].sq()));
    assert(x[a].y>=physics::radius[a]-1.e-7);
   }
  }
  if(t>=launch){
   V pos=positions[t-launch]=f.rig.joints[Tip];
   distance[t-launch]=(pos-start).dot(axis);
   speed[t-launch]=(pos-previous).len()/dt;
   sample.travel=max(sample.travel,distance[t-launch]);
  }
 }
 // Checkpoint reconstruction at sparse and high-rate display samples
 // must follow the same trajectory as the live 240 Hz simulation.
 for(int hz:{30,144})for(int frame=1;frame<=hz;frame++){
  int tick=frame*duration/hz-1;
  auto replay=tape.restore(launch+tick);
  assert((replay.players[slot].rig.joints[Tip]-positions[tick]).len()<1.e-9);
 }
 assert(f.act==Idle&&f.serial==(action==Idle?0:1));
 assert(sample.travel>.16);
 // Stop at maximum outward travel so a fast return cannot mask a slow attack.
 for(int n=0;n<duration;n++){
  sample.peak=max(sample.peak,speed[n]);
  if(!sample.ticks&&distance[n]>=.90*sample.travel)sample.ticks=n+1;
  if(distance[n]>=sample.travel)break;
 }
 assert(sample.ticks>1&&sample.ticks<duration);
 return sample;
}

int main(){
 const char* names[]={"Fine","Swipe","Quick","Lunge","Prepared"};
 for(int weighted:{0,1})for(auto action:{Swipe,Idle,Quick,Prepared,Lunge}){
  auto left=measure(0,weighted,action),right=measure(1,weighted,action);
  assert(std::abs(left.peak-right.peak)<.001);
  assert(std::abs(left.travel-right.travel)<.001);
  assert(left.ticks==right.ticks);
  std::printf("%s %s %.6f %.6f %.6f\n",weighted?"Weighted":"Standard",names[action],
              left.peak,left.ticks*dt*1000.,left.travel);
 }
}
