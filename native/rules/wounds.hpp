#pragma once
#include "results.hpp"
#include "../combat/organs.hpp"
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
 if(hit.kind==Injury::Sever){
  // Nobody outlives the loss of the head or of half the body. A limb is
  // gone for good, but so clean a cut bleeds less than it might.
  hit.disabled=limb;
  hit.amount=limb?min(16.,spare):vitality;
  hit.rate=limb?(part>=4?.85:.60):0.;
  return {hit.amount,part,limb?100.:0.,hit.rate};
 }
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
  // A keen edge opens the same stroke deeper.
  if(hit.sharp>1.){wear*=hit.sharp;hit.rate*=hit.sharp*hit.sharp;}
 }else{
  // Only the flesh. Organs count once the blade really reaches them.
  hit.amount=std::round(hit.amount*(limb?.55:.8));
  wear=limb?14.:7.;
  // While the blade stays in, it holds back most of the loss.
  hit.rate=head?.22:limb?.07:.16;
  hit.extra=head?.60:limb?.29:.56;
 }
 hit.amount=min(hit.amount,spare);
 hit.disabled=limb&&condition>0.&&wear>=condition;
 return {hit.amount,part,wear,hit.rate};
}

struct Opening{
 int tick=-1,id=0,part=0,duration=0;
 double increase=0,depth=0,chord=0;
 bool through=false;
 int organ=-1;
 // How far the blade had worked the wound open, as in Engagement.
 bool exits=false;std::array<V,4> tear{};
};
// A frame fixed to one link, the one the marks on it follow.
struct LinkFrame{
 V o,x,y,z;
 V in(V p)const{p=p-o;return {p.dot(x),p.dot(y),p.dot(z)};}
 V out(V p)const{return o+x*p.x+y*p.y+z*p.z;}
};
inline LinkFrame link_frame(const Rig& r,int bone){
 if(bone==0)return {r.joints[0],r.across,r.top,r.forward*(-1.)};
 if(bone==1){
  V y=(r.joints[Head]-r.joints[Chest]).unit(),x=(r.across-y*r.across.dot(y)).unit();
  return {r.joints[Head],x,y,x.cross(y)};
 }
 auto seg=shape(r.joints,bone);V axis=(seg.a-seg.b).unit();
 if(axis.sq()<.1)return {seg.a,{1,0,0},{0,1,0},{0,0,1}};
 V side=axis.cross(std::abs(axis.z)<.95?V{0,0,-1}:V{1,0,0}).unit();
 return {seg.b,side,axis,side.cross(axis)};
}
// Where a blade goes into one region and where it comes out, as fractions
// of its length, whichever of the region's overlapping links it crosses.
inline bool crossing(const Points& blade_owner,const Points& body,int part,double& from,double& to){
 Shape blade=shape(blade_owner,steel);from=2;to=-1;
 for(int k=0;k<steel;k++)if(region(k)==part){
  Span s=inside(blade,shape(body,k),k);
  if(s.link>=0){from=min(from,s.from);to=max(to,s.to);}
 }
 return from<=1.;
}
// Follow where the blade crosses the skin while it is in.
inline void follow(Engagement& e,const Fighter& holder,const Fighter& other){
 double from,to;
 if(e.bone<0||!crossing(holder.rig.joints,other.rig.joints,e.part,from,to))return;
 LinkFrame lf=link_frame(other.rig,e.bone);
 Shape blade=shape(holder.rig.joints,steel);
 V in=lf.in(mix(blade.a,blade.b,from)),back=lf.in(mix(blade.a,blade.b,to));
 bool out=to<1.-1e-6;
 if(!e.marked){e.marked=true;e.tear={in,in,back,back};e.exits=out;return;}
 if((in-e.tear[0]).sq()>(e.tear[1]-e.tear[0]).sq())e.tear[1]=in;
 if(!out)return;
 if(!e.exits){e.exits=true;e.tear[2]=e.tear[3]=back;}
 else if((back-e.tear[2]).sq()>(e.tear[3]-e.tear[2]).sq())e.tear[3]=back;
}
// Loss an organ added this tick, for the player's own opponent.
struct Reached{double loss=0;int organ=-1;};

// The solver has already let the point in. Attach the scored event.
inline void engage(Fighter& f,const Impact& hit,int tick){
 for(auto& e:f.passages)if(e.part==hit.region&&!e.id){
  e.id=hit.id;e.start=tick;e.extra=hit.extra;e.bone=hit.bone;
 }
}

