#include "scenes.hpp"
#include "../native/bridge/session.hpp"
#include <cassert>
#include <cstdio>
using namespace misura;

static void near(double a,double b){assert(std::abs(a-b)<1e-8);}

static Impact contact(int attacker,int part,Injury kind,double amount,double grade){
 Impact h;
 h.attacker=attacker;h.region=part;h.kind=kind;h.amount=amount;h.quality=grade;
 h.bone=std::array<int,6>{0,1,2,4,6,7}[part];
 h.along=.5;h.endpoint=kind==Injury::Point;h.time=.5;
 return h;
}

static void apply(State& s,Impact& hit){
 Frame f;f.hits={hit};
 decide(s,f,s.score);
 hit=f.hits[0];
}

// Drive the actual patch against two artificial contacts with the same
// motion. A near miss, passive contact and a crosspiece do not score.
static void sensors(){
 for(int slot:{0,1})for(int part:{0,1,2,3,4,5})for(bool endpoint:{false,true}){
  for(int mode:{0,1,2,3}){
   State s(blank(5.85));
   physics::BodyState pair[]={physics::BodyState(s.players[0]),physics::BodyState(s.players[1])};
   auto& a=pair[slot];auto& b=pair[1-slot];
   int bone=contact(slot,part,Injury::Cut,0.,0.).bone;
   Surface link=surfaces[bone];
   int index=mode==3?steel+1:steel;
   auto src=surfaces[index];
   for(int k:{0,1}){
    auto& p=k?a.x:a.old;auto& q=k?b.x:b.old;
    q[link.a]={0.,1.,0.};q[link.b]={0.,1.,0.};
    if(link.a!=link.b){q[link.a].y-=.2;q[link.b].y+=.2;}
    double r=src.r+link.r+(k?(mode==1?.0002:-.0002):.002);
    p[src.b]={r,1.,endpoint?0.:.16};
    p[src.a]={r,1.,-1.};
   }
   a.v[src.b]=a.v[src.a]={-.7,0.,0.};
   if(mode!=2)a.f.filter.held[Forward]=true;
   physics::Patch p{pair,pair+1,slot?bone:index,slot?index:bone};
   physics::ActionReport report;
   bool touched=p.resolve(pair,dt,0,report,physics::Patch::Sweep);
   assert(touched==(mode!=1));
   auto h=report.hit[slot];
   if(mode){assert(h.amount==0.);continue;}
   assert(h.endpoint==endpoint&&h.region==part&&h.kind==Injury::Scratch);
   apply(s,h);
   if(endpoint&&part<2){
    assert(h.kind==Injury::Critical&&s.finish==0&&s.score.hp[1-slot]==0.);
    assert(s.score.verdict.winner==slot&&s.score.verdict.reason==Death);
   }else{
    assert(s.finish<0&&h.kind==Injury::Scratch);
    near(s.score.hp[1-slot],98.);
    near(s.score.bleed[1-slot],0.);
    near(s.score.condition[1-slot][part],100.);
    assert(!s.players[1-slot].dynamics.stunned);
   }
  }
 }
 puts("PASS moving endpoint, edge, core and ordinary sensors, passive, clear and guard contacts in both slots");
}

static void surface(){
 for(int slot:{0,1})for(bool protected_mode:{false,true}){
  auto cfg=blank(6.);
  cfg.armour=protected_mode;State s(cfg);
  auto& score=s.score;
  auto scratch=contact(slot,0,Injury::Scratch,20,.12);
  scratch.endpoint=true;scratch.along=.92;
  for(int n=0;n<160;n++){
   auto h=scratch;
   apply(s,h);
   assert(h.kind==Injury::Scratch&&score.hp[1-slot]>=1.&&s.finish<0);
  }
  near(score.bleed[1-slot],0.);
  near(score.condition[1-slot][0],100.);
  score.hp[1-slot]=.12;
  apply(s,scratch);
  near(score.hp[1-slot],.12);
  assert(s.finish<0);
  State healthy(cfg);
  auto cut=contact(slot,0,Injury::Cut,20,.55);
  apply(healthy,cut);
  double rate=healthy.score.bleed[1-slot];
  assert(rate>0.&&!healthy.players[slot].engagement.active());
  double hp=healthy.score.hp[1-slot];
  for(int n=0;n<240;n++)step(healthy);
  near(healthy.score.hp[1-slot],hp-rate);
  near(healthy.score.bleed[1-slot],rate);
 }
 puts("PASS repeated scratches never finish, disable or bleed, ordinary wounds drain at the reported rate");
}

