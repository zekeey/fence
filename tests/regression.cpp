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
  assert(!before.seq&&after.seq==1&&after.score.wins[i]==1);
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
  State s(blank(swipe?1.52:1.93));
  for(int t=1;t<=218;t++){
   Trace a{t};
   if(t==1){
    a.aim(1-i,-.72,closed?(swipe?-.48:.12):-.54);
    a.aim(i,swipe?-.39:.098,swipe?-.104:-.127);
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
int main(){events();inputs();binds();replay();attrition();guard();}
