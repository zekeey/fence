#pragma once
#include "fighter.hpp"
namespace misura {
inline V bend(V a,V b,double l,double r,V pole){
 V d=(b-a).unit();
 double s=clamp((b-a).len(),std::abs(l-r)+1e-4,l+r-1e-4);
 double x=(s*s+l*l-r*r)/(2*s);
 return a+d*x+(pole-d*pole.dot(d)).unit()*std::sqrt(max(0.,l*l-x*x));
}
constexpr double length=1.265,grip_at=.135/length,guard_at=.239/length;
inline double palm_at(double grip,int side){
 double shift=.074*(1.-smooth((std::abs(grip)-.53)/.46));
 return grip_at+(side?-shift:shift)/length;
}
inline V pivot(const Points&p){return mix(p[Butt],p[Tip],grip_at);}
inline Pose orientation(const Points&p,double base){
 V d=(p[Tip]-p[Butt]).unit();
 double yaw=std::atan2(d.x,-d.z);
 return {pivot(p),base+std::remainder(yaw-base,2*pi),std::asin(clamp(d.y,-1.,1.))};
}
inline void axes(Rig&rig){
 auto&p=rig.joints;
 rig.top=(p[Chest]-p[Pelvis]).unit();
 rig.forward=rig.top.cross(p[2]-p[8]).unit();
 rig.across=rig.forward.cross(rig.top).unit();
}
// Desired relative lengths and directions for the muscles. Only spawn writes
// these positions into a live body. Once running, motors produce forces.
inline Points targets(const Fighter&f){
 Points j{};
 auto&d=f.dynamics;
 V r=f.side(),z=f.front();
 double lean=.06+f.extension*.21+f.lean*.06-.03*f.draw+.22*d.crouch;
 j[0]=f.pos+up*.926;
 j[1]=j[0]+up*std::sqrt(.434*.434-lean*lean)+z*lean;
 double turn=.23*f.grip+f.turn;
 V across=r*std::cos(turn)+z*std::sin(turn);
 j[Head]=j[1]+up*.266+z*.032;
 V travel=planar(d.wish*.65+d.velocity_cm*.35);
 if(travel.len()<.02)travel=z*.02;
 V step=travel.unit();
 for(int i:{0,1}){
  int k=i?-1:1,b=2+i*6;
  j[b]=j[1]+across*(.193*k);
  V free=j[1]+r*(.26*k)+z*.28-up*.103;
  double hold=clamp(1.35+2.65*k*f.grip,0.,1.);
  j[b+2]=mix(free,f.request.at({0,0,(palm_at(f.grip,i)-grip_at)*length}),hold);
  j[b+1]=bend(j[b],j[b+2],.338,.319,r*(.44*k)-up-z*.12);
  j[b+3]=j[0]+r*(.102*k);
  double phase=d.phase+(i?pi:0.);
  double swing=max(0.,std::sin(phase));
  V foot=f.pos+r*((.157+.16*d.crouch)*k)+z*(k*.198*(1.-.50*d.gait))+up*d.crouch;
  foot=foot-step*(.185*d.gait*std::cos(phase));
  V catch_step=planar(d.velocity_cm-d.wish).limited(1.4)*(.095*swing);
  double rise=.114*d.gait*swing;
  j[b+5]=foot+catch_step+up*(ankle_height+rise);
  j[b+4]=bend(j[b+3],j[b+5],.459,.454,z+r*(.26*k));
  j[Toe+i]=j[b+5]+(z+r*(.18*k)).unit()*.169-up*.017;
 }
 j[Butt]=f.request.at({0,0,-.135});
 j[Tip]=f.request.at({0,0,1.13});
 j[GuardR]=f.request.at({.143,0,.104});
 j[GuardL]=f.request.at({-.143,0,.104});
 return j;
}
struct Surface {int a,b; double r;};
inline constexpr std::array<Surface,20> surfaces{{
 {0,1,.144},{Head,Head,.112},{2,3,.079},{3,4,.062},{8,9,.079},{9,10,.062},
 {5,6,.095},{11,12,.095},{6,7,.066},{12,13,.066},{4,4,.069},{10,10,.069},
 {5,11,.112},{2,8,.096},{1,Head,.073},{7,15,.054},{13,16,.054},
 {Butt,Tip,.014},{GuardL,GuardR,.016},{Butt,Butt,.033}
}};
constexpr int steel=17;
using Body=std::array<Shape,steel>;
inline Shape shape(const Points&j,int i){
 auto s=surfaces[i];return {j[s.a],j[s.b],s.r};
}
inline Body body(const Rig&rig){
 Body b;
 for(int k=0;k<steel;k++)b[k]=shape(rig.joints,k);
 return b;
}
inline Body body(const Fighter&f){return body(f.rig);}
inline int anchor(int k){return k;}
inline int region(int k){
 if(k==1)return 1;
 if(k>=2&&k<6)return 2+(k-2)/2;
 if(k>=6&&k<10)return 4+(k%2);
 if(k==10||k==11)return 2+k%2;
 if(k==15||k==16)return 4+k-15;
 return 0;
}
}
