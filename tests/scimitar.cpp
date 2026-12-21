// The scimitar: quick, keen when the edge leads, poor with the point.
#include "scenes.hpp"
#include "injury_audit.hpp"
#include "../native/bridge/session.hpp"
#include <cassert>
#include <cstdio>
using namespace misura;

struct Stroke{double peak=0,lead=0;int rise=0,ready=0;};
static Stroke swing(int slot,int arm,int way,int heavy){
 auto g=blank(7.);g.arms=arm<<slot;g.style=heavy;State s(g);auto& f=s.players[slot];Stroke out;
 for(int t=1;t<=520;t++){
  Trace r{t};if(t==1)r.key(slot,Fine);
  if(t>=100&&t<160&&std::abs(f.x)<.45)r.key(slot,Motion,-way*.008/tune.fine,0);
  if(t==200){r.key(slot,Fine,0);r.key(slot,Motion,way*.95,.05);r.key(slot,Fine);}
  step(s,r.cmds);
  auto& x=f.rig.joints;
  assert(std::abs((x[Tip]-x[Butt]).len()-f.weapon().length)<.004);
  assert((x[4]-mix(x[Butt],x[Tip],grip_at)).len()<.004);
  if(t>200&&t<270){
   V v=f.dynamics.velocity[Tip]-f.dynamics.velocity_cm;
   if(v.len()>out.peak){out.peak=v.len();out.rise=t-200;out.lead=(x[GuardR]-x[GuardL]).unit().dot(v.unit());}
  }
  if(t>200&&!out.ready&&f.act==Idle&&t>=f.unlock)out.ready=t-200;
 }
 return out;
}
static void speed(){
 for(int heavy:{0,1})for(int slot:{0,1})for(int way:{-1,1}){
  auto a=swing(slot,0,way,heavy),b=swing(slot,1,way,heavy);
  if(!slot)printf("%s %s: longsword %.1f m/s after %.0f ms, ready in %.0f ms. Scimitar %.1f m/s after %.0f ms, ready in %.0f ms, edge leading %.2f\n",
   heavy?"weighted":"light",way>0?"right":"left",a.peak,a.rise*dt*1000,a.ready*dt*1000,b.peak,b.rise*dt*1000,b.ready*dt*1000,b.lead);
  assert(b.rise<a.rise*.8&&b.ready<a.ready*.85&&b.peak>a.peak&&b.lead>.85);
 }
 puts("PASS the scimitar is faster, sooner and ready earlier, with the edge in front both ways");
}

// The blade does not roll in the hand while it is only being aimed. From
// profile 22 the wrist turns the edge to lead a stroke made by hand, so the
// aiming here is slow, below `tune.edge_flow`, and fast circles only have to
// keep the edge within the forearm's reach.
static void steady(){
 double most=0,back=0,fast=0;
 for(int slot:{0,1}){
  auto g=blank(7.);g.arms=1<<slot;State s(g);auto& f=s.players[slot];auto& x=f.rig.joints;
  auto roll=[&]{V a=(x[Tip]-x[Butt]).unit(),r=a.cross(up).unit(),e=(x[GuardR]-x[GuardL]).unit();return std::atan2(e.dot(a.cross(r)),e.dot(r));};
  double rest=0;
  for(int t=1;t<=2600;t++){
   Trace r{t};if(t==1)r.key(slot,Fine);
   // Round, across, up and down, and quick changes of direction.
   if(t>300&&t<1500&&t%2==0)r.key(slot,Motion,.008*std::sin(t*.021),.008*std::cos(t*.017));
   if(t>1800&&t<2100)r.key(slot,Motion,.05*std::cos(t*.05),.05*std::sin(t*.05));
   if(t==1700){r.key(slot,Fine,0);r.key(slot,Motion,.9,.1);r.key(slot,Fine);}
   step(s,r.cmds);
   if(t==300)rest=roll();
   if(t>300&&t<1690)most=max(most,std::abs(std::remainder(roll()-rest,2*pi)));
   if(t>1800&&t<2100)fast=max(fast,std::abs(std::remainder(roll()-rest,2*pi)));
   if(t>2400)back=max(back,std::abs(std::remainder(roll()-rest,2*pi)));
  }
 }
 printf("Aiming rolls the edge %.0f degrees at most. Fast circles turn it %.0f, the forearm reaches %.0f. After a stroke it is back within %.0f\n",most*180/pi,fast*180/pi,tune.roll*180/pi,back*180/pi);
 assert(most<.35&&fast<tune.roll+.35&&back<.2);
 puts("PASS the edge stays where it is while the hand aims, and returns after a stroke");
}