// Hurt one organ. `open` is the share of the loss that starts at once. The
// rest is added to `kept`, for a blade that is still in the way.
inline double harm(Fighter& other,Score& score,int i,int k,double gain,int region,double open,double& kept,Reached& now){
 auto& v=other.vitals;auto& o=organs[k];
  double before=v.harm[k];
  v.harm[k]=min(1.,before+gain/o.full);
  double part=v.harm[k]-before;
  if(part<=0.)return 0.;
  double loss=part*o.bleed*(other.armour&&o.part==Part::Torso?.72:1.);
  now.loss+=open*loss;score.bleed[i]+=open*loss;kept+=(1.-open)*loss;
  v.pain=min(1.,v.pain+part*o.pain);
  auto& limbs=score.condition[i];auto& left=score.function[i];
  limbs[region]=max(0.,limbs[region]-30.*part);
  if(v.harm[k]>=.10&&before<.10){
   if(now.organ<0||k<now.organ)now.organ=k;
   auto& d=other.dynamics;
   d.shaken=max(d.shaken,.45+.55*o.pain);
   d.stunned=max(d.stunned,int(90+190*o.pain));
  }
  // A severed cord cuts off everything below it at once. The one nerve
  // supply that keeps anyone upright at all is the brain and upper spine.
  if(v.harm[k]>=.35){
   if(k==Brain||k==HighCord)v.out=true;
   if(k==LowCord)for(int p=2;p<6;p++)limbs[p]=left[p]=0.;
   if(k==BackCord)for(int p:{4,5})limbs[p]=left[p]=0.;
   if(k==Nerves)for(int p:{4,5})limbs[p]=min(limbs[p],35.);
  }
 return part;
}
// Cut the organs along the blade. Only new length does harm, so a blade at
// rest, or drawn back through its own channel, changes nothing. A blade that
// stays in holds back most of the loss.
inline void reach(Engagement& e,const Fighter& holder,Fighter& other,Score& score,int i,Reached& now){
 const auto& x=holder.rig.joints;
 Anatomy body(other.rig.joints);
 V axis=(x[Tip]-x[Butt]).unit(),edge=(x[GuardR]-x[GuardL]).unit();
 auto& v=other.vitals;
 for(int k=0;k<Organs;k++){
  auto& o=organs[k];
  if((o.part==Part::Head)!=(e.part==1))continue;
  double cut=body.cut(o,x[Tip],axis,edge,holder.weapon().length),gain=cut-e.cuts[k];
  if(gain<=0.)continue;
  e.cuts[k]=cut;
  double part=harm(other,score,i,k,gain,e.part,.35,e.held,now);
  if(part>0.&&v.harm[k]>=.10&&(e.organ<0||k<e.organ))e.organ=k;
 }
}

