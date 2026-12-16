#include "scenes.hpp"
#include "../native/bridge/session.hpp"
#include <cassert>
#include <cstdio>
#include <string>
using namespace misura;
static void events(){
 for(int i:{0,1}){
  State x(blank(3));Frame f;
  Impact a,b;a.attacker=i;b.attacker=1-i;a.time=.32;b.time=.66;a.amount=17;b.amount=100;
  f.hits={b,a};decide(x,f,x.score);
  assert(x.score.wins[i]==1&&x.score.hp[i]==100&&f.hits.size()==1&&x.pause);
  for(int n=0;n<302;n++)step(x,{{i,x.tick+1,0,0,Push,1}});
  assert(x.score.hp[1-i]==83&&x.score.wins[i]==1&&x.round==2&&x.players[i].act==Idle);
  b.time=.321;b.amount=23;f.hits={b,a};decide(x,f,x.score);
  assert(x.score.verdict.reason==Double&&x.score.hp[1-i]==83&&x.score.hp[i]==100);
  for(int n=0;n<302;n++)step(x);
  b.amount=100;f.hits={a,b};decide(x,f,x.score);
  assert(x.score.verdict.reason==Death&&x.score.verdict.winner==1-i);
  for(int t=0;t<520;t++)step(x,{{i,x.tick+1,0,0,Push,1}});
  assert(x.score.hp[i]==0&&x.score.wins[i]==1&&x.round==3);
  auto cfg=blank(1.93);cfg.scenario=2-i;State finish_state(cfg);
  for(int t=1;t<501;t++)step(finish_state,finish(t,i));
  assert(finish_state.score.wins[i]==1&&finish_state.score.wins[1-i]==2);
  assert(finish_state.finish==176&&finish_state.score.verdict.winner==i);
 }
 puts("PASS ordered, double, lethal, frozen results, fresh round, 1-2 reversal in both slots");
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
static void binds(){
 for(int i:{0,1}){
  V end[3];
  for(int variant:{0,1,2}){
   State s(blank(3.92));int first_cue=0,held=0;double traveled=0;
   for(int t=1;t<1290;t++){
    Trace a{t};
    if(t<=119)a.cmds=exchange(t,i);
    if(t==165)a.key(i,Fine);
    if(t>=201&&t<922&&t%4==0){
     if(variant!=2)a.key(i,Motion,0,.003*std::cos(t*.019));
    }
    if(variant!=1&&t>=200&&t<916&&t%90==20){
     a.key(i,Left,(t/90)%2);a.key(i,Right,1-(t/90)%2);
    }
    if(t==924){a.key(i,Left,0);a.key(i,Right,0);a.key(i,Back);}
    V prior=s.crossing;auto frame=step(s,a.cmds);
    if(s.onset&&!first_cue)first_cue=t;
    if(s.bind_age>1)traveled+=(s.crossing-prior).len();
    if(s.bind_age>held)held=s.bind_age;
    if(t==900)end[variant]=s.crossing;
    for(auto&node:frame.path.points)assert(closest(node.poses,solids(),solids()).d>=-1e-9);
    assert(s.players[i].act==Idle);
   }
   printf("slot=%d variant=%d first=%d longest=%d travel=%.3f cues=%d released=%d\n",i,variant,first_cue,held,traveled,s.cues,!s.bind_age);
   assert(held>=720&&s.cues==1&&s.bind_age==0&&traveled>.005);
  }
  assert((end[1]-end[2]).len()>.01);
 }
}
static void replay(){
 for(int i:{0,1}){
  Settings c=blank(3.92);Session session;session.tape=Tape(c);auto& tape=session.tape;
  State alternate(c);CountOnly counter;int tick_of_blood=0;
  for(int t=1;t<=1370;t++){
   auto cmds=exchange(t,i);
   Frame fr=tape.advance(cmds);
   if(!tick_of_blood){
    auto other=step_with(alternate,cmds,counter);
    for(int j:{0,1}){
     const auto&u=fr.path.points.back().poses[j],&v=other.path.points.back().poses[j];
     assert((u.p-v.p).sq()==0&&u.yaw==v.yaw&&u.pitch==v.pitch);
    }
    if(!fr.hits.empty())tick_of_blood=t;
   }
   if(t==413)assert(tape.state.players[i].stopped&&fr.hits.empty());
   if(t==831)assert(tape.state.players[1-i].stopped&&tape.state.players[i].serial==2);
  }
  assert(counter.total==1&&tape.marks.size()==1&&tick_of_blood);
  auto before=tape.restore(tick_of_blood-1),after=tape.restore(tick_of_blood);
  assert(tick_of_blood==844&&before.players[1-i].stopped&&before.bind_age>0);
  assert(!before.seq&&after.seq==1&&after.score.wins[1-i]==1);
  assert(after.touch_tick==tick_of_blood&&after.touch_slot==1-i);
  auto mid=tape.restore(518);
  assert(mid.players[i].preparing()&&mid.bind_age);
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
  tape.branch(518);for(int t=519;t<=1370;t++)tape.advance(exchange(t,i));
  assert(session.view(tape.state)==expected&&tape.marks.size()==1);
  printf("PASS slot=%d block, manual return, first blood t=%d, rules swap, reverse seek, bind+draw branch, 30/60/120/144 frame schedules with stalls\n",i,tick_of_blood);
 }
}
static void attrition(){
 Score s;s.continuous=true;
 s.apply({Damage{36,2},Damage{36,2}});
 assert(s.bleed[1]>.4&&s.condition[0][2]==0&&s.verdict.reason==Live);
 s.apply({Damage{64},Damage{64}},true);assert(s.verdict.reason==Mutual);
 Settings c=blank(3);c.continuous=true;
 State x(c);x.score.condition[0][2]=0;
 for(int i=0;i<167;i++){step(x);assert(x.clearance> -1e-8);}
 assert(x.players[0].grip<-.99);
 x.score.hp[1]=.01;x.score.bleed[1]=3.;
 assert(step(x).hits.empty()&&x.score.verdict.reason==Loss);
 puts("PASS simultaneous loss, grip transition and attrition without a new impact");
}
static void guard(){
 for(int i:{0,1})for(bool swipe:{false,true})for(bool closed:{false,true}){
  State s(blank(1.75));
  for(int t=1;t<=218;t++){
   Trace a{t};
   if(t==1){
    if(swipe)a.aim(1-i,0,closed?.55:-.54);
    else a.aim(1-i,-.40,closed?-.54:.55);
    a.aim(i,swipe?-.39:.098,swipe?-.18:-.127);
   }
   if(!swipe&&t==35)a.tap(i,Pull);
   if(t==154){
    if(swipe)a.key(i,Motion,.63,0);
    else a.tap(i,Push);
   }
   step(s,a.cmds);
  }
  assert(s.players[1-i].serial==0);
  if(closed)assert(s.players[i].stopped&&s.score.hp[1-i]==100);
  else assert(s.score.wins[i]==1&&s.score.hp[1-i]<100);
 }
 puts("PASS same swipe and same prepared input in closed and open paths, no automatic reply");
}
static void hands(){
 for(int i:{0,1}){
  // The free hand must stay forward in the fighter's own frame even
  // when the active side changes and the character turns or leans.
  Fighter f;
  for(double grip:{1.,-1.})for(double lean:{0.,.5,1.})for(double draw:{0.,1.}){
   f.face=i?pi-.45:.23;f.pos={1,0,2};f.grip=grip;f.lean=lean;
   f.draw=draw;f.extension=draw==0?.30:0;f.turn=.10*grip;
   f.actual=f.desired();f.rig=skeleton(f);
   int side=grip>0?1:0;
   auto&j=f.rig.joints;
   auto free=j[4+6*side];
   assert((free-j[0]).dot(f.front())>.24);
   assert((free-j[2+6*side]).dot(f.front())>.20);
   assert((body(f)[10+side].a-free).len()<1e-9);
   assert((j[4+6*(1-side)]-f.actual.p).len()<1e-9);
  }
  // This path used to miss the free arm when it was behind the torso.
  State s(blank(1.75));
  int contacts=0;
  for(int t=1;t<=218;t++){
   Trace a{t};
   if(t==1){a.aim(1-i,-.40,-.85);a.aim(i,-.39,-.18);}
   if(t==154)a.key(i,Motion,.63,0);
   auto frame=step(s,a.cmds);
   for(auto&hit:frame.hits){
    assert(s.bind_age>0&&hit.attacker==i&&hit.region==3&&hit.bone==5);
    ++contacts;
   }
  }
  assert(contacts==1&&s.score.wins[i]==1);
 }
 puts("PASS mirrored forward hands, free arm contact during a bind and single point");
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
static void body_contacts(){
 for(int i:{0,1}){
  // At 3.25 m the first contact now scores directly. Starting farther
  // back also exercises a soft touch and a branch before the point.
  for(double gap:{3.25,3.75}){
   auto cfg=blank(gap);cfg.levels[1-i]=5;
   Tape tape(cfg);auto &s=tape.state;
   int soft=0,bound=0;
   for(int t=1;t<=880;t++){
    Trace a{t};
    if(t==1)a.key(i,Forward);
    auto frame=tape.advance(a.cmds);
    if(s.touch_tick==t&&s.bind_age&&frame.hits.empty()&&!soft)soft=t;
    for(auto&hit:frame.hits)if(hit.move==Idle&&s.bind_age)++bound;
    for(int j:{0,1})assert(body_gap(s.players[j].actual,body(s.players[1-j]))>=-2e-6);
   }
   assert(bound==1&&s.seq==1&&s.stalls==0);
   if(gap==3.25)continue;
   assert(soft>0);
   assert(std::find(tape.contacts.begin(),tape.contacts.end(),soft)!=tape.contacts.end());
   tape.branch(soft);
   assert(s.touch_tick==soft&&!s.seq&&s.bind_age);
   for(int t=soft+1;t<=soft+500;t++){
    Trace a{t};
    if(t==soft+1){a.key(i,Forward,0);a.key(i,Back);}
    tape.advance(a.cmds);
   }
   assert(!s.bind_age&&!s.stalls);
  }
  // Two idle surfaces already touching must never create a point or
  // repeatedly retrigger the feedback while the contact is held.
  State quiet(blank(1.52));
  for(int t=1;t<=420;t++){
   Trace a{t};
   if(t==240)a.key(i,Back);
   assert(step(quiet,a.cmds).hits.empty());
   for(int j:{0,1})assert(body_gap(quiet.players[j].actual,body(quiet.players[1-j]))>=-2e-6);
  }
  assert(quiet.touch_count==2&&!quiet.stalls&&!quiet.players[i].in_body);
  assert((quiet.players[i].pos-quiet.players[1-i].pos).len()>2.);
 }
 puts("PASS both slots, soft touch, moving contact, single point, release and no overlap");
}
int main(){events();inputs();binds();replay();attrition();guard();hands();moving_surfaces();body_contacts();}
