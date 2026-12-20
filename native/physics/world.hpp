#pragma once
#include "body.hpp"
#include "pieces.hpp"
namespace misura::physics {
// A blade that has gone through a link, or out of it again half way.
struct Through{int slot=0,link=0;double along=0,speed=0;V point,motion,axis;bool clean=false;};
struct ActionReport{
 std::vector<Through> sliced;
 // The first scored contact of the tick, then any further region the
 // point reached in the same tick.
 Impact hit[2]{};
 std::vector<Impact> more[2];
 int touched[2]={-1,-1};
 V point[2];
 double press[2]={};
 Touch crossing{2.,0,0,{}};
 Gap closest;
};
struct Bounds{
 V low,high;
 static Bounds enclose(Shape s){
  auto a=s.a,b=s.b;V margin=V{1,1,1}*(s.r+.013);
  return {V{min(a.x,b.x),min(a.y,b.y),min(a.z,b.z)}-margin,
          V{max(a.x,b.x),max(a.y,b.y),max(a.z,b.z)}+margin};
 }
 bool shares(const Bounds&o)const{
  return low.x<=o.high.x&&low.y<=o.high.y&&low.z<=o.high.z&&
         high.x>=o.low.x&&high.y>=o.low.y&&high.z>=o.low.z;
 }
};
inline bool grip_pair(int a,int b){
 return b>=steel&&(a==3||a==5||a==10||a==11);
}
// Each endpoint carries its own share of the contact impulse, so a touch
// away from the centre also rotates the segment and loads the next joint.
struct Patch{
 BodyState *p,*q;
 int a,b;
 bool struck=false,rubbed=false;
 Gap at;

