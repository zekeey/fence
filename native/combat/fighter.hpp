#pragma once
#include <algorithm>
#include "../input/commands.hpp"
#include "../motion/contact.hpp"
#include "arms.hpp"
namespace misura {
using namespace motion;
inline const Mesh& solids(){
 static const Mesh s={
  {{0,0,.104},{0,0,1.13},.007},
  {{-.143,0,.104},{.143,0,.104},.015},
  {{0,0,-.112},{0,0,.095},.021},
  {{0,0,-.115},{0,0,-.135},.034}};
 return s;
}
constexpr double pi=3.141592653589793;
inline double move_to(double a,double b,double d){return a+clamp(b-a,-d,d);}
inline double smooth(double x){x=clamp(x,0.,1.);return x*x*(3-2*x);}
inline V planar(V a){return {a.x,0,a.z};}
constexpr V up{0,1,0};
constexpr double gravity=9.81,ankle_height=.065;
// Pelvis, sternum, two chains of shoulder/elbow/hand and hip/knee/ankle,
// head, two toes, then four points defining the independent held object.
enum PointId {Pelvis=0,Chest=1,Head=14,Toe=15,Butt=17,Tip=18,GuardR=19,GuardL=20,N=21};
using Points=std::array<V,N>;
struct Rig {
 Points joints{};
 V across,top,forward;
};
struct Dynamics {
 Points velocity{};
 V wish,pace,centre,velocity_cm;
 double sole_load=0,turn_speed=0;
 std::array<double,4> foot_load{};
 std::array<double,2> knee_flex{};
 int holding=0;
 int planted=0;
 double phase=0,gait=0,load=0,balance=1,control=1;
 int stunned=0,opening=0;
 double closing=0; // Distance still to close after taking hold of the grip.
 // A blow upsets the stance without switching the muscles off.
 double shaken=0,sway=0;
 V lurch;
 bool down=false;
 double crouch=0;
 double kneel=0; // Down on both knees with the body still upright.
 int support=0;
 bool limp=false,attached=true;
 bool paired=false; // The second hand has caught the grip.
 double slack=0;    // How far it still has to close, in metres.
 double kink=0;     // Bend a blade kept after being forced past its limit.
 V ring,last_tip;   // Quiver after a knock. Only drawn.
};
// The blade can run through several regions at once, such as a forearm
// and then the body behind it. Each passage keeps its own wound.
constexpr int organ_count=19;
struct Engagement{
 int part=-1,link=-1,id=0,start=0;
 double depth=0,peak=0,chord=0,extra=0;
 bool through=false;
 // Cut made so far in each organ on the way, and the loss it holds back.
 std::array<double,organ_count> cuts{};
 double held=0;
 int organ=-1;
 // The channel the blade lies in, in the frame of the body around it. The
 // sword can only leave this line by cutting a wider one.
 int seat=-1;V seat_p,seat_d,seat_e;double torn=0,told=0;
 bool active()const{return part>=0;}
 bool lodged()const{return active()&&depth>.0001;}
};
// What the organs still manage. Each part fails over seconds, and together
// they decide how much the body can do at all.
struct Vitals{
 std::array<double,organ_count> harm{};
 double flow=1,air=1,pain=0,vigor=1;
 bool sunk=false,out=false;
 // How the body carries it, from 0 to 1 and eased in. Sides are -1 to 1,
 // positive to the figure's right.
 double lung=0,lung_side=0,belly=0,flank=0,flank_side=0,heart=0,throat=0;
 double breath=0,cough=0;
 int winds=0;
 double clot=1; // Share of the loss that really flows.
 double surge=0; // Seconds left of a second wind.
 double ailing()const{return std::max({lung*.8,belly,flank*.9,heart,throat*.8});}
};
// What a clean cut has taken. Level 1 is the outer half of a limb, 2 the
// inner. For the head 1 is a slice through it and 2 the neck. `keep` is how
// much of the cut link is left, from the end nearest the heart.
struct Stump{int level=0;double keep=1;V face;int tick=-1000,link=0,ref=0;};
// A blade on its way through a link.
// `core` is how close to the middle it can get, or -1 to pass.
struct Slice{int link=-1,start=0;V side;double speed=0;V motion;bool through=false,told=false,mute=false;double least=9,along=0,core=-1,depth=0;V apex;};
struct Fighter{
 Rig rig;
 std::array<Stump,6> lost{};
 std::array<Slice,6> slices{};
 bool slicing(int link)const{for(auto& s:slices)if(s.link==link)return true;return false;}
 double core(int link)const{for(auto& s:slices)if(s.link==link)return s.core;return -1.;}
 bool chopping()const{for(auto& s:slices)if(s.link>=0)return true;return false;}
 bool whole()const{for(auto& l:lost)if(l.level)return false;return true;}
 bool halved()const{return lost[0].level>0;}
 bool legless()const{return lost[4].level||lost[5].level||halved();}
 // Points beyond a cut, including the end of the stump, have no muscles.
 bool missing(int a)const{
  if(a==14)return lost[1].level==2;
  for(int i:{0,1}){
   int b=2+6*i;
   if(a==b+2&&lost[2+i].level)return true;
   if(a==b+1&&lost[2+i].level==2)return true;
   if((a==b+5||a==15+i)&&(lost[4+i].level||halved()))return true;
   if(a==b+4&&(lost[4+i].level==2||halved()))return true;
   if(a==b+3&&halved())return true;
  }
  return false;
 }
 // Contact volumes that are no longer part of the body.
 bool gone(int link)const{
  if(link>=17)return false;
  if(link==1)return lost[1].level==2;
  if(link==12)return halved();
  for(int i:{0,1}){
   int arm=lost[2+i].level,leg=halved()?3:lost[4+i].level;
   if(link==10+i&&arm)return true;
   if(link==3+2*i&&arm==2)return true;
   if(link==15+i&&leg)return true;
   if(link==8+i&&leg>=2)return true;
   if(link==6+i&&leg==3)return true;
  }
  return false;
 }
 // Reaching for a sword on the ground.
 int fetching=0,reach_hand=0;double stoop=0;bool near_sword=false,fetched=false;
 int arm=0; // Index into `armoury`.
 const Weapon& weapon()const{return armoury[arm];}
 // Angle of the edge in the plane across the blade. It leads a stroke.
 double edge=1.134;int charge=-1000;
 int parted=-1; // The last swing that took something off or stopped in a body.
 // Turned a blow aside just now. An answer in time comes faster.
 int parried=-1000,riposte=-1000;
 Dynamics dynamics;
 Vitals vitals;
 std::array<Engagement,4> passages{};
 std::array<int,6> closed{};
 bool pulling=false,resting=false;
 int caught=0,working=0;
 double hindered=1;
 // Driving a blade home, and fighting it. `offer` and `driven` are set each
 // tick from what both figures are really doing.
 bool offer=false,driven=false;
 int pressed=-1000,brace_lock=-1000,countered=-1000,braced=-1000,freed=-1000,joined=-1000;
 double brace=0,commit=0,resist=0,own_grip=1;
 V wound,clutch; // The middle of the wound, and the place to seize the blade.
 double strain=0;
 double hoist=0; // Someone is hanging on this blade. The arms give way.
 std::array<double,6> strength{{1,1,1,1,1,1}};
 double recovery=0,effort_blend=0,pullback=0;
 bool contact_spent=false,scratched=false;
 int manual_wait=0;
 int impaired=0;
 bool pierces(int part)const{
  for(auto& e:passages)if(e.part==part)return true;
  return false;
 }
 bool engaged()const{for(auto& e:passages)if(e.active())return true;return false;}
 bool lodged()const{for(auto& e:passages)if(e.lodged())return true;return false;}
 const Engagement& held()const{
  for(auto& e:passages)if(e.lodged())return e;
  return passages[0];
 }
 double grip_strength()const{
  double one=strength[2+dynamics.holding];
  return dynamics.paired&&dynamics.slack<=0.?min(1.,one+.6*strength[3-dynamics.holding]):one;
 }
 // The free hand, or either one once the sword is gone.
 double seize_strength()const{
  double s=dynamics.attached?strength[3-dynamics.holding]:max(strength[2],strength[3]);
  return s*(stamina>1.?1.:.35);
 }
 bool disabled(int part)const{return impaired&(1<<part);}
 bool unarmed()const{return !dynamics.attached||(disabled(2)&&disabled(3));}
 bool ready_hand()const{return !unarmed()&&!disabled(2+dynamics.holding);}
 int leg_loss()const{return int(disabled(4))+int(disabled(5));}
 double stroke_x=0,stroke_y=0,arc=0,fine_arc=0,peak=0,turn=0;
 Action last_move=Idle;
 int intercepted=-1000;
 int early=-1000,full=-1000,swept=-1000,released=-1000;
 bool in_body=false;
 V steering;