static void limbs(){
 for(int slot:{0,1}){
  int other=1-slot;
  State s(blank(6.));
  auto& f=s.players[slot];auto& d=f.dynamics;
  auto one=contact(other,2,Injury::Cut,18,.91);
  apply(s,one);
  assert(one.disabled&&f.disabled(2)&&!f.ready_hand()&&s.finish<0);
  assert(!f.start(0,Quick));
  for(int t=0;t<860;t++)step(s);
  assert(d.holding==1&&d.attached&&f.ready_hand());
  auto two=contact(other,3,Injury::Cut,20,.92);
  apply(s,two);
  step(s);
  assert(two.disabled&&f.unarmed()&&!d.attached&&!f.start(s.tick,Quick));
  for(int t=1;t<=800;t++){
   Trace row{s.tick+1};
   if(t%100==0)row.tap(slot,Push);
   auto frame=step(s,row.cmds);
   assert(frame.hits.empty()&&!d.attached&&s.finish<0);
   auto g=measure_overlap(s);
   assert(max(g.opposing,g.self)<.00001);
  }
  assert(s.score.hp[slot]>0&&f.rig.joints[Tip].y<.4);
  State hurt(blank(7.)),base(blank(7.));
  auto leg=contact(other,4,Injury::Cut,18,.91);
  apply(hurt,leg);
  auto& body=hurt.players[slot];
  assert(leg.disabled&&body.leg_loss()==1);
  for(int t=1;t<=950;t++){
   Trace row{t};
   if(t==610)row.key(slot,Forward);
   step(hurt,row.cmds);step(base,row.cmds);
  }
  assert(!body.start(hurt.tick,Lunge));
  double slow=planar(body.dynamics.velocity_cm).len();
  double fast=planar(base.players[slot].dynamics.velocity_cm).len();
  assert(slow<fast*.75&&slow>.10);
  auto opposite=contact(other,5,Injury::Cut,16,.8);
  apply(hurt,opposite);
  for(int n=0;n<520;n++)step(hurt);
  assert(body.leg_loss()==2&&body.dynamics.down&&body.rig.joints[0].y<.55);
  assert(hurt.finish<0);
  printf("PASS slot %d, handover then disarmed, movement %.2f to %.2f m/s, loss of both legs leaves figure down\n",slot,fast,slow);
 }
}

static void priority(){
 for(int slot:{0,1}){
  State s(blank(5.85));
  Impact fatal=contact(slot,0,Injury::Point,12.,.5);
  Impact reply=contact(1-slot,1,Injury::Point,12.,.5);
  fatal.time=.2;reply.time=.7;
  Frame frame;frame.hits={reply,fatal};
  decide(s,frame,s.score);
  assert(s.score.verdict.winner==slot&&s.seq==1&&s.score.hp[slot]==100.);
  State tie(blank(5.85));
  reply.time=fatal.time;frame.hits={reply,fatal};
  decide(tie,frame,tie.score);
  assert(tie.score.verdict.reason==Mutual&&tie.seq==2);
  State graze(blank(5.85));
  graze.score.hp[1-slot]=1.;
  auto superficial=contact(slot,2,Injury::Scratch,11.,.1);
  superficial.time=.2;reply.time=.7;
  frame.hits={reply,superficial};
  decide(graze,frame,graze.score);
  assert(graze.score.verdict.winner==1-slot&&graze.seq==2);
 }
 puts("PASS earlier critical, simultaneous criticals and a scratch followed by a valid response");
}

static void recorded(){
 auto cfg=blank(5.85);cfg.seed=34697;cfg.levels[0]=cfg.levels[1]=2;
 Session original,loaded;original.tape=Tape(cfg);
 auto& tape=original.tape;auto& s=tape.state;
 int held[2]={},opened[2]={},scratch=0,critical=0,disabled=0;
 int branch=-1,end=-1;
 double worst=0.;
 while((s.finish<0||s.tick<s.finish+840)&&s.tick<10000){
  double hp[]={s.score.hp[0],s.score.hp[1]},loss[]={s.score.bleed[0],s.score.bleed[1]};
  bool live=s.finish<0;
  auto frame=tape.advance();
  auto gaps=measure_overlap(s);
  worst=max(worst,max(gaps.opposing,gaps.self));
  for(int i:{0,1}){
   double after=hp[i]-(live?loss[i]*dt:0.);
   double rate=loss[i];
   for(auto& h:frame.hits)if(h.attacker!=i){
    after-=h.amount;rate+=h.rate;
    scratch+=h.kind==Injury::Scratch;
    critical+=h.kind==Injury::Critical;
    disabled+=h.disabled;
   }
   auto& e=s.players[1-i].engagement;
   if(e.active()&&e.depth>.0001){
    assert(e.link>=0&&e.link<steel&&e.depth<=e.allowance+.00001);
    assert(e.allowance<=surfaces[e.link].r*.51);
    held[i]++;
   }
   auto& o=s.opening[i];
   if(o.tick==s.tick){
    assert(o.increase>0.&&o.depth>.0001&&!e.active());
    opened[i]++;rate+=o.increase;
    if(branch<0){branch=s.tick-3;end=s.tick+24;}
   }
   near(s.score.hp[i],max(0.,after));near(s.score.bleed[i],rate);
  }
 }
 assert(s.finish>0&&s.tick==s.finish+840&&worst<.00001);
 assert(critical==1&&scratch&&disabled&&opened[0]&&opened[1]&&held[0]&&held[1]);
 assert(branch>0&&end>branch);
 auto text=original.run("T");
 assert(loaded.run(("L"+text).c_str()).find("error")==std::string::npos);
 for(int t:{0,end,branch,branch+3,branch-8,s.finish,branch+2,s.tick}){
  auto cmd="S "+std::to_string(t);
  assert(original.run(cmd.c_str())==loaded.run(cmd.c_str()));
 }
 auto src=tape.inputs;
 auto duration=tape.duration();
 auto expected=original.run(("S "+std::to_string(duration)).c_str());
 tape.branch(branch);
 assert(tape.marks.back().opened.tick<0);
 assert(tape.state.players[0].engagement.active()||tape.state.players[1].engagement.active());
 for(int t=branch;t<duration;t++)tape.advance(src[t]);
 assert(original.run(("S "+std::to_string(duration)).c_str())==expected);
 assert(tape.marks.size()==loaded.tape.marks.size());
 printf("PASS held ticks %d / %d, %d withdrawals, per-tick health and bleed accounting, seek, save and branch\n",
        held[0],held[1],opened[0]+opened[1]);
}

int main(){sensors();surface();limbs();priority();recorded();}
