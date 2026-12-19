// Entry, passage, gradual loss of strength, stumbling and withdrawal.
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
 h.along=.5;h.endpoint=kind!=Injury::Cut;h.time=.5;
 return h;
}

static void apply(State& s,Impact& hit){
 Frame f;f.hits={hit};
 decide(s,f,s.score);
 hit=f.hits[0];
}

// Drive one contact between the blade and a bare link. Mode 0 thrusts along
// the blade, 1 slaps sideways, 2 backs away, 3 creeps, 4 misses by 0.2 mm,
// 5 meets the surface at a shallow angle and 6 leads with the edge.
static void entry(){
 int entered=0,refused=0;
 for(int slot:{0,1})for(int part:{0,1,2,3,4,5})for(int mode=0;mode<7;mode++){
  State s(blank(5.85));
  physics::BodyState pair[]={physics::BodyState(s.players[0]),physics::BodyState(s.players[1])};
  auto& a=pair[slot];auto& b=pair[1-slot];
  int bone=contact(slot,part,Injury::Cut,0.,0.).bone;
  Surface link=surfaces[bone];
  a.f.filter.held[Forward]=true;
  a.f.act=Quick;a.f.launch=1;
  V along=mode==5?V{-.2,0.,-std::sqrt(.96)}:V{-1.,0.,0.};
  V moving=mode==1||mode==6?V{0.,0.,-2.}:mode==2?along*-2.:mode==3?along*.2:along*2.;
  double r=surfaces[steel].r+link.r;
  for(int k:{0,1}){
   auto& p=k?a.x:a.old;auto& q=k?b.x:b.old;
   q[link.a]={0.,1.,0.};q[link.b]={0.,1.,0.};
   if(link.a!=link.b){q[link.a].y-=.2;q[link.b].y+=.2;}
   double gap=r+(k?(mode==4?.0002:-.0002):.002);
   if(mode==1)p[Tip]={0.,1.,gap};
   else if(mode==6)p[Tip]={-.45,1.,gap};
   else p[Tip]={gap,1.,0.};
   p[Butt]=p[Tip]-along*length;
  }
  a.v[Butt]=a.v[Tip]=moving;
  physics::Patch patch{pair,pair+1,slot?bone:steel,slot?steel:bone};
  physics::ActionReport report;
  patch.resolve(pair,dt,0,report,physics::Patch::Sweep);
  auto& f=a.f;auto hit=report.hit[slot];
  if(mode==0){
   assert(f.pierces(part)&&patch.passing()&&hit.endpoint&&hit.region==part);
   assert(hit.kind==Injury::Point);
   // The blade keeps the speed and position it arrived with.
   near(a.x[Tip].x,r-.0002);near(a.v[Tip].x,-2.);
   entered++;
  }else{
   assert(!f.engaged()&&!patch.passing());
   assert(hit.amount==0.||hit.kind==Injury::Cut||hit.kind==Injury::Scratch);
   refused++;
  }
 }
 printf("PASS %d thrusts enter every region, %d sideways, slow, shallow, edge, leaving and missed contacts do not\n",entered,refused);
}

static void footwork(){
 // Walking, strafing, steering gently and two fighters closing on each other
 // must never wound anyone. Only an attack may.
 int runs=0,rushed=0;
 for(int slot:{0,1})for(int mode=0;mode<4;mode++)for(double gap=1.9;gap<4.;gap+=.3)
 for(double ax:{-.2,0.,.098,.25})for(double ay:{-.3,-.127,.1}){
  State s(blank(gap));runs++;
  for(int t=1;t<=900;t++){
   Trace row{t};
   if(t==1){row.aim(slot,ax,ay);row.aim(1-slot,.74,.57);}
   if(t==100){
    row.key(slot,Forward);
    if(mode==1)row.key(slot,Right);
    if(mode==2)row.key(1-slot,Forward);
    if(mode==3)row.key(slot,Left);
   }
   auto frame=step(s,row.cmds);
   // With nothing holding them apart, two fighters walking into each
   // other may meet a point fast enough to be run through by it, as
   // someone running onto a blade is. Nothing else may wound.
   bool onto=mode==2;
   for(auto& h:frame.hits)assert(onto&&h.kind==Injury::Point&&h.speed>=tune.rush_speed);
   if(!frame.hits.empty()){rushed++;break;}
   assert(onto||(!s.players[slot].engaged()&&!s.players[1-slot].engaged()));
   if(s.players[slot].engaged()||s.players[1-slot].engaged())break;
  }
 }
 printf("PASS %d walks into a fighter without an attack: no marks, except %d where both walked onto a point\n",runs,rushed);
}

