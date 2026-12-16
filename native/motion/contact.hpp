#pragma once
#include <algorithm>
#include <cmath>
#include <array>
#include <vector>

// Metres, radians. Rigid shapes are finite round segments expressed in local
// coordinates. A path is linear in pivot, yaw and pitch, not endpoint position.
namespace motion {
using std::min; using std::max; using std::clamp;
struct V {
 double x=0,y=0,z=0;
 V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
 V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
 V operator*(double f)const{return {x*f,y*f,z*f};}
 V operator/(double f)const{return *this*(1./f);}
 double dot(V a)const{return x*a.x+y*a.y+z*a.z;}
 double sq()const{return dot(*this);}
 double len()const{return std::sqrt(sq());}
 V cross(V b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
 V unit()const{return *this*(1/max(1e-14,len()));}
 V limited(double m)const{return *this*(m/max(m,len()));}
};
inline V mix(V a,V b,double t){return a+(b-a)*t;}
struct Pose {
 V p; double yaw=0,pitch=0;
 V at(V a)const{
  double c=std::cos(yaw),s=std::sin(yaw),h=std::cos(pitch),v=std::sin(pitch);
  double f=a.z*h-a.y*v;
  return p+V{a.x*c+f*s,a.y*h+a.z*v,a.x*s-f*c};
 }
};
inline Pose mix(Pose a,Pose b,double t){return {mix(a.p,b.p,t),a.yaw+t*(b.yaw-a.yaw),a.pitch+t*(b.pitch-a.pitch)};}
struct Shape { V a,b; double r; };
inline Shape world(Pose p, Shape s){return {p.at(s.a),p.at(s.b),s.r};}
struct Gap {double d=1e9; V a,b,n; double u=0,v=0;};
inline Gap distance(Shape x, Shape y){
 V a=x.b-x.a,b=y.b-y.a,r=x.a-y.a;
 double aa=a.sq(),bb=b.sq(),ab=a.dot(b),ar=a.dot(r),br=b.dot(r),det=aa*bb-ab*ab;
 double s=0,t=0;
 if(bb<1e-24){if(aa>1e-24)s=clamp(-ar/aa,0.,1.);}
 else{
  if(det>1e-16*aa*bb)s=clamp((ab*br-bb*ar)/det,0.,1.);
  t=clamp((s*ab+br)/bb,0.,1.);
  if(aa>1e-24)s=clamp((ab*t-ar)/aa,0.,1.);
 }
 V pa=x.a+a*s,pb=y.a+b*t,n=(pa-pb).unit();
 return {(pa-pb).len()-x.r-y.r,pa-n*x.r,pb+n*y.r,n,s,t};
}
struct Sweep {
 Shape local; Pose start,end;
 Shape at(double t)const{return world(mix(start,end,t),local);}
 double turn()const{return std::abs(start.yaw-end.yaw)+std::abs(start.pitch-end.pitch);}
 double radius()const{return std::sqrt(max(local.a.sq(),local.b.sq()));}
 double bend()const{return radius()*turn()*turn()*.125;}
};
struct Hit {double t=2; Gap g; bool exhausted=false;};
// At the middle pose take a separating plane. Every point's maximum deviation
// from its chord is bounded by |local|*(|dyaw|+|dpitch|)^2 / 8. Projection
// uses BOTH endpoints and both times. Traverse earliest unresolved half first.
template<class Target,class Source>
inline Hit search(const Source&a,const Target&b,double lo,double hi,Shape a0,Shape b0,Shape a1,Shape b1,
                  double error,int depth,int&budget){
 double mid=(lo+hi)*.5;
 Shape am=a.at(mid),bm=b.at(mid);
 Gap g=distance(am,bm);
 if(g.d>0){
  V n=g.n;
  auto clearance=[&](Shape u,Shape v){return min(n.dot(u.a),n.dot(u.b))-max(n.dot(v.a),n.dot(v.b))-u.r-v.r;};
  if(min(clearance(a0,b0),clearance(a1,b1))>error+1e-12)return {};
  // A rotating separating axis, linearly interpolated, has norm <= 1.
  // Bound the dot products of the two chords in the Bernstein basis.
  auto u=distance(a0,b0),v=distance(a1,b1);
  if(min(u.d,v.d)>1e-12){
   bool safe=true;
   for(int i=0;i<2;i++)for(int j=0;j<2;j++){
    V x=(i?a0.b:a0.a)-(j?b0.b:b0.a),y=(i?a1.b:a1.a)-(j?b1.b:b1.a);
    double control=.5*(u.n.dot(y)+v.n.dot(x))-a0.r-b0.r;
    if(control<=2*error+1e-12)safe=false;
   }
   if(safe)return {};
  }
 }
 if(depth==0 || --budget<=0) return {lo,distance(a0,b0),budget<=0};
 Hit h=search(a,b,lo,mid,a0,b0,am,bm,error*.25,depth-1,budget);
 if(h.t<=1)return h;
 return search(a,b,mid,hi,am,bm,a1,b1,error*.25,depth-1,budget);
}
inline Hit first(Sweep a,Sweep b){
 Shape x=a.at(0),y=b.at(0);
 Gap g=distance(x,y);
 double range=((a.end.p-a.start.p)-(b.end.p-b.start.p)).len()+a.turn()*a.radius()+b.turn()*b.radius();
 if(g.d>range+1e-11)return {};
 if(g.d<=1e-12)return {0,g};
 int budget=768;
 return search(a,b,0,1,x,y,a.at(1),b.at(1),a.bend()+b.bend(),31,budget);
}
// A deforming segment has two independent endpoint trajectories. Reusing
// a rigid centre displacement misses e.g. a rotating forearm with a fixed elbow.
struct MovingSegment {
 Shape start,end;
 Shape at(double t)const{return {mix(start.a,end.a,t),mix(start.b,end.b,t),start.r};}
};
// Endpoints move linearly over one solver substep. A positive end gap
// alone cannot rule out a glancing hit. First try the final separating
// plane at the start, which rejects most candidate pairs without a search.
inline Hit between(MovingSegment a,MovingSegment b,Gap end){
 auto x=a.start,y=b.start;
 V n=end.n;
 if(min(n.dot(x.a),n.dot(x.b))-max(n.dot(y.a),n.dot(y.b))>x.r+y.r)return {};
 if(distance(x,y).d<=0.)return {}; // resolving a previous contact
 int budget=128;
 constexpr int depth=31;
 auto h=search(a,b,0.,1.,x,y,a.end,b.end,0.,depth,budget);
 if(h.t>1.||h.exhausted)return {};
 // The interval search returns a lower bound with a 1e-12 m margin.
 // If the upper bound is still just outside, advance through that margin
 // at the approach speed. A near miss must never generate an impulse.
 double t=min(1.,h.t+std::ldexp(1.,-depth));
 Gap g=distance(a.at(t),b.at(t));
 if(g.d>0.){
  V da=mix(a.end.a-x.a,a.end.b-x.b,g.u);
  V db=mix(b.end.a-y.a,b.end.b-y.b,g.v);
  double closing=g.n.dot(db-da);
  if(closing<=0.)return {};
  t=min(1.,t+(2.*g.d+1e-12)/closing);
  g=distance(a.at(t),b.at(t));
 }
 return g.d<=0.?Hit{t,g}:Hit{};
}
inline Hit first_moving(Sweep a,MovingSegment b){
 Shape x=a.at(0),y=b.start;
 double range=(a.end.p-a.start.p).len()+a.turn()*a.radius()+
              max((b.end.a-y.a).len(),(b.end.b-y.b).len());
 auto g=distance(x,y);
 if(g.d>range+1e-11)return {};
 // At a previous time of impact the shapes may be touching to roundoff.
 // Sweep from the current clearance, allowing separation but no deeper move.
 if(g.d<1e-9){
  if(g.d<0 && distance(a.at(1),b.end).d<g.d*.5)return {0,g};
  double inset=1e-8-g.d;
  y.r-=inset;b.start.r=y.r;b.end.r=y.r;
 }
 int budget=768;
 return search(a,b,0,1,x,y,a.at(1),b.end,a.bend(),31,budget);
}
using Pair=std::array<Pose,2>;
struct Node{double time; Pair poses;};
struct Touch{double time;int i,j; Gap gap;};
struct Path{
 std::vector<Node> points; std::vector<Touch> contacts;
 int stalls=0;
 Pair sample(double t)const{
  for(unsigned i=1;i<points.size();++i)if(t<=points[i].time){
   const auto &u=points[i-1],&v=points[i];double k=clamp((t-u.time)/max(1e-15,v.time-u.time),0.,1.);
   return {mix(u.poses[0],v.poses[0],k),mix(u.poses[1],v.poses[1],k)};
  }
  return points.back().poses;
 }
};
using Mesh=std::vector<Shape>;
inline Gap closest(Pair poses,const Mesh&a,const Mesh&b){
 Gap g;
 for(auto&s:a)for(auto&r:b){
  auto d=distance(world(poses[0],s),world(poses[1],r));if(d.d<g.d)g=d;
 }
 return g;
}
inline Path solve(Pair p,Pair goal,const Mesh&a,const Mesh&b,double friction=0){
 Path path; path.points.push_back({0,p}); double t=0;
 for(int step=0;step<20&&t<1;step++){
  double earliest=2;
  std::vector<Touch> group;
  for(int i=0;i<(int)a.size();i++)for(int j=0;j<(int)b.size();j++){
   auto h=first({a[i],p[0],goal[0]},{b[j],p[1],goal[1]});
   if(h.t>1||h.t>earliest+1e-6)continue;
   if(h.exhausted)++path.stalls;
   if(h.t<earliest-1e-6)group.clear();
   earliest=min(earliest,h.t); group.push_back({t+(1-t)*h.t,i,j,h.g});
  }
  if(earliest>1){path.points.push_back({1,goal});t=1;break;}
  // Keep a microscopic verified gap. Subsequent tangential paths are swept again.
  double u=max(0.,earliest*.987-0.0005);
  for(int k=0;k<2;++k)p[k]=mix(p[k],goal[k],u);
  t+=u*(1-t);
  if(u>0)path.points.push_back({t,p});
  if(step==4||step==8||step==12||step==16)for(int k=0;k<2;k++)goal[k]=mix(p[k],goal[k],.44);
  for(auto&touch:group)path.contacts.push_back(touch);
  // Reproject onto all active normal half-spaces. A new constraint may
  // otherwise undo the previous correction in a crowded encounter.
  for(int pass=0;pass<(step?10:1);++pass)for(auto &touch:path.contacts){
   V n=touch.gap.n;
   auto sa=a[touch.i],sb=b[touch.j];
   auto ga=world(goal[0],sa),gb=world(goal[1],sb);
   V va=mix(ga.a,ga.b,touch.gap.u),vb=mix(gb.a,gb.b,touch.gap.v);
   double loss=sa.r+sb.r-(va-vb).dot(n);
   double bias=.000038+min(.00065,(Sweep{sa,p[0],goal[0]}.bend()+Sweep{sb,p[1],goal[1]}.bend())*6.);
   if(step>0)bias+=min(.00026,step*.000045);
   if(step>5)bias=.000012;
   if(loss+bias<=0)continue;
   // Include rotational compliance when two or more normals constrain
   // the same pair. The requested turn is a soft motor, not a hard pivot.
   // Resist the relative travel of the two *material* points, not the
   // apparent speed of the geometric crossing. Apply friction only once.
   if(friction>0 && step==0 && pass==0 && loss>0){
    auto ca=world(p[0],sa),cb=world(p[1],sb);
    V rel=(va-mix(ca.a,ca.b,touch.gap.u))-(vb-mix(cb.a,cb.b,touch.gap.v));
    V slip=rel-n*rel.dot(n);
    V drag=(slip*.78).limited(friction*loss);
    goal[0].p=goal[0].p-drag*.5;
    goal[1].p=goal[1].p+drag*.5;
   }
   double invI=step>0?2.5:0,weight=2;
   double yaw[2],pitch[2];
   for(int k=0;k<2;k++){
    V arm=(k?vb:va)-goal[k].p;
    V jac=arm.cross(n)*(k?-1.:1.);
    yaw[k]=-jac.y;
    pitch[k]=jac.x*std::cos(goal[k].yaw)+jac.z*std::sin(goal[k].yaw);
    weight+=invI*(yaw[k]*yaw[k]+pitch[k]*pitch[k]);
   }
   double lambda=(loss+bias)/weight;
   for(int k=0;k<2;k++){
    goal[k].p=goal[k].p+n*(k?-lambda:lambda);
    goal[k].yaw+=lambda*invI*yaw[k];goal[k].pitch+=lambda*invI*pitch[k];
   }
  }
 }
 if(t<1){++path.stalls;path.points.push_back({1,p});}
 return path;
}
}
