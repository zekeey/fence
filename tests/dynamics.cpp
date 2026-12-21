#include "pressure_pose.hpp"
#include "../native/bridge/session.hpp"
#include <cassert>
#include <cstdio>
using namespace misura;

static double sole_gap(const Fighter& f){
 double gap=1e9;
 for(int a:physics::feet)gap=min(gap,f.rig.joints[a].y-physics::radius[a]);
 return gap;
}

static void spawn(){
 for(int mm=1400;mm<=8000;mm++){
  State s(blank(mm*.001));
  auto gap=measure_overlap(s);
  assert(gap.opposing==0.&&gap.self==0.);
  for(auto& f:s.players){
   for(int n=0;n<N;n++)assert(f.rig.joints[n].y>=physics::radius[n]-1e-12);
   assert(f.dynamics.support==4&&f.dynamics.velocity_cm.sq()==0);
   assert((f.rig.joints[4]-pivot(f.rig.joints)).len()<1e-8);
  }
 }
 puts("PASS 6601 starting distances, both slots, all soles grounded, clear contact volumes");
}

static void inertia(){
 for(int slot:{0,1})for(int key:{Forward,Back,Left,Right}){
  State s(blank(8.));
  auto& f=s.players[slot];auto& d=f.dynamics;
  V axis=key==Forward?f.front():key==Back?f.front()*-1.:key==Right?f.side():f.side()*-1.;
  for(int t=1;t<=360;t++){
   Trace row{t};if(t==121)row.key(slot,key);
   V pace=d.pace;
   step(s,row.cmds);
   if(t>120){
    assert((d.pace-pace).len()<=dt*13.+1e-10);
    assert(sole_gap(f)<.003);
   }
   if(t==121)assert(d.pace.len()<.05&&planar(d.velocity_cm).len()<.1);
  }
  double speed=d.velocity_cm.dot(axis);
  assert(speed>.50);
  for(bool reverse:{false,true}){
   State trial=s;
   auto& body=trial.players[slot].dynamics;
   V start=body.centre;
   int opposite=key==Forward?Back:key==Back?Forward:key==Left?Right:Left;
   for(int tick=1;tick<=240;tick++){
    Trace row{trial.tick+1};
    if(tick==1){
     row.key(slot,key,0);
     if(reverse)row.key(slot,opposite);
    }
    step(trial,row.cmds);
    if(tick==1)assert(body.velocity_cm.dot(axis)>speed*.75&&body.pace.dot(axis)>0);
    if(tick==8)assert((body.centre-start).dot(axis)>.003);
   }
   if(reverse)assert(body.velocity_cm.dot(axis)<-.4);
   else{
    assert(planar(body.velocity_cm).len()<.10);
    assert(planar(body.centre-start).len()<.38);
   }
  }
 }
 puts("PASS both slots, four directions, acceleration, braking distance, reversal and settling");
}

static void footwork(){
 // Repeat the sequence in the half-speed footwork clip, at full tick rate.
 State s(blank(6.));
 auto& d=s.players[0].dynamics;
 double start=0,speed=0,braking=0,reverse=0;
 int changed=0;
 for(int t=1;t<=1300;t++){
  Trace row{t};
  if(t==121||t==816)row.key(0,Forward);
  if(t==361||t==1056)row.key(0,Forward,0);
  if(t==576)row.key(0,Back);
  if(t==816)row.key(0,Back,0);
  step(s,row.cmds);
  assert(d.support&&!d.down);
  if(t==360){start=d.centre.z;speed=-d.velocity_cm.z;}
  if(t==575){
   braking=start-d.centre.z;
   assert(speed>1.&&braking>.1&&braking<.32&&std::abs(d.velocity_cm.z)<.05);
  }
  if(t==815){start=d.centre.z;assert(d.velocity_cm.z>.6);}
  if(t>815&&!changed&&d.velocity_cm.z<=0.){changed=t;reverse=d.centre.z-start;}
 }
 assert(changed>835&&changed<920&&reverse>.03&&reverse<.22);
 assert(planar(d.velocity_cm).len()<.05);
 printf("PASS footwork, release at %.3f m/s, coast %.1f cm, reverse after %.0f ms and %.1f cm\n",
        speed,braking*100.,1000.*(changed-815)*dt,reverse*100.);
}

