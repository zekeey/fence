#pragma once
#include "../input/commands.hpp"
#include "../motion/contact.hpp"
namespace misura {
using namespace motion;
inline const Mesh& solids(){
 static const Mesh s={
  {{0,0,.104},{0,0,1.13},.014},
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
 bool down=false;
 double crouch=0;
 int support=0;
 bool limp=false,attached=true;
};
// A point contact opens one small, temporary allowance on a single
// opposing collider. The rest of the object keeps its ordinary contacts.
struct Engagement{
 int link=-1,id=0,start=0;
 double allowance=0,depth=0,peak=0,extra=0;
 bool pulling=false;
 bool active()const{return link>=0;}
 bool lodged()const{return active()&&depth>.0001;}
};
struct Fighter{
 Rig rig;
 Dynamics dynamics;
 Engagement engagement;
 double recovery=0,effort_blend=0,pullback=0;
 bool contact_spent=false,scratched=false;
 int manual_wait=0;
 int impaired=0;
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
  unlock=max(launch+rearm(),tick+tune.back[act]);
 }
 int rearm()const{return act==Lunge||act==Prepared?tune.heavy_rearm:tune.rearm;}
 bool start(int tick,Action a){
  if(!ready_hand()||engagement.active()||(a==Lunge&&leg_loss())||act!=Idle||preparing()||tick<unlock||available()+1e-8<tune.costs[a]){denied=tick;return false;}
  act=last_move=a;launch=tick;peak=0;return_tick=-1;stopped=spent=false;++serial;
  exert(tick,tune.costs[a]);unlock=tick+max(rearm(),tune.out[a]+tune.back[a]);
  if(a==Lunge){
   step_dir=(front()+side()*((filter.held[Right]-filter.held[Left])*.34)).unit()*(filter.held[Back]?.65:1.);
   brake=1;
  }
  return true;
 }
 void input(Command c){
  int t=c.tick;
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
  if(!ready_hand()&&(c.key==Pull||c.key==Push||c.key==Leap)){denied=t;return;}
  // A single key or wheel pulse asks for a steady pull, never a new
  // preparation. Continue passing directional input and release edges.
  if(c.key==Pull&&engagement.lodged()){
   engagement.pulling=true;released=t;begin=-1000;
   if(act!=Idle&&return_tick<0)retract_now(t);
   if(act==Lunge)checked=t;
   return;
  }
  if(c.key==Back&&act==Lunge&&t-launch<tune.plant&&return_tick<0){
   checked=t;retract_now(t);return;
  }
  if(c.key==Leap)start(t,Lunge);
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
  if(preparing()&&tick-begin>=tune.expire)begin=-1000;
  if(act!=Idle&&return_tick>=0&&recovery>=tune.back[act]){act=Idle;extension=0;return_tick=-1;}
  filter.idle(tick);
 }
 void walk(int t,double mobility){
  if(leg_loss())mobility*=leg_loss()==2?0.:.38;
  int age=t-launch;
  bool pulling=engagement.pulling&&ready_hand();
  pullback=move_to(pullback,pulling?1.:0.,pulling?.017:.014);
  if(pulling){rest=t+tune.rest;unlock=max(unlock,t+24);}
  draw=move_to(draw,preparing()?1.:0.,preparing()?.038:.050);
  bool steering_now=steering.sq()>1e-10||act!=Idle||preparing()||pullback>0;
  effort_blend=steering_now?1.:max(0.,effort_blend-dt*4.);
  if(act!=Idle){
   if(age>=tune.out[act]&&return_tick<0)retract_now(t);
   if(return_tick<0)extension=tune.extension[act]*smooth((age+1.)/tune.out[act]);
   else{
    // Slow the arm, never the clock. On release, resume from the actual
    // return phase, so the arm cannot jump straight back to guard.
    recovery+=engagement.lodged()?(pulling?tune.pull_return:tune.held_return):1.;
    extension=return_from*(1-smooth(recovery/tune.back[act]));
    unlock=max(unlock,t+1+int(std::ceil(tune.back[act]-recovery)));
   }
   peak=max(peak,extension);rest=t+tune.rest;
  }else if(preparing())rest=t+tune.rest;else if(t>=rest)stamina=min(100.,stamina+tune.regen*dt);
  turn=move_to(turn,clamp(x*.18,-.12,.12),.008);
  int f=filter.held[Forward]-filter.held[Back],s=filter.held[Right]-filter.held[Left];
  V desire=(front()*(f*tune.speeds[f<0?2:0])+side()*(s*tune.speeds[1]))*(mobility*(armour?.87:1.)/max(1.,std::sqrt(double(f*f+s*s))));
  if(act==Lunge&&age<tune.plant){
   if(checked>=launch)brake=max(0.,brake-.087);
   desire=step_dir*(tune.lunge_speed*brake*mobility);
  }
  lean=act==Lunge?std::sin(pi*clamp(double(age)/(tune.out[Lunge]+tune.back[Lunge]),0.,1.)):0;
  dynamics.wish=desire;
 }
 Pose desired()const{
  double reach=.395+extension-.225*draw-.18*pullback;
  V base=pos+V{0,1.13+.27*y+.08*draw+.24*extension,0}+front()*reach+side()*(.235*grip+.155*x+.08*draw*grip);
  Pose standard={base,face-.335*grip+1.01*x+.12*extension*grip,.28+.85*y-.26*extension+.09*draw};
  if(std::abs(grip)>.8)return standard;
  // Pass through a reachable pose between the shoulders.
  return mix(standard,Pose{pos+up*1.20+front()*.40,face,.24},smooth(1.-std::abs(grip)/.8));
 }
};
}
