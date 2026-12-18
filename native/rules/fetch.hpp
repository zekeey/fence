#pragma once
#include "../physics/body.hpp"
#include "../combat/dropped.hpp"
namespace misura {
// Going down for a sword that has been dropped. It takes a free hand, time
// and bending low in front of the opponent. Nothing is handed back: the hand
// has to reach the grip, and the sword is picked up from where it lies.
inline void fetch(Fighter* both,bool live){
 for(int i:{0,1}){
  auto& f=both[i];auto& d=f.dynamics;
  bool able=live&&can_fetch(f);
  f.near_sword=able&&sword_near(f);
  bool want=f.near_sword&&f.filter.held[Push]&&!d.stunned;
  f.stoop=move_to(f.stoop,want?1.:0.,want?.012:.016);
  if(!want){f.fetching=0;continue;}
  if(!f.fetching)f.reach_hand=free_hand(f);
  ++f.fetching;
  int k=f.reach_hand;
  if(f.disabled(2+k)||f.lost[2+k].level){f.fetching=0;continue;}
  d.wish={};
  auto& x=f.rig.joints;auto& v=d.velocity;
  double side=k?-1.:1.,t=palm_at(side,k,f.weapon());
  V gap=x[4+6*k]-mix(x[Butt],x[Tip],t);
  if(gap.len()>.32)continue;
  d.opening=physics::release_ticks+1;
  if(f.stoop<.6||gap.len()>.17)continue;
  // The fingers close and draw the grip into the palm.
  V pull=v[4+6*k]+gap.limited(.012)/dt*.5;
  if(gap.len()>.012&&!(f.fetching>60&&gap.len()<.06)){
   V now=mix(v[Butt],v[Tip],t),add=(pull-now).limited(.35);
   for(int a:{int(Butt),int(Tip),int(GuardR),int(GuardL)})v[a]=v[a]+add;
   continue;
  }
  d.attached=true;d.closing=gap.len();d.holding=k;d.opening=0;d.paired=false;
  f.own_grip=f.grip=side;f.transfer=-1;f.begin=-1000;f.fetching=0;
  f.act=Idle;f.extension=0;f.return_tick=-1;f.strain=1.;f.fetched=true;
  f.filter.held[Push]=false;f.pressed=-1000;
 }
}
}