static void steering(){
 for(int slot:{0,1}){
  double speed[2]={};
  for(int heavy:{0,1}){
   auto cfg=blank(5.85);cfg.style=heavy;
   State s(cfg);auto& f=s.players[slot];
   const V right=f.side();
   for(int t=1;t<=240;t++){
    Trace row{t};
    if(t==181)row.aim(slot,.85,0);
    if(t==193)row.aim(slot,-1.7,0);
    double yaw=f.actual.yaw;
    step(s,row.cmds);
    double tip_speed=f.dynamics.velocity[Tip].dot(right);
    if(t==181)assert(f.request.yaw-yaw>.7&&std::abs(f.actual.yaw-yaw)<.01);
    if(t==192)speed[heavy]=tip_speed;
    // A reversed command initially brakes the moving load.
    if(t==193)assert(tip_speed>0&&tip_speed<speed[heavy]&&f.actual.yaw>yaw);
    if(t==215)assert(tip_speed<0);
   }
  }
  assert(speed[1]>0&&speed[1]<speed[0]*.8);
 }
 puts("PASS steering reversal preserves momentum, weighted handling accelerates more slowly");
}

static void pressure(){
 // A snapshot avoids relying on two versions of the AI taking the same path.
 for(bool swap:{false,true}){
  State s=pressure_pose();
  if(swap){
   std::swap(s.players[0],s.players[1]);
   std::swap(s.score.hp[0],s.score.hp[1]);
   std::swap(s.score.bleed[0],s.score.bleed[1]);
   std::swap(s.score.condition[0],s.score.condition[1]);
  }
  int loaded=0,pressed=0;double gap=0;
  for(int t=s.tick+1;t<=2450;t++){
   auto commands=pressure_commands(t);
   if(swap)for(auto& c:commands)c.slot=1-c.slot;
   step(s,commands);
   for(auto& f:s.players)gap=max(gap,sole_gap(f));
   auto& f=s.players[swap?0:1];
   loaded+=f.dynamics.sole_load>0;
   pressed+=f.pressure>.05;
   if(t==2400){
    printf("Seed 34034 from tick 2250, slot %d at 2400, sole gap %.3f mm, sole load %.1f N, vertical speed %+.3f m/s\n",
           swap?0:1,1000*sole_gap(f),f.dynamics.sole_load,f.dynamics.velocity_cm.y);
    assert(f.dynamics.sole_load>100&&std::abs(f.dynamics.velocity_cm.y)<.35);
   }
  }
  assert(gap<.003&&loaded>180&&pressed>90);
 }
 puts("PASS original pressure pose and exchanged slots, continued loading without a lift");
}

static void falling_pair(){
 // Translate the entire pressure pose above the court. Both grips, muscle
 // forces and contact impulses are now internal to the same falling system.
 for(int load=0;load<4;load++){
  auto s=pressure_pose();
  for(auto& f:s.players){
   f.heavy=load&1;f.armour=(load>>1);
   for(auto& x:f.rig.joints)x.y+=2.;
   physics::BodyState(f).measure();
  }
  auto velocity=[&](){
   V p{};double mass=0;
   for(auto& f:s.players){
    physics::BodyState b(f);
    for(int n=0;n<N;n++)p=p+b.v[n]*b.mass[n];
    mass+=b.total;
   }
   return p/mass;
  };
  V start=velocity();
  int contacts=0;
  for(int i=1;i<=85;i++){
   auto frame=step(s,pressure_commands(s.tick+1));
   contacts+=!frame.path.contacts.empty();
   for(auto& f:s.players){
    assert(!f.dynamics.support&&f.dynamics.load==0.);
    for(int n=0;n<N;n++)assert(f.rig.joints[n].y>physics::radius[n]);
   }
   V error=velocity()-start+up*(gravity*dt*i);
   assert(error.len()<1.e-8);
  }
  assert(contacts>=60);
 }
 puts("PASS both fighters falling in contact, gravity and combined momentum over 85 ticks in all four loadouts");
}