static void tissue(){
 // Only the tissue acts here. It must slow the blade without pushing back.
 for(int slot:{0,1})for(int bone:{0,3,6})for(double speed:{3.,-3.})for(double across:{0.,1.}){
  State s(blank(6.));
  physics::BodyState a(s.players[slot]),b(s.players[1-slot]);
  auto link=surfaces[bone];
  b.x[link.a]={0.,1.,0.};b.x[link.b]={0.,1.45,0.};
  a.x[Butt]={.95,1.22,0.};a.x[Tip]=a.x[Butt]-V{length,0.,0.};
  a.old=a.x;b.old=b.x;
  a.f.passages[0].part=region(bone);a.f.passages[0].depth=.1;
  double h=dt;
  for(int n:{Butt,Tip})a.x[n]=a.x[n]+V{-speed*h,across*h,0.};
  auto ax=a.x;auto bx=b.x;
  physics::Channel c;c.prepare(a,b,a.f.passages[0],h,10);
  for(int k=0;k<10;k++)c.solve(a,b);
  V total{};
  for(int n=0;n<N;n++)total=total+(a.x[n]-ax[n])*a.mass[n]+(b.x[n]-bx[n])*b.mass[n];
  assert(total.len()<1e-12);
  V rest=mix(a.x[Butt],a.x[Tip],.75)-mix(a.old[Butt],a.old[Tip],.75);
  V body=mix(b.x[link.a],b.x[link.b],.49)-mix(b.old[link.a],b.old[link.b],.49);
  double along=-(rest.x-body.x)/h,up_=(rest.y-body.y)/h;
  assert(along*speed>0.&&std::abs(along)<std::abs(speed));
  assert(std::abs(along)>.20*std::abs(speed));
  assert(up_<=across+1e-9&&up_>=-1e-9&&(across==0.||up_<.75*across));
 }
 puts("PASS tissue slows a blade both ways, grips it sideways, conserves momentum and never pushes back");
}

