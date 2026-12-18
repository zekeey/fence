// The three swords: how they move, what they cut, how the rapier springs and
// answers, and how any of them sits in a body.
#include "scenes.hpp"
#include "injury_audit.hpp"
#include "../native/bridge/session.hpp"
#include <cassert>
#include <cstdio>
#include <set>
using namespace misura;
static const char* NAME[]={"longsword","rapier","greatsword"};

struct Stroke{double peak=0,lead=0;int rise=0,ready=0;};
static Stroke swing(int slot,int arm,int way){
 auto g=blank(7.);g.arms=arm<<2*slot;State s(g);auto& f=s.players[slot];Stroke out;
 for(int t=1;t<=1100;t++){
  Trace r{t};if(t==1)r.key(slot,Fine);
  if(t<330&&t%3==0)r.key(slot,Motion,clamp((-way*.45-f.x)*2.5,-.06,.06),clamp(-f.y*2.5,-.06,.06));
  if(t==340){r.key(slot,Fine,0);r.key(slot,Motion,way*.95,.05);r.key(slot,Fine);}
  step(s,r.cmds);auto& x=f.rig.joints;
  if(arm!=Rapier)assert(std::abs((x[Tip]-x[Butt]).len()-f.weapon().length)<.004);
  assert((x[4]-mix(x[Butt],x[Tip],grip_at)).len()<.004);
  if(t>340){
   V v=f.dynamics.velocity[Tip]-f.dynamics.velocity_cm;
   if(v.len()>out.peak){out.peak=v.len();out.rise=t-340;out.lead=std::abs((x[GuardR]-x[GuardL]).unit().dot(v.unit()));}
   if(!out.ready&&f.act==Idle&&t>=f.unlock)out.ready=t-340;
  }
 }
 return out;
}
static void speed(){
 for(int slot:{0,1})for(int way:{-1,1}){
  Stroke a[3];for(int k:{0,1,2})a[k]=swing(slot,k,way);
  if(!slot)for(int k:{0,1,2})printf("%s to the %s: %.1f m/s after %.0f ms, ready in %.0f ms\n",NAME[k],way>0?"right":"left",a[k].peak,a[k].rise*dt*1000,a[k].ready*dt*1000);
  assert(a[1].ready<a[0].ready*.8&&a[2].ready>a[0].ready*3&&a[2].rise>a[0].rise*1.3&&a[0].lead>.85&&a[2].lead>.85);
 }
 puts("PASS the rapier is ready first, the greatsword winds up slowly and leaves a long gap, and both cutting edges lead");
}
// The blade does not roll in the hand while it is only being aimed.
static void steady(){
 double most=0,back=0;
 for(int arm:{0,1,2})for(int slot:{0,1}){
  auto g=blank(7.);g.arms=arm<<2*slot;State s(g);auto& f=s.players[slot];auto& x=f.rig.joints;
  auto roll=[&]{V a=((x[GuardR]+x[GuardL])*.5-x[Butt]).unit(),r=a.cross(up).unit(),e=(x[GuardR]-x[GuardL]).unit();return std::atan2(e.dot(a.cross(r)),e.dot(r));};
  double rest=0;
  for(int t=1;t<=3200;t++){
   Trace r{t};if(t==1)r.key(slot,Fine);
   if(t>300&&t<1500&&t%2==0)r.key(slot,Motion,.045*std::sin(t*.021),.045*std::cos(t*.017));
   if(t==1700){r.key(slot,Fine,0);r.key(slot,Motion,.9,.1);r.key(slot,Fine);}
   step(s,r.cmds);
   if(t==300)rest=roll();
   if(t>300&&t<1690)most=max(most,std::abs(std::remainder(roll()-rest,pi)));
   if(t>3000)back=max(back,std::abs(std::remainder(roll()-rest,pi)));
  }
 }
 printf("Aiming rolls an edge %.0f degrees at most. After a stroke it is back within %.0f\n",most*180/pi,back*180/pi);
 assert(most<.35&&back<.2);
}