static void support(){
 for(int slot:{0,1}){
  State s(blank(5.85));
  for(int i=0;i<180;i++)step(s);
  auto& f=s.players[slot]; auto& d=f.dynamics;
  for(auto& x:f.rig.joints)x.y+=.55;
  d.down=true;
  physics::BodyState(f).measure();
  for(int t=1;t<=40;t++){
   step(s);
   assert(d.down&&!d.support&&d.sole_load==0&&d.planted==0);
  }
  for(int i=0;i<1600&&d.down;i++)step(s);
  assert(!d.down&&d.sole_load>0&&d.support&&std::abs(d.velocity_cm.y)<.62);
 }
 puts("PASS a high torso alone cannot clear a knockdown during free flight");
}

static void loaded_step(){
 // In both cases the heel unloaded while the toe was tipped up and the
 // other foot was still in mid-swing. Track both players for the full duel.
 for(int seed:{34040,34533}){
  Settings cfg=blank(5.85);cfg.seed=seed;
  cfg.levels[0]=2;
  if(seed==34040){cfg.levels[1]=2;cfg.armour=cfg.style=1;}
  State s(cfg);
  double gap=0;
  int steps=0;
  for(int t=1;t<=30000&&s.finish<0;t++){
   Trace row{t};
   if(t==1&&!cfg.levels[1])row.key(1,Forward);
   step(s,row.cmds);
   for(auto& f:s.players){
    if(f.rig.joints[0].y<.69)continue;
    gap=max(gap,sole_gap(f));
    if(f.dynamics.support==1&&f.dynamics.gait>.25)steps++;
   }
  }
  assert(steps>10&&s.finish>0&&gap<=.003);
  printf("PASS unloading during a step, seed %d, peak upright sole gap %.3f mm\n",seed,gap*1000);
 }
}

static void braced_recovery(){
 // Find genuine knee-first landings under the current timing. An early
 // controller could propel the body up during this recovery.
 int found=0;double clearance=0,peak_speed=0;
 for(int seed=34000;seed<34400&&found<3;seed++){
  Settings cfg=blank(5.85);cfg.seed=seed;cfg.levels[0]=cfg.levels[1]=2;
  State s(cfg);
  bool braced[2]={};
  for(int t=1;t<=20000&&s.finish<0;t++){
   bool down[]={s.players[0].dynamics.down,s.players[1].dynamics.down};
   step(s);
   if(s.finish>=0)break;
   for(int i:{0,1}){
    auto& f=s.players[i];auto& d=f.dynamics;
    if(!d.down&&down[i]&&braced[i]){assert(d.planted==6&&d.sole_load>0);found++;}
    if(!d.down){braced[i]=false;continue;}
    if(d.control<.10)continue;
    for(int knee:{6,12})if(f.rig.joints[knee].y<=physics::radius[knee]+.001&&d.load-d.sole_load>150)braced[i]=true;
    if(braced[i]&&d.velocity_cm.y>0){
     clearance=max(clearance,body_clearance(f));
     peak_speed=max(peak_speed,d.velocity_cm.y);
    }
   }
  }
 }
 assert(found>=2&&clearance<.004&&peak_speed<1.2);
 printf("PASS %d knee-supported get-ups, clearance %.3f mm, peak rising speed %.3f m/s\n",found,clearance*1000,peak_speed);
}