struct Sum{int cuts=0,grazes=0;double amount=0,rate=0;int organs=0;};
static Sum hew(int arm,double turn){
 Sum out;
 for(int slot:{0,1})for(double ay:{-.35,-.1,.2})for(int way:{-1,1}){
  auto g=blank(1.4);g.arms=arm<<slot;State s(g);int o=1-slot;InjuryAudit audit;
  for(int t=1;t<=420;t++){
   Trace r{t};
   if(t==1){r.aim(o,.74,.57);r.key(slot,Fine);r.key(slot,Motion,0,ay/tune.fine);r.key(slot,Forward);}
   if((s.players[0].pos-s.players[1].pos).len()<1.1)r.key(slot,Forward,0);
   if(t>=200&&t<260)r.key(slot,Motion,-way*.008/tune.fine,0);
   if(t==290){r.key(slot,Fine,0);r.key(slot,Motion,way*.95,0);r.key(slot,Fine);}
   if(turn&&t>290){s.players[slot].edge+=turn;s.players[slot].stroke_x*=-1;turn=-turn;turn=0;}
   auto old=s.score;auto f=step(s,r.cmds);audit.check(s,old,f);
   for(auto& h:f.hits)if(h.attacker==slot&&t>290){
    if(h.kind==Injury::Cut){out.cuts++;out.amount+=h.amount;out.rate+=h.rate;out.organs+=h.organ>=0;}else out.grazes++;
   }
   auto m=measure_overlap(s);assert(max(m.opposing,m.self)<.00001);
  }
 }
 return out;
}
static void keen(){
 auto a=hew(0,0),b=hew(1,0);
 printf("12 strokes at a still partner. Longsword %d cuts, %.1f VP and %.2f/s each. Scimitar %d cuts, %.1f VP and %.2f/s each, %d into an organ\n",
  a.cuts,a.amount/a.cuts,a.rate/a.cuts,b.cuts,b.amount/b.cuts,b.rate/b.cuts,b.organs);
 assert(b.cuts>=a.cuts&&b.amount/b.cuts>1.25*a.amount/a.cuts&&b.rate/b.cuts>1.8*a.rate/a.cuts);
 puts("PASS it hits harder and the wounds bleed three times as fast");
}

static void opened(){
 // A hard cut, a light one and a longsword's, at four places.
 struct{const char* name;int region,bone;double along;V from;int want;} at[]={
  {"belly",0,0,.25,{0,0,1},Bowel},{"throat",0,14,.42,{0,0,1},Airway},{"side of the neck",0,14,.45,{1,0,0},CarotidR},{"right side",0,0,.60,{1,0,.4},Liver}};
 for(auto& p:at){
  int reached[3];
  for(int kind:{0,1,2}){
   auto g=blank(6.);g.arms=kind==2?0:1;State s(g);auto& f=s.players[1];auto& x=f.rig.joints;
   Anatomy body(x);auto link=shape(x,p.bone);V spine=(link.b-link.a).unit();
   V out=(f.side()*p.from.x+f.front()*p.from.z).unit();out=(out-spine*out.dot(spine)).unit();
   Impact h;h.attacker=0;h.region=p.region;h.bone=p.bone;h.kind=Injury::Cut;h.quality=kind==1?.3:.95;h.amount=10;
   h.point=mix(link.a,link.b,p.along)+out*link.r;h.heading=out*-1.;
   // Lay the blade across the body at that place.
   auto& j=s.players[0].rig.joints;V across=spine.cross(out).unit();j[Butt]=h.point-across*.6;j[Tip]=h.point+across*.3;
   Frame fr;fr.hits={h};decide(s,fr,s.score);reached[kind]=fr.hits[0].organ;
   if(kind==0)assert(f.vitals.harm[p.want]>=.10);
  }
  printf("%s: a hard cut reaches the %s\n",p.name,organ_names[reached[0]]);
  assert(reached[0]>=0&&reached[1]<0&&reached[2]<0);
 }
 puts("PASS only a hard, keen cut opens what is underneath");
}

