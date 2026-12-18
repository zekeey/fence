#pragma once
#include "contact.hpp"
namespace misura {
// Simple volumes fixed to the moving skeleton. They never collide and are
// never drawn. They are only looked at while a blade is inside the torso,
// the neck or the head. Listed with the most serious first.
enum OrganId{
 Brain,HighCord,Heart,LowCord,Aorta,CarotidR,CarotidL,Cava,BackCord,Airway,
 LungR,LungL,Liver,Spleen,KidneyR,KidneyL,Stomach,Nerves,Bowel,Organs
};
inline constexpr const char* organ_names[]={"brain","upper spine","heart","lower neck cord","aorta","right carotid",
 "left carotid","vena cava","chest cord","airway","right lung","left lung","liver","spleen","right kidney","left kidney","stomach","lumbar nerves","bowel"};
enum class Part{Torso,Neck,Head};
struct Organ{
 Part part;
 // Centre and half sizes in metres. x to the figure's right, y up the
 // spine from the hips, the base of the neck or the middle of the head, z forward.
 V at,half;
 bool tube;     // An upright elliptical cylinder instead of an ellipsoid.
 double full;   // Length of blade inside that ruins it completely.
 double bleed;  // Vitality lost per second once ruined and open.
 double pain;
};
// An adult 1.74 m tall, like the figure. Heights follow surface landmarks:
// the notch above the breastbone at 1.42 m, its lower end at 1.24, the
// first lumbar vertebra at 1.16 and the navel at 1.06. Depths are stretched
// by a fifth because the figure's chest is rounder than a real one.
inline constexpr std::array<Organ,Organs> organs{{
 {Part::Head, { .000, .030,-.008},{.064,.056,.079},false,.050,20.00,1.00},
 {Part::Neck, { .000, .165,-.027},{.008,.060,.007},true, .007,14.00,1.00},
 {Part::Torso,{-.016, .350, .060},{.050,.061,.045},false,.040,5.00,0.90},
 {Part::Neck, { .000, .060,-.030},{.008,.045,.007},true, .007,0.35,0.90},
 {Part::Torso,{-.011, .285,-.015},{.011,.150,.011},true, .014,6.00,0.70},
 {Part::Neck, { .028, .120, .006},{.011,.060,.010},true, .012,4.60,0.40},
 {Part::Neck, {-.028, .120, .006},{.011,.060,.010},true, .012,4.60,0.40},
 {Part::Torso,{ .016, .265,-.009},{.012,.135,.011},true, .014,3.60,0.65},
 {Part::Torso,{ .000, .335,-.085},{.008,.105,.007},true, .007,0.25,0.90},
 {Part::Neck, { .000, .105, .036},{.011,.070,.011},true, .014,0.90,0.60},
 {Part::Torso,{ .070, .375,-.006},{.054,.122,.100},false,.110,0.75,0.75},
 {Part::Torso,{-.077, .375,-.010},{.047,.122,.096},false,.110,0.72,0.75},
 {Part::Torso,{ .050, .262, .020},{.078,.058,.086},false,.090,1.60,0.95},
 {Part::Torso,{-.098, .262,-.052},{.021,.050,.035},false,.035,1.40,0.90},
 {Part::Torso,{ .062, .205,-.064},{.026,.055,.023},false,.035,1.10,1.00},
 {Part::Torso,{-.062, .218,-.064},{.026,.055,.023},false,.035,1.10,1.00},
 {Part::Torso,{-.050, .232, .036},{.047,.058,.045},false,.065,0.65,0.95},
 {Part::Torso,{ .000, .140,-.080},{.011,.090,.008},true, .012,0.20,0.90},
 {Part::Torso,{ .000, .090, .034},{.104,.092,.084},false,.140,0.45,0.80},
}};

// Half the width of the blade, so far behind its point.
inline double half_width(double behind){
 return behind<.057?behind*.102:behind<.137?.0058+(behind-.057)*.0425:
        min(.0165,.0092+(behind-.137)*.0110);
}
// The skeleton's own directions. The shoulders can turn against the hips,
// so organs in between turn part of the way.
struct Anatomy{
 V hips,top,low,high,chest,neck,head,wide;
 explicit Anatomy(const Points& x){
  auto across=[](V v,V along){return (v-along*v.dot(along)).unit();};
  hips=x[Pelvis];chest=x[Chest];head=x[Head];
  top=(chest-hips).unit();neck=(head-chest).unit();
  low=across(x[5]-x[11],top);high=across(x[2]-x[8],top);wide=across(x[2]-x[8],neck);
 }
 // Longest cut the blade makes in one organ. Its middle and both edges are
 // straight lines, so each is the root of one quadratic.
 double cut(const Organ& o,V tip,V axis,V edge,double size=length)const{
  V origin=o.part==Part::Torso?hips:o.part==Part::Neck?chest:head;
  V y=o.part==Part::Torso?top:neck;
  V x=wide;
  if(o.part==Part::Torso){
   x=mix(low,high,clamp(o.at.y/.434,0.,1.));x=(x-y*x.dot(y)).unit();
  }
  V z=y.cross(x);
  auto local=[&](V v){return V{v.dot(x)/o.half.x,v.dot(y)/o.half.y,v.dot(z)/o.half.z};};
  V p=local(tip-origin);
  p=p-V{o.at.x/o.half.x,o.at.y/o.half.y,o.at.z/o.half.z};
  V d=local(axis*(-1.)),side=local(edge);
  // Distance behind the point where the blade comes closest.
  double behind=max(0.,(tip-origin-x*o.at.x-y*o.at.y-z*o.at.z).dot(axis));
  double w=half_width(behind),best=0.;
  for(double k:{0.,w,-w}){
   V q=p+side*k;
   double from=0.,to=size*(1.-guard_at);
   if(o.tube){
    // Keep to the part of the line between the two ends of the tube.
    if(std::abs(d.y)<1e-9){if(std::abs(q.y)>1.)continue;}
    else{
     double a=(-1.-q.y)/d.y,b=(1.-q.y)/d.y;
     from=max(from,min(a,b));to=min(to,max(a,b));
    }
   }
   double dy=o.tube?0.:d.y,qy=o.tube?0.:q.y;
   double a=d.x*d.x+dy*dy+d.z*d.z,b=q.x*d.x+qy*dy+q.z*d.z,c=q.x*q.x+qy*qy+q.z*q.z-1.;
   if(a<1e-9){if(c>0.)continue;}
   else{
    double root=b*b-a*c;
    if(root<=0.)continue;
    root=std::sqrt(root);
    from=max(from,(-b-root)/a);to=min(to,(-b+root)/a);
   }
   best=max(best,to-from);
  }
  return best;
 }
};
}