 static V mix_at(const Points&j,Surface s,double t){return mix(j[s.a],j[s.b],t);}
 static double weight(BodyState&body,Surface s,double t){
  return s.a==s.b?body.inv[s.a]:body.inv[s.a]*(1-t)*(1-t)+body.inv[s.b]*t*t;
 }
 static void shift(BodyState&body,Surface s,double t,V value){
  body.x[s.a]=body.x[s.a]+value*(body.inv[s.a]*(1-t));
  body.x[s.b]=body.x[s.b]+value*(body.inv[s.b]*t);
 }
 // Returns true if the point enters. The pair stops colliding at once,
 // so the blade keeps its speed and only meets the tissue resistance.
 bool mark(BodyState&u,BodyState&w,int slot,int k,Gap g,double h,double time,ActionReport&out){
  if(g.u<guard_at)return false;
  auto&f=u.f;
  if(out.touched[slot]<0){out.touched[slot]=k;out.point[slot]=g.b;}
  bool endpoint=g.u>=1.-1.e-7;
  int part=region(k);
  V velocity=mix_at(u.v,surfaces[steel],g.u);
  V limb=mix_at(w.v,surfaces[k],g.v);
  V axis=(u.old[Tip]-u.old[Butt]).unit(),relative=velocity-limb;
  double forward=relative.dot(axis),across=(relative-axis*forward).len();
  Engagement* slot_free=nullptr;
  for(auto& e:f.passages)if(!e.active()){slot_free=&e;break;}
  bool inside=f.engaged();
  // A hard swing with the edge in front does not stop at the skin.
  if(f.weapon().slice>0.&&!inside&&f.ready_hand()&&!u.d.limp&&u.d.attached&&w.f.vitals.clot>0.){
   V lead=relative-axis*forward;double pace=lead.len();
   bool swung=f.act==Swipe||f.stroking();
   // Aiming alone only does it when the blade is really whipped round.
   double need=f.weapon().slice*(f.act==Swipe?1.:3.2)*(k==0||k>=12&&k<=13?1.55:k==14||k==1?1.12:1.);
   double edge_=(u.old[GuardR]-u.old[GuardL]).unit().dot(lead.unit());
   if(swung&&pace>=need&&edge_>.45){
    for(auto& s:f.slices)if(s.link<0){
     auto c=distance(shape(u.old,steel),shape(w.old,k));
     s={k,0,(c.a-c.b).unit(),pace,lead.unit()};
     return true;
    }
   }
  }
  // Walking is not an attack. A point needs a thrust behind it, or the
  // other fighter running onto it. Once in, it may go on into the next part.
  bool thrust=(f.act==Quick||f.act==Lunge||f.act==Prepared)&&f.return_tick<0;
  bool rushed=forward>=tune.rush_speed&&-limb.dot(axis)>=tune.rush_share;
  // From inside a wound the point goes on into the next part only when it
  // is driven straight along its own line. A blade levered or swung round
  // in the wound does not open new ones from within.
  bool driven=inside?forward>=tune.pierce_speed*.35&&across<=forward*.5:(thrust&&forward>=tune.pierce_speed*f.weapon().skin)||rushed;
  bool enters=endpoint&&slot_free&&f.ready_hand()&&!u.d.limp&&!f.pulling&&!f.closed[part]&&
   driven&&across<=forward*tune.pierce_slope&&axis.dot(g.n)<=-tune.pierce_angle;
  if(!enters&&(out.hit[slot].amount>0||f.contact_spent||inside||!f.ready_hand()||u.d.limp))return false;
  // Judge everything else by the motion of the arm. Footwork alone can
  // press a blade against someone but never marks them. A stroke counts
  // while the blade the hand set moving is still travelling, not only on
  // the ticks the aim itself moves, or a quick stroke would be over before
  // the blade arrived.
  bool manual=f.stroking();
  V swing=velocity-u.d.velocity_cm;
  double closing=-relative.dot(g.n);
  double approach=-swing.dot(g.n);
  bool edge=f.act==Swipe||manual;
  double speed=edge?swing.len():velocity.dot(f.front());
  double threshold=manual?tune.slide_speed:tune.minimum[f.act];
  if(!enters){
   if(manual&&f.manual_wait>0)return false;
   if(!manual&&(f.act==Idle||f.return_tick>=0||f.spent))return false;
   // Retain a deliberate skim below the normal hit threshold. Resting
   // contact, passive motion and separating surfaces stay harmless.
   if(closing<.05||approach<.05||speed<threshold*(manual?1.:.75))return false;
  }else speed=forward;
  double grade=clamp(speed/(!enters&&(manual||f.act==Swipe)?6.:3.15),0.,1.);
  // The edge of a sabre has to lead. Its flat and its back only bruise.
  double keen=1.;
  if(f.weapon().sabre&&!enters){
   V lead=relative-axis*forward;
   keen=clamp((u.old[GuardR]-u.old[GuardL]).unit().dot(lead.unit())*1.15,0.,1.);
   grade=min(1.,grade*1.25)*keen;
  }
  // The last of any blade bites when it moves fast with an edge in front,
  // if less deeply. With the flat in front it only scratches.
  double edge_on=f.weapon().sabre?keen:std::abs((u.old[GuardR]-u.old[GuardL]).unit().dot((relative-axis*forward).unit()));
  bool tipped=endpoint&&speed>3.2&&edge_on>.5;
  if(tipped&&!enters)grade*=.70;
  bool graze=!enters&&((endpoint&&!tipped)||keen<.25||closing<.25||approach<.20||speed<threshold*(manual?1.5:1.));
  // A grazing touch earlier in the substep may be on a different link.
  // Make the feedback point and region agree with the damaging event.
  out.touched[slot]=k;out.point[slot]=g.b;
  Impact hit;
  hit.contact_at=g.u;
  hit.endpoint=endpoint;
  hit.quality=grade;
  auto seg=shape(w.x,k);
  hit.kind=enters?Injury::Point:graze?Injury::Scratch:Injury::Cut;
  hit.attacker=slot;hit.region=part;hit.bone=k;hit.along=g.v;
  hit.move=f.act;hit.time=time;hit.point=g.b;hit.local=g.n*surfaces[k].r;
  hit.velocity=velocity;hit.pose=orientation(u.x,f.face);hit.speed=speed;
  hit.amount=std::round((.55+.45*grade)*tune.cap[enters&&f.act==Idle?Quick:manual?Swipe:f.act]*(enters?f.weapon().thrust:f.weapon().cut));
  hit.sharp=enters?1.:f.weapon().cut;
  V line=(seg.a-seg.b).unit(),side=line.cross(std::abs(line.z)<.95?V{0,0,-1}:V{1,0,0}).unit();
  auto local=[&](V d){return V{side.dot(d),line.dot(d),side.cross(line).dot(d)};};
  hit.boneNormal=local(g.n);hit.boneAxis=local(axis);hit.heading=axis;
  hit.flat=(u.old[GuardR]-u.old[GuardL]).unit();hit.boneFlat=local(hit.flat);
  if(!enters){
   // A cut runs along the surface in the direction the edge moved.
   hit.heading=g.n*(-1.);hit.flat=(relative-g.n*relative.dot(g.n)).unit();
   hit.boneAxis=local(hit.heading);hit.boneFlat=local(hit.flat);
  }
  if(enters){
   *slot_free={};
   slot_free->part=part;slot_free->link=k;slot_free->depth=.0002;
  }
  // A graze that turns into an entry in the same tick is one wound.
  if(out.hit[slot].amount>0&&!(enters&&out.hit[slot].region==part))out.more[slot].push_back(hit);
  else out.hit[slot]=hit;
  return enters;
 }
 bool passing()const{
  return p!=q&&((a==steel&&b<steel&&(p->f.pierces(region(b))||p->f.slicing(b)))||(b==steel&&a<steel&&(q->f.pierces(region(a))||q->f.slicing(a))));
 }
 Gap contact()const{
  auto sa=surfaces[a],sb=surfaces[b];
  Gap g=distance(shape(p->x,a),shape(q->x,b));
  // Restore the enclosing palm and forearm contacts gradually. A dropped
  // object can come to rest in the palm before it has cleared every link.
  if(p==q&&p->d.opening&&grip_pair(a,b))
   g.d+=(sa.r+sb.r)*p->d.opening/release_ticks;
  return g;
 }
 enum Pass{Sweep,Constrain,Polish};
 bool resolve(BodyState*both,double h,int substep,ActionReport&out,Pass pass){
  if(passing())return false;
  auto sa=surfaces[a],sb=surfaces[b];
  Gap g=contact();
  double fraction=-1.;
  if(pass==Polish&&g.d>=-.000001)return false;
  if(g.d>0){
   // Check the actual motion once. Later passes refine the same instant.
   if(pass!=Sweep||(p==q&&p->d.opening&&grip_pair(a,b)))return false;
   auto hit=between({shape(p->old,a),shape(p->x,a)},{shape(q->old,b),shape(q->x,b)},g);
   if(hit.t>1.)return false;
   fraction=hit.t;g=hit.g;
  }
  if(g.n.sq()<.5){
   g.n=(mix_at(p->old,sa,g.u)-mix_at(q->old,sb,g.v)).unit();
   if(g.n.sq()<.5)g.n={1,0,0};
  }
  V before=mix_at(p->old,sa,g.u)-mix_at(q->old,sb,g.v);
  V slip=mix_at(p->x,sa,g.u)-mix_at(q->x,sb,g.v)-before;
  double travelled=-slip.dot(g.n);
  // For a graze remove only the motion into the impact plane remaining
  // after contact. The earlier, unimpeded part of the path is unchanged.
  double depth=.000015-g.d;
  if(fraction>=0.){
   depth+=(1.-fraction)*max(0.,travelled);
   slip=slip*(1.-fraction);
  }
  if(p!=q){
   if(fraction<0.)fraction=travelled>1e-9?clamp(1.+g.d/travelled,0.,1.):0.;
   double time=(substep+fraction)*h/dt;
   if(a>=steel&&b>=steel&&time<out.crossing.time)
    out.crossing={time,a-steel,b-steel,g};
   if(a==steel&&b<steel&&mark(*p,*q,int(p-both),b,g,h,time,out))return true;
   if(b==steel&&a<steel&&mark(*q,*p,int(q-both),a,{g.d,g.b,g.a,g.n*(-1.),g.v,g.u},h,time,out))return true;
   if(a>=steel)out.press[p-both]+=depth;
   if(b>=steel)out.press[q-both]+=depth;
  }
  // Steel slides on steel; skin and cloth grip a little more. On steel,
  // friction acts once on each contact in a step, against the slip over it.
  double friction=a>=steel&&b>=steel?tune.steel_friction:tune.body_friction;
  V tangent=slip-g.n*slip.dot(g.n);
  V correction=g.n*depth;
  // Body on body keeps its grip in every pass, as before.
  bool steel_in=a>=steel||b>=steel;
  if(pass!=Polish&&(!steel_in||!rubbed)){correction=correction-tangent.limited(friction*depth);rubbed=true;}
  V delta=correction/(weight(*p,sa,g.u)+weight(*q,sb,g.v));
  if(p!=q){
   p->load_foot(sa,g.u,g.n.y,delta.y);
   q->load_foot(sb,g.v,-g.n.y,-delta.y);
  }
  shift(*p,sa,g.u,delta);shift(*q,sb,g.v,delta*(-1.));
  struck=true;at=g;
  return true;
 }
 // Pushing overlapping surfaces apart must not leave them flying apart.
 // Steel on a body ends up moving with it. Steel on steel keeps whatever
 // the collision left it, so a blade can glance off another. The equal and
 // opposite change conserves momentum.
 void settle(){
  if(!struck||p==q||(a<steel&&b<steel)||(a>=steel&&b>=steel))return;
  auto sa=surfaces[a],sb=surfaces[b];
  double apart=(mix_at(p->v,sa,at.u)-mix_at(q->v,sb,at.v)).dot(at.n)-.02;
  if(apart<=0.)return;
  V change=at.n*(apart/(weight(*p,sa,at.u)+weight(*q,sb,at.v)));
  auto push=[](BodyState& body,Surface s,double t,V value){
   body.v[s.a]=body.v[s.a]-value*(body.inv[s.a]*(1-t));
   body.v[s.b]=body.v[s.b]-value*(body.inv[s.b]*t);
  };
  push(*p,sa,at.u,change);push(*q,sb,at.v,change*(-1.));
 }
};
// The part of a body that holds a blade, moved as one solid piece. Pushing on
// it anywhere keeps both momentum and spin.
struct Hold{
 BodyState* b=nullptr;
 std::array<int,6> at{};int n=0;
 double m=0;V c;double i[6]{}; // Inverse inertia: xx yy zz xy xz yz.
 Hold(BodyState& body,int part,int link):b(&body){
  auto put=[&](int a){at[n++]=a;};
  if(part==0){for(int a:{0,1,2,8,5,11})put(a);}
  else if(part==1){put(Head);put(1);}
  else{put(surfaces[link].a);if(surfaces[link].b!=surfaces[link].a)put(surfaces[link].b);else put(surfaces[link].a-1);}
  for(int k=0;k<n;k++){double w=1./b->inv[at[k]];m+=w;c=c+b->x[at[k]]*w;}
  c=c/m;
  double xx=m*.0036,yy=xx,zz=xx,xy=0,xz=0,yz=0;
  for(int k=0;k<n;k++){
   double w=1./b->inv[at[k]];V r=b->x[at[k]]-c;
   xx+=w*(r.y*r.y+r.z*r.z);yy+=w*(r.x*r.x+r.z*r.z);zz+=w*(r.x*r.x+r.y*r.y);
   xy-=w*r.x*r.y;xz-=w*r.x*r.z;yz-=w*r.y*r.z;
  }
  double A=yy*zz-yz*yz,B=xz*yz-xy*zz,C=xy*yz-xz*yy,det=xx*A+xy*B+xz*C;
  i[0]=A/det;i[1]=(xx*zz-xz*xz)/det;i[2]=(xx*yy-xy*xy)/det;i[3]=B/det;i[4]=C/det;i[5]=(xy*xz-xx*yz)/det;
 }
 V spin(V t)const{return {i[0]*t.x+i[3]*t.y+i[4]*t.z,i[3]*t.x+i[1]*t.y+i[5]*t.z,i[4]*t.x+i[5]*t.y+i[2]*t.z};}
 double weight(V p,V d)const{V r=p-c;return 1./m+spin(r.cross(d)).cross(r).dot(d);}
 void push(V p,V j){
  V turn=spin((p-c).cross(j)),go=j/m;
  for(int k=0;k<n;k++)b->x[at[k]]=b->x[at[k]]+go+turn.cross(b->x[at[k]]-c);
  c=c+go;
 }
};
// The same axes every tick, whichever way the body lies. A limb has no front
// of its own, so there the blade itself marks one.
struct Seat{V o;Frame3 f;
 V in(V p)const{return f.in(p-o);}
 V out(V p)const{return o+f.out(p);}
};
inline Seat seat(const Points& x,int part,int link,V blade){
 if(part==0)return {x[0],frame3(x[1]-x[0],x[2]-x[8])};
 if(part==1)return {x[Head],frame3(x[Head]-x[1],x[2]-x[8])};
 int a=surfaces[link].a,b=surfaces[link].b;if(a==b)b=a-1;
 return {x[a],frame3(x[b]-x[a],blade)};
}
// Soft tissue around a blade. It grips firmly across the blade at both
// ends of the passage and drags along it, more on the way out. All of it
// only removes relative motion within a fixed force budget, so it can
// never push, pull or fling either body by itself.
struct Channel{
 struct End{double u=0,t=0,left=0;};
 Surface link{};
 V axis{};
 End ends[2];
 // Where the wound runs, and how hard it holds the blade to that line.
 Engagement* bed=nullptr;double hold[2]={},station[2]={},stiff=1,pushed[2]={};V keen;
 double across=0,fill=0,in_left=0,out_left=0,drawn=0,h=0;
 int passes=1;
 void prepare(BodyState& holder,BodyState& other,Engagement& e,double step,int count){
  in_left=out_left=drawn=0;link={};bed=nullptr;
  if(!e.active())return;
  Span s=passage(holder.old,other.old,e.part);
  if(s.link<0)return;
  h=step;passes=count;
  link=surfaces[s.link];
  V line=holder.old[Tip]-holder.old[Butt];axis=line.unit();
  V bone=other.old[link.b]-other.old[link.a];
  auto where=[&](double u){
   V p=mix(holder.old[Butt],holder.old[Tip],u);
   return bone.sq()>1e-9?clamp((p-other.old[link.a]).dot(bone)/bone.sq(),0.,1.):0.;
  };
  // A curved blade cannot follow a straight line in, so a wound does not
  // hold it to one.
  if(!holder.f.weapon().sabre)settle(holder,other,e,s);
  double grip=tune.across_force*h*h*clamp(s.deepest*2.,.15,1.)*.5;
  ends[0]={s.from,where(s.from),grip};ends[1]={s.to,where(s.to),grip};
  across=1.-std::exp(-h*tune.across_rate/passes);
  // Resistance grows with the length inside. A forearm holds a blade
  // less than a chest does.
  fill=clamp(s.size()/.26,.22,1.25);
  // Full force at the skin until the point is through it. Going back over
  // an open part of the channel is easier than making it longer.
  bool fresh=e.depth>=e.peak-.004;
  double push=fresh&&e.peak<tune.skin_depth?tune.skin_force*holder.f.weapon().skin:
   (tune.enter_force*fill+tune.enter_grip*min(s.size(),.40))*(fresh?1.:.45);
  // Both hands rock a straight blade on its way along the line the wound
  // holds it to. A steady shove would only tip him over.
  if(!holder.f.weapon().sabre)push*=1.-.48*holder.f.commit;
  // A hand on the blade holds it back, as far as the arm still can.
  if(other.f.resist>0.)push+=tune.resist_force*other.f.resist*other.f.seize_strength();
  in_left=push*h*h;out_left=tune.leave_force*fill*h*h;
  // Working the blade back and forth loosens it. The first pull still
  // meets the full grip.
  out_left/=1.+max(0,holder.f.working-45)/90.;
  // Hands on a loose sword push against the body it is leaving, so the two
  // forces cancel.
  if(!holder.d.attached&&holder.f.caught>=tune.draw_wait&&!other.d.limp&&other.f.vitals.vigor>.2){
   drawn=tune.draw_force*h*h;
   for(auto& e:ends)e.left*=.2;
  }
 }
 // The wound has a line in the body it is in. The blade gets a couple of
 // degrees of play along it, then the flesh holds it there: levering the
 // hilt turns the body with it instead of the blade turning in the wound. A
 // lever strong enough to beat that tears the channel wider, and the blade
 // stays where it got to.
 void settle(BodyState& holder,BodyState& other,Engagement& e,const Span& s){
  auto& x=holder.old;
  Seat body=seat(other.old,e.part,s.link,axis);
  keen=(x[GuardR]-x[GuardL]).unit();
  double inside=s.size();
  if(inside<.012){e.seat=-1;return;}
  int key=e.part<2?e.part:100+s.link;
  if(e.seat!=key){
   e.seat=key;e.seat_p=body.in(mix(x[Butt],x[Tip],(s.from+s.to)*.5));e.seat_d=body.f.in(axis);e.seat_e=body.f.in(keen);
  }
  // Two places along the passage. Near the skin there is little to hold it.
  double span=holder.f.weapon().length,half=max(.022,inside*.5)/span,mid=(s.from+s.to)*.5;
  station[0]=mid-half;station[1]=min(mid+half,1.);
  double firm=smooth((inside-.012)/.10)*(e.part==0?1.:e.part==1?1.1:.55);
  // Pulling it out, he works it along the wound, which gives far more.
  if(holder.f.pulling)firm*=tune.seat_pull;
  V p=body.out(e.seat_p),d=body.f.out(e.seat_d),moved[2];bool cut=false;
  double most=tune.seat_play+tune.seat_bend*half*span;
  stiff=1./(tune.seat_bend*half*span);
  for(int k:{0,1}){
   V at=mix(x[Butt],x[Tip],station[k]),on=p+d*(at-p).dot(d),off=at-on;
   double side=off.sq()>1e-14?std::abs(off.unit().dot(keen)):0.;
   hold[k]=firm*(tune.seat_flat+(tune.seat_edge-tune.seat_flat)*side*side);
   moved[k]=on;
   if(off.len()>most){V more=off-off.limited(most);moved[k]=on+more;e.torn+=more.len()*.5;cut=true;}
  }
  if(cut&&(moved[1]-moved[0]).len()>.01){
   e.seat_p=body.in((moved[0]+moved[1])*.5);e.seat_d=body.f.in((moved[1]-moved[0]).unit());
  }
  // The flat of the blade turns with the body as well.
  V want=body.f.out(e.seat_e);want=(want-axis*want.dot(axis)).unit();
  V now=holder.x[GuardR]-holder.x[GuardL],line=(holder.x[Tip]-holder.x[Butt]).unit();now=(now-line*now.dot(line)).unit();
  want=(want-line*want.dot(line)).unit();
  if(want.sq()>.5&&now.sq()>.5){
   double angle=std::atan2(now.cross(want).dot(line),now.dot(want)),turn=clamp(angle*.5,-20.*h,20.*h)*firm;
   V middle=(holder.x[GuardR]+holder.x[GuardL])*.5,sideways=now*std::cos(turn)+line.cross(now)*std::sin(turn);
   double c=holder.f.weapon().cross;holder.x[GuardR]=middle+sideways*c;holder.x[GuardL]=middle-sideways*c;
   if(std::abs(angle)>.10){V back=now*std::cos(angle*.3)+line.cross(now)*std::sin(angle*.3);e.seat_e=body.f.in(back);}
  }
  bed=&e;
 }
 void seated(BodyState& holder,BodyState& other){
  if(!bed)return;
  V line=(holder.x[Tip]-holder.x[Butt]).unit();
  Seat body=seat(other.x,bed->part,bed->seat>=100?bed->seat-100:0,line);
  V p=body.out(bed->seat_p),d=body.f.out(bed->seat_d);
  Hold flesh(other,bed->part,bed->seat>=100?bed->seat-100:0);
  for(int k:{0,1}){
   V at=mix(holder.x[Butt],holder.x[Tip],station[k]),on=p+d*(at-p).dot(d),off=at-on;
   double far=off.len();if(far<=tune.seat_play||hold[k]<=0.)continue;
   V n=off/far;
   double w=Patch::weight(holder,surfaces[steel],station[k])+flesh.weight(at,n);
   double soft=1./(stiff*hold[k]*h*h);
   double& lambda=pushed[k];
   double add=clamp((far-tune.seat_play-soft*lambda)/(w+soft),0.,max(0.,hold[k]*h*h-lambda));
   lambda+=add;
   // Flesh cannot hang a body on a blade, nor throw it up. It bears at
   // most the weight of the part it is in, and once nothing of him is on
   // the floor it gives rather than lift him any further.
   V j=n*add;
   double most=other.d.support==0?0.:flesh.m*9.81*h*h;
   if(j.y>most)j.y=most;
   Patch::shift(holder,surfaces[steel],station[k],j*(-1.));
   flesh.push(at,j);
  }
 }
 void shift(BodyState& holder,BodyState& other,double u,double t,V value){
  Patch::shift(holder,surfaces[steel],u,value*(-1.));
  Patch::shift(other,link,t,value);
 }
 void solve(BodyState& holder,BodyState& other){
  if(in_left<=0.&&out_left<=0.)return;
  seated(holder,other);
  auto motion=[&](double u,double t){
   return Patch::mix_at(holder.x,surfaces[steel],u)-Patch::mix_at(holder.old,surfaces[steel],u)
         -(Patch::mix_at(other.x,link,t)-Patch::mix_at(other.old,link,t));
  };
  for(auto& e:ends){
   V slip=motion(e.u,e.t);slip=slip-axis*slip.dot(axis);
   double size=slip.len();
   if(size<1e-12||e.left<=0.)continue;
   double w=Patch::weight(holder,surfaces[steel],e.u)+Patch::weight(other,link,e.t);
   double used=min(e.left,size*across/w);
   e.left-=used;
   shift(holder,other,e.u,e.t,slip*(used/size));
  }
  double u=(ends[0].u+ends[1].u)*.5,t=(ends[0].t+ends[1].t)*.5;
  double along=motion(u,t).dot(axis);
  bool in=along>0;
  double& left=in?in_left:out_left;
  double w=Patch::weight(holder,surfaces[steel],u)+Patch::weight(other,link,t);
  double drag=(in?tune.enter_drag:tune.leave_drag)*fill*h*std::abs(along)/passes;
  double used=min(std::abs(along)/w,left/passes+drag);
  shift(holder,other,u,t,axis*(in?used:-used));
  if(drawn>0.){
   double lag=motion(u,t).dot(axis)+tune.draw_speed*h;
   if(lag>0.)shift(holder,other,u,t,axis*min(lag/w,drawn/passes));
   // Lift a hilt that hangs down, or it would wedge against the floor.
   double low=holder.x[Tip].y-.10-holder.x[Butt].y;
   double rise=(holder.x[Butt]-holder.old[Butt]).y-(Patch::mix_at(other.x,link,t)-Patch::mix_at(other.old,link,t)).y;
   if(low>0.&&rise<.7*h){
    double lift=min((.7*h-rise)/(holder.inv[Butt]+Patch::weight(other,link,t)),drawn/passes);
    shift(holder,other,0.,t,up*(-lift));
   }
  }
 }
};
inline bool self_pair(int a,int b,bool held){
 if(a>=steel)return false;
 if(b>=steel){
  if(held&&grip_pair(a,b))return false;
  return true;
 }
 auto s=surfaces[a],t=surfaces[b];
 if(s.a==t.a||s.a==t.b||s.b==t.a||s.b==t.b)return false;
 // Adjacent sockets overlap by design. Other limbs can collide even
 // when both belong to the same player.
 static constexpr int group[]={0,0,1,1,2,2,3,4,3,4,1,2,0,0,0,3,4};
 if(group[a]==group[b])return false;
 if(group[a]==0||group[b]==0){
  int limb=group[a]?a:b;
  return limb==3||limb==5||limb==8||limb==9||limb>=10;
 }
 return true;
}
// Watch each blade on its way through. Once its line has crossed the middle
// of the link with steel to spare, the link is in two.
inline void follow(BodyState& u,BodyState& w,int slot,ActionReport& out){
 for(auto& s:u.f.slices){
  if(s.link<0)continue;
  Surface link=surfaces[s.link];
  Shape blade=shape(u.x,steel);blade.r=0.;
  Shape bone=shape(w.x,s.link);bone.r=0.;
  Gap g=distance(blade,bone);V apart=g.a-g.b;
  bool crossed=!s.through&&apart.dot(s.side)<0.&&g.u>guard_at&&g.u<.985;
  bool lost=w.f.gone(s.link)||!u.d.attached;
  if(crossed&&!lost)
   out.sliced.push_back({slot,s.link,g.v,s.speed,g.b,s.motion,(u.x[Tip]-u.x[Butt]).unit(),true});
  bool clear=apart.len()>link.r+surfaces[steel].r+.004;
  if(g.u>guard_at&&apart.len()<s.least){s.least=apart.len();s.along=g.v;}
  // Most of the way through a limb is as good as through. The rest tears.
  bool most=s.link!=0&&s.link<12&&s.link!=1&&s.least<link.r*.5;
  if(crossed)s.through=true;
  if(lost){s.link=-1;continue;}
  if(clear||++s.start>3000){
   if(!s.through&&most&&!lost)out.sliced.push_back({slot,s.link,s.along,s.speed,mix(bone.a,bone.b,s.along),s.motion,(u.x[Tip]-u.x[Butt]).unit(),true});
   else if(!s.through)out.sliced.push_back({slot,s.link,g.v,s.speed,g.b-s.motion*link.r,s.motion,(u.x[Tip]-u.x[Butt]).unit(),false});
   s.link=-1;
  }
 }
}
inline ActionReport advance(Fighter*f,bool alive0,bool alive1){
 BodyState both[]={BodyState(f[0]),BodyState(f[1])};
 ActionReport out;
 double fastest=0;
 for(int i:{0,1}){
  both[i].prepare(i?alive1:alive0);
  for(V v:both[i].v)fastest=max(fastest,v.sq());
 }
 // Target 7 mm per endpoint at the incoming speeds, so two blades 14 mm
 // thick together cannot skip each other. Bound the work for outliers.
 int steps=int(clamp(std::ceil(std::sqrt(fastest)*dt/.007),1.,96.));
 double h=dt/steps;
 for(int j=0;j<steps;j++){
  Bounds bounds[2][surfaces.size()];
  for(auto& body:both)body.integrate(h);
  constexpr int passes=10;
  Channel channels[2][4];
  for(int i:{0,1})for(int k=0;k<4;k++)channels[i][k].prepare(both[i],both[1-i],f[i].passages[k],h,passes);
  for(int i:{0,1}){
   for(int a=0;a<int(surfaces.size());a++)bounds[i][a]=Bounds::enclose(shape(both[i].x,a));
  }
  std::array<Patch,800> patches;
  int count=0;
  for(int i:{0,1})for(int k=i;k<2;k++){
   for(int a=0;a<int(surfaces.size());a++)for(int b=(i==k?a+1:0);b<int(surfaces.size());b++){
    if(!bounds[i][a].shares(bounds[k][b]))continue;
    if(f[i].gone(a)||f[k].gone(b))continue;
    if(i==k&&!self_pair(a,b,both[i].d.attached))continue;
    if(distance(shape(both[i].x,a),shape(both[k].x,b)).d>.026)continue;
    patches[count]={both+i,both+k,a,b};
    if(!patches[count].passing())count++;
   }
  }
  for(int pass=0;pass<passes;pass++){
   for(auto&body:both)body.joints();
   for(int i:{0,1})for(auto& c:channels[i])c.solve(both[i],both[1-i]);
   for(int k=0;k<count;k++)patches[k].resolve(both,h,j,out,pass?Patch::Constrain:Patch::Sweep);
   for(auto&body:both)body.ground();
  }
  // Converge the remaining inequalities when a joint or the floor
  // pushes a contact into another one on the last structural pass.
  // Use normal corrections only here. Re-applying friction on each pass
  // can wedge a light segment between a body and the ground.
  for(int pass=0;pass<256;pass++){
   // Tighten a stretched limb or grip only while the load calls for it.
   // Leave the final passes free to separate the surfaces at rest.
   bool strained=pass<40&&(both[0].strained()||both[1].strained());
   if(strained)for(auto&body:both)body.joints(false);
   bool corrected=false;
   for(int k=0;k<count;k++)
    if(patches[k].resolve(both,h,j,out,Patch::Polish))corrected=true;
   if(!corrected&&!strained)break;
   for(auto&body:both)body.ground(false);
  }
  for(auto&body:both)body.finish(h);
  for(int i:{0,1})follow(both[i],both[1-i],i,out);
  for(int k=0;k<count;k++)patches[k].settle();
 }
 for(auto&body:both)body.complete(h);
 for(int a=steel;a<int(surfaces.size());a++)for(int b=steel;b<int(surfaces.size());b++){
  auto g=distance(shape(both[0].x,a),shape(both[1].x,b));if(g.d<out.closest.d)out.closest=g;
 }
 return out;
}
}
