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
 double contact_at=0,quality=0,rate=0,extra=0;
 V boneAxis,heading,boneFlat,flat;
};
// The stretch of the blade inside one link, as fractions of its length.
// Walk outwards from the closest point, where the overlap is deepest.
struct Span{
 double from=0,to=0,deepest=0,along=0;
 int link=-1;
 bool through()const{return link>=0&&to<1.-1e-6;}
 double size()const{return (to-from)*length;}
};
inline Span inside(const Shape& blade,const Shape& link,int id){
 Span out;
 Gap g=distance(blade,link);
 if(g.d>=0)return out;
 double limit=blade.r+link.r;
 auto clear=[&](double u){
  V p=mix(blade.a,blade.b,u);
  return distance({p,p,blade.r},link).d>=0.;
 };
 auto edge=[&](double in,double end){
  if(!clear(end))return end;
  for(int k=0;k<22;k++){double mid=(in+end)*.5;(clear(mid)?end:in)=mid;}
  return (in+end)*.5;
 };
 out.link=id;out.along=g.v;out.deepest=clamp(-g.d/limit,0.,1.);
 out.from=edge(g.u,0.);out.to=edge(g.u,1.);
 return out;
}
// Torso, neck and shoulder links overlap. Treat each region as one body
// and follow whichever link the blade runs deepest through.
inline Span passage(const Points& holder,const Points& other,int part){
 Span best;
 Shape blade=shape(holder,steel);
 for(int k=0;k<steel;k++)if(region(k)==part){
  Span s=inside(blade,shape(other,k),k);
  if(s.link>=0&&(best.link<0||s.deepest*surfaces[k].r>best.deepest*surfaces[best.link].r))best=s;
 }
 return best;
}
inline double body_gap(Pose pose,const Body&links){
 double gap=1e9;
 Shape blade=world(pose,solids()[0]);
 for(auto&s:links)gap=min(gap,distance(blade,s).d);
 return gap;
}
}
