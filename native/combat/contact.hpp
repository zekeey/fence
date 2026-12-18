#pragma once
#include "rig.hpp"
namespace misura {
enum class Injury{Cut,Scratch,Point,Sever};
struct Impact{
 int attacker=0,region=0; Action move=Idle;
 double time=2,speed=0,amount=0; V point,local,velocity; Pose pose;int id=0,bone=0;double along=0;V boneNormal;
 Injury kind=Injury::Cut;
 bool endpoint=false,disabled=false;
 double contact_at=0,quality=0,rate=0,extra=0,sharp=1;int organ=-1;
 V boneAxis,heading,boneFlat,flat;
 // Depth of a chop that stopped in the body, and its deepest place.
 double wedge=0;V apex;
};
// The stretch of the blade inside one link, as fractions of its length.
// Walk outwards from the closest point, where the overlap is deepest.
struct Span{
 double from=0,to=0,deepest=0,along=0;
 int link=-1;
 double whole=length;
 bool through()const{return link>=0&&to<1.-1e-6;}
 double size()const{return (to-from)*whole;}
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
 out.whole=std::abs((blade.b-blade.a).len()-length)<.02?length:(blade.b-blade.a).len();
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
// Which part a cut takes, and how far along that part's link it passed.
struct Where{int part=-1,level=0,link=0;double at=0;};
inline Where locate(const Fighter& f,int link,double along){
 auto limb=[&](int part,int level,int l,double at){return Where{part,level,l,at};};
 if(link==1)return limb(1,1,1,.5);
 if(link==14)return limb(1,2,14,clamp(along,.15,.85));
 for(int i:{0,1}){
  if(link==2+2*i)return limb(2+i,2,link,clamp(along,.06,.97));
  if(link==3+2*i)return limb(2+i,1,link,clamp(along,.05,.97));
  if(link==10+i)return limb(2+i,1,3+2*i,.93);
  if(link==6+i)return limb(4+i,2,link,clamp(along,.10,.97));
  if(link==8+i)return limb(4+i,1,link,clamp(along,.05,.97));
  if(link==15+i)return limb(4+i,1,8+i,.95);
 }
 // Across the shoulders or the hips, the outer thirds are the limb.
 if(link==13)return along<.22?limb(2,2,2,.08):along>.78?limb(3,2,4,.08):limb(0,1,0,.90);
 if(link==12)return along<.20?limb(4,2,6,.12):along>.80?limb(5,2,7,.12):limb(0,1,0,.12);
 return limb(0,1,0,clamp(along,.10,.90));
}
inline double body_gap(Pose pose,const Body&links){
 double gap=1e9;
 Shape blade=world(pose,solids()[0]);
 for(auto&s:links)gap=min(gap,distance(blade,s).d);
 return gap;
}
}