static void chops(){
 int swings=0,parts[6]={},wedges=0;double deepest=0;int thin=0;
 for(int slot:{0,1})for(double near:{1.6,1.75,1.9})for(int way:{-1,1})for(int guard:{0,1})for(double ay:{-.75,-.45,-.15,0.,.15,.3}){
  auto g=blank(near);g.arms=0;State s(g);InjuryAudit audit;auto& f=s.players[slot];int serial=-1,count=0,taken=0;swings++;
  for(int t=1;t<=900;t++){
   Trace r{t};if(t==1){r.aim(1-slot,guard?.1:.74,guard?-.8:.57);r.key(slot,Fine);}
   if(t<330&&t%3==0)r.key(slot,Motion,clamp((-way*.45-f.x)*2.5,-.06,.06),clamp((ay-f.y)*2.5,-.06,.06));
   if(t==340){r.key(slot,Fine,0);r.key(slot,Motion,way*.95,.05);r.key(slot,Fine);}
   auto old=s.score;auto fr=step(s,r.cmds);audit.check(s,old,fr);
   for(auto& h:fr.hits)if(h.attacker==slot){
    if(f.serial!=serial){serial=f.serial;count=taken=0;}
    if(h.kind==Injury::Sever){parts[h.region]++;count++;taken++;assert(h.region!=0&&(h.region!=1||h.bone==14));}
    if(h.wedge>.03){wedges++;taken++;deepest=max(deepest,h.region==0?h.wedge:0.);if(h.region==0)assert(h.wedge<=surfaces[h.bone].r+.012);}
    thin+=h.kind==Injury::Cut&&h.wedge<=.03;
    assert(count<=1&&taken<=1);
   }
   auto m=measure_overlap(s);assert(max(m.opposing,m.self)<.00001);
  }
 }
 printf("%d longsword swings: %d wedges, up to %.0f cm into the trunk, %d shallow cuts. Through the neck %d, arms %d, legs %d\n",swings,wedges,deepest*100,thin,parts[1],parts[2]+parts[3],parts[4]+parts[5]);
 assert(wedges>4&&parts[1]+parts[2]+parts[3]+parts[4]+parts[5]>3);
 // Whole duels, for the same rule.
 int duels=0,off=0;
 for(int n=0;n<30;n++){
  auto g=blank(5.85);g.seed=61000+n;g.levels[0]=g.levels[1]=2;State s(g);InjuryAudit a;std::set<std::pair<int,int>> done;
  while(s.finish<0&&s.tick<40000){auto old=s.score;auto f=step(s);a.check(s,old,f);
   for(auto& h:f.hits)if(h.kind==Injury::Sever||h.wedge>.03){off+=h.kind==Injury::Sever;auto key=std::make_pair(h.attacker,s.players[h.attacker].serial);if(h.move==Swipe)assert(done.insert(key).second);assert(h.kind!=Injury::Sever||h.region>0);}}
  duels++;
 }
 printf("PASS the longsword takes one part at most in a swing and never the trunk, also in %d duels with %d parts off\n",duels,off);
}

