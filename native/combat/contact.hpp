#pragma once
#include "rig.hpp"
namespace misura {
struct Impact{
 int attacker=0,region=0; Action move=Idle;
 double time=2,speed=0,amount=0; V point,local,velocity; Pose pose;int id=0,bone=0;double along=0;V boneNormal;
};
struct Encounter{
 Impact hit;
 int surface=-1;
 V normal,offset;
 double yaw=0,pitch=0;
 bool valid() const {return surface>=0;}
};
// Every piece of the constrained path counts, including motion after a clash.
// A touch is always physical. Only the part of the motion driven by the
// player may score. The solver cannot turn a stationary guard into an attack.
inline Encounter encounter(const Fighter&f,int slot,const Path&path,Pose motor,
                           const Body&from,const Body&to,bool crossed,int tick){
 Encounter result;
 const auto shaft=solids()[0];
 for(unsigned j=1;j<path.points.size();j++){
  const auto&l=path.points[j-1];const auto&r=path.points[j];
  if(l.time>=result.hit.time)break;
  double span=r.time-l.time;
  if(span<1e-12)continue;
  Sweep blade{shaft,l.poses[slot],r.poses[slot]};
  for(unsigned k=0;k<from.size();k++){
   MovingSegment link{from[k],to[k]};
   auto a=link.at(l.time),b=link.at(r.time);
   auto h=first_moving(blade,{a,b});
   if(h.t>1)continue;
   double time=l.time+span*h.t;
   if(time>=result.hit.time)continue;
   V point=mix(shaft.a,shaft.b,h.g.u);
   V v=(blade.end.at(point)-blade.start.at(point))*(tune.hz/span);
   V wish=(motor.at(point)-path.points.front().poses[slot].at(point))*tune.hz;
   V body_delta=mix(to[k].a-from[k].a,to[k].b-from[k].b,h.g.v);
   V n=h.g.n;
   auto limb=link.at(time);
   V axis=(limb.a-limb.b).unit(),side=axis.cross(std::abs(axis.z)<.95?V{0,0,-1}:V{1,0,0}).unit();
   V radial{side.dot(n),axis.dot(n),side.cross(axis).dot(n)};
   auto pose=mix(blade.start,blade.end,h.t);
   auto&hit=result.hit;
   hit={slot,region(k),f.act,time,0,0,h.g.b,n*limb.r,v,pose,0,anchor(k),h.g.v,radial};
   result.surface=k;
   result.normal=n;
   // Constrain the remainder using the contact plane and moving target.
   V at_end=path.points.back().poses[slot].at(point);
   V surface=mix(to[k].a,to[k].b,h.g.v);
   double loss=shaft.r+to[k].r-(at_end-surface).dot(n);
   // The first short piece can still be heading inward even when a
   // later blade correction would leave a clear endpoint. Remove that
   // inward velocity too, or the next sweep repeatedly stops at t = 0.
   if(j==1 && r.time<1)
    loss=max(loss,(body_delta-v*dt).dot(n)*(1-time));
   // Share the constraint between translation and rotation. A distal
   // touch must not fling the whole hand sideways into the other arm.
   V jac=(pose.at(point)-pose.p).cross(n);
   double y=-jac.y,p=jac.x*std::cos(pose.yaw)+jac.z*std::sin(pose.yaw);
   double inv=6.,lambda=(max(0.,loss)+tune.skin)/(1+inv*(y*y+p*p));
   result.offset=n*lambda;
   result.yaw=inv*y*lambda;result.pitch=inv*p*lambda;
   bool in_bind=crossed||(!path.contacts.empty()&&path.contacts.front().time<=time);
   bool manual=f.act==Idle && in_bind && tick>=f.unlock && !f.preparing() &&
               (f.swept==tick || f.filter.held[Forward] || f.filter.held[Left] || f.filter.held[Right]);
   // An idle surface driven by contact pressure alone is harmless.
   if(manual){
    V hand=(f.side()*f.steering.x+V{0,f.steering.y,0})*tune.hz;
    if((hand+f.vel).dot(v.unit())<tune.slide_speed)manual=false;
   }
   if(h.exhausted || f.in_body || (!manual&&(f.act==Idle||f.return_tick>=0||f.spent)))continue;
   // Relative approach, actual inward travel and requested inward travel must
   // agree. Sliding through a bind can still qualify. A rebound cannot.
   double approach=min(-v.dot(n),min(-wish.dot(n),(body_delta*tune.hz-v).dot(n)));
   if(approach<tune.close_speed)continue;
   bool cut=f.act==Swipe||manual;
   V axis_v=cut?v.unit():f.front();
   double speed=min(v.dot(axis_v),wish.dot(axis_v));
   if(speed<(manual?tune.slide_speed:tune.minimum[f.act]))continue;
   hit.speed=speed;
   hit.amount=std::round(clamp(.55+.45*speed/(cut?6.:3.15),.55,1.)*tune.cap[manual?Swipe:f.act]);
  }
 }
 return result;
}
inline double body_gap(Pose pose,const Body&links){
 double gap=1e9;
 Shape blade=world(pose,solids()[0]);
 for(auto&s:links)gap=min(gap,distance(blade,s).d);
 return gap;
}
// In a crowded contact, pushing the stances apart along one 3D normal can
// lift a player. Solve for one horizontal separation and two small, independent
// wrist offsets instead. Shoulders and feet move only with the stance.
struct Relief {
 V stance,wrist[2];
 double hold[2][2];
 double arm(int slot,int bone,double along) const {
  if(bone==10||bone==11)return hold[slot][bone-10];
  if(bone<2||bone>5)return 0;
  return hold[slot][(bone-2)/2]*.5*((bone%2)+along);
 }
 struct Plane { V normal; double gap,a,b; };
 std::vector<Plane> planes;
 void include(Gap g,int slot,double target){
  if(g.d<=.006)planes.push_back({g.n*(slot?-1.:1.),g.d,slot?target:1.,slot?1.:target});
 }
 void project(){
  // The same near contacts constrain each pass. Weights are the fraction
  // of each wrist's motion carried by the point on its arm or held object.
  for(int sweep=0;sweep<16;sweep++){
   bool changed=false;
   for(auto &plane:planes){
    auto [n,gap,a,b]=plane;
    double need=.00009-gap-n.dot(stance+wrist[0]*a-wrist[1]*b);
    if(need<=0)continue;
    V floor=planar(n);
    double impulse=need/(floor.sq()+a*a+b*b);
    stance=stance+floor*impulse;
    wrist[0]=wrist[0]+n*(a*impulse);
    wrist[1]=wrist[1]-n*(b*impulse);
    changed=true;
   }
   if(!changed)break;
  }
 }
};
inline bool separate(const Pair&old,const V prior[2],const Rig rig[2],const Body prev[2],
                     Fighter*f,Body next[2],Pair&now){
 Relief r{};
 r.stance=planar(prior[0]-prior[1]).unit()*.002;
 for(int i:{0,1})for(int j:{0,1})
  r.hold[i][j]=grip_weight(f[i].grip,j);
 for(auto&a:solids())for(auto&b:solids())
  r.include(distance(world(old[0],a),world(old[1],b)),0,1.);
 for(int i:{0,1})for(unsigned k=0;k<prev[1-i].size();k++){
  auto g=distance(world(old[i],solids()[0]),prev[1-i][k]);
  r.include(g,i,r.arm(1-i,k,g.v));
 }
 r.project();
 // Limit the whole solution together. Independent clipping can invalidate
 // the direction of a correction when several surfaces are touching.
 double scale=.004/max({.004,r.stance.len(),r.wrist[0].len(),r.wrist[1].len()});
 Pair release=old;
 Rig moved[2]={rig[0],rig[1]};
 Body links[2];
 V shift[2];
 for(int i:{0,1}){
  shift[i]=r.stance*((i?-.5:.5)*scale);
  V wrist=r.wrist[i]*scale;
  release[i].p=old[i].p+shift[i]+wrist;
  auto&j=moved[i].joints;
  for(unsigned k=0;k<j.size();k++)if(k!=1)j[k]=j[k]+shift[i];
  for(int k:{0,1}){
   j[3+6*k]=j[3+6*k]+wrist*(.5*r.hold[i][k]);
   j[4+6*k]=j[4+6*k]+wrist*r.hold[i][k];
  }
  links[i]=body(moved[i]);
 }
 // The projection is only a proposal. Sweep every moving surface before
 // committing any part of the new stance or the new hand position.
 for(auto&a:solids())for(auto&b:solids())
  if(motion::first({a,old[0],release[0]},{b,old[1],release[1]}).t<=1)return false;
 for(int i:{0,1})for(unsigned k=0;k<prev[1-i].size();k++)
  if(first_moving({solids()[0],old[i],release[i]},{prev[1-i][k],links[1-i][k]}).t<=1)return false;
 for(int i:{0,1}){
  auto&x=f[i];
  x.actual=release[i];x.pos=prior[i]+shift[i];x.vel=x.vel*.45;
  x.rig=moved[i];next[i]=links[i];
 }
 now=release;
 return true;
}
}