static void obstruction(){
 // Walk over a loose object. Keep the other body away and use the same
 // starting geometry in each slot so this remains independent of AI timing.
 for(int slot:{0,1})for(double offset:{.56,1.04,1.28}){
  State s(blank(6.));
  for(int t=0;t<180;t++)step(s);
  auto& f=s.players[slot];auto& other=s.players[1-slot];
  auto& rod=other.rig.joints;auto& loose=other.dynamics;
  loose.limp=true;loose.attached=false;
  V mid=planar(f.pos)+f.front()*offset+up*.035;
  rod[Butt]=mid-f.side()*(length*.5);rod[Tip]=mid+f.side()*(length*.5);
  for(int j:{GuardL,GuardR})
   rod[j]=mix(rod[Butt],rod[Tip],guard_at)+f.front()*(j==GuardL?-.143:.143);
  for(int j=Butt;j<N;j++)loose.velocity[j]={};
  physics::BodyState(other).measure();
  assert(measure_overlap(s).opposing==0);
  double peak=0,gap=0,travel=0;
  for(int t=1;t<=520;t++){
   Trace row{s.tick+1};
   if(t==1)row.key(slot,Forward);
   step(s,row.cmds);
   const auto& d=f.dynamics;
   auto residual=measure_overlap(s);
   assert(max(residual.self,residual.opposing)<.00001&&!d.down);
   gap=max(gap,sole_gap(f));
   travel=max(travel,planar((rod[Tip]+rod[Butt])*.5-mid).len());
   peak=max(peak,max(d.knee_flex[0],d.knee_flex[1]));
  }
  // A sole may stand on the object itself, which is 28 mm thick. The foot
  // either shoves it along or stands on it.
  assert(peak>.8&&gap<.034&&(travel>.02||gap>.005));
 }
 puts("PASS both slots step over loose objects at three distances with a sole on the floor or the object");
 State s(blank(5.85));
 for(int leg:{0,1}){
  auto& f=s.players[leg];auto& d=f.dynamics;
  physics::BodyState body(f);
  body.load_foot(surfaces[8+leg],.8,.2,1.);
  body.complete(dt);
  assert(d.knee_flex[leg]==0);
  body.load_foot(surfaces[15+leg],.5,.9,1.);
  body.complete(dt);
  assert(d.knee_flex[leg]==1&&d.knee_flex[1-leg]==0&&d.sole_load==0&&!d.planted);
  for(int t=0;t<31;t++)physics::BodyState(f).complete(dt);
  assert(!d.knee_flex[leg]);
 }
 puts("PASS a sideways shin contact leaves gait alone, underfoot reactions fade and supply no traction");
}

static void hands(){
 double worst=0;
 for(int slot:{0,1})for(int mode=0;mode<5;mode++){
  State s(blank(7.));s.score.condition[slot][2]=s.score.function[slot][2]=0;
  auto& f=s.players[slot];auto& d=f.dynamics;auto& x=f.rig.joints;
  int changes=0;
  for(int t=1;t<=1500;t++){
   Trace row{t};
   if(t==1&&mode==1)row.key(slot,Forward);
   if(t==300&&mode==1)row.key(slot,Forward,0);
   if(t==1&&mode==2)row.aim(slot,.6,-.2);
   // Out at reach, short of where the aim turns a player round.
   if(t==1&&mode==3)row.aim(slot,-.78,-.8);
   if(mode==4&&(t==90||t==300))row.key(slot,Release);
   int prev=d.holding;
   double before=(x[10]-mix(x[Butt],x[Tip],palm_at(0.,1))).len();
   step(s,row.cmds);
   if(prev!=d.holding){assert(before<.006&&d.holding==1);changes++;}
   assert(d.attached);
   V grip=mix(x[Butt],x[Tip],palm_at(f.grip,d.holding));
   worst=max(worst,(x[4+6*d.holding]-grip).len());
  }
  assert(changes==1&&f.grip<-.99&&!d.down);
 }
 assert(worst<.007);
 printf("PASS handovers at rest, in motion, at reach and interrupted, maximum latch error %.3f mm\n",worst*1000);
}

