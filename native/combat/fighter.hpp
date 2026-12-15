#pragma once
#include "../input/commands.hpp"
#include "../motion/contact.hpp"
namespace linea {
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
struct Fighter{
 V pos,vel,step_dir; double face=0,x=0,y=0,stamina=100,extension=0,draw=0;
 double slope=0,pressure=0,grip=1,stride=0,brake=0,return_from=0;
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
  act=a;launch=tick;return_tick=-1;stopped=spent=false;++serial;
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
   x=clamp(x+gain*c.x,-1.,1.);y=clamp(y+gain*c.y,-1.,1.);
   double m=0;
   if(filter.flick(t,c.x,c.y,m)&&!preparing()&&start(t,Swipe))slope=m;
   return;
  }
  if(!filter.edge(c))return;
  if(c.key==Back&&act==Lunge&&t-launch<tune.plant&&return_tick<0){
   checked=t;retract_now(t);return;
  }
  if(c.key==Leap)start(t,Lunge);
  if(c.key==Push){
   bool full=preparing()&&t-begin>=tune.ready;begin=-1000;start(t,full?Prepared:Quick);
  }
  if(c.key==Pull){
   if(act==Prepared||act==Quick){if(return_tick<0)retract_now(t);return;}
   if(preparing()){begin=-1000;feint=t;return;}
   if(act==Idle&&t>=unlock&&stamina>=tune.reserve+tune.draw){exert(t,tune.draw);begin=t;}
   else denied=t;
  }
 }
 void before(int tick){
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
   rest=t+tune.rest;
  }else if(preparing())rest=t+tune.rest;else if(t>=rest)stamina=min(100.,stamina+tune.regen*dt);
  int f=filter.held[Forward]-filter.held[Back],s=filter.held[Right]-filter.held[Left];
  V desire=(front()*(f*tune.speeds[f<0?2:0])+side()*(s*tune.speeds[1]))*(mobility*(armour?.87:1.)/max(1.,std::sqrt(double(f*f+s*s))));
  if(act==Lunge&&age<tune.plant)desire={};
  vel=vel+(desire-vel).limited(dt*10.);
  V delta=vel*dt;
  if(act==Lunge&&age<tune.plant){
   if(checked>=launch)brake=max(0.,brake-.087);
   delta=delta+step_dir*(.59*brake*mobility*(smooth((age+1.)/tune.plant)-smooth(double(age)/tune.plant)));
  }
  stride+=delta.len();pos=(pos+delta).limited(5.05);
 }
 Pose desired()const{
  double reach=.395+extension-.225*draw;
  V base=pos+V{0,1.13+.27*y+.08*draw+.24*extension,0}+front()*reach+side()*(.235*grip+.155*x+.08*draw*grip);
  return {base,face-.335*grip+1.01*x+.12*extension*grip,.28+.85*y-.26*extension+.09*draw};
 }
 Pose motor(double control){
  request=desired();double rate=control*(heavy?.86:1.);
  Pose to=actual;
  to.p=actual.p+(request.p-actual.p).limited(.021*rate);
  to.yaw=move_to(actual.yaw,request.yaw,.059*rate);to.pitch=move_to(actual.pitch,request.pitch,.053*rate);
  return to;
 }
 void resistance(int t,V blocked,bool pushing){
  if(blocked.len()>.000002){
   this->blocked=t;
   if(act!=Idle&&return_tick<0)stopped=true;
  }
  pressure=pushing?clamp((blocked.len()-.00025)*130.,0.,1.):0;
  if(pressure>0&&available()>1e-8)exert(t,min(available(),tune.pressure*dt*pressure));
 }
};
inline Mesh body(const Fighter&f){
 V up={0,1,0},hip=f.pos+up*.93,shoulder=f.pos+up*1.404+f.front()*(.05+f.extension*.32-f.draw*.06);
 V r=f.side(),z=f.front();
 Mesh result={{hip,shoulder,.183},{shoulder+up*.18,shoulder+up*.294,.113}};
 for(int i:{1,-1}){
  V s=shoulder+r*(i*.197);
  V hand=f.grip*i>.1?f.actual.p:f.pos+up*1.06+r*(i*.35)-z*.22;
  result.push_back({s,mix(s,hand,.87)-up*.064,.075});
 }
 for(int i:{1,-1})result.push_back({hip+r*(i*.10),f.pos+r*(i*.155)+z*(i*.26)+up*.19,.10});
 return result;
}
struct Impact{
 int attacker=0,region=0;Action move=Idle;
 double time=2,speed=0,amount=0; V point,local,velocity; Pose pose;int id=0;
};
inline Impact classify(const Fighter&f,int slot,const Path&path,const Mesh&oldBody,const Mesh&newBody,double blocked_at){
 Impact hit;hit.attacker=slot;
 if(f.act==Idle||f.return_tick>=0||f.stopped||f.spent)return hit;
 for(unsigned j=1;j<path.points.size();j++){
  auto l=path.points[j-1],r=path.points[j];
  if(l.time>=blocked_at||r.time<=l.time+1e-10)break;
  Sweep blade{solids()[0],l.poses[slot],r.poses[slot]};
  for(int k=0;k<(int)oldBody.size();k++){
   auto a=oldBody[k],b=newBody[k];
   // Translation of each proxy centre during the tick. Limb articulation
   // is sampled again on the following tick.
   V delta=((b.a+b.b)-(a.a+a.b))*.5;
   auto h=first(blade,{a,Pose{delta*l.time},Pose{delta*r.time}});
   double time=l.time+(r.time-l.time)*h.t;
   if(h.t>1||time>=blocked_at-1e-6||time>=hit.time)continue;
   V p=mix(blade.local.a,blade.local.b,h.g.u);
   V v=(blade.end.at(p)-blade.start.at(p))*(240./(r.time-l.time));
   double speed=f.act==Swipe?v.len():v.dot(f.front());
   if(speed<tune.minimum[f.act]||v.dot(h.g.n)>.05)continue;
   double ratio=clamp(.55+.45*speed/(f.act==Swipe?6.:3.15),.55,1.);
   hit={slot,k,f.act,time,speed,std::round(ratio*tune.cap[f.act]),h.g.a,h.g.a-mix(a.a,a.b,h.g.v)-delta*time,v,mix(blade.start,blade.end,h.t)};
  }
 }
 return hit;
}
}
