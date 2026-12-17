#pragma once
#include "../combat/contact.hpp"
namespace misura::physics {
// Kilograms and metres. Shared endpoints are ball joints. Rigid struts,
// cross braces and joint stops remain active even without muscle power.
constexpr double kg[N]={13,16,3,2.1,1.2,5,5,1.45,3,2.1,1.2,5,5,1.45,5,.75,.75,.47,.44,.17,.17};
constexpr double radius[N]={.144,.144,.096,.079,.069,.112,.095,.066,.096,.079,.069,.112,.095,.066,.112,.054,.054,.033,.014,.016,.016};
constexpr int feet[]={7,13,15,16};
constexpr int release_ticks=48;
struct BodyState{
 Fighter&f;
 Dynamics&d;
 Points&x;
 Points&v;
 Points old{},goal{};
 double mass[N],inv[N],total=0;
 double floor_impulse=0;
 std::array<double,4> soles{};
 std::array<double,2> underfoot{};
 void load_foot(Surface s,double t,double normal,double impulse){
  // A supporting contact under the sole can lift the foot. A sideways
  // knock against the shin should not pull a planted foot off the floor.
  if(normal<=.5)return;
  for(int i:{0,1}){
   if(s.b==Toe+i)underfoot[i]+=impulse;
   if(s.b==feet[i])underfoot[i]+=t*impulse;
  }
 }
 explicit BodyState(Fighter&player):f(player),d(f.dynamics),x(f.rig.joints),v(d.velocity){
  for(int a=0;a<N;a++){
   mass[a]=kg[a]*(a>=Butt?(f.heavy?1.6:1.):(a<=Chest&&f.armour?1.15:1.));
   inv[a]=1./mass[a];total+=mass[a];
  }
 }
 V mean(const Points&q)const{
  V sum{};
  for(int a=0;a<Butt;a++)sum=sum+q[a]*mass[a];
  return sum/(total-mass[Butt]-mass[Tip]-mass[GuardL]-mass[GuardR]);
 }
 void measure(){
  axes(f.rig);
  d.centre=mean(x);d.velocity_cm=mean(v);
  d.support=0;
  for(int a:feet)if(x[a].y<=radius[a]+.003)++d.support;
  f.pos=x[0]-up*.926;
  f.vel=d.velocity_cm;
  f.actual=orientation(x,f.face);
 }
 void prepare(bool alive){
  if(d.opening>0)--d.opening;
  if(!alive){
   d.limp=true;
   if(d.attached)d.opening=release_ticks;
   d.attached=false;
  }
  if(d.stunned>0)--d.stunned;
  bool collapsed=x[0].y<.6||x[1].y<.91;
  if(collapsed)d.down=true;
  double lean=planar(x[1]-x[0]).len();
  V base=(x[7]+x[13])*.5;
  double outside=planar(d.centre-base).len();
  d.balance=clamp(1.-max(0.,outside-.145)*2.2-max(0.,lean-.16)*2.9,0.,1.);
  // Flex the legs to find support underneath the pelvis. Shorten the
  // desired stance as upward speed rises to avoid springing off the floor.
  double rise=clamp(x[0].y+.065-.117*max(0.,d.velocity_cm.y),.33,.926);
  d.crouch=(d.down||d.control<.99||d.crouch>.01)?.926-rise:move_to(d.crouch,0.,.002);
  if(f.leg_loss()==2){d.down=true;d.control=0;}
  else if(d.limp)d.control=0;
  else if(d.stunned)d.control=0;
  else d.control=move_to(d.control,1.,dt*(d.down?1.15:3.8));
  // The step target takes time to turn, accelerate and brake. It never
  // writes body velocity. Regain footing at the actual speed after a fall.
  if(d.control<.82||d.down){d.wish={};d.pace={};}
  else if(d.sole_load>0){
   bool braking=d.wish.dot(d.pace)<d.pace.sq();
   double rate=f.act==Lunge?tune.lunge_accel:braking?13.:10.;
   V change=d.wish-d.pace;
   d.pace=d.pace+change.limited(rate*dt*d.control);
  }else if(!d.support)d.pace=planar(d.velocity_cm).limited(1.8);
  double speed=max(planar(d.velocity_cm).len()*.78,d.pace.len());
  // Begin the cycle with the leading foot already ahead in the stance.
  if(d.gait<.02&&d.wish.sq()>.2)d.phase=d.wish.dot(f.front())>.1?2.6:0.;
  // Finish the swing early if the supporting leg has been lifted.
  // The other foot can then reach the floor without adding a net force.
  double gait=d.down||!d.support?0.:clamp(speed/1.24,0.,1.);
  d.gait=move_to(d.gait,gait,dt*(d.support?6.:12.));
  d.phase+=(4.8+min(2.65,speed)*3.45)*dt*min(1.,d.gait*5.);
  f.request=f.desired();
  goal=targets(f);
 }
 // Servo forces are internal. The mass-weighted reaction on the rest of
 // the chain cancels their sum, including when airborne or falling.
 void integrate(double h){
  old=x;
  Points accel{};
  if(d.control>0){
   // Ease off as the body rises. A braced knee can otherwise launch the
   // whole figure before the soles take the load. Momentum stays intact.
   double effort=d.control;
   if(d.down)effort*=1.-.9*smooth((d.velocity_cm.y-.40)/.42);
   V offset=mean(goal)-d.centre;
   V sum{};
   for(int a=0;a<N;a++){
    if(a>=Butt&&!d.attached)continue;
    bool shoe=a==7||a==13||a==15||a==16;
    bool wrist=a==4||a==10||a>=Butt;
    double rate=shoe?52.:wrist?56.:a==3||a==9?39.:44.;
    bool driving=d.attached&&(a>=Butt||a==4+6*d.holding||a==3+6*d.holding);
    if(driving)rate*=1.-(1.-tune.attack_rate)*f.effort_blend;
    if(f.heavy&&a>=Butt)rate*=.80;
    V error=goal[a]-x[a]-offset;
    if(shoe){
     error.y-=.031-.052*d.velocity_cm.y;
     // A heel can lose its load just before the other foot completes
     // a swing. Reach down with the toes as the stance extends. If both
     // soles unload, bring the other foot back too. The reaction stays
     // internal and the usual acceleration limit still applies.
     if(!d.down&&d.control>.82&&d.support<4){
      double gap=x[a].y-radius[a];
      bool reach=d.sole_load==0;
      if(a>=Toe&&x[0].y>.926){
       int ankle=feet[a-Toe];
       double heel=x[ankle].y-radius[ankle];
       if(heel<.003&&gap-heel>.018)reach=true;
      }
      if(reach)error.y=min(error.y,-gap-.070);
     }
    }
    V relative=v[a]-d.velocity_cm;
    V drive=error*(rate*rate)-relative*(rate*1.66);
    // Limit sustained effort at the extremities. With a rigid grip, driving
    // every object mass at full strength can suspend the entire body.
    double limit=shoe?340.:a>=Butt?150./(f.heavy?1.6:1.):wrist?155.:180.;
    if(driving)limit*=1.-(1.-tune.attack_drive)*f.effort_blend;
    accel[a]=drive.limited(limit)*effort;
    sum=sum+accel[a]*mass[a];
   }
   double carried=d.attached?total:total-mass[Butt]-mass[Tip]-mass[GuardR]-mass[GuardL];
   for(int a=0;a<(d.attached?N:Butt);a++)accel[a]=accel[a]-sum/carried;
   // The motor pushes backwards through loaded soles. Ground friction
   // supplies the only net drive. A foot in the air supplies no traction.
   if(d.support>0&&d.sole_load>0&&!d.down){
    V desired=planar(mix(d.pace,d.wish,.55)-d.velocity_cm);
    V push=(desired*(carried*15.*d.control)).limited(min(carried*(f.act==Lunge&&f.return_tick<0?tune.lunge_push:10.),d.sole_load));
    V reaction{};
    for(int k=0;k<4;k++){
     int a=feet[k];
     if(x[a].y>radius[a]+.003||d.foot_load[k]==0)continue;
     V change=push*(d.foot_load[k]/d.sole_load);
     accel[a]=accel[a]-change*inv[a];
     reaction=reaction+change;
    }
    for(int a=0;a<(d.attached?N:Butt);a++)accel[a]=accel[a]+reaction/carried;
   }
  }
  for(int a=0;a<N;a++){
   v[a]=v[a]+(accel[a]-up*gravity)*h;
   x[a]=x[a]+v[a]*h;
  }
 }
 void strut(int a,int b,double target,double stiffness=1.){
  V line=x[b]-x[a];double len=line.len();
  if(len<1e-9)return;
  V corr=line*((len-target)*stiffness/(len*(inv[a]+inv[b])));
  x[a]=x[a]+corr*inv[a];x[b]=x[b]-corr*inv[b];
 }
 void stop(int a,int b,double low,double high,double stiffness=1.){
  double dist=(x[b]-x[a]).len();
  if(dist<low||dist>high)strut(a,b,clamp(dist,low,high),stiffness);
 }
 void rod(){
  // Rigid cross piece, perpendicular to the shaft. Correct the midpoint
  // with the inverse masses of all four endpoints.
  strut(Butt,Tip,length);
  strut(GuardR,GuardL,.286);
  V side=x[GuardR]-x[GuardL],axis=x[Tip]-x[Butt];
  double e=side.dot(axis)/((inv[GuardR]+inv[GuardL])*axis.sq()+(inv[Butt]+inv[Tip])*side.sq()+1e-12);
  x[GuardR]=x[GuardR]-axis*(e*inv[GuardR]);
  x[GuardL]=x[GuardL]+axis*(e*inv[GuardL]);
  x[Tip]=x[Tip]-side*(e*inv[Tip]);x[Butt]=x[Butt]+side*(e*inv[Butt]);
  double t=guard_at,l=1-t;
  V gap=(x[GuardR]+x[GuardL])*.5-mix(x[Butt],x[Tip],t);
  V q=gap/(.25*(inv[GuardR]+inv[GuardL])+l*l*inv[Butt]+t*t*inv[Tip]);
  for(int a:{GuardR,GuardL})x[a]=x[a]-q*(.5*inv[a]);
  x[Butt]=x[Butt]+q*(l*inv[Butt]);x[Tip]=x[Tip]+q*(t*inv[Tip]);
 }
 void joints(){
  strut(0,1,.434);strut(2,8,.386);strut(5,11,.204);
  strut(1,Head,.268);
  for(int i:{0,1}){
   int b=2+i*6;
   strut(1,b,.193);strut(0,b+3,.102);
   strut(0,b,.475);strut(1,b+3,.446);
   stop(b,b+3,.421,.469);
   stop(Head,b,.288,.364);
   strut(b,b+1,.338);strut(b+1,b+2,.319);
   stop(b,b+2,.195,.654);
   strut(b+3,b+4,.459);strut(b+4,b+5,.454);
   stop(b+3,b+5,.27,.906);
   strut(b+5,Toe+i,.170);
   stop(b+4,Toe+i,.384,.568);
   stop(0,b+4,.403,.556);stop(1,b+1,.255,.515);
   stop(1,b+4,.315,.921);
  }
  stop(6,12,.186,1.025);stop(Head,0,.604,.701);
  if(d.attached){
   int a=4+d.holding*6;
   double t=palm_at(f.grip,d.holding),l=1.-t;
   V err=x[a]-mix(x[Butt],x[Tip],t);
   // The latch is already closed. Use the full constraint so pressure
   // cannot ratchet the handle out of the hand on consecutive ticks.
   V q=err/(inv[a]+l*l*inv[Butt]+t*t*inv[Tip]);
   x[a]=x[a]-q*inv[a];x[Butt]=x[Butt]+q*(l*inv[Butt]);x[Tip]=x[Tip]+q*(t*inv[Tip]);
  }
  rod();
 }
 bool strained()const{
  // About 1.5 mm of stretch. Compare squared lengths to keep the
  // common case cheap when the first ten passes have converged.
  constexpr double tolerance=.0015;
  auto off=[&](int a,int b,double target){
   return std::abs((x[b]-x[a]).sq()-target*target)>2.*target*tolerance;
  };
  if(d.attached&&(x[4+6*d.holding]-mix(x[Butt],x[Tip],palm_at(f.grip,d.holding))).sq()>tolerance*tolerance)return true;
  if(off(Butt,Tip,length)||off(GuardR,GuardL,.286)||off(0,1,.434))return true;
  for(int k:{2,8})if(off(k,k+1,.338)||off(k+1,k+2,.319)||off(k+3,k+4,.459)||off(k+4,k+5,.454))return true;
  return false;
 }
 void ground(bool friction=true){
  for(int a=0;a<N;a++){
   double penetration=radius[a]-x[a].y;
   if(penetration>0){
    if(a<Butt)floor_impulse+=penetration*mass[a];
    for(int k=0;k<4;k++)if(a==feet[k])soles[k]+=penetration*mass[a];
    V slip=planar(x[a]-old[a]);
    x[a]=x[a]+up*penetration;
    if(friction)x[a]=x[a]-slip.limited(penetration*(a>=Butt?.47:.92));
   }
   // Circular inside face of the courtyard boundary.
   V radial=planar(x[a]);
   double wall=6.08-radius[a];
   if(radial.sq()>wall*wall)x[a]=x[a]-radial+radial.limited(wall);
  }
 }
 void finish(double h){
  for(int a=0;a<N;a++)v[a]=(x[a]-old[a])/h;
  f.stride+=planar(x[0]-old[0]).len();
  measure();
 }
 void complete(double h){
  d.load=floor_impulse/(h*dt);
  d.sole_load=0;
  for(int k=0;k<4;k++){
   d.foot_load[k]=soles[k]/(h*dt);
   d.sole_load+=d.foot_load[k];
  }
  // Ease the knee over an obstruction, then relax over 125 ms.
  // These loads never count as floor traction or a planted stance.
  for(int i:{0,1}){
   double load=underfoot[i]/(h*dt);
   double contact=clamp((load/(total*gravity)-.08)/.30,0.,1.);
   d.knee_flex[i]=max(contact,d.knee_flex[i]-dt*8.);
  }
  d.planted=d.support&&d.sole_load>total*gravity*.12?min(6,d.planted+1):0;
  if(d.down&&d.planted>=6&&x[0].y>.882&&x[1].y>1.21&&d.control>.8&&
     !d.limp&&!d.stunned&&std::abs(d.velocity_cm.y)<.62)d.down=false;
 }
};
}
