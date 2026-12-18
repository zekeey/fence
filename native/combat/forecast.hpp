#pragma once
#include "contact.hpp"
namespace misura {
// Where a planned stroke would take the blade, using the same pose the arm
// would aim for. It works on a copy, so asking never changes the duel. The
// opponent is taken where they stand now. They may well have moved.
struct Forecast{
 static constexpr int steps=24;
 std::array<V,steps+1> tip,root;
 int hit=-1,part=-1; // First sample that meets the opponent, and the region.
 bool blocked=false;
 V point;
};
inline Forecast forecast(Fighter f,const Fighter& other,double x0,double y0,double x1,double y1,double reach,bool bound){
 Forecast out;
 // From the opposing blade to this one. Start from where the swords really
 // are. Pressed together, the aim can already lie beyond the other blade.
 auto held=distance(shape(f.rig.joints,steel),shape(other.rig.joints,steel));
 V side=held.a-held.b;
 for(int k=0;k<=Forecast::steps;k++){
  double u=double(k)/Forecast::steps;
  f.x=clamp(x0+(x1-x0)*u,-1.,1.);f.y=clamp(y0+(y1-y0)*u,-1.,1.);
  f.extension=reach*u;f.draw=0;
  Pose p=f.desired();
  out.tip[k]=p.at({0,0,f.weapon().point});out.root[k]=p.at({0,0,f.weapon().guard});
  if(out.hit>=0)continue;
  Shape blade{out.root[k],out.tip[k],surfaces[steel].r};
  // Blades are thin enough to change sides between two samples. Then the
  // stroke ends on steel, before the body behind it.
  if(other.dynamics.attached){
   auto g=distance(blade,shape(other.rig.joints,steel));
   V now=g.a-g.b;
   bool crossed=side.dot(now)<0.&&g.d<.09;
   // Already pressed together. Only a stroke that leaves the bind is free.
   if(bound&&k==Forecast::steps/2&&g.d<.02)crossed=true;
   side=now;
   if(crossed){out.hit=k;out.blocked=true;out.point=g.b;continue;}
  }
  double nearest=-.008; // Leave out touches too slight to count on.
  for(int i=0;i<steel;i++){
   if(other.gone(i))continue;
   auto g=distance(blade,shape(other.rig.joints,i));
   if(g.d<nearest){nearest=g.d;out.hit=k;out.point=g.b;out.part=region(i);}
  }
 }
 return out;
}
}
