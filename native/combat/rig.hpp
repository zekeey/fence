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
inline double palm_at(double grip,int side,const Weapon& w=armoury[0]){
 double shift=w.slide*(1.-smooth((std::abs(grip)-.53)/.46));
 return grip_at+(side?-shift:shift)/w.length;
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
 // As weight transfers between feet, let the knees take up 125 ms of
 // excess upward travel. Only the motor targets change.
 double compression=!d.down&&d.support&&d.control>.95?clamp(.125*(d.velocity_cm.y-.24),0.,.085):0.;
 double lean=.06+f.extension*.21+f.lean*.06-.03*f.draw+.22*d.crouch;
 // A shaken figure rolls through the hips while the feet catch up.
 double roll=.075*d.shaken*std::sin(d.sway);
 lean+=.055*d.shaken*std::cos(d.sway*.73);
 // Curl around an injury, towards its side, and labour for breath.
 const auto& ill=f.vitals;
 double heave=(1.-ill.air)*std::sin(ill.breath);
 lean+=.085*ill.lung+.175*ill.belly+.07*ill.flank+.13*ill.heart+.05*ill.throat+.022*heave+.07*ill.cough;
 roll+=.075*ill.lung*ill.lung_side+.095*ill.flank*ill.flank_side-.02*ill.heart;
 lean=min(lean,.31);
 // Put the shoulders over the sword.
 if(!d.down)lean+=f.brace*(.05+.13*f.commit);
 // However much adds up, the spine only bends so far.
 lean=clamp(lean,-.20,.34);roll=clamp(roll,-.19,.19);
 if(f.stoop>0.){
  // Bend right down, towards the sword.
  V to=planar(pivot(f.rig.joints)-f.rig.joints[0]),way=(to+z*.15).limited(1.)*smooth(to.len()/.25);
  V bent=V{roll,0,lean}*(1.-smooth(f.stoop))+V{way.dot(r),0,way.dot(z)}.unit()*(.40*smooth(f.stoop));
  roll=bent.x;lean=bent.z;
 }
 j[0]=f.pos+up*.926;
 j[1]=j[0]+up*std::sqrt(.434*.434-lean*lean-roll*roll)+z*lean+r*roll;
 double turn=.23*f.grip+f.turn;
 V across=r*std::cos(turn)+z*std::sin(turn);
 j[1]=j[1]+up*(.012*heave);
 {
  // The head hangs, or tips over the wounded side.
  V tip=up*.266+z*(.032+.06*ill.belly+.05*ill.heart+.045*ill.throat+.05*ill.cough)+r*(.03*ill.lung*ill.lung_side);
  j[Head]=j[1]+tip.unit()*.268;
 }
 V travel=planar(d.pace*.55+d.velocity_cm*.45);
 V step=travel/max(.67,travel.len());
 for(int i:{0,1}){
  int k=i?-1:1,b=2+i*6;
  j[b]=j[1]+across*(.193*k);
  V free=j[1]+r*(.26*k)+z*.28-up*.103;
  double hold=clamp(1.35+2.65*k*f.grip,0.,1.);
  bool joins=f.brace>0.&&i!=d.holding&&d.attached;
  if(joins)hold=max(hold,smooth(f.brace));
  double palm=palm_at(f.grip,i,f.weapon());
  V destination=f.request.at({0,0,(palm-grip_at)*f.weapon().length});
  if((i==1&&d.holding==0&&hold>0)||joins){
   auto&x=f.rig.joints;
   destination=mix(x[Butt],x[Tip],palm);
   if(joins&&!d.paired){
    // Reach around the hand that is already there, towards the pommel.
    double far=smooth(((x[b+2]-destination).len()-.155)/.08);
    destination=destination+(r*(.13*k)-z*.03)*far;
   }
  }
  j[b+2]=mix(free,destination,hold);
  // An impaired free arm hangs beside the figure. During a handover
  // maintain the occupied palm until the other palm has arrived.
  // The free hand goes to the wound, unless it has something better to do.
  if(i!=d.holding&&f.grip*(d.holding?-1.:1.)>.8&&!f.disabled(2+i)&&f.brace<=0.){
   double spot[]={ill.lung,ill.belly,ill.flank,ill.heart,ill.throat};
   int worst=0;for(int n=1;n<5;n++)if(spot[n]>spot[worst])worst=n;
   V spine=(j[1]-j[0]).unit(),fore=(z-spine*z.dot(spine)).unit();
   V at=worst==0?j[0]+spine*.335+r*(.085*ill.lung_side)+fore*.205:
        worst==1?j[0]+spine*.125+fore*.222:
        worst==2?j[0]+spine*.20+r*(.125*ill.flank_side)+fore*.185:
        worst==3?j[0]+spine*.35-r*.02+fore*.222:
                 j[1]+spine*.10+fore*.165;
   j[b+2]=mix(j[b+2],at,smooth(spot[worst]/.6)*(f.act==Idle?1.:.75));
  }
  // Seize the blade that is being pushed in.
  if(f.resist>0.&&(i!=d.holding||!d.attached)&&!f.disabled(2+i))j[b+2]=mix(j[b+2],f.clutch,smooth(f.resist));
  if(!joins&&(!d.attached||(f.disabled(2+i)&&d.holding!=i)))
   j[b+2]=j[b]+r*(.095*k)-up*.59+z*.095;
  if(f.stoop>0.&&f.fetching&&i==f.reach_hand){
   auto& x=f.rig.joints;
   j[b+2]=mix(j[b+2],mix(x[Butt],x[Tip],palm_at(i?-1.:1.,i,f.weapon())),smooth(f.stoop*1.6));
  }
  j[b+1]=bend(j[b],j[b+2],.338,.319,r*((.44+1.25*(1.-std::abs(f.grip)))*k)-up-z*.12);
  j[b+3]=j[0]+r*(.102*k);
  double phase=d.phase+(i?pi:0.);
  double swing=max(0.,std::sin(phase));
  V foot=f.pos+r*((.157+.16*d.crouch)*k)+z*(k*.198*(1.-.60*d.gait))+up*(d.crouch+compression+.023*d.gait);
  foot=foot-step*(.16*d.gait*std::cos(phase));
  V catch_step=planar(d.velocity_cm-d.pace*(1.-.5*d.shaken)).limited(1.6)*((.048+.10*d.shaken)*swing);
  double rise=.145*d.gait*swing*(2.-swing);
  // Let the loaded knee bend and bring the other foot down to take weight.
  if(!d.down&&d.control>.6)
   rise=max(rise*(1.-d.knee_flex[1-i]),.09*d.knee_flex[i]);
  if(f.disabled(4+i))rise*=.48;
  j[b+5]=foot+catch_step+up*(ankle_height+rise);
  j[b+4]=bend(j[b+3],j[b+5],.459,.454,z+r*(.26*k));
  j[Toe+i]=j[b+5]+(z+r*(.18*k)).unit()*.169-up*.017;
  if(d.kneel>0.){
   // Thighs upright, shins back along the floor.
   double n=smooth(d.kneel);
   V knee=j[b+3]+r*(.045*k)+z*.085-up*.448;
   V heel=knee-z*.452+up*.012;
   V toe=heel-z*.10-up*.137;
   toe=heel+(toe-heel).unit()*.170;
   // The knees buckle over planted feet. Only when they are nearly down do
   // the heels come off and the shins fold back.
   double landed=n*max(smooth((.27-f.rig.joints[b+4].y)/.13),smooth((.66-f.rig.joints[0].y)/.10));
   j[b+4]=mix(j[b+4],knee,max(landed,.55*n));j[b+5]=mix(j[b+5],heel,landed);j[Toe+i]=mix(j[Toe+i],toe,landed);
  }
 }
 const Weapon& w=f.weapon();
 j[Butt]=f.request.at({0,0,-w.tail});
 j[Tip]=f.request.at({0,0,w.point});
 // At rest the edge is about 25 degrees off vertical, as in a relaxed grip.
 double across_=w.cross*std::cos(f.edge),up_=w.cross*std::sin(f.edge);
 j[GuardR]=f.request.at({across_,up_,w.guard});
 j[GuardL]=f.request.at({-across_,-up_,w.guard});
 return j;
}
// Turn a direction by the shortest rotation that takes one axis to another.
inline V carry(V value,V from,V to){
 V half=from+to;double n=half.sq();
 if(n<1e-6)return value;
 return value-half*(2.*value.dot(half)/n)+to*(2.*value.dot(from));
}
// The point on the way from one direction to another, at most so far along.
inline V toward(V from,V to,double most){
 double c=clamp(from.dot(to),-1.,1.),angle=std::acos(c);
 if(angle<=most)return to;
 V side=(to-from*c).unit();
 if(side.sq()<.5)side=from.cross(std::abs(from.y)<.9?up:V{1,0,0}).unit();
 return from*std::cos(most)+side*std::sin(most);
}
// Directions in the frame of a link, with any other vector for reference.
struct Frame3{V side,axis,back;
 V in(V d)const{return {side.dot(d),axis.dot(d),back.dot(d)};}
 V out(V d)const{return side*d.x+axis*d.y+back*d.z;}
};
inline Frame3 frame3(V axis,V ref){
 axis=axis.unit();V side=(ref-axis*ref.dot(axis)).unit();
 if(side.sq()<.5)side=axis.cross(std::abs(axis.z)<.95?V{0,0,1}:V{1,0,0}).unit();
 return {side,axis,side.cross(axis)};
}
struct Surface {int a,b; double r;};
inline constexpr std::array<Surface,20> surfaces{{
 {0,1,.144},{Head,Head,.112},{2,3,.079},{3,4,.062},{8,9,.079},{9,10,.062},
 {5,6,.095},{11,12,.095},{6,7,.066},{12,13,.066},{4,4,.069},{10,10,.069},
 {5,11,.112},{2,8,.096},{1,Head,.073},{7,15,.054},{13,16,.054},
 {Butt,Tip,.007},{GuardL,GuardR,.016},{Butt,Butt,.033}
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
inline Body body(const Fighter&f){
 Body b=body(f.rig);
 if(!f.whole())for(int k=0;k<steel;k++)if(f.gone(k))b[k]={V{0,-99.,0},V{0,-99.,0},0.};
 return b;
}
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