static void gradual(){
 for(int slot:{0,1}){
  // A flesh wound alone kills slowly. Strength and vitality drain.
  for(int part:{0,1}){
   State s(blank(6.));
   auto h=contact(1-slot,part,Injury::Point,20.,1.);
   apply(s,h);
   auto& f=s.players[slot];
   assert(s.finish<0&&s.score.hp[slot]>70.&&f.dynamics.attached&&!f.dynamics.limp);
   near(s.score.function[slot][2],100.);
   s.score.bleed[slot]+=h.extra;
   s.score.condition[slot][part]=20.;
   int ticks=0;double quarter=0;
   while(s.finish<0&&ticks<40000){
    auto before=s.score;
    step(s);ticks++;
    for(int k=0;k<6;k++){
     double drop=before.function[slot][k]-s.score.function[slot][k];
     assert(drop>=0.&&drop<=tune.fade*1.35*dt+1e-9);
    }
    if(ticks==240)quarter=s.score.function[slot][2];
   }
   assert(ticks>15*240&&quarter>75.&&s.score.function[slot][2]<90.);
   assert(s.score.verdict.reason==Loss&&s.score.verdict.winner==1-slot);
   if(!slot)printf("PASS %s wound that misses the organs, %.1f s to live, no instant loss of strength\n",part?"head":"torso",ticks*dt);
  }
  // One hole in the sword arm weakens it. The arm keeps its sword.
  State s(blank(6.));auto& f=s.players[slot];
  auto h=contact(1-slot,2,Injury::Point,11.,.8);
  apply(s,h);s.score.condition[slot][2]=42.;
  V tip=f.actual.at({0,0,1.13});
  for(int t=0;t<60;t++)step(s);
  double early=s.score.function[slot][2];
  for(int t=0;t<1400;t++)step(s);
  assert(early>90.&&s.score.function[slot][2]<=42.+1e-9);
  assert(f.ready_hand()&&f.dynamics.holding==0&&!f.disabled(2));
  assert(s.score.function[slot][3]>90.&&s.score.function[slot][0]>85.);
  double droop=tip.y-f.actual.at({0,0,1.13}).y;
  assert(droop>.12);
  // Ruin it and the other hand takes over, but only once it has failed.
  s.score.condition[slot][2]=0.;
  int failed=0;
  for(int t=1;t<=2400;t++){step(s);if(!failed&&f.disabled(2))failed=t;if(!failed)assert(f.dynamics.holding==0);}
  assert(failed>200&&f.dynamics.holding==1&&f.dynamics.attached&&f.ready_hand());
  s.score.condition[slot][3]=0.;
  for(int t=0;t<2400;t++)step(s);
  assert(f.unarmed()&&!f.dynamics.attached&&s.finish<0);
  // One failed leg is a limp. Two take the figure down, still armed.
  State legs(blank(7.));auto& g=legs.players[slot];
  legs.score.condition[slot][4]=0.;
  for(int t=1;t<=1900;t++){Trace row{t};if(t==1400)row.key(slot,Forward);step(legs,row.cmds);}
  assert(g.leg_loss()==1&&!g.dynamics.down&&planar(g.dynamics.velocity_cm).len()>.10);
  legs.score.condition[slot][5]=0.;
  for(int t=0;t<2400;t++)step(legs);
  assert(g.leg_loss()==2&&g.dynamics.down&&g.ready_hand()&&legs.finish<0);
  V before=g.rig.joints[Tip];double moved=0;
  for(int t=1;t<=160;t++){
   Trace row{legs.tick+1};if(t==1)row.aim(slot,.5,.35);if(t==60)row.tap(slot,Push);
   step(legs,row.cmds);moved=max(moved,(g.rig.joints[Tip]-before).len());
  }
  assert(moved>.18&&g.last_move==Quick&&g.serial==1);
  printf("PASS slot %d, weak arm drops the point %.0f cm, fails after %.1f s, handover, disarm, limp, and a thrust from the ground moving the point %.0f cm\n",
         slot,droop*100,failed*dt,moved*100);
 }
}

static void stumble(){
 // Run a standing figure through with three attacks from each slot.
 int through=0,steps=0,dropped=0;double furthest=0,lowest=2;
 for(int slot:{0,1})for(int action:{Quick,Prepared,Lunge})for(double gap:{1.75,1.90}){
  State s(blank(gap));int other=1-slot;
  auto& f=s.players[slot];auto& v=s.players[other];
  int hit=0,clear=0;double depth=0;bool out=false,lifted=false,gone=false;V start;
  for(int t=1;t<=1300;t++){
   Trace row{t};
   if(t==1){row.aim(other,.74,.57);row.aim(slot,.098,-.127);}
   if(t==35&&action==Prepared)row.tap(slot,Pull);
   if(t==154)row.tap(slot,action==Lunge?Leap:Push);
   if(hit&&t==hit+60)row.tap(slot,Pull);
   auto frame=step(s,row.cmds);
   for(auto& h:frame.hits)if(!hit&&h.kind>=Injury::Point){hit=t;start=v.dynamics.centre;}
   if(!hit)continue;
   for(auto& e:f.passages){depth=max(depth,e.peak);out|=e.through;}
   if(!clear&&t>hit+2&&!f.engaged())clear=t-hit;
   // Only a failing organ may bring the figure down.
   if(v.vitals.sunk||v.vitals.out||v.leg_loss()==2){dropped++;gone=true;break;}
   assert(!v.dynamics.down&&!v.dynamics.limp&&v.dynamics.attached&&s.finish<0);
   lifted|=v.dynamics.support<4;
   furthest=max(furthest,planar(v.dynamics.centre-start).len());
   lowest=min(lowest,v.rig.joints[1].y);
   auto g=measure_overlap(s);assert(max(g.opposing,g.self)<.00001);
  }
  if(gone)continue;
  assert(hit&&clear>20&&clear<600&&depth>.01&&lifted);
  assert(v.dynamics.shaken==0.&&v.dynamics.control==1.&&planar(v.dynamics.velocity_cm).len()<.12);
  through+=out;steps++;
 }
 assert(through&&steps>=6&&furthest>.12);
 printf("PASS %d body thrusts, %d felled by an organ, the others regained balance, %d right through, staggered up to %.0f cm, chest never below %.2f m\n",steps+dropped,dropped,through,furthest*100,lowest);
}

