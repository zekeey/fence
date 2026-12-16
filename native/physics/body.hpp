#pragma once
#include "../combat/contact.hpp"
namespace misura::physics {
// Kilograms and metres. Shared endpoints are ball joints. Rigid struts,
// cross braces and joint stops remain active even without muscle power.
constexpr double kg[N]={13,16,3,2.1,1.2,5,5,1.45,3,2.1,1.2,5,5,1.45,5,.75,.75,.47,.44,.17,.17};
constexpr double radius[N]={.144,.144,.096,.079,.069,.112,.095,.066,.096,.079,.069,.112,.095,.066,.112,.054,.054,.033,.014,.016,.016};
constexpr int feet[]={7,13,15,16};
struct BodyState{
 Fighter&f;
 Dynamics&d;
 Points&x;
 Points&v;
 Points old{},goal{};
 double mass[N],inv[N],total=0;
 double floor_impulse=0;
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
  if(!alive){
   d.limp=true;
   if(d.attached)d.opening=true;
   d.attached=false;
  }
  // Opening a hand cannot impart an impulse. Avoid solving the initial
  // overlap between the enclosing palm and its handle as a fresh collision.
  if(d.opening){
   bool clear=true;
   for(int a:{3,5,10,11})for(int b:{17,18,19})if(distance(shape(x,a),shape(x,b)).d<=.001)clear=false;
   if(clear)d.opening=false;
  }
  if(d.stunned>0)--d.stunned;
  bool collapsed=x[0].y<.6||x[1].y<.91;
  if(collapsed)d.down=true;
  if(x[0].y>.882&&x[1].y>1.21&&d.control>.8&&d.velocity_cm.y<.62)d.down=false;
  double lean=planar(x[1]-x[0]).len();
  V base=(x[7]+x[13])*.5;
  double outside=planar(d.centre-base).len();
  d.balance=clamp(1.-max(0.,outside-.145)*2.2-max(0.,lean-.16)*2.9,0.,1.);
  // Flex the legs to find support underneath the pelvis. Shorten the
  // desired stance as upward speed rises to avoid springing off the floor.
  double rise=clamp(x[0].y+.065-.117*max(0.,d.velocity_cm.y),.33,.926);
  d.crouch=(d.down||d.control<.99||d.crouch>.01)?.926-rise:move_to(d.crouch,0.,.002);
  if(d.limp)d.control=0;
  else if(d.stunned)d.control=0;
  else d.control=move_to(d.control,1.,dt*(d.down?1.15:3.8));
  if(d.control<.82||d.down)d.wish={};
  double speed=max(planar(d.velocity_cm).len(),d.wish.len());
  double gait=d.down?0.:clamp(speed/1.24,0.,1.);
  d.gait=move_to(d.gait,gait,dt*6.);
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
   V offset=mean(goal)-d.centre;
   V sum{};
   for(int a=0;a<N;a++){
    if(a>=Butt&&!d.attached)continue;
    bool shoe=a==7||a==13||a==15||a==16;
    bool wrist=a==4||a==10||a>=Butt;
    double rate=shoe?52.:wrist?56.:a==3||a==9?39.:44.;
    if(f.heavy&&a>=Butt)rate*=.80;
    V error=goal[a]-x[a]-offset;
    if(shoe)error.y-=.031;
    V relative=v[a]-d.velocity_cm;
    V drive=error*(rate*rate)-relative*(rate*1.66);
    double limit=shoe?340.:a>=Butt?460.:wrist?290.:180.;
    accel[a]=drive.limited(limit)*d.control;
    sum=sum+accel[a]*mass[a];
   }
   double carried=d.attached?total:total-mass[Butt]-mass[Tip]-mass[GuardR]-mass[GuardL];
   for(int a=0;a<(d.attached?N:Butt);a++)accel[a]=accel[a]-sum/carried;
   // The motor pushes backwards through loaded soles. Ground friction
   // supplies the only net drive. A foot in the air supplies no traction.
   if(d.support>0&&!d.down){
    V desired=planar(d.wish-d.velocity_cm);
    V push=desired.limited(1.1)*(carried*11.*d.control);
    for(int a:feet)if(x[a].y<=radius[a]+.003)
     accel[a]=accel[a]-push*(inv[a]/d.support);
    for(int a=0;a<(d.attached?N:Butt);a++)accel[a]=accel[a]+push/carried;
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
   for(int i:{0,1}){
    double hold=clamp(1.35+2.65*(i?-f.grip:f.grip),0.,1.);
    if(hold<=0)continue;
    int a=4+i*6;
    double t=palm_at(f.grip,i),l=1.-t;
    V err=x[a]-mix(x[Butt],x[Tip],t);
    // Only latch the receiving palm once within reach. Bound the approach
    // impulse during a handover instead of snapping two hands together.
    double reach=(i?-f.grip:f.grip)<.56?.00035:.003;
    V q=err.limited(reach)*(hold/(inv[a]+l*l*inv[Butt]+t*t*inv[Tip]));
    x[a]=x[a]-q*inv[a];x[Butt]=x[Butt]+q*(l*inv[Butt]);x[Tip]=x[Tip]+q*(t*inv[Tip]);
   }
  }
  rod();
 }
 void ground(){
  for(int a=0;a<N;a++){
   double penetration=radius[a]-x[a].y;
   if(penetration>0){
    if(a<Butt)floor_impulse+=penetration*mass[a];
    V slip=planar(x[a]-old[a]);
    x[a]=x[a]+up*penetration-slip.limited(penetration*(a>=Butt?.47:.92));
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
};
}
