#pragma once
#include "agents/opponent.hpp"
#include "physics/world.hpp"
#include "rules/clinch.hpp"
#include "rules/sever.hpp"
#include "rules/fetch.hpp"
namespace misura {
struct Settings{
 int levels[2]={0,2},target=1,scenario=0,armour=0,style=0,arms=0; // Two bits of `arms` for each player.
 unsigned seed=921;double gap=5.85;bool continuous=true,contest=true;
};
struct State{
 Settings cfg;
 Fighter players[2];Agent bots[2];Score score;
 Opening opening[2];
 Reached reached[2];
 std::vector<Piece> pieces[2];
 std::vector<Gash> gashes[2];
 int tick=0,age=0,round=1,pause=0,finish=-1,bind_age=0,cues=0,stalls=0,last=0,seq=0;
 int touch_tick=-1000,touch_slot=-1,touch_region=-1,touch_count=0;
 V touch_point;
 V crossing;double sliding=0,clearance=1;
 bool onset=false,separation=false;
 explicit State(Settings s={}):cfg(s){
  cfg.continuous=true;cfg.target=1;
  if(cfg.scenario)score.hp[cfg.scenario-1]=40;
  for(int i:{0,1}){
   auto&f=players[i];f.pos.z=(i?-1.:1.)*cfg.gap*.5;f.face=i?pi:0;
   f.armour=cfg.armour;f.heavy=cfg.style;
   f.arm=min(cfg.arms>>2*i&3,arm_count-1);
   f.request=f.desired();
   f.rig.joints=targets(f);
   physics::BodyState(f).measure();
   bots[i].seed=(cfg.seed+463u+i*92183u)*31337u;
  }
  // Resolve overlapping starting configurations before the first live tick.
  for(int k=0;k<120;k++){
   auto&x=players[0].rig.joints;auto&y=players[1].rig.joints;
   auto g=distance(shape(x,steel),shape(y,steel));clearance=g.d;
   if(g.d>0&&body_gap(players[0].actual,body(players[1]))>0&&body_gap(players[1].actual,body(players[0]))>0)break;
   for(auto&f:players){
    f.request.p=f.request.p-f.front()*.007;
    f.rig.joints=targets(f);
    physics::BodyState(f).measure();
   }
  }
  // Walking targets preload the soles. Place them on the paving before
  // tick zero without turning that initial correction into velocity.
  for(auto& f:players){
   physics::BodyState body(f);
   body.ground(false);
   body.measure();
  }
 }
};
struct Frame{
 Path path;Commands commands;std::vector<Impact> hits;
};
template<class Policy> inline void decide(State&s,Frame&fr,Policy&policy){
 std::stable_sort(fr.hits.begin(),fr.hits.end(),[](auto&a,auto&b){return a.time<b.time;});
 // Grade each actual contact once. Nobody dies on the spot, so a reply
 // later in the same tick always counts.
 for(auto& h:fr.hits){
  int v=1-h.attacker;h.id=++s.seq;
  auto& attacker=s.players[h.attacker];auto& victim=s.players[v];
  std::array<Damage,2>d{};
  if(h.kind==Injury::Sever){
   auto w=locate(victim,h.bone,h.along);
   Piece p;physics::Through cut{h.attacker,h.bone,h.along,h.speed,h.point,h.flat,h.heading,true};
   if(!sever(victim,s.score,v,s.tick,cut,w,p)){h.kind=Injury::Scratch;h.amount=0;}
   else{if(s.pieces[v].size()<9)s.pieces[v].push_back(p);h.region=w.part;h.quality=1.;}
  }
  d[v]=assess(h,s.score.hp[v],s.score.condition[v][h.region],victim.armour);
  if(s.score.verdict.final()){h.amount=h.rate=h.extra=0;h.disabled=false;}
  if(policy.apply(d).final()&&s.finish<0)s.finish=s.tick;
  attacker.spent=true;attacker.contact_spent=true;
  // Ignore momentary separation and recollision within one manual sweep.
  attacker.manual_wait=24;
  attacker.scratched=h.kind==Injury::Scratch;
  if(h.kind==Injury::Scratch)continue;
  if(h.kind==Injury::Point)engage(attacker,h,s.tick);
  else if(h.kind==Injury::Cut&&h.wedge>0.){
   slash(h,attacker,victim,s.score,v,s.reached[v]);
   if(s.gashes[v].size()<40)s.gashes[v].push_back(gash(victim.rig,h.id,h.bone,s.tick,true,h.apex,h.flat,h.heading*-1.,h.wedge));
  }
  // Upset the balance. The muscles keep working and the feet try to
  // catch the body, so the push decides the direction of the stumble.
  auto& dyn=victim.dynamics;
  double jolt=clamp((h.region>=4?.42:h.region>=2?.26:h.region==1?.75:.45)+.35*h.quality,0.,1.);
  dyn.shaken=max(dyn.shaken,jolt);
  dyn.stunned=max(dyn.stunned,int(70+210*jolt));
  // Mostly along the blow, with some of the turn a blow to one side gives.
  V along=planar(h.kind==Injury::Cut?h.velocity:h.heading).unit();
  double side=planar(h.point-victim.rig.joints[0]).dot(victim.side());
  dyn.lurch=along*(2.1*jolt)+victim.side()*clamp(side*4.,-.6,.6)*jolt;
 }
}
template<class Policy> inline Frame step_with(State&s,const Commands&input,Policy&policy){
 Frame fr;int t=++s.tick;
 s.onset=s.separation=false;
 s.reached[0]=s.reached[1]={};
 Fighter*f=s.players;
 if(s.finish<0)for(int i:{0,1}){wither(s.score,i);ail(s.players[i],s.score,i);weaken(s.players[i],s.score,i);}
 if(s.finish<0&&policy.apply({Damage{s.score.bleed[0]*dt*s.players[0].vitals.clot},Damage{s.score.bleed[1]*dt*s.players[1].vitals.clot}},true).final())s.finish=t;
 bool live=s.finish<0;
 for(int i:{0,1}){
  auto&x=f[i];x.before(t);
  if(live&&s.cfg.levels[i]&&!x.dynamics.limp){
   auto a=s.bots[i].drive(t,s.age,i,s.cfg.levels[i],x,observe(x,f[1-i],s.bind_age>0),s.cfg.contest);
   fr.commands.insert(fr.commands.end(),a.begin(),a.end());
  }
 }
 if(live)for(auto&c:input)if(c.slot>=0&&c.slot<2&&c.tick==t&&(!s.cfg.levels[c.slot]||c.key==Release))fr.commands.push_back(c);
 std::stable_sort(fr.commands.begin(),fr.commands.end(),[](auto&a,auto&b){
  return a.order!=b.order?a.order<b.order:a.seq<b.seq;
 });
 clinch(f,s.score,t,live);
 for(auto&c:fr.commands){
  auto&x=f[c.slot];auto&d=x.dynamics;
  if(live&&c.x>0&&(c.key==Back||c.key==Left||c.key==Right)&&!x.filter.held[c.key])counter(f,c.slot,c.key,t);
  if(c.key==Release){if(x.vitals.out)continue;d.limp=!d.limp;d.control=0;d.wish={};continue;}
  // The arms keep working through a stumble and from the floor.
  if(c.x>0&&c.key>=Push&&c.key<=Leap&&(d.limp||(c.key==Leap&&(d.down||d.control<.6))))continue;
  x.input(c);
 }
 Pair old={f[0].actual,f[1].actual};
 for(int i:{0,1}){
  auto&x=f[i];auto&h=s.score.function[i];auto&d=x.dynamics;
  V dir=planar(f[1-i].pos-x.pos).unit();
  if(!d.limp&&s.score.hp[i]>0&&dir.sq()>.5){
   V look=dir;
   if(x.fetching&&x.stoop>.05){
    // Turn the hand that reaches towards the sword.
    V to=planar(pivot(x.rig.joints)-x.rig.joints[0]);
    if(to.len()>.18)look=(to+x.side()*(x.reach_hand?.12:-.12)).unit();else look=x.front();
   }
   double angle=std::remainder(std::atan2(look.x,-look.z)-x.face,2*pi);
   double rate=clamp(angle*18.,-5.28,5.28);
   d.turn_speed=move_to(d.turn_speed,rate,dt*39.);
   x.face+=d.turn_speed*dt;
  }else d.turn_speed=0;
  for(int part=2;part<6;part++)if(h[part]<=14.)x.impaired|=1<<part;
  // Braced, both hands share the grip, as in the middle of a handover.
  x.grip=x.own_grip;
  if(x.disabled(2)&&x.disabled(3)){
   if(d.attached){d.attached=false;d.opening=physics::release_ticks;}
   x.begin=-1000;x.transfer=-1;
  }else if(x.disabled(2)&&x.transfer<0&&d.holding==0)x.transfer=t;
  if(x.transfer>=0){
   if(d.limp||d.control<.5)++x.transfer;
   else{
    double next=1-2*smooth((t-x.transfer-42.)/155.);
    if(next<0&&d.holding==0){
     // Keep the old hand closed if a contact obstructs the handover.
     // The new hand has to travel to the solved grip under its own power.
     auto&j=x.rig.joints;
     if((j[10]-mix(j[Butt],j[Tip],palm_at(0.,1,x.weapon()))).len()<.006)d.holding=1;
     else{++x.transfer;next=0.;}
    }
    x.own_grip=x.grip=next;
   }
  }
  if(x.brace>0.)x.grip=x.own_grip+((d.holding?-.12:.12)-x.own_grip)*smooth(x.brace);
  double mobility=.58+.0021*(h[4]+h[5]);
  // A blade through the body or a leg hinders every step. Nobody can
  // walk quickly up a blade, wherever it went in.
  x.hindered=1.;
  for(auto& e:f[1-i].passages)if(e.lodged()){
   x.hindered=.45;
   if(e.part==0||e.part>=4)mobility*=.75;
  }
  x.walk(t,mobility);
  if(!live)d.wish={};
  // Step back from the edge and from an occupied stance, using traction.
  double gap=planar(f[1-i].pos-x.pos).len();
  double into=d.wish.dot(dir);
  // Walking slows before the points are past the body. A lunge, or
  // following a blade that is already in, can still close the distance.
  bool closing=x.act==Lunge||x.lodged();
  double limit=x.brace>.5?clamp((.86-.4*x.weapon().closer-gap)/.16,0.,1.):closing?clamp((1.62-.6*x.weapon().closer-gap)/.42,0.,1.):clamp((2.02-x.weapon().closer-gap)/.40,0.,1.);
  if(into>0)d.wish=d.wish-dir*(into*limit);
  double least=1.21-.6*max(f[0].weapon().closer,f[1].weapon().closer);
  if(gap<least&&x.brace<=0.&&f[1-i].brace<=0.)d.wish=d.wish-dir*min(1.25,(least-gap)*6.);
  // After a short struggle the fighter pulling the blade shoves the other
  // off it. Without this, one with a wall behind has no room to pull.
  if(f[1-i].working>150&&f[1-i].ready_hand())d.wish=d.wish-dir*(max(0.,d.wish.dot(dir))+.95);
  if(planar(x.pos).len()>4.75)d.wish=d.wish-planar(x.pos).unit()*min(2.8,(planar(x.pos).len()-4.75)*8.);
 }
 fetch(f,live);
 auto report=physics::advance(f,s.score.hp[0]>0,s.score.hp[1]>0);
 fr.path.points={{0,old},{1,{f[0].actual,f[1].actual}}};
 auto g=report.closest;s.clearance=g.d;
 // Start feedback only on an actual contact. Allow an existing crossing
 // a little separation so solver corrections do not retrigger the sound.
 bool crossed=report.crossing.time<=1.;
 bool contact=crossed||(s.bind_age&&g.d<.003);
 if(contact){
  // A glancing contact may have separated again by the end of the tick.
  if(crossed&&g.d>=.003)g=report.crossing.gap;
  auto centre=(g.a+g.b)*.5;
  s.onset=!s.bind_age;if(s.onset){s.cues++;s.last=t;}else s.sliding=(centre-s.crossing).len()*tune.hz;
  s.crossing=centre;++s.bind_age;
  // A light blade that meets an attack with its strong half, on purpose, has
  // the opening for an answer.
  if(s.onset&&live)for(int i:{0,1}){
   auto& x=f[i];auto& o=f[1-i];
   double u=i?g.v:g.u;
   bool attack=o.act!=Idle&&o.return_tick<0&&t-o.launch>4;
   bool meant=(x.act==Idle||x.return_tick>=0)&&!x.preparing()&&t-x.swept<60;
   if(x.weapon().riposte&&attack&&meant&&u<.72&&u>guard_at*.8&&x.ready_hand()&&!o.lodged()){
    x.parried=t;
    // His stroke has been led past. A greatsword has too much behind it.
    if(o.arm!=Greatsword){o.retract_now(t);o.unlock=max(o.unlock,t+86);}
   }
  }
  if(crossed)fr.path.contacts.push_back(report.crossing);
 }else{s.separation=s.bind_age>0;s.bind_age=0;}
 for(int i:{0,1}){
  auto&x=f[i];
  bool touched=report.touched[i]>=0;
  auto&hit=report.hit[i];
  auto&more=report.more[i];
  if(live&&touched&&(!x.in_body||hit.amount>0)){
   s.touch_tick=t;s.touch_slot=i;s.touch_region=region(report.touched[i]);
   s.touch_point=report.point[i];++s.touch_count;
  }
  if(live&&hit.amount>0){
   fr.hits.push_back(hit);
   if(x.intercepted==x.launch)x.intercepted=-1000;
   fr.hits.insert(fr.hits.end(),more.begin(),more.end());
  }
  x.in_body=touched||(x.in_body&&body_gap(x.actual,body(f[1-i]))<.003);
  if(!x.in_body&&!x.engaged()){x.contact_spent=false;x.scratched=false;}
  x.pressure=clamp(report.press[i]*180.,0.,1.);
  // Even a light contact can hold back a blade that is aimed elsewhere.
  x.resting=contact||report.press[i]>0.;
  if(x.pressure>.002){
   x.blocked=t;
   if(x.act!=Idle&&x.return_tick<0){
    x.stopped=true;
    if(contact&&!touched&&!x.spent)x.intercepted=x.launch;
   }
   if(x.steering.sq()>1e-10)x.exert(t,min(x.available(),tune.pressure*dt*x.pressure));
  }
 }
 for(auto& list:s.pieces)for(auto& p:list)p.step();
 if(live)for(auto& c:report.sliced){
  // Several parts can go in one swing. Each is its own event.
  if(fr.hits.size()>=4)break;
  auto& x=f[c.slot];auto& o=f[1-c.slot];Impact h;
  h.attacker=c.slot;h.bone=c.link;h.along=c.along;h.region=region(c.link);h.move=x.act;h.time=1.;
  h.speed=c.speed;h.point=c.point;h.contact_at=.7;h.velocity=c.motion*c.speed;h.heading=c.axis;h.flat=c.motion;
  h.kind=c.clean?Injury::Sever:Injury::Cut;h.quality=clamp(c.speed/6.,.5,1.);
  h.pose=x.actual;h.sharp=x.weapon().cut;
  auto seg=shape(o.rig.joints,c.link);V out=c.motion*-1.;
  h.local=out*surfaces[c.link].r;
  // The same axes as the surface marks.
  V spine=(seg.a-seg.b).unit(),across=spine.cross(std::abs(spine.z)<.95?V{0,0,-1}:V{1,0,0}).unit();Frame3 skin{across,spine,across.cross(spine)};
  h.boneNormal=skin.in(out);
  if(!c.clean){h.heading=c.motion;h.flat=c.axis;h.amount=min(26.,std::round((6.+110.*c.depth)*x.weapon().cut));h.wedge=c.depth;h.apex=c.apex;}
  h.boneAxis=skin.in(h.heading);h.boneFlat=skin.in(h.flat);
  // One wound to one part in one tick. The deeper cut counts.
  bool done=false;
  for(auto& old:fr.hits)if(old.attacker==h.attacker&&old.region==h.region){
   if(old.kind!=Injury::Sever&&old.kind!=Injury::Point)old=h;
   done=true;break;
  }
  if(!done)fr.hits.push_back(h);
 }
 if(live&&!fr.hits.empty())decide(s,fr,policy);
 for(int i:{0,1})
  separation(f[1-i],f[i],s.opening[i],s.reached[i],s.score,i,t,s.finish<0,s.gashes[i]);
 ++s.age;
 return fr;
}
inline Frame step(State&s,const Commands&c={}){return step_with(s,c,s.score);}
}
