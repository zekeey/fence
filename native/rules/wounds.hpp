#pragma once
#include "results.hpp"
#include "../combat/contact.hpp"
namespace misura {
// The game uses a unitless contact grade and vitality points. Surface
// contact has to be confirmed by the solver before this is ever called.
// No single event ends a duel. The worst wounds start a heavy loss and
// the figure weakens until it runs out.
inline Damage assess(Impact& hit,double vitality,double condition,bool armour){
 int part=hit.region;
 bool limb=part>=2,head=part==1;
 bool covered=armour&&!head;
 double grade=hit.quality;
 hit.extra=hit.rate=0.;
 hit.disabled=false;
 double spare=max(0.,vitality-1.);
 if(hit.kind==Injury::Scratch){
  // A surface mark cannot start blood loss or weaken a limb.
  hit.amount=min(covered?1.:2.,std::floor(spare));
  return {hit.amount,part,0.,0.};
 }
 if(covered)hit.amount=std::ceil(hit.amount*.72);
 double wear=0;
 if(hit.kind==Injury::Cut){
  wear=limb?24.+46.*grade:head?18.+26.*grade:9.+14.*grade;
  hit.rate=(limb?.07+.18*grade:.11+.30*grade)*(covered?.72:1.);
 }else{
  bool core=hit.kind==Injury::Critical;
  hit.amount=std::round(hit.amount*(core?1.15:limb?.55:.8));
  wear=limb?14.:core?16.:7.;
  // While the blade stays in, it holds back most of the loss.
  hit.rate=head?1.10:core?.65:limb?.07:.16;
  hit.extra=head?2.0:core?1.65:limb?.29:.56;
 }
 hit.amount=min(hit.amount,spare);
 hit.disabled=limb&&condition>0.&&wear>=condition;
 return {hit.amount,part,wear,hit.rate};
}

struct Opening{
 int tick=-1,id=0,part=0,duration=0;
 double increase=0,depth=0,chord=0;
 bool through=false;
};

// The solver has already let the point in. Attach the scored event.
inline void engage(Fighter& f,const Impact& hit,int tick){
 for(auto& e:f.passages)if(e.part==hit.region&&!e.id){
  e.id=hit.id;e.start=tick;e.extra=hit.extra;
  e.core=hit.kind==Injury::Critical;
 }
}

// Measure each passage. Going deeper keeps weakening the region. The
// wound opens once, when the whole blade has left it. Report at most one
// opening per tick so every change has its own place on the timeline.
inline void separation(Fighter& holder,const Fighter& other,Opening& last,
                       double& loss,double* condition,int tick,bool live){
 bool reported=false;
 for(auto& e:holder.passages){
  if(!e.active())continue;
  Span s=passage(holder.rig.joints,other.rig.joints,e.part);
  if(s.link>=0){
   e.link=s.link;e.depth=(1.-s.from)*length;
   double gain=max(0.,min(e.depth,s.size())-e.peak);
   e.peak+=gain;
   e.through=e.through||s.through();
   e.chord=max(e.chord,s.size());
   if(live&&gain>0.){
    double full=2.*surfaces[s.link].r;
    double harm=e.part==1?85.:e.part>=2?44.:e.core?52.:20.;
    condition[e.part]=max(0.,condition[e.part]-harm*gain/full);
   }
   continue;
  }
  e.depth=0;
  if(reported)continue;
  if(live&&e.id&&e.peak>.0001){
   double full=2.*surfaces[e.link].r;
   double more=e.extra*(.30+.70*min(1.,e.peak/full));
   loss+=more;
   last={tick,e.id,e.part,tick-e.start,more,e.peak,e.chord,e.through};
   reported=true;
  }
  holder.closed[e.part]=36;
  e={};
 }
}

// Strength drains towards what each wound allows, never at once. Damage
// also reaches the neighbours. A torso wound weakens every limb, and an
// arm or leg wound slightly weakens the side it hangs from.
inline void wither(Score& score,int i){
 auto& c=score.condition[i];auto& now=score.function[i];
 for(int part=0;part<6;part++){
  double limit=c[part];
  auto share=[&](int from,double weight){limit=min(limit,100.-weight*(100.-c[from]));};
  if(part!=0)share(0,part==1?.12:.34);
  if(part!=1)share(1,.42);
  if(part==0)for(int k=2;k<6;k++)share(k,.14);
  if(part==4||part==5)share(9-part,.16);
  if(part==2||part==3)share(5-part,.10);
  double rate=tune.fade*(now[part]-limit>45.?1.35:1.)*dt;
  now[part]=now[part]>limit?max(limit,now[part]-rate):now[part];
 }
}
inline void weaken(Fighter& f,const Score& score,int i){
 // Blood loss saps the whole figure, mostly near the end.
 double vital=.50+.50*smooth(score.hp[i]/42.);
 for(int part=0;part<6;part++)f.strength[part]=vital*score.function[i][part]/100.;
}
}
