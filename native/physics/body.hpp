#pragma once
#include "../combat/contact.hpp"
namespace misura::physics {
// Kilograms and metres. Shared endpoints are ball joints. Rigid struts,
// cross braces and joint stops remain active even without muscle power.
constexpr double kg[N]={13,16,3,2.1,1.2,5,5,1.45,3,2.1,1.2,5,5,1.45,5,.75,.75,.92,.66,.26,.26};
constexpr double radius[N]={.144,.144,.096,.079,.069,.112,.095,.066,.096,.079,.069,.112,.095,.066,.112,.054,.054,.033,.007,.016,.016};
constexpr int feet[]={7,13,15,16};
constexpr int release_ticks=48;
inline double mix_angle(double a,double b,double t){return a+std::remainder(b-a,2*pi)*t;}
struct BodyState{
 Fighter&f;
 Dynamics&d;
 Points&x;
 Points&v;
 Points old{},goal{};
 V aim,edge;
 double span=0; // Length of the current substep.
 double sprung[2]={},bowed=0; // Pull of a bent blade so far in this substep.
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
   mass[a]=(a>=Butt?f.weapon().mass[a-Butt]:kg[a])*(a>=Butt?(f.heavy?1.45:1.):(a<=Chest&&f.armour?1.15:1.));
   if(a<Butt&&f.missing(a))mass[a]*=.22;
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
  for(int a:feet)if(!f.missing(a)&&x[a].y<=radius[a]+.003)++d.support;
  f.pos=x[0]-up*.926;
  f.vel=d.velocity_cm;
  f.actual=orientation(x,f.face);
 }
 void prepare(bool alive){
  if(d.opening>0)--d.opening;
  if(d.closing>0.)d.closing=max(0.,d.closing-.0012);
  if(!alive){
   d.limp=true;
   if(d.attached)d.opening=release_ticks;
   d.attached=false;
  }
  if(d.stunned>0)--d.stunned;
  if(!f.vitals.sunk||d.limp)d.kneel=f.stoop>0.&&!d.limp?move_to(d.kneel,smooth(f.stoop),dt*3.2):move_to(d.kneel,0.,dt*2.);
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
  // Going down on the knees, the legs fold instead of holding the height.
  if(d.kneel>0.)d.crouch=min(.62,d.crouch+.21*d.kneel);
  if(f.leg_loss()==2||f.legless()){d.down=true;d.control=0;d.kneel=0;}
  else if(d.limp)d.control=0;
  else if(f.vitals.sunk){
   // Too weak to stand. The legs gather and give way again, more feebly
   // each time.
   d.down=true;
   // While some strength is left and the body is still up, hold it on the
   // knees. Below that it topples.
   bool knees=f.vitals.vigor>(d.kneel>.5?.15:.19)&&x[0].y>(d.kneel>.5?.30:.40)&&up.dot((x[1]-x[0]).unit())>.45&&!f.leg_loss();
   d.kneel=move_to(d.kneel,knees?1.:0.,dt*(knees?3.2:2.2));
   if(knees)d.control=move_to(d.control,.80,dt*2.5);
   else{
   double heave=max(0.,.30+.70*std::sin(d.sway*.42));
   d.control=move_to(d.control,(.15+1.1*f.vitals.vigor)*heave,dt*1.5);
   }
  }
  else{
   // A blow loosens the legs for a moment. It never switches them off.
   double steady=d.stunned?1.-.30*d.shaken:1.;
   d.control=move_to(d.control,steady,dt*(d.control>steady?5.:d.down?(f.vitals.surge>0.?2.4:1.15*f.vitals.vigor*f.vitals.vigor):2.2));
  }
  if(!d.stunned)d.shaken=move_to(d.shaken,0.,dt*1.1);
  d.sway+=dt*(5.1+1.4*d.shaken);
  // The step target takes time to turn, accelerate and brake. It never
  // writes body velocity. Regain footing at the actual speed after a fall.
  if(d.control<.45||d.down){d.wish={};d.pace={};}
  else if(d.shaken>.12&&d.sole_load>0){
   // Step after the moving body to catch it. Little of the player's own
   // direction gets through until the balance returns.
   V drift=planar(d.velocity_cm);
   V reel=f.side()*(.75*std::sin(d.sway*.61))+f.front()*(.45*std::sin(d.sway*.37));
   // Held on a blade, the figure sags onto it. It reels once it is free.
   bool held_up=f.hindered<1.;
   V aim=(drift*(.35+.25*d.shaken)+d.lurch*(held_up?.25:1.)+reel*d.shaken+d.wish*(1.-.62*d.shaken)).limited(1.9);
   d.lurch=d.lurch*(1.-(held_up?.5:1.5)*dt);
   d.pace=d.pace+(aim-d.pace).limited(15.*dt);
   d.wish=mix(d.wish,d.pace,.55*d.shaken);
  }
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
  double gait=d.down||!d.support?0.:clamp(max(speed/1.24,min(.85,1.1*d.shaken)*min(1.,d.pace.len()*3.)),0.,1.);
  d.gait=move_to(d.gait,gait,dt*(d.support?6.:12.));
  d.phase+=(4.8+min(2.65,speed)*3.45)*dt*min(1.,d.gait*5.);
  // Under pressure, or with the blade caught, the aim cannot wind up far
  // ahead of the real sword. Once free it catches up over a few tenths of
  // a second instead of being flung there by the stored error.
  bool loaded=f.resting||f.lodged();
  f.strain=move_to(f.strain,loaded?1.:0.,loaded&&f.riposte!=f.launch?.09:limber()?.055:.011);
  f.request=f.desired();
  if(f.strain>0.&&d.attached){
   double slack=1.-f.strain;slack*=slack;
   double reach=tune.lead+(f.lodged()?.10:0.)+.12*f.brace+.55*slack,arc=tune.lead_turn*(limber()?4.:1.)+1.5*slack;
   Pose now=f.actual;
   f.request.p=now.p+(f.request.p-now.p).limited(reach);
   f.request.yaw=now.yaw+clamp(std::remainder(f.request.yaw-now.yaw,2*pi),-arc,arc);
   f.request.pitch=now.pitch+clamp(f.request.pitch-now.pitch,-arc,arc);
   if(f.lodged()&&f.brace>.3){
    // Both hands follow the channel and put everything into it.
    V line=(x[Tip]-x[Butt]).unit(),way=f.request.p-now.p;
    f.request.p=now.p+line*max(way.dot(line),.14*f.commit)+(way-line*way.dot(line))*.35;
    f.request.yaw=mix_angle(f.request.yaw,now.yaw,.85);f.request.pitch=mix_angle(f.request.pitch,now.pitch,.85);
   }else if(f.lodged()&&(f.pulling||f.return_tick>=0)){
    // Draw it out the way it went in. A sword does not come out sideways.
    V line=(x[Tip]-x[Butt]).unit(),way=f.request.p-now.p;
    double back=min(way.dot(line),f.pulling?-.10:-.03);
    f.request.p=now.p+line*back+(way-line*way.dot(line))*.25;
    f.request.yaw=mix_angle(f.request.yaw,now.yaw,.8);f.request.pitch=mix_angle(f.request.pitch,now.pitch,.8);
   }
  }
  // Nobody lifts a man on the end of a sword.
  if(f.hoist>0.&&d.attached)f.request.p.y-=.50*f.hoist;
  goal=targets(f);
  aim=(goal[Tip]-goal[Butt]).unit();edge=(goal[GuardR]-goal[GuardL]).unit();
  if(d.attached){
   // Swing through an arc. Aim the muscles at a pose part of the way round,
   // never straight across at the far side, which folds the sword up.
   int hand=4+6*d.holding;
   double t=palm_at(f.grip,d.holding,f.weapon());
   V grip=mix(goal[Butt],goal[Tip],t),now=(x[Tip]-x[Butt]).unit();
   V to=toward(now,aim,tune.swing),g=carry(edge,aim,to);
   double size=f.weapon().length,half=f.weapon().cross;
   goal[Butt]=grip-to*(size*t);goal[Tip]=grip+to*(size*(1.-t));
   V cross=mix(goal[Butt],goal[Tip],guard_at);
   goal[GuardR]=cross+g*half;goal[GuardL]=cross-g*half;
   goal[hand]=grip;
  }
 }
 // Servo forces are internal. The mass-weighted reaction on the rest of
 // the chain cancels their sum, including when airborne or falling.
 void integrate(double h){
  old=x;span=h;sprung[0]=sprung[1]=0.;bowed=f.weapon().buckle*h*h;
  Points accel{};
  if(!d.limp){
   // Ease off as the body rises. A braced knee can otherwise launch the
   // whole figure before the soles take the load. Momentum stays intact.
   double legs=d.control;
   if(d.down)legs*=1.-.9*smooth((d.velocity_cm.y-.40)/.42);
   // Aiming does not depend on standing.
   double arms=max(legs,.85);
   static constexpr int owner[N]={0,0,2,2,2,4,4,4,3,3,3,5,5,5,1,4,5,-1,-1,-1,-1};
   V offset=mean(goal)-d.centre;
   V sum{};
   for(int a=0;a<N;a++){
    if(a>=Butt&&!d.attached)continue;
    if(a<Butt&&f.missing(a))continue;
    // The hand moves the hilt. Only the steel moves the point.
    if(a==Tip&&limber())continue;
    int part=owner[a]<0?2+d.holding:owner[a];
    bool arm=part==2||part==3;
    double power=f.strength[part];
    if(part<2)power=.45+.55*power;
    // The good arm helps to steady the sword while it changes hands.
    if(f.transfer>=0&&part==2+d.holding)power=max(power,.55*f.strength[3-d.holding]);
    double effort=(arm?arms:legs)*(arm?1.:d.down?.5+.5*power:min(1.,.10+1.35*power));
    if(effort<=0.)continue;
    bool shoe=a==7||a==13||a==15||a==16;
    bool wrist=a==4||a==10,held=a>=Butt;
    double rate=shoe?52.:held?47.:wrist?(a==4+6*d.holding?50.:58.):a==3||a==9?39.:44.;
    bool driving=d.attached&&(a>=Butt||a==4+6*d.holding||a==3+6*d.holding);
    // Braced arms work slowly with all their strength.
    double backed=d.paired?1.+.85*f.brace:1.;
    if(driving)rate*=(1.-(1.-tune.attack_rate)*f.effort_blend)*f.weapon().pace;
    if(f.heavy&&held)rate*=.84;
    V error=goal[a]-x[a]-offset;
    if(shoe){
     error.y-=.031-.052*d.velocity_cm.y;
     // A heel can lose its load just before the other foot completes
     // a swing. Reach down with the toes as the stance extends. If both
     // soles unload, bring the other foot back too. The reaction stays
     // internal and the usual acceleration limit still applies.
     if(!d.down&&d.control>.6&&d.support<4){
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
    // The held object is damped past the point where it could ring.
    V drive=error*(rate*rate)-relative*(rate*(held?2.05:1.66));
    if(f.strain>0.&&(held||wrist)){
     // Let a freed blade drift back to the aim instead of whipping there.
     double slack=1.-f.strain,pace=(limber()?5.5:1.9)+14.*slack*slack;
     double damping=rate*(held?2.05:1.66);
     V approach=(error*(rate*rate/damping)).limited(pace);
     drive=(approach-relative)*damping;
    }
    if(arm)drive=drive*(.10+.90*power);
    // Limit sustained effort at the extremities. With a rigid grip, driving
    // every object mass at full strength can suspend the entire body.
    double limit=shoe?340.:held?118./(f.heavy?1.45:1.):wrist?150.:180.;
    if(arm)limit*=.08+.92*power;
    if(driving)limit*=(d.paired?backed:1.-(1.-tune.attack_drive)*f.effort_blend)*f.weapon().drive;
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
  hold_edge(h);
 }
 // The palm turns the sword about its own length. Bring the edge back to
 // where the hand holds it, whichever way the blade points by now.
 void hold_edge(double h){
  if(!d.attached||d.limp)return;
  for(auto& e:f.passages)if(e.lodged()&&e.seat>=0&&e.depth>.05)return;
  // Start from the last substep, so the hand sets the turning speed instead
  // of adding to a spin the sword already has.
  V axis=hilt(x);
  V now=carry(old[GuardR]-old[GuardL],hilt(old),axis);
  now=(now-axis*now.dot(axis)).unit();
  V want=carry(edge,aim,axis);want=(want-axis*want.dot(axis)).unit();
  if(now.sq()<.5||want.sq()<.5)return;
  double angle=std::atan2(now.cross(want).dot(axis),now.dot(want));
  // Never faster than a hand can turn, or a guard caught on the floor would
  // throw the whole figure.
  double most=26.*f.weapon().turn*h*(.25+.75*f.grip_strength());
  double turn=clamp(angle*(1.-std::exp(-h*tune.twist*(.25+.75*f.grip_strength()))),-most,most);
  V middle=(x[GuardR]+x[GuardL])*.5;
  V side=now*std::cos(turn)+axis.cross(now)*std::sin(turn);
  x[GuardR]=middle+side*f.weapon().cross;x[GuardL]=middle-side*f.weapon().cross;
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
 // How readily a push part way along moves this end. Near the hilt of a
 // springy blade the push goes into the hand, and the point lags behind.
 double give(int a,double t=1.)const{return a==Tip&&limber()?inv[a]*(tune.whip+(1.-tune.whip)*t*t*t):inv[a];}
 bool limber()const{return f.weapon().flat>0.;}
 // The way the hilt points. A stiff blade points the same way.
 V hilt(const Points& q)const{return limber()?((q[GuardR]+q[GuardL])*.5-q[Butt]).unit():(q[Tip]-q[Butt]).unit();}
 // Tempered steel. The hilt is stiff, the blade springs. It gives easily
 // across the flat and hardly at all on edge. Pushed end on, it stands up to
 // a limit and then bows. It comes back straight unless it is forced very far.
 void spring(){
  const Weapon& w=f.weapon();double size=w.length;
  strut(GuardR,GuardL,2.*w.cross);
  double side=std::sqrt(guard_at*size*guard_at*size+w.cross*w.cross);
  strut(Butt,GuardR,side);strut(Butt,GuardL,side);
  V line=x[Tip]-x[Butt];double now=line.len();
  if(now<1e-9)return;
  if(now>size||now<.80*size)strut(Butt,Tip,clamp(now,.80*size,size));
  else{
   double push=min((size-now)/(inv[Butt]+inv[Tip]),bowed);bowed-=push;
   V way=line*(push/now);x[Butt]=x[Butt]-way*inv[Butt];x[Tip]=x[Tip]+way*inv[Tip];
  }
  V hand=(x[GuardR]+x[GuardL])*.5-x[Butt],axis=hand.unit(),keen=(x[GuardR]-x[GuardL]).unit(),broad=axis.cross(keen).unit();
  double k=1./guard_at,m=k*k*.25*(inv[GuardR]+inv[GuardL])+(k-1.)*(k-1.)*inv[Butt]+inv[Tip];
  V off=x[Tip]-x[Butt]-hand*k;
  // The further it bends, the harder it gets to bend.
  double far=off.len()/(.28*size);far*=far*far;double firm=1.+far*far;
  for(int n:{0,1}){
   V way=n?keen:broad;double soft=1./((n?w.edge:w.flat)*firm*span*span);
   double c=off.dot(way)-(n?0.:d.kink),add=-(c+soft*sprung[n])/(m+soft);
   sprung[n]+=add;
   x[Tip]=x[Tip]+way*(add*inv[Tip]);x[Butt]=x[Butt]+way*(add*(k-1.)*inv[Butt]);
   for(int a:{GuardR,GuardL})x[a]=x[a]-way*(add*k*.5*inv[a]);
  }
 }
 // How far the point stands off the line of the hilt, flat and on edge.
 V flexed()const{
  V hand=(x[GuardR]+x[GuardL])*.5-x[Butt],axis=hand.unit(),keen=(x[GuardR]-x[GuardL]).unit();
  V off=x[Tip]-x[Butt]-hand/guard_at;return {off.dot(axis.cross(keen)),off.dot(keen),off.dot(axis)};
 }
 void rod(){
  if(limber())return spring();
  // Rigid cross piece, perpendicular to the shaft. Correct the midpoint
  // with the inverse masses of all four endpoints.
  strut(Butt,Tip,f.weapon().length);
  strut(GuardR,GuardL,2.*f.weapon().cross);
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
// The same joints for a body that has lost something. A stump keeps its
 // share of the link. Points past it fold up into its end.
 void remains(){
  bool half=f.halved();
  strut(0,1,.434*(half?f.lost[0].keep:1.));strut(2,8,.386);
  if(!half)strut(5,11,.204);
  bool neck=f.lost[1].level==2;
  strut(1,Head,.268*(neck?f.lost[1].keep:1.));
  for(int i:{0,1}){
   int b=2+i*6;auto& arm=f.lost[2+i];auto& leg=f.lost[4+i];
   strut(1,b,.193);
   if(!half){strut(0,b+3,.102);strut(0,b,.475);strut(1,b+3,.446);stop(b,b+3,.421,.469);}
   if(!neck)stop(Head,b,.288,.364);
   strut(b,b+1,.338*(arm.level==2?arm.keep:1.));
   strut(b+1,b+2,arm.level==2?.012:.319*(arm.level?arm.keep:1.));
   if(!arm.level)stop(b,b+2,.195,.654);
   if(arm.level<2)stop(1,b+1,.255,.515);
   if(half){for(int a:{b+3,b+4,b+5,Toe+i})strut(0,a,.012);continue;}
   strut(b+3,b+4,.459*(leg.level==2?leg.keep:1.));
   strut(b+4,b+5,leg.level==2?.012:.454*(leg.level?leg.keep:1.));
   strut(b+5,Toe+i,leg.level?.012:.170);
   if(!leg.level){stop(b+3,b+5,.27,.906);stop(b+4,Toe+i,.384,.568);}
   if(leg.level<2){stop(0,b+4,.403,.556);stop(1,b+4,.315,.921);}
  }
  if(!half&&!neck)stop(Head,0,.604,.701);
 }
  void joints(bool wrist=true){
  if(f.whole()){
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
  }else remains();
  if(d.attached){
   int a=4+d.holding*6;
   double t=palm_at(f.grip,d.holding,f.weapon()),l=1.-t;
   V err=x[a]-mix(x[Butt],x[Tip],t);
   if(d.closing>0.)err=err-err.limited(d.closing);
   // The latch is already closed. Use the full constraint so pressure
   // cannot ratchet the handle out of the hand on consecutive ticks.
   V q=err/(inv[a]+l*l*inv[Butt]+t*t*inv[Tip]);
   x[a]=x[a]-q*inv[a];x[Butt]=x[Butt]+q*(l*inv[Butt]);x[Tip]=x[Tip]+q*(t*inv[Tip]);
   if(d.paired){
    int o=10-d.holding*6;double u=palm_at(f.grip,1-d.holding,f.weapon()),m=1.-u;
    V gap=x[o]-mix(x[Butt],x[Tip],u);
    gap=gap-gap.limited(d.slack);
    V p=gap/(inv[o]+m*m*inv[Butt]+u*u*inv[Tip]);
    x[o]=x[o]-p*inv[o];x[Butt]=x[Butt]+p*(m*inv[Butt]);x[Tip]=x[Tip]+p*(u*inv[Tip]);
   }
   // A wrist only bends so far. Past that the whole arm has to follow.
   double reach=f.weapon().length*l;
   double least=std::sqrt(.319*.319+reach*reach+2.*.319*reach*std::cos(tune.wrist));
   // Hold the limit, but ease back into range after a blow or a fall.
   least=min(least,(old[Tip]-old[a-1]).len()+1.5*span);
   if(wrist)stop(a-1,Tip,least,10.,.35);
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
  if(d.attached&&(x[4+6*d.holding]-mix(x[Butt],x[Tip],palm_at(f.grip,d.holding,f.weapon()))).sq()>tolerance*tolerance)return true;
  if((!limber()&&off(Butt,Tip,f.weapon().length))||off(GuardR,GuardL,2.*f.weapon().cross))return true;
  if(!f.whole())return false;
  if(off(0,1,.434))return true;
  for(int k:{2,8})if(off(k,k+1,.338)||off(k+1,k+2,.319)||off(k+3,k+4,.459)||off(k+4,k+5,.454))return true;
  return false;
 }
 void ground(bool friction=true){
  for(int a=0;a<N;a++){
   double penetration=radius[a]-x[a].y;
   if(penetration>0){
    if(a<Butt)floor_impulse+=penetration*mass[a];
    for(int k=0;k<4;k++)if(a==feet[k]&&!f.missing(a))soles[k]+=penetration*mass[a];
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
  // Internal friction. A blade squeezed and let go does not become a whip.
  if(limber())v[Tip]=v[Butt]+(v[Tip]-v[Butt]).limited(13.);
  f.stride+=planar(x[0]-old[0]).len();
  measure();
 }
 void complete(double h){
  if(limber()){
   // Past about a third of its length the steel keeps a little of the bend.
   double limit=.34*f.weapon().length,bend=flexed().x;
   if(std::abs(bend)>limit)d.kink=clamp(d.kink+(bend>0.?1.:-1.)*(std::abs(bend)-limit)*.02,-.045,.045);
   V jump=v[Tip]-d.last_tip;d.last_tip=v[Tip];
   d.ring=d.ring*std::exp(-5.*dt);
   if(jump.len()>.9&&f.actual.p.sq()>0.)d.ring=(d.ring+jump.limited(8.)*.0022).limited(.016);
  }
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
     !d.limp&&!d.stunned&&!f.vitals.sunk&&std::abs(d.velocity_cm.y)<.62)d.down=false;
 }
};
}
