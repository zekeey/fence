#pragma once
#include "results.hpp"
#include "../combat/contact.hpp"
namespace misura {
// The game uses a unitless contact grade and vitality points. Surface
// contact has to be confirmed by the solver before this is ever called.
inline Damage assess(Impact& hit,double vitality,double condition,bool armour){
 int part=hit.region;
 bool limb=part>=2;
 bool covered=armour&&part!=1;
 double grade=hit.quality;
 hit.extra=hit.allowance=hit.rate=0.;
 hit.disabled=false;
 if(hit.endpoint&&core_sensor(hit.bone,hit.along)){
  hit.kind=Injury::Critical;
  hit.amount=vitality;
  return {vitality,part,0.,0.};
 }
 if(hit.kind==Injury::Scratch){
  // A surface mark cannot start blood loss, disable a limb or be the
  // cause of death, including when the recipient is already below 1 VP.
  hit.amount=min(covered?1.:2.,max(0.,std::floor(vitality-1.)));
  return {hit.amount,part,0.,0.};
 }
 if(covered)hit.amount=std::ceil(hit.amount*.72);
 double wear=hit.amount*2.8;
 if(limb){
  if(grade>=(covered?.88:.68))wear=100.;
  hit.disabled=condition>0.&&wear>=condition;
 }
 if(hit.kind==Injury::Point){
  // This allowance is smaller than the collider radius. Contact
  // remains solid on every other link and on the rest of the segment.
  hit.allowance=surfaces[hit.bone].r*(.27+.24*grade);
  double opened=hit.amount*(.045+.025*grade);
  hit.rate=opened*.25;
  hit.extra=opened-hit.rate;
 }else{
  hit.rate=hit.amount*(.012+.016*grade);
 }
 return {hit.amount,part,wear,hit.rate};
}

struct Opening{
 int tick=-1,id=0,part=0,duration=0;
 double increase=0,depth=0;
};

inline void engage(Fighter& f,const Impact& hit,int tick){
 if(hit.kind!=Injury::Point)return;
 f.engagement={hit.bone,hit.id,tick,hit.allowance,0.,0.,hit.extra};
}

// Inspect the full segment even while the contact solver uses a shortened
// one for this link. The end must clear the wound before the extra loss
// begins. A different contact elsewhere on the body cannot keep it closed.
inline void separation(Fighter& holder,const Fighter& other,Opening& last,
                       double& loss,int tick,bool live){
 auto& e=holder.engagement;
 if(!e.active())return;
 Shape full=shape(holder.rig.joints,steel);
 Shape link=shape(other.rig.joints,e.link);
 double end=distance({full.b,full.b,full.r},link).d;
 e.depth=max(0.,-end);
 e.peak=max(e.peak,e.depth);
 if(end<=.0015||distance(full,link).d<-.000001)return;
 if(live&&e.peak>.0001){
  loss+=e.extra;
  last={tick,e.id,region(e.link),tick-e.start,e.extra,e.peak};
 }
 e={};
}
}
