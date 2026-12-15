#pragma once
#include "agents/opponent.hpp"
#include "rules/results.hpp"
namespace misura {
struct Settings{
 int levels[2]={0,2},target=3,scenario=0,armour=0,style=0;
 unsigned seed=921;double gap=5.85;bool continuous=false,contest=true;
};
struct State{
 Settings cfg;
 Fighter players[2];Agent bots[2];Score score;
 int tick=0,age=0,round=1,pause=0,finish=-1,bind_age=0,cues=0,stalls=0,last=0,seq=0;
 V crossing;double sliding=0,clearance=1;
 bool onset=false,separation=false;
 void reset(){
  age=pause=bind_age=0;sliding=0;onset=separation=false;
  for(int i=0;i<2;i++){
   auto&f=players[i];f=Fighter{};f.pos.z=(i?-1.:1.)*cfg.gap*.5;f.face=i?pi:0;
   f.actual=f.request=f.desired();
   f.armour=cfg.continuous&&cfg.armour;f.heavy=cfg.continuous&&cfg.style;
   bots[i]=Agent{};bots[i].seed=(cfg.seed+round*463u+i*92183u)*31337u;
  }
  clearance=closest({players[0].actual,players[1].actual},solids(),solids()).d;
 }
 explicit State(Settings s={}):cfg(s){
  score.target=cfg.target;score.continuous=cfg.continuous;
  if(cfg.scenario){round=4;int lead=cfg.scenario-1;score.wins[lead]=2;score.wins[1-lead]=1;score.hp[lead]=40;}
  reset();
 }
};
struct Frame{
 Path path;Commands commands;std::vector<Impact> hits;
};
template<class Policy> inline void decide(State&s,Frame&fr,Policy&policy){
 std::array<Damage,2>d{};double first_time=2;
 std::stable_sort(fr.hits.begin(),fr.hits.end(),[](const Impact&a,const Impact&b){return a.time<b.time;});
 if(!fr.hits.empty())first_time=fr.hits[0].time;
 if(fr.hits.size()>1&&(fr.hits.back().time-first_time)*dt>tune.simultaneous){
  const auto&first=fr.hits.front();int victim=1-first.attacker;
  double loss=first.amount;
  if(s.players[victim].armour&&(first.region==0||first.region==2))loss=std::ceil(loss*.72);
  if(!s.cfg.continuous||loss>=s.score.hp[victim])fr.hits.resize(1);
 }
 for(auto&h:fr.hits){
  int v=1-h.attacker;h.id=++s.seq;
  if(s.players[v].armour&&(h.region==0||h.region==2))h.amount=std::ceil(h.amount*.72);
  d[v]={h.amount,h.region};s.players[h.attacker].spent=true;
 }
 auto verdict=policy.apply(d);
 if(verdict.final())s.finish=s.tick;
 else if(verdict.reason!=Live)s.pause=302;
 if(verdict.reason!=Live&&!fr.path.points.empty()){
  Pair p=fr.path.sample(first_time);
  for(int i=0;i<2;i++)s.players[i].actual=p[i];
 }
}
template<class Policy> inline Frame step_with(State&s,const Commands&input,Policy&policy){
 Frame fr;int t=++s.tick;s.onset=s.separation=false;s.sliding=0;
 if(s.finish>=0){
  // Preserve the verdict. Continue CCD on the two lowering hands so the
  // body animation never stretches a sleeve to a frozen world-space grip.
  int elapsed=t-s.finish;
  if(elapsed<=270&&(s.score.hp[0]<=0||s.score.hp[1]<=0)){
   Pair from={s.players[0].actual,s.players[1].actual},goal=from;
   for(int i=0;i<2;i++){
    auto&x=s.players[i];
    double fall=smooth(elapsed/204.);
    Pose end=x.request;
    if(s.score.hp[i]<=0){
     end.p=x.pos+x.side()*(.55*x.grip)-x.front()*.67+V{0,.105,0};
     end.yaw=x.face+.44*x.grip;end.pitch=.004;
    }else{
     end.p=x.pos+x.side()*(.27*x.grip)+x.front()*.34+V{0,1.01,0};
     end.yaw=x.face+.08*x.grip;end.pitch=-.37;
    }
    Pose wanted=mix(x.request,end,fall);
    goal[i].p=from[i].p+(wanted.p-from[i].p).limited(.022);
    goal[i].yaw=move_to(from[i].yaw,wanted.yaw,.038);
    goal[i].pitch=move_to(from[i].pitch,wanted.pitch,.031);
   }
   fr.path=solve(from,goal,solids(),solids());s.stalls+=fr.path.stalls;
   auto solved=fr.path.sample(1);
   for(int i=0;i<2;i++)s.players[i].actual=solved[i];
   auto g=closest(solved,solids(),solids());s.clearance=g.d;
   if(g.d>.002)s.bind_age=0;
   else{s.crossing=(g.a+g.b)*.5;++s.bind_age;}
  }
  return fr;
 }
 if(s.pause){if(--s.pause==0){++s.round;s.score.verdict={};s.reset();}return fr;}
 if(s.cfg.continuous){
  auto v=policy.apply({Damage{s.score.bleed[0]*dt},Damage{s.score.bleed[1]*dt}},true);
  if(v.final()){s.finish=t;return fr;}
 }
 Fighter*f=s.players;
 Pair old={f[0].actual,f[1].actual},wanted;
 Mesh prev[2]={body(f[0]),body(f[1])};
 V prior[2]={f[0].pos,f[1].pos};
 bool pushing[2]={};
 for(int i=0;i<2;i++){
  f[i].before(t);
  if(s.cfg.levels[i]){
   auto a=s.bots[i].drive(t,s.age,i,s.cfg.levels[i],f[i],observe(f[i],f[1-i],s.bind_age>0),s.cfg.contest);
   fr.commands.insert(fr.commands.end(),a.begin(),a.end());
  }
 }
 for(auto&c:input)if(c.slot>=0&&c.slot<2&&c.tick==t&&!s.cfg.levels[c.slot])fr.commands.push_back(c);
 std::stable_sort(fr.commands.begin(),fr.commands.end(),[](const Command&a,const Command&b){
  if(a.order!=b.order)return a.order<b.order;
  return a.seq<b.seq;
 });
 for(auto&c:fr.commands){
  auto&x=f[c.slot];x.input(c);if(c.key==Motion&&std::abs(c.x)+std::abs(c.y)>(x.filter.held[Fine]?.018:.007))pushing[c.slot]=true;
 }
 for(int i=0;i<2;i++){
  auto&x=f[i];auto&h=s.score.condition[i];
  if(h[2]<=0&&x.transfer<0)x.transfer=t;
  if(x.transfer>=0)x.grip=1-2*smooth((t-x.transfer-42.)/86.);
  x.walk(t,.58+.0021*(h[4]+h[5]));
 }
 V axis=(f[1].pos-f[0].pos);double gap=axis.len();axis=axis.unit();
 if(gap<1.37){V delta=axis*((1.37-gap)*.5);f[0].pos=f[0].pos-delta;f[1].pos=f[1].pos+delta;}
 for(int i=0;i<2;i++){
  auto&x=f[i];V dir=axis*(i?-1.:1.);
  x.face+=std::remainder(std::atan2(dir.x,-dir.z)-x.face,2*pi);
  auto&h=s.score.condition[i];
  wanted[i]=x.motor(.48+.002*(h[0]+h[1])+.0012*h[x.grip>0?2:3]);
 }
 fr.path=solve(old,wanted,solids(),solids());
 s.stalls+=fr.path.stalls;
 Pair now=fr.path.sample(1);auto g=closest(now,solids(),solids());
 s.clearance=g.d;double blocked_at=fr.path.contacts.empty()?2.:fr.path.contacts.front().time;
 for(int i=0;i<2;i++)f[i].actual=now[i];
 for(int i=0;i<2;i++){
  auto&x=f[i];
  if(x.act!=Idle&&!x.spent&&!x.stopped){
   Impact h=classify(x,i,fr.path,prev[1-i],body(f[1-i]),blocked_at);
   if(h.time<=1)fr.hits.push_back(h);
  }
  x.resistance(t,now[i].p-wanted[i].p,pushing[i]);
  // The motor cannot stockpile a rejected translation. Bound body drift from
  // a pinned hand and shed any forward velocity into the constraint.
  V err=x.actual.p-x.request.p;
  if(err.len()>.20){
   V travel=x.pos-prior[i];
   if(travel.dot(err)<0){x.pos=prior[i];x.vel=x.vel*.6;}
  }
 }
 bool contact=g.d<.000049||(!fr.path.contacts.empty()&&g.d<.001)||(s.bind_age&&g.d<.002);
 if(contact){
  auto centre=(g.a+g.b)*.5;
  s.onset=!s.bind_age;if(s.onset){s.cues++;s.last=t;}else s.sliding=(centre-s.crossing).len()*240;
  s.crossing=centre;++s.bind_age;
 }else{s.separation=s.bind_age>0;s.bind_age=0;}
 if(!fr.hits.empty())decide(s,fr,policy);
 s.age++;
 return fr;
}
inline Frame step(State&s,const Commands&c={}){return step_with(s,c,s.score);}
}
