#pragma once
#include "body.hpp"
namespace misura::physics {
struct ActionReport{
 Impact hit[2]{};
 int touched[2]={-1,-1};
 V point[2];
 double press[2]={};
 bool crossed=false;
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
  if(out.hit[slot].amount>0||f.in_body||!u.d.attached||u.d.limp||u.d.stunned)return;
  bool manual=f.act==Idle&&(f.filter.held[Forward]||f.filter.held[Right]||f.filter.held[Left]||f.steering.sq()>1e-10);
  if(!manual&&(f.act==Idle||f.return_tick>=0||f.spent))return;
  V velocity=mix_at(u.v,surfaces[steel],g.u);
  V limb=mix_at(w.v,surfaces[k],g.v);
  double closing=-(velocity-limb).dot(g.n);
  double approach=-velocity.dot(g.n);
  double speed=(f.act==Swipe||manual)?velocity.len():velocity.dot(f.front());
  double threshold=manual?tune.slide_speed:tune.minimum[f.act];
  if(closing<.11||approach<.08||speed<threshold)return;
  auto&hit=out.hit[slot];
  hit.attacker=slot;hit.region=region(k);hit.bone=k;hit.along=g.v;
  hit.move=f.act;hit.time=time;hit.point=g.b;hit.local=g.n*surfaces[k].r;
  hit.velocity=velocity;hit.pose=orientation(u.x,f.face);hit.speed=speed;
  hit.amount=std::round(clamp(.55+.45*speed/((manual||f.act==Swipe)?6.:3.15),.55,1.)*tune.cap[manual?Swipe:f.act]);
  auto seg=shape(w.x,k);
  V axis=(seg.a-seg.b).unit(),side=axis.cross(std::abs(axis.z)<.95?V{0,0,-1}:V{1,0,0}).unit();
  hit.boneNormal={side.dot(g.n),axis.dot(g.n),side.cross(axis).dot(g.n)};
 }
 void resolve(BodyState*both,double h,int substep,ActionReport&out){
  auto sa=surfaces[a],sb=surfaces[b];
  Gap g=distance(shape(p->x,a),shape(q->x,b));
  if(g.d>0)return;
  if(g.n.sq()<.5){
   g.n=(mix_at(p->old,sa,g.u)-mix_at(q->old,sb,g.v)).unit();
   if(g.n.sq()<.5)g.n={1,0,0};
  }
  V before=mix_at(p->old,sa,g.u)-mix_at(q->old,sb,g.v);
  double depth=.000015-g.d;
  V slip=mix_at(p->x,sa,g.u)-mix_at(q->x,sb,g.v)-before;
  if(p!=q){
   double travelled=-slip.dot(g.n);
   double time=(substep+(travelled>1e-9?clamp(1.+g.d/travelled,0.,1.):0.))*h/dt;
   if(a>=steel&&b>=steel)out.crossed=true;
   if(a==steel&&b<steel)mark(*p,*q,int(p-both),b,g,h,time,out);
   if(b==steel&&a<steel)mark(*q,*p,int(q-both),a,{g.d,g.b,g.a,g.n*(-1.),g.v,g.u},h,time,out);
   if(a>=steel)out.press[p-both]+=depth;
   if(b>=steel)out.press[q-both]+=depth;
  }
  double friction=a>=steel&&b>=steel?.73:.42;
  V tangent=slip-g.n*slip.dot(g.n);
  V delta=(g.n*depth-tangent.limited(friction*depth))/(weight(*p,sa,g.u)+weight(*q,sb,g.v));
  shift(*p,sa,g.u,delta);shift(*q,sb,g.v,delta*(-1.));
 }
};
inline bool self_pair(int a,int b,bool held){
 if(a>=steel)return false;
 if(b>=steel){
  if(held&&(a==3||a==5||a==10||a==11))return false;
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
 int steps=1;
 for(int i:{0,1}){
  both[i].prepare(i?alive1:alive0);
  for(V v:both[i].v)steps=max(steps,int(std::ceil(v.len()*dt/.010)));
 }
 // Keep relative travel below the diameter of the narrowest collider.
 // Rebuild the candidate pairs on every substep, including after a fall.
 steps=clamp(steps,1,12);
 double h=dt/steps;
 for(int j=0;j<steps;j++){
  Bounds bounds[2][surfaces.size()];
  for(int i:{0,1}){
   both[i].integrate(h);
   for(int a=0;a<int(surfaces.size());a++)bounds[i][a]=Bounds::enclose(shape(both[i].x,a));
  }
  std::array<Patch,800> patches;
  int count=0;
  for(int i:{0,1})for(int k=i;k<2;k++){
   for(int a=0;a<int(surfaces.size());a++)for(int b=(i==k?a+1:0);b<int(surfaces.size());b++){
    if(!bounds[i][a].shares(bounds[k][b]))continue;
    if(i==k&&!self_pair(a,b,both[i].d.attached||both[i].d.opening))continue;
    if(distance(shape(both[i].x,a),shape(both[k].x,b)).d>.026)continue;
    patches[count++]={both+i,both+k,a,b};
   }
  }
  for(int pass=0;pass<10;pass++){
   for(auto&body:both)body.joints();
   for(int k=0;k<count;k++)patches[k].resolve(both,h,j,out);
   for(auto&body:both)body.ground();
  }
  // Converge the remaining inequalities when a joint or the floor
  // pushes a contact into another one on the last structural pass.
  for(int pass=0;pass<28;pass++){
   bool corrected=false;
   for(int k=0;k<count;k++){
    auto&c=patches[k];
    if(c.p==c.q)continue;
    if(distance(shape(c.p->x,c.a),shape(c.q->x,c.b)).d<-.000001){
     c.resolve(both,h,j,out);corrected=true;
    }
   }
   if(!corrected)break;
   for(auto&body:both)body.ground();
  }
  for(auto&body:both)body.finish(h);
 }
 for(auto&body:both)body.d.load=body.floor_impulse/(h*dt);
 for(int a=steel;a<int(surfaces.size());a++)for(int b=steel;b<int(surfaces.size());b++){
  auto g=distance(shape(both[0].x,a),shape(both[1].x,b));if(g.d<out.closest.d)out.closest=g;
 }
 return out;
}
}
