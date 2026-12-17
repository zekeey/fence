#pragma once
#include "body.hpp"
namespace misura::physics {
struct ActionReport{
 Impact hit[2]{};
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

 static V mix_at(const Points&j,Surface s,double t){return mix(j[s.a],j[s.b],t);}
 static double weight(BodyState&body,Surface s,double t){
  return s.a==s.b?body.inv[s.a]:body.inv[s.a]*(1-t)*(1-t)+body.inv[s.b]*t*t;
 }
 static void shift(BodyState&body,Surface s,double t,V value){
  body.x[s.a]=body.x[s.a]+value*(body.inv[s.a]*(1-t));
  body.x[s.b]=body.x[s.b]+value*(body.inv[s.b]*t);
 }
 void mark(BodyState&u,BodyState&w,int slot,int k,Gap g,double h,double time,ActionReport&out){
  if(g.u<guard_at)return;
  auto&f=u.f;
  if(out.touched[slot]<0){out.touched[slot]=k;out.point[slot]=g.b;}
  bool endpoint=g.u>=1.-1.e-7;
  bool critical=endpoint&&core_sensor(k,g.v);
  bool promoted=f.scratched&&critical;
  if(out.hit[slot].amount>0||(f.contact_spent&&!promoted)||f.engagement.active()||!f.ready_hand()||
     u.d.limp||u.d.stunned||u.d.down||u.d.control<.8)return;
  // Walking into a new surface can cause an impact. Continuing to hold
  // that key against a resting contact cannot manufacture a new one.
  bool walking=f.filter.held[Forward]||f.filter.held[Right]||f.filter.held[Left];
  bool manual=f.act==Idle&&((!f.in_body&&walking)||f.steering.sq()>1e-10);
  if(manual&&f.manual_wait>0&&!critical)return;
  if(!manual&&(f.act==Idle||f.return_tick>=0||(f.spent&&!promoted)))return;
  V velocity=mix_at(u.v,surfaces[steel],g.u);
  V limb=mix_at(w.v,surfaces[k],g.v);
  double closing=-(velocity-limb).dot(g.n);
  double approach=-velocity.dot(g.n);
  double speed=(f.act==Swipe||manual)?velocity.len():velocity.dot(f.front());
  double threshold=manual?tune.slide_speed:tune.minimum[f.act];
  double grade=clamp(speed/((manual||f.act==Swipe)?6.:3.15),0.,1.);
  // Retain a deliberate skim below the normal hit threshold. Resting
  // contact, passive motion and separating surfaces stay harmless.
  if(closing<.01||approach<.01||speed<threshold*.55)return;
  bool graze=closing<.11||approach<.08||speed<threshold;
  // A grazing touch earlier in the substep may be on a different link.
  // Make the feedback point and region agree with the damaging event.
  out.touched[slot]=k;out.point[slot]=g.b;
  auto&hit=out.hit[slot];
  hit.contact_at=g.u;
  hit.endpoint=endpoint;
  hit.quality=grade;
  hit.kind=graze?Injury::Scratch:hit.endpoint?Injury::Point:Injury::Cut;
  hit.attacker=slot;hit.region=region(k);hit.bone=k;hit.along=g.v;
  hit.move=f.act;hit.time=time;hit.point=g.b;hit.local=g.n*surfaces[k].r;
  hit.velocity=velocity;hit.pose=orientation(u.x,f.face);hit.speed=speed;
  hit.amount=std::round((.55+.45*grade)*tune.cap[manual?Swipe:f.act]);
  auto seg=shape(w.x,k);
  V axis=(seg.a-seg.b).unit(),side=axis.cross(std::abs(axis.z)<.95?V{0,0,-1}:V{1,0,0}).unit();
  hit.boneNormal={side.dot(g.n),axis.dot(g.n),side.cross(axis).dot(g.n)};
 }
 double length_a()const{return p!=q&&a==steel?contact_length(p->f,b):1.;}
 double length_b()const{return p!=q&&b==steel?contact_length(q->f,a):1.;}
 Gap contact()const{
  auto sa=surfaces[a],sb=surfaces[b];
  Gap g=distance(clipped(shape(p->x,a),length_a()),clipped(shape(q->x,b),length_b()));
  // Restore the enclosing palm and forearm contacts gradually. A dropped
  // object can come to rest in the palm before it has cleared every link.
  if(p==q&&p->d.opening&&grip_pair(a,b))
   g.d+=(sa.r+sb.r)*p->d.opening/release_ticks;
  return g;
 }
 enum Pass{Sweep,Constrain,Polish};
 bool resolve(BodyState*both,double h,int substep,ActionReport&out,Pass pass){
  auto sa=surfaces[a],sb=surfaces[b];
  Gap g=contact();
  double fraction=-1.;
  if(pass==Polish&&g.d>=-.000001)return false;
  if(g.d>0){
   // Check the actual motion once. Later passes refine the same instant.
   if(pass!=Sweep||(p==q&&p->d.opening&&grip_pair(a,b)))return false;
   auto hit=between({clipped(shape(p->old,a),length_a()),clipped(shape(p->x,a),length_a())},
                    {clipped(shape(q->old,b),length_b()),clipped(shape(q->x,b),length_b())},g);
   if(hit.t>1.)return false;
   fraction=hit.t;g=hit.g;
  }
  g.u*=length_a();g.v*=length_b();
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
   if(a==steel&&b<steel)mark(*p,*q,int(p-both),b,g,h,time,out);
   if(b==steel&&a<steel)mark(*q,*p,int(q-both),a,{g.d,g.b,g.a,g.n*(-1.),g.v,g.u},h,time,out);
   if(a>=steel)out.press[p-both]+=depth;
   if(b>=steel)out.press[q-both]+=depth;
  }
  double friction=a>=steel&&b>=steel?.73:.42;
  V tangent=slip-g.n*slip.dot(g.n);
  V correction=g.n*depth;
  if(pass!=Polish)correction=correction-tangent.limited(friction*depth);
  V delta=correction/(weight(*p,sa,g.u)+weight(*q,sb,g.v));
  if(p!=q){
   p->load_foot(sa,g.u,g.n.y,delta.y);
   q->load_foot(sb,g.v,-g.n.y,-delta.y);
  }
  shift(*p,sa,g.u,delta);shift(*q,sb,g.v,delta*(-1.));
  return true;
 }
};
// The normal belongs to the original moving link, not the trimmed
// collider. Consume a single force budget across all structural passes.
// Resistance is dissipative and can never draw a separated pair together.
struct ExitDrag{
 Surface link{};
 V normal{};
 double along=0,amount=0,budget=0;
 void prepare(BodyState& holder,BodyState& other,double h,int passes){
  const auto& e=holder.f.engagement;
  if(!e.lodged()||!holder.d.attached||e.allowance<=0.)return;
  V tip=holder.old[Tip];
  Gap g=distance({tip,tip,surfaces[steel].r},shape(other.old,e.link));
  if(g.d>=0.||g.n.sq()<.5)return;
  link=surfaces[e.link];along=g.v;normal=g.n;
  double depth=clamp(-g.d/(.35*e.allowance),0.,1.);
  double drag=1.-std::exp(-h*tune.exit_drag*depth/passes);
  amount=drag/(holder.inv[Tip]+Patch::weight(other,link,along));
  budget=tune.exit_force*h*h*depth;
 }
 void solve(BodyState& holder,BodyState& other){
  if(budget<=0.)return;
  V travel=holder.x[Tip]-holder.old[Tip]
          -(Patch::mix_at(other.x,link,along)-Patch::mix_at(other.old,link,along));
  double outward=travel.dot(normal);
  if(outward<=0)return;
  double used=min(budget,outward*amount);
  budget-=used;
  V change=normal*used;
  holder.x[Tip]=holder.x[Tip]-change*holder.inv[Tip];
  Patch::shift(other,link,along,change);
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
inline ActionReport advance(Fighter*f,bool alive0,bool alive1){
 BodyState both[]={BodyState(f[0]),BodyState(f[1])};
 ActionReport out;
 double fastest=0;
 for(int i:{0,1}){
  both[i].prepare(i?alive1:alive0);
  for(V v:both[i].v)fastest=max(fastest,v.sq());
 }
 // Target 10 mm per endpoint at the incoming speeds (20 mm in relative
 // motion, below the narrowest 28 mm pair). Bound the work for outliers.
 int steps=int(clamp(std::ceil(std::sqrt(fastest)*dt/.010),1.,64.));
 double h=dt/steps;
 for(int j=0;j<steps;j++){
  Bounds bounds[2][surfaces.size()];
  for(auto& body:both)body.integrate(h);
  constexpr int passes=10;
  ExitDrag drag[2];
  if(alive0&&alive1)for(int i:{0,1})drag[i].prepare(both[i],both[1-i],h,passes);
  for(int i:{0,1}){
   for(int a=0;a<int(surfaces.size());a++)bounds[i][a]=Bounds::enclose(shape(both[i].x,a));
  }
  std::array<Patch,800> patches;
  int count=0;
  for(int i:{0,1})for(int k=i;k<2;k++){
   for(int a=0;a<int(surfaces.size());a++)for(int b=(i==k?a+1:0);b<int(surfaces.size());b++){
    if(!bounds[i][a].shares(bounds[k][b]))continue;
    if(i==k&&!self_pair(a,b,both[i].d.attached))continue;
    if(distance(shape(both[i].x,a),shape(both[k].x,b)).d>.026)continue;
    patches[count++]={both+i,both+k,a,b};
   }
  }
  for(int pass=0;pass<passes;pass++){
   for(auto&body:both)body.joints();
   for(int i:{0,1})drag[i].solve(both[i],both[1-i]);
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
   if(strained)for(auto&body:both)body.joints();
   bool corrected=false;
   for(int k=0;k<count;k++)
    if(patches[k].resolve(both,h,j,out,Patch::Polish))corrected=true;
   if(!corrected&&!strained)break;
   for(auto&body:both)body.ground(false);
  }
  for(auto&body:both)body.finish(h);
 }
 for(auto&body:both)body.complete(h);
 for(int a=steel;a<int(surfaces.size());a++)for(int b=steel;b<int(surfaces.size());b++){
  auto g=distance(shape(both[0].x,a),shape(both[1].x,b));if(g.d<out.closest.d)out.closest=g;
 }
 return out;
}
}