 V pos,vel,step_dir; double face=0,x=0,y=0,stamina=100,extension=0,draw=0;
 double lean=0,slope=0,pressure=0,grip=1,stride=0,brake=0,return_from=0;
 int begin=-1000,launch=-1000,unlock=0,rest=0,return_tick=-1,denied=-1000,transfer=-1;
 int feint=-1000,retract=-1000,checked=-1000,serial=0,blocked=-1000;
 bool spent=false,stopped=false,armour=false,heavy=false;
 Action act=Idle;
 Filter filter;
 Pose actual,request;
 V front()const{return {std::sin(face),0,-std::cos(face)};}
 V side()const{return {std::cos(face),0,std::sin(face)};}
 bool preparing()const{return begin>=0;}
 double available()const{return max(0.,stamina-(preparing()?tune.reserve:0));}
 void exert(int tick,double cost){stamina=max(0.,stamina-cost);rest=tick+tune.rest;}
 void retract_now(int tick){
  return_from=extension;return_tick=tick;retract=tick;recovery=0;
  unlock=max(launch+rearm(),tick+timed(tune.back[act]));
 }
 // A lighter blade strikes and recovers sooner.
 int timed(int ticks)const{return int(ticks*weapon().recover*(riposte==launch&&act!=Idle?.88:1.)+.5);}
 int rearm()const{return timed(act==Lunge||act==Prepared?tune.heavy_rearm:tune.rearm);}
 bool start(int tick,Action a){
  // A swing can come out of the step of a lunge.
  bool running=arm!=Rapier&&a==Swipe&&act==Lunge&&return_tick<0&&tick-launch>=18&&!lodged();
  if(running)unlock=tick;
  // Straight from the parry, before the other has recovered his sword.
  bool answer=(a==Quick||a==Lunge)&&(act==Idle||return_tick>=0)&&!lodged()&&tick-parried<=weapon().riposte;
  double cost=tune.costs[a]*weapon().cost*(answer?.5:1.);
  if(!ready_hand()||(lodged()&&a!=Quick)||(a==Lunge&&leg_loss())||(act!=Idle&&!running&&!answer)||preparing()||(tick<unlock&&!answer)||available()+1e-8<cost){denied=tick;return false;}
  pulling=false;
  if(running)charge=launch+tune.plant;
  act=last_move=a;launch=tick;peak=0;return_tick=-1;stopped=spent=false;++serial;
  if(answer){riposte=tick;parried=-1000;}
  exert(tick,cost);unlock=tick+max(rearm(),timed(tune.out[a])+timed(tune.back[a]));
  if(a==Lunge){
   step_dir=(front()+side()*((filter.held[Right]-filter.held[Left])*.34)).unit()*(filter.held[Back]?.65:1.);
   brake=1;
  }
  return true;
 }
 // A tap in a clinch is still a thrust. Holding is a drive or a hold.
 bool clinch()const{return offer||driven||brace>0.;}
 bool wants_brace(int t)const{return filter.held[Push]&&pressed>=0&&t-pressed>=tune.hold_press;}
 void input(Command c){
  int t=c.tick;
  if(c.key==Push&&c.x<=0&&c.device==0&&filter.held[Push]&&pressed>=0){
   bool tap=t-pressed<tune.hold_press;
   pressed=-1000;filter.held[Push]=false;
   if(tap&&ready_hand())start(t,Quick);
   return;
  }
  if(c.key==Motion){
   double gain=filter.held[Fine]?tune.fine:1.;
   double px=x,py=y;
   x=clamp(x+gain*c.x,-1.,1.);y=clamp(y+gain*c.y,-1.,1.);
   steering=steering+V{x-px,y-py,0};
   if(std::abs(x-px)+std::abs(y-py)>1e-7)swept=t;
   double m=0;
   if(filter.flick(t,c.x,c.y,m)&&!preparing()&&start(t,Swipe)){
    slope=m;stroke_x=filter.stroke_x;stroke_y=filter.stroke_y;
   }
   if(filter.held[Fine])fine_arc+=std::hypot(x-px,y-py);
   if(act==Idle&&(filter.held[Fine]||filter.speed<tune.swipe_rate))
    arc+=std::hypot(x-px,y-py);
   return;
  }
  if(!filter.edge(c))return;
  if(!ready_hand()&&!(c.key==Push&&(offer||near_sword))&&(c.key==Pull||c.key==Push||c.key==Leap)){denied=t;return;}
  // A single key or wheel pulse asks for a steady pull, never a new
  // preparation. Continue passing directional input and release edges.
  if(c.key==Pull&&lodged()){
   pulling=true;released=t;begin=-1000;
   if(act!=Idle&&return_tick<0)retract_now(t);
   if(act==Lunge)checked=t;
   return;
  }
  if(c.key==Back&&act==Lunge&&t-launch<tune.plant&&return_tick<0){
   checked=t;retract_now(t);return;
  }
  if(c.key==Leap)start(t,Lunge);
  if(c.key==Push&&!dynamics.attached)return;
  if(c.key==Push&&clinch()&&c.device==0){pressed=t;return;}
  if(c.key==Push){
   bool loaded=preparing(),ready=loaded&&t-begin>=tune.ready;
   begin=-1000;
   if(start(t,ready?Prepared:Quick)&&loaded){if(ready)full=t;else early=t;}
  }
  if(c.key==Pull){
   if(act==Prepared||act==Quick){if(return_tick<0){released=t;retract_now(t);}return;}
   if(preparing()){begin=-1000;feint=t;return;}
   if(act==Idle&&t>=unlock&&stamina>=tune.reserve+tune.draw){exert(t,tune.draw);begin=t;}
   else denied=t;
  }
 }
 void before(int tick){
  steering={};
  if(manual_wait>0)--manual_wait;
  for(int& n:closed)if(n>0)--n;
  caught=lodged()?caught+1:0;
  working=lodged()&&(pulling||(!dynamics.attached&&caught>=tune.draw_wait))?working+1:0;
  if(!engaged())pulling=false;
  // Work a forgotten blade loose rather than dragging each other about.
  if(caught>=tune.hold_limit&&ready_hand()&&brace<=0.&&!filter.held[Push])pulling=true;
  if(preparing()&&tick-begin>=tune.expire)begin=-1000;
  if(act!=Idle&&return_tick>=0&&recovery>=timed(tune.back[act])){act=Idle;extension=0;return_tick=-1;}
  filter.idle(tick);
 }
 void walk(int t,double mobility){
  if(leg_loss())mobility*=leg_loss()==2?0.:.38;
  int age=t-launch;
  bool drawing=pulling&&ready_hand();
  pullback=move_to(pullback,drawing?1.:0.,drawing?.017:.014);
  if(drawing){rest=t+tune.rest;unlock=max(unlock,t+24);}
  draw=move_to(draw,preparing()?1.:0.,preparing()?.038:.050);
  bool steering_now=steering.sq()>1e-10||act!=Idle||preparing()||pullback>0;
  effort_blend=steering_now?1.:max(0.,effort_blend-dt*4.);
  if(act!=Idle){
   // Once the point is in, follow through before drawing back.
   if(age>=timed(tune.out[act])+(lodged()?tune.follow:0)&&return_tick<0)retract_now(t);
   if(return_tick<0)extension=weapon().stretch[act]*tune.extension[act]*smooth((age+1.)/timed(tune.out[act]));
   else{
    // Slow the arm, never the clock. On release, resume from the actual
    // return phase, so the arm cannot jump straight back to guard.
    recovery+=lodged()?(drawing?tune.pull_return:tune.held_return):1.;
    extension=return_from*(1-smooth(recovery/timed(tune.back[act])));
    unlock=max(unlock,t+1+int(std::ceil(timed(tune.back[act])-recovery)));
   }
   peak=max(peak,extension);rest=t+tune.rest;
  }else if(preparing())rest=t+tune.rest;else if(t>=rest)stamina=stamina+tune.regen*vitals.air*dt;
  // Failing lungs leave less breath to spend.
  stamina=min(stamina,100.*vitals.air);
  {
   // The hand holds the edge at one angle while it aims. Only a stroke turns
   // it, to lead with whichever edge is nearer, and then it comes back.
   bool stroke=act==Swipe&&return_tick<0&&arm!=Rapier;
   double want=stroke?std::atan2(stroke_y,stroke_x):act==Swipe&&arm!=Rapier?edge:1.134;
   double most=(stroke?.24:.045)*min(1.3,weapon().turn);
   if(!lodged())edge+=clamp(std::remainder(want-edge,pi),-most,most);
  }
  turn=move_to(turn,clamp(x*.18,-.12,.12),.008);
  // Someone holding himself together takes short steps.
  mobility*=1.-.42*vitals.ailing();
  int f=filter.held[Forward]-filter.held[Back],s=filter.held[Right]-filter.held[Left];
  V desire=(front()*(f*tune.speeds[f<0?2:0])+side()*(s*tune.speeds[1]))*(mobility*weapon().step*(armour?.87:1.)/max(1.,std::sqrt(double(f*f+s*s))));
  // Put the legs into a pull. The same traction limits still apply.
  if(lodged()&&!drawing&&f>0)desire=desire*.55;
 if(f>0)desire=desire*hindered;
  if(brace>0.){
   // Short, heavy steps behind the blade. Nothing sideways.
   rest=t+tune.rest;
   // Stand where both hands have room between the body and the pommel.
   double room=(actual.p-rig.joints[0]).dot(front());
   double adjust=dynamics.paired?0.:clamp((room-.33)*4.,-.35,0.)+clamp((room-.46)*5.,0.,1.);
   // The sword will not turn in the wound, so get behind it and walk its line.
   V line=planar(rig.joints[Tip]-rig.joints[Butt]).unit();
   if(line.dot(front())<.35)line=front();
   V across=line.cross(up),off=planar(actual.p-rig.joints[0]);
   double drift=clamp((off.dot(across)-.06*grip)*3.,-.6,.6);
   desire=(line*(tune.drive_speed*commit*mobility+adjust)+across*drift)*smooth(brace);
   exert(t,(commit>.3?tune.drive_cost:tune.set_cost)*brace*dt);
  }
  if(resist>0.)exert(t,tune.resist_cost*resist*dt);
  if(drawing&&(f<=0||caught>=tune.hold_limit))desire=front()*(-1.05*max(.8,mobility))+side()*desire.dot(side());
  if(lodged()&&brace<=0.&&act!=Idle&&act!=Swipe&&return_tick<0&&!filter.held[Back])desire=desire+front()*(1.25*mobility);
  if(((act==Lunge&&age<tune.plant)||t<charge)&&!lodged()){
   if(checked>=launch)brake=max(0.,brake-.087);
   desire=step_dir*(tune.lunge_speed*brake*mobility*weapon().step);
  }
  lean=act==Lunge?std::sin(pi*clamp(double(age)/(tune.out[Lunge]+tune.back[Lunge]),0.,1.)):0;
  dynamics.wish=desire;
 }
 // Upright, the hands follow the hips. In a fall they follow the chest,
 // so a figure on its knees or its side can still aim and thrust.
 V anchor()const{
  if(rig.joints[1].y<=0.)return pos; // Not placed yet.
  V chest=rig.joints[1]-(pos+up*1.356+front()*.06);
  return pos+chest*(.9*smooth((1.22-rig.joints[1].y)/.36));
 }
 Pose desired()const{
  double reach=.395+extension-.225*draw-.18*pullback;
  V base=anchor()+V{0,1.13+.27*y+.08*draw+.24*extension,0}+front()*reach+side()*(.235*grip+.155*x+.08*draw*grip);
  // A weakening arm carries the point lower.
  double weak=1.-grip_strength();
  base.y-=.17*weak;
  Pose standard={base,face-.335*grip+1.01*x+.12*extension*grip,.28+.85*y-.26*extension+.09*draw-.42*weak};
  if(dynamics.down){
   // Fight from the floor without driving the point into the paving.
   standard.p.y=max(standard.p.y,.15);
   standard.pitch=max(standard.pitch,std::asin(clamp((.07-standard.p.y)/weapon().point,-1.,1.)));
  }
  if(brace>0.){
   // Both hands low in front of the body, the blade in line with the wound.
   // Committing puts the weight behind it.
   // Until the push, the arms give and the blade stays where it is.
   V base_=anchor();
   double ahead=clamp((actual.p-base_).dot(front()),.37,.56);
   V hand=base_+front()*ahead;
   hand.y=clamp(wound.y+.10,.66,1.16);
   // Keep the sword in line with its own channel. Turning it would lever the
   // point out through the side.
   V now=(rig.joints[Tip]-rig.joints[Butt]).unit();
   V line=(now*(1.-.35*commit)+(wound-hand).unit()*(.35*commit)).unit();
   hand.y+=((actual.p.y-hand.y)*(1.-.7*commit));
   hand=hand+line*(.16*commit);
   Pose push{hand,face+std::remainder(std::atan2(line.x,-line.z)-face,2*pi),std::asin(clamp(line.y,-1.,1.))};
   Pose rest_=std::abs(grip)>.8?standard:mix(standard,Pose{pos+up*1.20+front()*.40,face,.24},smooth(1.-std::abs(grip)/.8));
   return mix(rest_,push,smooth(brace));
  }
  if(std::abs(grip)>.8)return standard;
  // Pass through a reachable pose between the shoulders.
  return mix(standard,Pose{pos+up*1.20+front()*.40,face,.24},smooth(1.-std::abs(grip)/.8));
 }
};
}