static void springy(){
 // Hang a load on the point of a rapier held still, then let it go.
 auto g=blank(7.);g.arms=1;State s(g);auto& f=s.players[0];
 for(int t=0;t<200;t++)step(s);
 double loads[]={4.,8.,16.},bend[3];
 for(int k=0;k<3;k++){
  for(int t=0;t<220;t++){f.dynamics.velocity[Tip].y-=loads[k]/armoury[Rapier].mass[1]*dt;step(s);}
  bend[k]=std::hypot(physics::BodyState(f).flexed().x,physics::BodyState(f).flexed().y);
 }
 int turns=0;double last=0,first=0;int at=0,t=0;
 for(;t<480;t++){step(s);double b=physics::BodyState(f).flexed().x;if(t==0)first=b;if(b*last<0.&&std::abs(last)>.0004){turns++;at=t;}last=b;}
 double left=std::abs(last);
 printf("Loads of 4, 8 and 16 N bend the point %.0f, %.0f and %.0f mm. Let go, it swings past straight %d times in %.0f ms and stops within %.1f mm\n",
  bend[0]*1000,bend[1]*1000,bend[2]*1000,turns,at*dt*1000,left*1000);
 assert(bend[0]<bend[1]&&bend[1]<bend[2]&&turns>=2&&left<.004&&std::abs(first)>.01);
 // A greatsword brought down on it, from several places.
 double most=0,sum=0,whip=0;int n=0;
 for(double ax:{-.5,-.2,.1})for(double ay:{-.2,.1,.3})for(double near:{1.8,1.95}){
  auto c=blank(near);c.arms=Rapier|Greatsword<<2;State w(c);double b=0;auto& r=w.players[0];auto& o=w.players[1];
  for(int t=1;t<=1300;t++){
   Trace q{t};if(t==1){q.aim(0,ax,ay);q.key(1,Fine);}
   if(t<320&&t%3==0)q.key(1,Motion,clamp((-.1-o.x)*2.5,-.06,.06),clamp((.6-o.y)*2.5,-.06,.06));
   if(t==340){q.key(1,Fine,0);q.key(1,Motion,.2,-1.5);q.key(1,Fine);}
   step(w,q.cmds);
   for(int a=0;a<N;a++){assert(std::isfinite(r.rig.joints[a].sq()));whip=max(whip,r.dynamics.velocity[a].len());}
   auto m=measure_overlap(w);assert(max(m.opposing,m.self)<.00001);
   if(t>340&&r.dynamics.attached){auto d=physics::BodyState(r).flexed();b=max(b,std::hypot(d.x,d.y));}
  }
  most=max(most,b);sum+=b;n++;
  assert(std::abs(r.dynamics.kink)<=.045);
 }
 printf("PASS under %d heavy downward swings the point gives %.0f cm on average and %.0f at most, and springs back at up to %.0f m/s\n",n,sum/n*100,most*100,whip);
 assert(sum/n>.03&&most>.10&&most<.75&&whip<40.);
}

static void answers(){
 // Turn a longsword thrust aside on purpose, then thrust back.
 int parries=0,hits=0,idle=0,tries=0;double sooner=0;
 for(int slot:{0,1})for(int when:{4,8,12,16,20,26})for(int way:{-1,1})for(double ay:{-.3,-.1,.1}){
  for(int meant:{0,1}){
   auto g=blank(1.95);g.arms=Rapier<<2*slot;State s(g);auto& f=s.players[slot];int o=1-slot,seen=0;tries+=meant;
   for(int t=1;t<=420;t++){
    Trace r{t};if(t==1){r.aim(slot,-way*.35,ay);r.aim(o,.10,-.12);r.key(slot,Fine);}
    if(t==200)r.tap(o,Leap);
    if(meant&&t>=200+when&&t<200+when+24&&!seen)r.key(slot,Motion,way*.085,0);
    if(seen&&t>seen&&t<seen+28)r.key(slot,Motion,clamp((.10-f.x)*2.5,-.088,.088),clamp((-.12-f.y)*2.5,-.085,.085));
    if(seen&&t==seen+28)r.tap(slot,Push);
    auto fr=step(s,r.cmds);
    if(f.parried==t&&!seen){seen=t;if(meant)parries++;else idle++;}
    for(auto& h:fr.hits)if(h.attacker==slot&&h.kind==Injury::Point&&f.riposte==f.launch&&meant)hits++;
    if(seen&&f.act==Quick&&f.launch==t)assert(f.riposte==t);
   }
  }
 }
 sooner=1.-(armoury[Rapier].recover*.88)/1.;
 printf("%d of %d timed sweeps parry the lunge, %d by only holding still. %d answers land, thrust %.0f%% quicker than a longsword's\n",parries,tries,idle,hits,sooner*100);
 assert(parries>=6&&idle==0&&hits>=2);
 puts("PASS only a blade moved to meet the attack earns a riposte");
}

