#include "scenes.hpp"
#include "../native/bridge/session.hpp"
#include <cassert>
#include <cstdio>
#include <string>
using namespace misura;
static void events(){
 for(int i:{0,1}){
  State s(blank(4.2));Frame frame;Impact a,b;
  a.attacker=i;b.attacker=1-i;a.time=.25;b.time=.75;a.amount=35;b.amount=20;
  frame.hits={b,a};decide(s,frame,s.score);
  assert(s.score.hp[i]==80&&s.score.hp[1-i]==65&&s.seq==2&&!s.pause&&s.finish<0);
  for(int t=0;t<1240;t++)step(s);
  assert(s.round==1&&s.score.hp[1-i]<65&&s.players[1-i].rig.joints[1].y>1.20);
  a.amount=82;frame.hits={b,a};decide(s,frame,s.score);
  // Even an overwhelming hit leaves the last of the vitality to drain.
  assert(frame.hits.size()==2&&s.finish<0&&s.score.hp[1-i]>0&&s.score.hp[1-i]<=1.);
  assert(!s.players[1-i].dynamics.limp&&s.players[1-i].dynamics.attached);
  while(s.finish<0)step(s);
  assert(s.score.verdict.winner==i&&s.score.verdict.reason==Loss);
  double remaining=s.score.hp[i];
  for(int t=0;t<880;t++)step(s);
  assert(s.score.hp[i]==remaining&&!s.players[1-i].dynamics.attached);
  State simultaneous(blank(3));
  a.time=b.time=.5;a.amount=b.amount=100;
  frame.hits={a,b};decide(simultaneous,frame,simultaneous.score);
  assert(simultaneous.finish<0);
  while(simultaneous.finish<0)step(simultaneous);
  assert(simultaneous.score.verdict.reason==Mutual);
 }
 puts("PASS ongoing damage, recovery, lethal order, simultaneous deaths and final outcome");
}
static void inputs(){
 for(int i:{0,1}){
  State s(blank(4.1));
  for(int t=1;t<340;t++){
   Trace a{t};
   if(t<143)a.key(i,Pull,1,0,1);
   if(t==150)a.key(i,Push);
   if(t==154)a.key(i,Pull);
   if(t>=156)a.key(i,Push);
   step(s,a.cmds);
   if(t==143)assert(s.players[i].begin==1&&s.players[i].available()==65);
   if(t==150)assert(s.players[i].act==Prepared&&s.players[i].stamina==65);
   if(t==154)assert(!s.players[i].preparing()&&s.players[i].return_tick==154);
  }
  assert(s.players[i].serial==1);
  Fighter f;f.stamina=34;f.input({i,1,0,0,Pull,1});assert(!f.preparing()&&f.stamina==34);
  f.input({i,2,0,0,Clear});f.input({i,3,0,0,Fine,1});f.input({i,4,0,0,Motion,.75,.25});
  assert(f.act==Idle&&std::abs(f.x-.30)<1e-8);
  f.input({i,4,1,1,Fine,0});f.input({i,4,2,2,Motion,0,.4});assert(f.act==Idle);
  f.input({i,5,0,3,Motion,-.21,.2});f.input({i,5,1,4,Motion,.39,-.2});assert(f.serial==1&&f.act==Swipe&&f.slope<0);
  State l(blank(5.9)),m=l;
  for(int t=1;t<65;t++){
   Trace a{t};if(t==1)a.tap(i,Leap);step(l,a.cmds);if(t==19)a.key(i,Back);step(m,a.cmds);
  }
  assert(m.players[i].checked==19&&m.players[i].stride<l.players[i].stride&&m.players[i].stamina==76);
 }
 puts("PASS wheel bursts, denied input, holds, within-tick edge ordering, fine and checked step");
}
static void pressure(){
 for(int i:{0,1}){
  auto cfg=blank(3.10);cfg.levels[1-i]=5;Tape tape(cfg);auto&s=tape.state;
  int longest=0,first=-1;double moved=0;
  for(int t=1;t<=800;t++){
   Trace row{t};if(t==175)row.key(i,Forward);if(t==193)row.key(i,Forward,0);
   auto old=s.crossing;tape.advance(row.cmds);
   if(s.onset&&first<0)first=t;
   if(s.bind_age>1)moved+=(s.crossing-old).len();
   longest=max(longest,s.bind_age);
   assert(s.clearance>=-.00001);
  }
  assert(first>0&&longest>=480&&moved>.005&&!s.seq);
  tape.branch(first+120);
  assert(s.bind_age>0);
  for(int t=s.tick+1;t<first+440;t++){
   Trace row{t};if(t==first+121)row.key(i,Back);tape.advance(row.cmds);
  }
  assert(!s.bind_age&&!s.seq);
 }
 puts("PASS both slots, sustained moving contact, no passive damage and retreat after branch");
}
static void replay(){
 for(int i:{0,1}){
  auto c=blank(1.93);Session session;session.tape=Tape(c);auto&tape=session.tape;
  State alternate(c);CountOnly counter;int tick_of_hit=0;
  for(int t=1;t<=1370;t++){
   auto cmds=finish(t,i);
   if(t==620||t==740){Trace a{t};a.tap(i,t==620?Pull:Push);cmds=a.cmds;}
   Frame fr=tape.advance(cmds);
   if(!tick_of_hit){
    auto other=step_with(alternate,cmds,counter);
    for(int j:{0,1})for(int k=0;k<N;k++)assert((tape.state.players[j].rig.joints[k]-alternate.players[j].rig.joints[k]).sq()==0);
    if(!fr.hits.empty())tick_of_hit=t;
   }
  }
  assert(tick_of_hit>0&&counter.total==1&&tape.marks.size()>=1);
  auto before=tape.restore(tick_of_hit-1),after=tape.restore(tick_of_hit);
  assert(!before.seq&&after.seq==1&&after.finish<0&&!after.pause);
  assert(after.touch_tick==tick_of_hit&&after.touch_slot==i);
  for(int hz:{30,60,120,144}){
   State replayed(c);int frame=0;
   while(replayed.tick<tape.duration()){
    ++frame;int end=min(tape.duration(),int(frame*240./hz)+(frame%33==0?27:0));
    while(replayed.tick<end)step(replayed,tape.inputs[replayed.tick]);
    assert(session.view(replayed)==session.view(tape.restore(replayed.tick)));
   }
   assert(session.view(replayed)==session.view(tape.state));
  }
  auto expected=session.view(tape.state);
  auto inputs=tape.inputs;
  tape.branch(tick_of_hit+94);
  while(tape.duration()<1370)tape.advance(inputs[tape.duration()]);
  assert(session.view(tape.state)==expected);
 }
 puts("PASS 30/60/120/144 Hz schedules, rewind and branch in a knockdown, both slots");
}
static void attrition(){
 Score s;
 s.apply({Damage{36,2},Damage{36,2}});
 assert(s.bleed[1]>.4&&s.condition[0][2]==0&&s.verdict.reason==Live);
 s.apply({Damage{64},Damage{64}},true);assert(s.verdict.reason==Mutual);
 Settings c=blank(3);c.continuous=true;
 State x(c);x.score.condition[0][2]=x.score.function[0][2]=0;
 for(int i=0;i<560;i++){step(x);assert(x.clearance> -1e-8);}
 assert(x.players[0].grip<-.99);
 x.score.hp[1]=.01;x.score.bleed[1]=3.;
 assert(step(x).hits.empty()&&x.score.verdict.reason==Loss);
 puts("PASS simultaneous loss, grip transition and attrition without a new impact");
}
static void guard(){
 for(int i:{0,1})for(bool closed:{false,true}){
  auto cfg=blank(3.45);cfg.levels[1-i]=4;
  State s(cfg);
  for(int t=1;t<=425;t++){
   Trace a{t};if(t==2)a.aim(i,closed?-.105:0.,0);
   step(s,a.cmds);
  }
  assert(s.players[i].serial==0);
  if(closed)assert(s.players[1-i].intercepted>0&&s.score.hp[i]==100);
  else assert(s.score.hp[i]<100&&s.players[1-i].intercepted<0);
 }
 puts("PASS actual interception versus damaging contact and no automatic reply");
}
static void hands(){
 for(int side:{0,1}){
  State s(blank(5.85));if(side)s.score.condition[0][2]=s.score.function[0][2]=0;
  for(int t=0;t<460;t++)step(s);
  auto&f=s.players[0];auto&j=f.rig.joints;
  assert((j[4+6*side]-f.actual.p).len()<.003);
  if(side==0)assert((j[10]-j[1]).dot(f.front())>.18);
  else assert(f.disabled(2)&&j[4].y<j[1].y-.35&&f.dynamics.holding==1);
  assert((body(f)[11-side].a-j[4+6*(1-side)]).len()<1e-9);
 }
 puts("PASS palm contact volumes, free hand forward when healthy and lowered after disabled handover");
}
static void moving_surfaces(){
 // A moving segment sweeps through a stationary sample between two clear
 // endpoints. Its centre never moves, so tracking only the centre misses it.
 Sweep sample{{{.4,0,-.2},{.4,0,.2},.01},{},{}};
 MovingSegment limb{{{-.5,-.3,0},{.5,.3,0},.04},{{-.5,.3,0},{.5,-.3,0},.04}};
 auto h=first_moving(sample,limb);
 assert(distance(sample.at(0),limb.start).d>0&&distance(sample.at(1),limb.end).d>0);
 assert(h.t>.35&&h.t<.5&&!h.exhausted);
 Mesh a={{{0,-.4,0},{0,.4,0},.014}},b={{{-.4,0,0},{.4,0,0},.014}};
 Pair from={Pose{{0,0,.029}},Pose{}},to=from;
 to[0].p={.009,0,.009};
 auto slip=[&](double friction){
  auto path=solve(from,to,a,b,friction);
  auto p=path.sample(1);
  assert(!path.contacts.empty()&&closest(p,a,b).d>=0);
  return p[0].p.x-p[1].p.x;
 };
 assert(slip(tune.friction)<slip(0)*.4);
 puts("PASS swept moving endpoints and reduced tangential slip under load");
}
static void return_after_pressure(){
 // A persistently short observed reach used to override every approach,
 // even from the far side of the courtyard.
 for(int slot:{0,1})for(int level:{2,3}){
  State s(blank(5.85));auto& agent=s.bots[slot];
  Sight seen;seen.gap=5.85;seen.reach=.10;
  for(auto& view:agent.history)view=seen;
  agent.habits=24;
  agent.drive(1,0,slot,level,s.players[slot],seen);
  assert(agent.f==1);
 }
 auto cfg=blank(5.25);cfg.seed=36001;cfg.levels[0]=2;cfg.armour=1;
 State s(cfg);
 double furthest=0.;
 // The first wound may already be the last. Otherwise he has to come back.
 // From profile 18 a blade held in the wound may stay longer, so the first
 // wound can take a little more than 40 seconds to end it.
 for(int t=1;t<=12000&&s.seq<2&&s.finish<0;t++){
  step(s);
  if(s.seq)furthest=max(furthest,(s.players[0].pos-s.players[1].pos).len());
 }
 assert((s.seq==2||(s.seq==1&&s.finish>0&&s.score.verdict.winner==0))&&furthest<4.);
 printf("PASS both slots approach at distance, seed 36001 second hit or death at %d, maximum separation %.2f m after contact\n",s.tick,furthest);
}
int main(){events();inputs();pressure();replay();attrition();guard();hands();moving_surfaces();return_after_pressure();}