static bool falls(unsigned seed){
 // A wounded figure that goes down keeps its muscles, gets back on loaded
 // feet, and the whole sequence replays from a branch.
 Settings cfg=blank(5.85);cfg.seed=seed;cfg.levels[0]=cfg.levels[1]=2;
 Session session;session.tape=Tape(cfg);
 auto& tape=session.tape;auto& s=tape.state;
 int fell[2]={};
 for(int t=1;t<20000;t++){
  bool down[]={s.players[0].dynamics.down,s.players[1].dynamics.down};
  tape.advance();
  if(s.finish>=0)return false;
  for(int i:{0,1}){
   auto& d=s.players[i].dynamics;
   if(d.down&&!down[i]&&s.score.hp[i]<100){fell[i]=t;assert(d.attached||s.players[i].unarmed());assert(!d.limp);}
   if(d.down||!down[i]||!fell[i])continue;
   assert(d.support&&d.sole_load>80&&d.planted>=6&&std::abs(d.velocity_cm.y)<.62);
   printf("PASS wounded slot %d down at %d, upright %d with %.1f N and %+.3f m/s, vitality %.2f\n",
          i,fell[i],t,d.sole_load,d.velocity_cm.y,s.score.hp[i]);
   auto expected=session.view(s);auto marks=tape.marks.size();
   tape.branch(fell[i]-1);
   while(s.tick<t)tape.advance();
   assert(tape.marks.size()==marks&&session.view(s)==expected);
   return true;
  }
 }
 return false;
}

static void grip(){
 // Swirl and flick the mouse far beyond normal play. The sword stays in the
 // hand: the wrist keeps its limit and the edge never spins loose.
 double bend=0,twist=0,settled=0;
 for(int slot:{0,1})for(int heavy:{0,1})for(int mode:{0,1,2}){
  auto cfg=blank(mode==2?2.3:6.);cfg.style=heavy;State s(cfg);
  auto& f=s.players[slot];auto& x=f.rig.joints;double last=0;int still=0;
  for(int t=1;t<=2400;t++){
   Trace row{t};
   if(mode==0)row.key(slot,Motion,std::cos(t*.05)*.05,std::sin(t*.05)*.05);
   else if(t%70==0)row.key(slot,Motion,(t/70)%2?1.4:-1.4,(t/140)%2?.9:-.9);
   step(s,row.cmds);
   int hand=4+6*f.dynamics.holding;
   V axis=(x[Tip]-x[Butt]).unit(),edge=(x[GuardR]-x[GuardL]).unit();
   auto want=targets(f);
   V held=carry((want[GuardR]-want[GuardL]).unit(),(want[Tip]-want[Butt]).unit(),axis);
   bend=max(bend,std::acos(clamp((x[hand]-x[hand-1]).unit().dot(axis),-1.,1.)));
   // A flick moves the aim at once, the sword a moment later: judge the
   // peak on the way and, a fifth of a second after the hand has stopped
   // turning the edge, the hold itself. From profile 22 the wrist turns
   // the edge to lead a fast stroke, so in the swirls it never stops.
   double off=std::acos(clamp(edge.dot(held),-1.,1.));
   twist=max(twist,off);
   still=std::abs(f.edge-last)<1e-9?still+1:0;last=f.edge;
   if(still>=48)settled=max(settled,off);
  }
 }
 printf("violent swirls and flicks: wrist %.1f, edge off by %.1f in flight and %.1f once held (degrees)\n",bend*180./pi,twist*180./pi,settled*180./pi);fflush(stdout);
 assert(bend<tune.wrist+.06&&twist<1.4&&settled<.30);
 puts("PASS the sword stays in the hand");
}

int main(){
 spawn();inertia();footwork();steering();pressure();falling_pair();support();loaded_step();braced_recovery();obstruction();hands();grip();
 int found=0;
 for(unsigned seed=34000;found<3;seed++){assert(seed<34100);found+=falls(seed);}
}