static void release(){
 // Load two crossed blades, then take one away. The other must not whip.
 double worst=0;
 for(int slot:{0,1})for(int heavy:{0,1}){
  auto cfg=blank(3.0);cfg.style=heavy;State s(cfg);auto& f=s.players[slot];auto& o=s.players[1-slot];
  for(int t=1;t<=420;t++){
   Trace row{t};
   if(t==1)for(int i:{0,1})row.key(i,Forward);
   if(t==130)for(int i:{0,1})row.key(i,Forward,0);
   if(t>=200&&t<296&&t%4==0)row.key(slot,Motion,-.02,0);
   if(t==300){o.dynamics.attached=false;o.dynamics.opening=physics::release_ticks;}
   step(s,row.cmds);
   if(t>300)worst=max(worst,(f.dynamics.velocity[Tip]-f.dynamics.velocity_cm).len());
  }
 }
 assert(worst<3.2);
 printf("PASS pressed blades, support removed, freed point stays under %.2f m/s\n",worst);
}

static void recorded(){
 // Independent accounting over whole duels, then seek, save and branch.
 int held=0,opened=0,through=0,several=0;
 // One of them (34013) has a blade in two parts at once, through an arm into the chest.
 for(unsigned seed:{34001u,34007u,34013u}){
  auto cfg=blank(5.85);cfg.seed=seed;cfg.levels[0]=cfg.levels[1]=2;
  Session original,loaded;original.tape=Tape(cfg);
  auto& tape=original.tape;auto& s=tape.state;
  int branch=-1,end=-1;
  while((s.finish<0||s.tick<s.finish+840)&&s.tick<30000){
   auto old=s.score;bool live=s.finish<0;
   auto frame=tape.advance();
   for(int i:{0,1}){
    double after=old.hp[i]-(live?old.bleed[i]*dt*s.players[i].vitals.clot:0.),rate=old.bleed[i];
    for(auto& h:frame.hits)if(h.attacker!=i){after-=h.amount;rate+=h.rate;}
    rate+=s.reached[i].loss;
    auto& o=s.opening[i];
    if(o.tick==s.tick){
     assert(o.increase>0.&&o.depth>.0001);rate+=o.increase;opened++;through+=o.through;
     if(branch<0){branch=s.tick-3;end=s.tick+24;}
    }
    near(s.score.hp[i],max(0.,after));near(s.score.bleed[i],rate);
    int active=0;
    for(auto& e:s.players[1-i].passages)if(e.lodged()){active++;held++;}
    several+=active>1;
   }
  }
  assert(s.finish>0&&s.score.verdict.reason>=Mutual&&branch>0);
  auto text=original.run("T");
  assert(loaded.run(("L"+text).c_str()).find("error")==std::string::npos);
  for(int t:{0,end,branch,branch+3,branch-8,s.finish,branch+2,s.tick}){
   auto cmd="S "+std::to_string(t);
   assert(original.run(cmd.c_str())==loaded.run(cmd.c_str()));
  }
  auto src=tape.inputs;auto duration=tape.duration();
  auto expected=original.run(("S "+std::to_string(duration)).c_str());
  tape.branch(branch);
  for(int t=branch;t<duration;t++)tape.advance(src[t]);
  assert(original.run(("S "+std::to_string(duration)).c_str())==expected);
 }
 assert(held&&opened&&through&&several);
 printf("PASS three recorded duels, %d withdrawals, %d right through, %d ticks with two regions on one blade, seek, save and branch\n",opened,through,several);
}

int main(){entry();footwork();tissue();gradual();stumble();release();recorded();}
