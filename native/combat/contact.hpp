#pragma once
#include "rig.hpp"
namespace misura {
enum class Injury{Cut,Scratch,Point,Critical};
// Abstract sensors on the moving figures, expressed in collider space.
inline bool core_sensor(int link,double along){
 return link==1||(link==0&&std::abs(along-.5)<=.18);
}
struct Impact{
 int attacker=0,region=0; Action move=Idle;
 double time=2,speed=0,amount=0; V point,local,velocity; Pose pose;int id=0,bone=0;double along=0;V boneNormal;
 Injury kind=Injury::Cut;
 bool endpoint=false,disabled=false;
 double contact_at=0,quality=0,rate=0,extra=0,allowance=0;
};
// The end of the active segment can enter the contacted surface, with
// the unmodified centre line used everywhere else. Fractions refer to
// the original segment, so force weights and grip constraints stay valid.
inline double contact_length(const Fighter& f,int other){
 auto& e=f.engagement;
 return e.active()&&other==e.link?1.-e.allowance/length:1.;
}
inline Shape clipped(Shape s,double fraction){
 if(fraction<1.)s.b=mix(s.a,s.b,fraction);
 return s;
}
inline double body_gap(Pose pose,const Body&links){
 double gap=1e9;
 Shape blade=world(pose,solids()[0]);
 for(auto&s:links)gap=min(gap,distance(blade,s).d);
 return gap;
}
}