// A hard cut from a keen edge goes deep enough to open what lies under the
// skin. Follow the slash inwards at a few places along the edge.
inline void slash(Impact& hit,const Fighter& holder,Fighter& other,Score& score,int i,Reached& now){
 double bite=holder.weapon().bite*smooth((hit.quality-.20)/.55)*(other.armour&&hit.region==0?.5:1.)*(hit.region==1||hit.bone==14?.6:1.);
 if(hit.kind!=Injury::Cut||hit.region>1||bite<.01)return;
 Anatomy body(other.rig.joints);
 auto& x=holder.rig.joints;
 V along=(x[Tip]-x[Butt]).unit(),in=hit.heading.unit(),point=hit.point+in*bite;
 double none=0;
 for(int k=0;k<Organs;k++){
  if((organs[k].part==Part::Head)!=(hit.region==1))continue;
  double best=0;
  for(int n=-5;n<=5;n++)best=max(best,body.cut(organs[k],point+along*(.012*n),in,along,bite/(1.-guard_at)));
  if(best<=0.)continue;
  // A slash lies across an organ and opens it more than a point would.
  harm(other,score,i,k,best*1.5,hit.region,1.,none,now);
  if(other.vitals.harm[k]>=.10&&(hit.organ<0||k<hit.organ))hit.organ=k;
 }
}
// Measure each passage. Going deeper keeps weakening the region. The
// wound opens once, when the whole blade has left it. Report at most one
// opening per tick so every change has its own place on the timeline.
inline void separation(Fighter& holder,Fighter& other,Opening& last,Reached& organ,
                       Score& score,int i,int tick,bool live){
 double* condition=score.condition[i];
 bool reported=false;
 for(auto& e:holder.passages){
  if(!e.active())continue;
  Span s=passage(holder.rig.joints,other.rig.joints,e.part);
  if(s.link>=0){
   e.link=s.link;e.depth=(1.-s.from)*s.whole;
   double gain=max(0.,min(e.depth,s.size())-e.peak);
   e.peak+=gain;
   e.through=e.through||s.through();
   e.chord=max(e.chord,s.size());
   follow(e,holder,other);
   if(live&&gain>0.){
    double full=2.*surfaces[s.link].r;
    double harm=e.part==1?40.:e.part>=2?44.:20.;
    condition[e.part]=max(0.,condition[e.part]-harm*gain/full);
    if(e.part<2)reach(e,holder,other,score,i,organ);
    // Leaning on the blade works the wound open around it.
    if(e.part==0&&holder.commit>.3&&e.held>0.){
     double more=min(e.held,.45*holder.commit*dt);
     e.held-=more;organ.loss+=more;score.bleed[i]+=more;
    }
   }
   continue;
  }
  e.depth=0;
  if(reported)continue;
  if(live&&e.id&&e.peak>.0001){
   double full=2.*surfaces[e.link].r;
   double more=e.extra*(.30+.70*min(1.,e.peak/full))+e.held;
   score.bleed[i]+=more;
   last={tick,e.id,e.part,tick-e.start,more,e.peak,e.chord,e.through,e.organ};
   last.exits=e.exits;last.tear=e.tear;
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
// Organs fail over seconds. A heart or great vessel leaves a few seconds on
// the feet, a punctured lung closes over several more, and pain fades.
inline void ail(Fighter& f,const Score& score,int i){
 auto& v=f.vitals;auto& h=v.harm;auto& d=f.dynamics;
 double pump=(1.-.95*h[Heart])*(1.-.80*h[Aorta])*(1.-.55*h[Cava])*
             (1.-.62*h[CarotidR])*(1.-.62*h[CarotidL]);
 double breath=max(.10,(1.-.50*h[LungR]-.42*h[LungL])*(1.-.75*h[Airway]));
 v.flow=move_to(v.flow,pump,.085*dt);
 v.air=move_to(v.air,breath,.065*dt);
 // The first shock fades. A dull share stays for as long as the wound does.
 double ache=0;
 for(int k=0;k<Organs;k++)ache+=h[k]*organs[k].pain;
 v.pain=max(min(.5,.45*ache),v.pain-.055*dt);
 double blood=.12+.88*smooth(score.hp[i]/50.);
 v.vigor=v.out?0.:v.flow*(.30+.70*smooth(v.air/.62))*(1.-.62*v.pain)*blood;
 // Guard what hurts. The worst of each group decides the side.
 auto ease=[&](double& now,double want){now=move_to(now,min(1.,want),1.5*dt);};
 auto side=[&](double& now,double want){now=move_to(now,want,2.5*dt);};
 double r=h[LungR],l=h[LungL],fr=max(h[Liver]*.9,h[KidneyR]),fl=max(h[Spleen],h[KidneyL]);
 ease(v.lung,1.3*max(r,l));side(v.lung_side,r+l>.05?(r-l)/max(r,l):0.);
 ease(v.belly,1.3*max(h[Stomach],h[Bowel]));
 ease(v.flank,1.3*max(fr,fl));side(v.flank_side,fr+fl>.05?(fr-fl)/max(fr,fl):0.);
 ease(v.heart,1.4*max(h[Heart],max(h[Aorta],h[Cava])));
 ease(v.throat,1.4*max(h[Airway],max(h[CarotidR],h[CarotidL])));
 // Breath comes faster and harder as the lungs fail, with fits of coughing.
 double short_=1.-v.air;
 v.breath+=dt*(5.2+9.*short_);
 double fit=std::sin(v.breath*.105);
 v.cough=max(v.lung,v.throat)>.3&&fit>.90?smooth((fit-.90)/.06)*(.5+.5*std::sin(v.breath*3.1)):0.;
 if(v.cough>.6&&!d.down)d.shaken=max(d.shaken,.20*max(v.lung,v.throat));
 // Breaking free of a blade buys a few seconds on nerve alone.
 v.clot=v.surge>0.?.40:1.;
 if(v.surge>0.){
  v.surge=max(0.,v.surge-dt);
  if(!v.out)v.vigor=max(v.vigor,.80*smooth(v.surge/1.5));
 }
 if(v.vigor<.42)v.sunk=true;
 else if(v.vigor>.56)v.sunk=false;
 if(v.vigor<.10)v.out=true;
 if(v.out&&!d.limp){
  d.limp=true;
  if(d.attached){d.attached=false;d.opening=48;}
 }
}
inline void weaken(Fighter& f,const Score& score,int i){
 // Blood loss saps the whole figure, mostly near the end.
 double vital=(.50+.50*smooth(score.hp[i]/42.))*(.45+.55*f.vitals.vigor);
 for(int part=0;part<6;part++)f.strength[part]=vital*score.function[i][part]/100.;
}
}
