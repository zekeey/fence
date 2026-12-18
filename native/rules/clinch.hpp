#pragma once
#include "wounds.hpp"
namespace misura {
// A blade in the chest of someone who has gone down. The one standing may put
// both hands to it and drive. The one below may hold the blade, shove or
// twist. No roll decides it. Each side has two choices that beat and lose to
// the other's, and everything is paid for in strength, breath and footing.
//   Driver pushes (Advance): the blade goes in, but the weight is forward.
//   Driver sets his feet:    nothing moves, and he is hard to pull over.
//   Below, shove (Retreat):  throws back a driver who has set his feet.
//   Below, twist (sideways): pulls over a driver who is pushing.
inline const Engagement* chest_passage(const Fighter& f){
 const Engagement* best=nullptr;
 for(auto& e:f.passages)if(e.lodged()&&e.part==0&&e.id&&(!best||e.depth>best->depth))best=&e;
 return best;
}
inline void clinch(Fighter* f,Score& score,int t,bool live){
 for(int i:{0,1}){
  auto& a=f[i];auto& b=f[1-i];auto& d=a.dynamics;
  const Engagement* e=live?chest_passage(a):nullptr;
  bool low=b.dynamics.down||b.vitals.sunk||b.rig.joints[1].y<1.10;
  bool able=e&&!d.down&&!d.limp&&(a.ready_hand()||(a.transfer>=0&&!a.unarmed()&&!a.disabled(3-d.holding)))&&d.control>.5&&d.shaken<.45&&!a.leg_loss()&&!a.pulling;
  a.offer=able&&e->depth>.03&&low&&t>=a.brace_lock&&a.stamina>6.;
  bool on=able&&(a.offer||a.brace>0.)&&a.wants_brace(t)&&t>=a.brace_lock&&a.stamina>.5;
  if(a.brace>0.&&!on&&a.stamina<=.5)a.brace_lock=t+tune.brace_rest;
  if(on&&a.brace<=0.)a.braced=t;
  a.brace=move_to(a.brace,on?1.:0.,on?tune.brace_rate:.022);
  bool push=on&&d.paired&&d.slack<=0.&&a.filter.held[Forward]&&!a.filter.held[Back];
  a.commit=move_to(a.commit,push?1.:0.,push?.016:.022);
  if(e){
   Span s=passage(a.rig.joints,b.rig.joints,0);
   auto& x=a.rig.joints;
   if(s.link>=0){
    a.wound=mix(x[Butt],x[Tip],(s.from+s.to)*.5);
    b.clutch=mix(x[Butt],x[Tip],max(guard_at+.07,s.from-.11));
   }
  }
  double under=1;for(int k=0;k<Butt;k++)under=min(under,b.rig.joints[k].y-physics::radius[k]);
  bool hung=a.lodged()&&!a.pulling&&under>.004;
  a.hoist=move_to(a.hoist,hung?1.:0.,hung?.10:.012);
  // The second hand catches the grip once it is near, then closes on it.
  if(a.brace<=.5||!d.attached)d.paired=false;
  else if(d.paired)d.slack=max(0.,d.slack-.0016);
  else if(!d.paired&&on){
   auto& x=a.rig.joints;
   int o=10-6*d.holding;
   double away=(x[o]-mix(x[Butt],x[Tip],palm_at(a.grip,1-d.holding,a.weapon()))).len();
   if(away<(a.brace<1.?.03:t-a.braced>150?min(.36,.26+.0008*(t-a.braced-150)):.135)){d.paired=true;d.slack=away;a.joined=t;}
  }
  // The sword arm has failed, but the other hand is already there.
  if(d.paired&&d.slack<=0.&&d.holding==0&&a.disabled(2)&&!a.disabled(3)){
   d.holding=1;a.own_grip=-1.;
  }
  b.driven=live&&a.brace>0.&&!b.vitals.out&&!b.dynamics.limp;
 }
 for(int i:{0,1}){
  auto& b=f[i];auto& a=f[1-i];
  bool hands=!b.disabled(3-b.dynamics.holding)||(!b.dynamics.attached&&!(b.disabled(2)&&b.disabled(3)));
  bool hold=b.driven&&hands&&b.wants_brace(t)&&b.stamina>.5;
  b.resist=move_to(b.resist,hold?1.:0.,hold?.02:.03);
  // Bare hands on an edge.
  if(b.resist>.5&&a.commit>.2){
   int part=b.dynamics.attached?3-b.dynamics.holding:b.strength[2]>b.strength[3]?0:1;
   if(b.dynamics.attached)part=1-b.dynamics.holding;
   auto& c=score.condition[i][2+part];
   c=max(18.,c-5.*dt);
  }
 }
}
// Answer a counter the moment it is pressed. Equal and opposite, so the pair
// as a whole gains nothing.
inline void counter(Fighter* f,int i,int key,int t){
 auto& b=f[i];auto& a=f[1-i];
 if(!b.driven||a.brace<.3||t-b.countered<tune.counter_rest||b.stamina<tune.counter_cost*.5)return;
 bool shove=key==Back;
 double breath=min(1.,b.stamina/tune.counter_cost);
 b.countered=t;b.exert(t,tune.counter_cost);
 double arms=.5*(b.strength[2]+b.strength[3]),legs=.5*(b.strength[4]+b.strength[5]);
 double power=(.25+.75*min(1.,b.vitals.vigor/.45))*(.55+.45*min(1.,(arms+legs)*.75))*breath;
 double read=shove?1.-.75*a.commit:.22+.78*a.commit;
 // Both hands have only just closed. There is nothing to read yet.
 if(!a.dynamics.paired||t-a.joined<80)read*=.5;
 double footing=1.12-.22*min(1.,.5*(a.strength[4]+a.strength[5]))-.06*a.stamina/100.;
 double effect=power*read*footing;
 V away=planar(a.pos-b.pos).unit();
 V side=b.side()*(key==Left?-1.:1.);
 V push=(shove?away:(side*.8-away*.45))*(1.75*effect);
 double ma=0,mb=0;
 physics::BodyState A(a),B(b);ma=A.total;mb=B.total;
 for(int k=0;k<N;k++){
  if(k<Butt||a.dynamics.attached)a.dynamics.velocity[k]=a.dynamics.velocity[k]+push;
  if(k<Butt||b.dynamics.attached)b.dynamics.velocity[k]=b.dynamics.velocity[k]-push*(ma/mb);
 }
 auto& d=a.dynamics;
 if(effect>=tune.counter_break){
  a.brace_lock=t+tune.brace_rest;a.pressed=-1000;a.commit=0;d.paired=false;
  d.shaken=max(d.shaken,.55+.4*effect);d.stunned=max(d.stunned,int(60+110*effect));
  d.lurch=(shove?away:side)*(1.6*effect);
  // Caught early and cleanly, he is thrown off his feet.
  // The sword stays where it is, and his hands do not.
  if(effect>=tune.counter_throw){
   d.attached=false;d.opening=physics::release_ticks;a.begin=-1000;
   d.down=true;d.control=min(d.control,.12);d.stunned=max(d.stunned,330);d.shaken=1.;}
  b.freed=t;
  // Less each time, and less the closer it was to the end.
  if(b.vitals.surge<=0.)b.vitals.surge=tune.surge*min(1.,b.vitals.vigor/.36)/(1.+b.vitals.winds++);
 }else d.shaken=max(d.shaken,.30*effect);
}
}