// Meet a bare arm with the edge, the flat and the back at the same speed.
static void facing(){
 // First fast enough to go clean through, then only fast enough to cut.
 double got[3];bool through[3];
 for(double pace:{6.,3.2}){
 for(int face:{0,1,2}){
  auto g=blank(5.85);g.arms=1;State s(g);
  physics::BodyState pair[]={physics::BodyState(s.players[0]),physics::BodyState(s.players[1])};
  auto& a=pair[0];auto& b=pair[1];Surface link=surfaces[3];
  a.f.act=Swipe;a.f.launch=1;
  V move{0,0,-pace};double r=surfaces[steel].r+link.r;
  V edge=face==0?V{0,0,-1}:face==1?V{0,1,0}:V{0,0,1};
  for(int k:{0,1}){
   auto& p=k?a.x:a.old;auto& q=k?b.x:b.old;
   q[link.a]={0.,.8,0.};q[link.b]={0.,1.2,0.};
   p[Tip]={-.25,1.,r+(k?-.0002:.004)};p[Butt]=p[Tip]+V{.90,0,0};
   V c=mix(p[Butt],p[Tip],guard_at);p[GuardR]=c+edge*.075;p[GuardL]=c-edge*.075;
  }
  for(int n:{Butt,Tip})a.v[n]=move;
  physics::Patch patch{pair,pair+1,steel,3};physics::ActionReport out;
  patch.resolve(pair,dt,0,out,physics::Patch::Sweep);
  got[face]=out.hit[0].kind==Injury::Cut?out.hit[0].amount:0.;through[face]=a.f.slicing(3);
 }
 assert(got[1]==0.&&got[2]==0.&&!through[1]&&!through[2]);
 if(pace>5.)assert(through[0]);else assert(!through[0]&&got[0]>8.);
 }
 printf("PASS at 6 m/s the edge goes into the arm without stopping, at 3.2 it takes %.0f VP. The flat and the back only graze\n",got[0]);
}

static void point(){
 // The same thrust at the same place, each from its own distance.
 double depth[2]={};int entered[2]={};
 for(int arm:{0,1})for(int slot:{0,1})for(int action:{Prepared,Lunge})for(double gap:{1.45,1.6,1.75,1.9}){
  auto g=blank(gap);g.arms=arm<<slot;State s(g);double d=0;
  for(int t=1;t<=420;t++){Trace r{t};
   if(t==1){r.aim(1-slot,.74,.57);r.aim(slot,.098,-.127);}
   if(t==35&&action==Prepared)r.tap(slot,Pull);
   if(t==154)r.tap(slot,action==Lunge?Leap:Push);
   step(s,r.cmds);for(auto& e:s.players[slot].passages)d=max(d,e.depth);}
  depth[arm]=max(depth[arm],d);entered[arm]+=d>.02;
 }
 printf("PASS of 16 thrusts %d enter with the longsword, up to %.0f cm, and %d with the scimitar, up to %.0f cm\n",entered[0],depth[0]*100,entered[1],depth[1]*100);
 assert(entered[1]<entered[0]&&depth[1]<depth[0]);
}

static void hands(){
 for(int slot:{0,1}){
  auto g=blank(7.);g.arms=3;State s(g);auto& f=s.players[slot];
  s.score.condition[slot][2]=s.score.function[slot][2]=0.;
  int changed=0;for(int t=1;t<=900;t++){step(s);auto m=measure_overlap(s);assert(m.self<.00001);if(!changed&&f.dynamics.holding)changed=t;}
  assert(changed&&f.ready_hand()&&f.dynamics.attached);
  s.score.condition[slot][3]=0.;for(int t=0;t<2400;t++)step(s);
  assert(f.unarmed()&&!f.dynamics.attached);
  if(!slot)printf("PASS it changes hands in %.1f s and falls when both are gone\n",changed*dt);
 }
}

static void recorded(){
 for(int arms:{1,2,3}){
  Session a,b;auto g=blank(5.85);g.seed=90004+arms;g.levels[0]=g.levels[1]=2;g.arms=arms;a.tape=Tape(g);
  while(a.tape.state.finish<0&&a.tape.state.tick<20000)a.tape.advance();
  auto text=a.run("T");
  assert(b.run(("L"+text).c_str()).find("error")==std::string::npos&&b.tape.state.cfg.arms==arms);
  for(int t:{0,333,a.tape.state.finish,900}){auto q="S "+std::to_string(t);assert(a.run(q.c_str())==b.run(q.c_str()));}
 }
 // A recording from before there was a choice.
 Session a,b;auto g=blank(5.85);g.seed=34001;g.levels[0]=g.levels[1]=2;a.tape=Tape(g);for(int t=0;t<3000;t++)a.tape.advance();
 auto text=a.run("T");auto line=text.find('\n');assert(text[line-1]=='0');text.erase(line-2,2);
 assert(b.run(("L"+text).c_str()).find("error")==std::string::npos&&a.run("S 3000")==b.run("S 3000"));
 puts("PASS duels with each mix of weapons replay exactly, and older recordings still open");
}
int main(){setvbuf(stdout,nullptr,_IONBF,0);speed();steady();keen();opened();facing();point();hands();recorded();}
