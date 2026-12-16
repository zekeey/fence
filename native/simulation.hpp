#pragma once
#include "agents/opponent.hpp"
#include "combat/contact.hpp"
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
 int touch_tick=-1000,touch_slot=-1,touch_region=-1,touch_count=0;
 V touch_point;
 V crossing;double sliding=0,clearance=1;
 bool onset=false,separation=false;
 void reset(){
  age=pause=bind_age=0;touch_tick=-1000;touch_slot=-1;sliding=0;onset=separation=false;
  for(int i=0;i<2;i++){
   auto&f=players[i];f=Fighter{};f.pos.z=(i?-1.:1.)*cfg.gap*.5;f.face=i?pi:0;
   f.actual=f.request=f.desired();
   f.armour=cfg.continuous&&cfg.armour;f.heavy=cfg.continuous&&cfg.style;
   f.rig=skeleton(f);
   bots[i]=Agent{};bots[i].seed=(cfg.seed+round*463u+i*92183u)*31337u;
  }
  // Start close-range fixtures with clear surfaces, including the arms.
  for(int k=0;k<40;k++){
   if(body_gap(players[0].actual,body(players[1]))>0 &&
      body_gap(players[1].actual,body(players[0]))>0 &&
      closest({players[0].actual,players[1].actual},solids(),solids()).d>0)break;
   for(auto&f:players){f.actual.p=f.actual.p-f.front()*.01;f.rig=skeleton(f);}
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
 Body prev[2]={body(f[0]),body(f[1])};
 Rig old_rig[2]={f[0].rig,f[1].rig};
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
  // Shed the component of walking into an already constrained hand before
  // computing this tick's body geometry. Never move a target after testing it.
  V debt=x.actual.p-x.request.p,travel=x.pos-prior[i];
  if(debt.len()>.115 && travel.dot(debt)<0){
   V n=debt.unit();
   x.pos=x.pos-n*travel.dot(n);
   x.vel=x.vel-n*min(0.,x.vel.dot(n));
  }
 }
 if(s.bind_age>0){
  // Load on the crossing resists walking straight through a bind. Only
  // limit inward translation, so circling and disengaging stay responsive.
  for(int i:{0,1}){
   V n=(prior[1-i]-prior[i]).unit();
   auto&x=f[i];
   double into=(x.pos-prior[i]).dot(n);
   double load=clamp((x.actual.p-x.request.p).len()/.10,0.,1.);
   if(into>0){
    double resist=.18*load;
    x.pos=x.pos-n*(into*resist);
    x.vel=x.vel-n*(max(0.,x.vel.dot(n))*resist*.15);
   }
  }
 }
 V axis=(f[1].pos-f[0].pos);double gap=axis.len();axis=axis.unit();
 double limit=min(1.60,s.cfg.gap);
 if(gap<limit){V delta=axis*((limit-gap)*.5);f[0].pos=f[0].pos-delta;f[1].pos=f[1].pos+delta;}
 for(int i=0;i<2;i++){
  auto&x=f[i];V dir=axis*(i?-1.:1.);
  x.face+=std::remainder(std::atan2(dir.x,-dir.z)-x.face,2*pi);
  auto&h=s.score.condition[i];
  wanted[i]=x.motor(.48+.002*(h[0]+h[1])+.0012*h[x.grip>0?2:3]);
 }
 Pair goal=wanted,now;
 double amount=1.;
 V destination[2]={f[0].pos,f[1].pos};
 Encounter brush[2];
 Body next[2];
 for(int pass=0;;pass++){
  fr.path=solve(old,goal,solids(),solids(),tune.friction);
  s.stalls+=fr.path.stalls;
  now=fr.path.sample(1);
  for(int i:{0,1}){
   f[i].actual=now[i];f[i].rig=skeleton(f[i]);
   if(amount<1){
    f[i].rig=blend(old_rig[i],f[i].rig,amount);
    for(int j:{0,1}){
     double k=j?-1:1,hold=clamp(1.35+2.65*k*f[i].grip,0.,1.);
     if(hold>.999)f[i].rig.joints[4+6*j]=now[i].at({0,0,k*(1-smooth(std::abs(f[i].grip)*2.4))*.038});
    }
   }
   next[i]=body(f[i]);
  }
  Encounter e[2];double first=2;
  for(int i:{0,1}){
   e[i]=encounter(f[i],i,fr.path,wanted[i],prev[1-i],next[1-i],
                  s.bind_age>0,t);
   first=min(first,e[i].hit.time);
  }
  if(first>1){
   if(amount<1)for(int i:{0,1})f[i].pos=mix(prior[i],destination[i],amount);
   break;
  }
  // Collect both sides at the earliest instant. Only non-scoring motion
  // gets projected back onto the surface and re-swept against both objects.
  for(int i:{0,1})if(e[i].valid()&&(e[i].hit.time-first)*dt<=tune.simultaneous){
   // Projecting a soft contact can expose a later hit on the other
   // side. Never promote the soft contact itself during re-projection.
   if(amount==1.&&!brush[i].valid()&&e[i].hit.amount>0)fr.hits.push_back(e[i].hit);
   if(!brush[i].valid())brush[i]=e[i];
  }
  if(pass==19){
   // Crowded simultaneous constraints: the wrist cannot always absorb all
   // of the reaction. Distribute up to 2 mm to each stance, conservatively
   // checking the entire rigid displacement before accepting it.
   V delta=(prior[0]-prior[1]).unit()*.002;
   for(int sweep=0;sweep<6;sweep++){
    auto project=[&](Gap g,double sign){
     if(g.d>.006)return;
     V normal=g.n*sign;
     delta=delta+normal*max(0.,.00009-g.d-delta.dot(normal));
    };
    for(auto&a:solids())for(auto&b:solids())
     project(distance(world(old[0],a),world(old[1],b)),1);
    for(int i:{0,1})for(auto&link:prev[1-i])
     project(distance(world(old[i],solids()[0]),link),i?-1.:1.);
   }
   delta=delta.limited(.004);
   Pair release=old;
   for(int i:{0,1})release[i].p=old[i].p+delta*(i?-.5:.5);
   bool safe=delta.len()>1e-6;
   for(auto&a:solids())for(auto&b:solids())
    if(motion::first({a,old[0],release[0]},{b,old[1],release[1]}).t<=1)safe=false;
   for(int i:{0,1}){
    V shift=release[i].p-old[i].p;
    for(auto&link:prev[1-i]){
     Shape end{link.a-shift,link.b-shift,link.r};
     if(first_moving({solids()[0],old[i],release[i]},{link,end}).t<=1)safe=false;
    }
   }
   if(safe){
    now=release;
    for(int i:{0,1}){
     auto&x=f[i];V shift=release[i].p-old[i].p;
     x.actual=now[i];x.pos=prior[i]+shift;x.vel=x.vel*.45;
     x.rig=old_rig[i];
     for(unsigned j=0;j<x.rig.joints.size();j++)if(j!=1)x.rig.joints[j]=x.rig.joints[j]+shift;
     next[i]=body(x);
    }
    fr.path.points={{0,old},{1,now}};fr.path.contacts.clear();
    break;
   }
  }
  if(!fr.hits.empty()||pass==24){
   if(fr.hits.empty())++s.stalls;
   // Truncate both the recorded trajectory and the articulated target.
   double safe=!fr.hits.empty()?first:max(0.,first*.965-1e-4);
   now=fr.path.sample(safe);
   while(fr.path.points.size()>1&&fr.path.points.back().time>=safe)fr.path.points.pop_back();
   if(safe>0)fr.path.points.push_back({safe,now});
   if(safe<1)fr.path.points.push_back({1,now});
   auto&contacts=fr.path.contacts;
   contacts.erase(std::remove_if(contacts.begin(),contacts.end(),[&](const Touch&c){return c.time>safe;}),contacts.end());
   for(int i:{0,1}){
    f[i].pos=mix(prior[i],f[i].pos,safe*amount);f[i].actual=now[i];
    f[i].rig=blend(old_rig[i],f[i].rig,safe);next[i]=body(f[i]);
   }
   break;
  }
  if(pass==6||pass==13||pass==19){
   amount*=.25;
   for(int i:{0,1})goal[i]=mix(old[i],wanted[i],amount);
   continue;
  }
  for(int i:{0,1})if(e[i].valid()){
   goal[i].p=goal[i].p+e[i].offset;
   goal[i].yaw+=e[i].yaw;
   goal[i].pitch+=e[i].pitch;
  }
 }
 auto g=closest(now,solids(),solids());s.clearance=g.d;
 for(int i:{0,1}){
  auto&x=f[i];
  if(brush[i].valid()&&!x.in_body&&(s.touch_slot!=i||t-s.touch_tick>14||!fr.hits.empty())){
   s.touch_tick=t;s.touch_slot=i;s.touch_region=brush[i].hit.region;
   s.touch_point=brush[i].hit.point;++s.touch_count;
  }
  x.in_body=brush[i].valid()||(x.in_body&&body_gap(now[i],next[1-i])<.002);
  bool advancing=x.act!=Idle&&x.return_tick<0;
  x.resistance(t,wanted[i],pushing[i]);
  if(advancing&&x.blocked==t&&!fr.path.contacts.empty()&&!brush[i].valid()&&fr.hits.empty())
   x.intercepted=x.launch;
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