// Run someone through and see how far the sword turns in him afterwards.
static void jammed(){
 double held=0,dropped=0,wrench=0;int gashes=0,quiet=0;
 for(int arm:{0,1})for(int slot:{0,1})for(int action:{Prepared,Lunge})for(int mode:{0,1,2}){
  auto g=blank(arm?1.6:1.75);g.arms=arm<<2*slot;State s(g);auto& f=s.players[slot];auto& o=s.players[1-slot];int in=0;V d0;double turn=0;
  for(int t=1;t<=1100;t++){
   Trace r{t};if(t==1){r.aim(1-slot,.74,.57);r.aim(slot,.098,-.127);}
   if(t==35&&action==Prepared)r.tap(slot,Pull);
   if(t==154)r.tap(slot,action==Lunge?Leap:Push);
   if(in&&mode==1&&t==in+60){s.score.hp[1-slot]=0;s.score.verdict={Loss,slot};s.finish=t;}
   if(in&&mode!=1&&t>in+50){s.score.bleed[1-slot]=0;s.score.hp[1-slot]=90;}
   // Throw the whole weight of both figures sideways against the blade.
   if(in&&mode==2&&t>in+60&&t<in+110)for(int a=Butt;a<N;a++)f.dynamics.velocity[a]=f.dynamics.velocity[a]+f.side()*.9;
   step(s,r.cmds);auto& x=f.rig.joints;
   const Engagement* e=nullptr;for(auto& q:f.passages)if(q.lodged()&&q.part==0)e=&q;
   if(!in&&e)in=t;
   if(!in||t<in+60||!e||e->depth<.14)continue;
   V axis=(x[Tip]-x[Butt]).unit();auto b=physics::seat(o.rig.joints,0,0,axis);V d=b.f.in(axis);
   if(t==in+60||d0.sq()<.5)d0=d;
   turn=max(turn,std::acos(clamp(d.dot(d0),-1.,1.))*180/pi);
  }
  int count=0;for(auto& q:s.gashes[1-slot])count+=!q.wedge;
  if(mode==0){held=max(held,turn);quiet+=count;}else if(mode==1)dropped=max(dropped,turn);else{wrench=max(wrench,turn);gashes+=count;}
 }
 printf("In the wound a sword turns %.0f degrees while it is held, %.0f as the body falls, %.0f when wrenched with great force, which cut %d new gashes. Left alone, %d\n",held,dropped,wrench,gashes,quiet);
 assert(dropped<14.&&held<14.&&gashes>=2&&quiet<=1);
 puts("PASS a lodged sword jams, and only force cuts the wound wider");
}

static void recorded(){
 for(int a=0;a<3;a++)for(int b=0;b<3;b++){
  Session one,two;auto g=blank(5.85);g.seed=90004+a*3+b;g.levels[0]=g.levels[1]=2;g.arms=a|b<<2;one.tape=Tape(g);
  while(one.tape.state.finish<0&&one.tape.state.tick<20000)one.tape.advance();
  auto text=one.run("T");
  assert(two.run(("L"+text).c_str()).find("error")==std::string::npos&&two.tape.state.cfg.arms==g.arms);
  for(int t:{0,333,one.tape.state.finish,900}){auto q="S "+std::to_string(t);assert(one.run(q.c_str())==two.run(q.c_str()));}
 }
 Session bad;auto g=blank(5.85);bad.tape=Tape(g);auto text=bad.run("T");auto line=text.find('\n');text.replace(line-1,1,"3");
 assert(bad.run(("L"+text).c_str()).find("error")!=std::string::npos);
 puts("PASS duels with every pair of swords replay exactly");
}
int main(){setvbuf(stdout,nullptr,_IONBF,0);speed();steady();springy();answers();jammed();recorded();chops();}
