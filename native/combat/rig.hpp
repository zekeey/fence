#pragma once
#include "fighter.hpp"
namespace misura {
inline V bend(V a,V b,double l,double r,V pole){
 V d=(b-a).unit();
 double s=clamp((b-a).len(),std::abs(l-r)+1e-4,l+r-1e-4);
 double x=(s*s+l*l-r*r)/(2*s);
 return a+d*x+(pole-d*pole.dot(d)).unit()*std::sqrt(max(0.,l*l-x*x));
}
inline Rig blend(const Rig&a,const Rig&b,double t){
 Rig out;
 // Normalizing these axes after a partial step inflates the torso beyond
 // the swept surface. Interpolate the basis just like the limb endpoints.
 out.across=mix(a.across,b.across,t);
 out.top=mix(a.top,b.top,t);
 out.forward=mix(a.forward,b.forward,t);
 for(unsigned i=0;i<out.joints.size();i++)out.joints[i]=mix(a.joints[i],b.joints[i],t);
 // Blend the signed step height so a change of support foot passes
 // through double support. Blending two elevated feet can lift both.
 double lift=out.joints[7].y-out.joints[13].y;
 out.joints[7].y=ankle_height+max(0.,lift);
 out.joints[13].y=ankle_height+max(0.,-lift);
 return out;
}
inline Rig skeleton(const Fighter&f){
 Rig rig;auto&j=rig.joints;
 V up={0,1,0},r=f.side(),z=f.front();
 double phase=f.stride*2*pi/.99,walk=clamp(f.vel.len()/.9,0.,1.);
 double rise=std::abs(std::sin(phase))*.016*walk;
 j[0]=f.pos+up*(1.006+rise-.084*f.lean)+z*(.016+.29*f.extension-.06*f.draw);
 j[1]={-.105-f.extension*.29+.11*f.draw,.30*f.grip+f.turn,0};
 V across=r*std::cos(j[1].y)+z*std::sin(j[1].y);
 V front=z*std::cos(j[1].y)-r*std::sin(j[1].y);
 V top=up*std::cos(j[1].x)-front*std::sin(j[1].x);
 V forward=front*std::cos(j[1].x)+up*std::sin(j[1].x);
 rig.across=across;rig.top=top;rig.forward=forward;
 for(int i:{0,1}){
  int k=i?-1:1,b=2+6*i;
  j[b]=j[0]+top*.35+across*(.204*k);
  // Keep the free palm ahead of the chest in the facing frame on both
  // sides. The same target also drives the elbow and the contact volumes.
  double sway=.014*walk*std::sin(phase)*k;
  V free=j[0]+r*(.205*k)+up*(.292+sway+.027*f.draw)+z*(.288+.035*f.lean-.5*sway);
  double hold=grip_weight(f.grip,i);
  double shift=(1-smooth(std::abs(f.grip)*2.4))*.038;
  j[b+2]=mix(free,f.actual.at({0,0,k*shift}),hold);
  V pole=mix(r*(k*.39)-up+z*.09,r*(k*.68)-up-z*.28,hold);
  j[b+1]=bend(j[b],j[b+2],.364,.348,pole);
  j[b+3]=j[0]+across*(k*.105)-top*.08;
  j[b+5]=f.pos+r*(k*.159)+up*(ankle_height+max(std::sin(phase)*k,0.)*.052*walk)+
         z*(k*(.26+.16*walk*std::cos(phase)+.19*f.lean));
  j[b+4]=bend(j[b+3],j[b+5],.489,.486,r*(k*.32)+up*.08+z);
  j[b+4].y=max(.105,j[b+4].y);
 }
 return rig;
}
// Stable anchor IDs are shared with Figure and the replay marks.
using Body=std::array<Shape,17>;
inline int anchor(int k){return k<12?k:0;}
inline int region(int k){
 if(k>=12)return 0;
 if(k<2)return k;
 if(k<6)return 2+(k-2)/2;
 if(k<10)return 4+(k%2);
 return 2+k%2;
}
inline Body body(const Rig&rig){
 Body shapes;auto&j=rig.joints;
 V across=rig.across,top=rig.top,forward=rig.forward;
 auto band=[&](int k,double height,double half_width,double radius){
  V c=j[0]+top*height;
  shapes[k]={c-across*(half_width-radius),c+across*(half_width-radius),radius};
 };
 band(0,.213,.187,.133);
 band(12,.003,.171,.129);
 band(13,.099,.158,.117);
 band(14,.304,.214,.144);
 band(15,.36,.228,.107);
 shapes[16]={j[0]+top*.39,j[0]+top*.523+forward*.018,.088};
 V head=j[0]+top*.607+forward*.024;
 shapes[1]={head-top*.031+forward*.016,head+top*.055,.098};
 for(int i:{0,1}){
  int b=2+i*6;
  shapes[2+i*2]={j[b],j[b+1],.098};
  shapes[3+i*2]={j[b+1],j[b+2],.069};
  shapes[6+i]={j[b+3],j[b+4],.111};
  shapes[8+i]={j[b+4],j[b+5],.071};
  shapes[10+i]={j[b+2],j[b+2],.055};
 }
 return shapes;
}
inline Body body(const Fighter&f){return body(f.rig);}
}
