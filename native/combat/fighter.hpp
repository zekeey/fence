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
// The courtyard constrains player translation and velocity to XZ. The
// hands, upper body and individual stepping feet still move in 3D.
inline V planar(V v){return {v.x,0,v.z};}
inline constexpr double ankle_height=.054;
inline double grip_weight(double grip,int side){
 return clamp(1.35+2.65*(side?-1.:1.)*grip,0.,1.);
}
struct Rig {
 // Chest centre, chest angles, then shoulder/elbow/palm and hip/knee/ankle per side.
 std::array<V,14> joints{};
 // Preserve the same interpolated torso axes at a fractional hit time.
 V across,top,forward;
};
struct Fighter{
 Rig rig;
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
  return_from=extension;return_tick=tick;retract=tick;
 }
 bool start(int tick,Action a){
  if(act!=Idle||preparing()||tick<unlock||available()+1e-8<tune.costs[a]){denied=tick;return false;}
  act=last_move=a;launch=tick;peak=0;return_tick=-1;stopped=spent=false;++serial;
  exert(tick,tune.costs[a]);unlock=tick+((a==Lunge||a==Prepared)?tune.heavy_rearm:tune.rearm);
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
  if(preparing()&&tick-begin>=tune.expire)begin=-1000;
  if(act!=Idle&&return_tick>=0&&tick-return_tick>=tune.back[act]){act=Idle;extension=0;return_tick=-1;}
  filter.idle(tick);
 }
 void walk(int t,double mobility){
  int age=t-launch;
  draw=move_to(draw,preparing()?1.:0.,preparing()?.038:.072);
  if(act!=Idle){
   if(age>=tune.out[act]&&return_tick<0)retract_now(t);
   extension=return_tick<0?tune.extension[act]*smooth((age+1.)/tune.out[act]):return_from*(1-smooth(double(t-return_tick+1)/tune.back[act]));
   peak=max(peak,extension);rest=t+tune.rest;
  }else if(preparing())rest=t+tune.rest;else if(t>=rest)stamina=min(100.,stamina+tune.regen*dt);
  turn=move_to(turn,clamp(x*.18,-.12,.12),.008);
  int f=filter.held[Forward]-filter.held[Back],s=filter.held[Right]-filter.held[Left];
  V desire=(front()*(f*tune.speeds[f<0?2:0])+side()*(s*tune.speeds[1]))*(mobility*(armour?.87:1.)/max(1.,std::sqrt(double(f*f+s*s))));
  if(act==Lunge&&age<tune.plant)desire={};
  vel=planar(vel+(desire-vel).limited(dt*10.));
  V delta=vel*dt;
  if(act==Lunge&&age<tune.plant){
   if(checked>=launch)brake=max(0.,brake-.087);
   delta=delta+step_dir*(.59*brake*mobility*(smooth((age+1.)/tune.plant)-smooth(double(age)/tune.plant)));
  }
  lean=act==Lunge?std::sin(pi*clamp(age/119.,0.,1.)):0;
  pos=planar(pos+delta).limited(5.05);
 }
 Pose desired()const{
  double reach=.395+extension-.225*draw;
  V base=pos+V{0,1.13+.27*y+.08*draw+.24*extension,0}+front()*reach+side()*(.235*grip+.155*x+.08*draw*grip);
  return {base,face-.335*grip+1.01*x+.12*extension*grip,.28+.85*y-.26*extension+.09*draw};
 }
 Pose motor(double control){
  request=desired();double rate=control*(heavy?.86:1.)*(in_body?.58:1.);
  Pose to=actual;
  to.p=actual.p+(request.p-actual.p).limited(tune.motor_step*rate);
  to.yaw=move_to(actual.yaw,request.yaw,tune.motor_yaw*rate);to.pitch=move_to(actual.pitch,request.pitch,tune.motor_pitch*rate);
  return to;
 }
 void resistance(int t,Pose motor,bool pushing){
  V blocked=actual.p-motor.p;
  if(blocked.len()>.000002){
   this->blocked=t;
   if(act!=Idle&&return_tick<0){
    stopped=true;
    if(act!=Swipe&&(actual.p-request.p).dot(front())<-.08)retract_now(t);
   }
   // Discard angular input that the motor could not apply during contact.
   // The next outward movement should take effect immediately.
   if(std::abs(actual.yaw-motor.yaw)>.0001)
    x=clamp(x+(actual.yaw-motor.yaw)/1.01,-1.,1.);
   if(std::abs(actual.pitch-motor.pitch)>.0001)
    y=clamp(y+(actual.pitch-motor.pitch)/.85,-1.,1.);
  }
  pressure=pushing?clamp((blocked.len()-.00025)*130.,0.,1.):0;
  if(pressure>0&&available()>1e-8)exert(t,min(available(),tune.pressure*dt*pressure));
 }
};
}
