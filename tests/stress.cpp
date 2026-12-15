#include "../native/motion/contact.hpp"
#include <random>
#include <cstdio>
#include <limits>
#include <cassert>
using namespace motion;
namespace reference {
using R=long double;
struct P {
 R x,y,z;
 P operator+(P v)const{return {x+v.x,y+v.y,z+v.z};}
 P operator-(P v)const{return {x-v.x,y-v.y,z-v.z};}
 P operator*(R a)const{return {x*a,y*a,z*a};}
 R dot(P b)const{return x*b.x+y*b.y+z*b.z;}
 P cross(P b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
 R sq()const{return dot(*this);}
};
P lift(V a){return {a.x,a.y,a.z};}
P endpoint(Sweep a,V p,R t){
 R y=(1-t)*a.start.yaw+t*a.end.yaw,x=(1-t)*a.start.pitch+t*a.end.pitch;
 R cy=cosl(y),sy=sinl(y),cx=cosl(x),sx=sinl(x);
 P delta=P{cy,0,sy}*p.x+P{-sy*sx,cx,cy*sx}*p.y+P{sy*cx,sx,-cy*cx}*p.z;
 return lift(a.start.p)*(1-t)+lift(a.end.p)*t+delta;
}
R point(P p,P a,P b){
 auto u=b-a;R t=std::clamp((p-a).dot(u)/std::max(1e-26L,u.sq()),0.L,1.L);
 return (p-(a+u*t)).sq();
}
R sep(Sweep a,Sweep b,R t){
 P p=endpoint(a,a.local.a,t),q=endpoint(a,a.local.b,t);
 P r=endpoint(b,b.local.a,t),s=endpoint(b,b.local.b,t);
 R d=std::min({point(p,r,s),point(q,r,s),point(r,p,q),point(s,p,q)});
 P u=q-p,v=s-r,n=u.cross(v);
 R h=n.sq();
 if(h>1e-30L){
  R l=(r-p).cross(v).dot(n),k=(r-p).cross(u).dot(n);
  if(l>=0&&l<=h&&k>=0&&k<=h)d=std::min(d,(r-p).dot(n)*(r-p).dot(n)/h);
 }
 return sqrtl(d)-a.local.r-b.local.r;
}
// Independent interval test. Reject by the sum of endpoint speed bounds.
// A proven overlap at any witness is enough. Report unresolved grazes.
int judge(Sweep a,Sweep b,R lo,R hi,R speed,int&budget){
 R mid=(lo+hi)*.5;
 R d=sep(a,b,mid);
 if(d<0)return 1;
 if(d>speed*(hi-lo)*.5L+1e-16L)return 0;
 if(--budget<=0||hi-lo<1e-12)return -1;
 int left=judge(a,b,lo,mid,speed,budget);
 if(left==1)return 1;
 int right=judge(a,b,mid,hi,speed,budget);
 return right?right:left;
}
}
int main(){
 std::mt19937 rng(7642026);
 auto rnd=[&](){return double(rng())/4294967296.;};
 int miss=0,extra=0,unknown=0,hits=0,unsafe=0,held=0;
 double low=1e3;int tested=0;
 for(int i=0;i<100000;i++){
  auto vec=[&](){return V{rnd()-.5,rnd()-.5,rnd()-.5};};
  Sweep a{{{0,0,-.12},{0,0,1.13},.014},{vec(),rnd()*6,rnd()-.5},{vec(),rnd()*6,rnd()-.5}};
  Sweep b{{{0,0,-.12},{0,0,1.13},.014},{vec(),rnd()*6,rnd()-.5},{vec(),rnd()*6,rnd()-.5}};
  if(i%5==0){
   a.end={a.start.p+vec()*.2,a.start.yaw+(rnd()-.5)*.17,a.start.pitch+.07};
   b.end={b.start.p+vec()*.1,b.start.yaw-(rnd()-.5)*.17,b.start.pitch-.07};
  }
  if(i%5==1){
   double y=.028+(rnd()-.5)*.0008;
   a={{{-.87,0,0},{.87,0,0},.014},{{0,0,-.94}},{{0,0,.9}}};
   b={{{0,0,-.4},{0,0,.3},.014},{{0,y,0}},{{0,y,0}}};
  }
  if(i%5==2){
   b.local={{-.146,0,.10},{.146,0,.10},.015};
   b.end.yaw=b.start.yaw+.04;
  }
  if(i%5==3){
   a.local={{-.88,0,0},{.88,0,0},.012};a.start={{0,.6,0}};a.end={{0,-.72,0}};
   b.local={{0,0,-.97},{0,0,.97},.012};b.start={{rnd()-.5,-.42,0}};b.end={{.08,.53,0}};
  }
  auto h=first(a,b);
  double bound=(a.end.p-a.start.p).len()+(b.end.p-b.start.p).len()+a.turn()*a.radius()+b.turn()*b.radius();
  int budget=100000;
  int ref=i%5==1?int(b.start.p.y<.028):(reference::sep(a,b,0)<0?1:reference::judge(a,b,0,1,bound*1.00000001,budget));
  if(ref<0&&h.t<=1&&reference::sep(a,b,min(1.,h.t+2e-8))<0)ref=1;
  if(ref<0)unknown++;
  if(ref==1)hits++;
  if(ref==1&&h.t>1){miss++;std::printf("miss %d\n",i);}
  if(ref==0&&h.t<=1){extra++;std::printf("extra %d\n",i);}
  if(i%10==5&&reference::sep(a,b,0)>1e-9){
   Path path=solve({a.start,b.start},{a.end,b.end},{a.local},{b.local});
   ++tested;held+=path.stalls;
   for(double alpha:{.1,.3,.55,.7,.95,1.}){
    auto pp=path.sample(alpha);
    double d=distance(world(pp[0],a.local),world(pp[1],b.local)).d;
    low=min(low,d);if(d< -1e-8)unsafe++;
   }
  }
 }
 printf("seed 7642026 | pairs 100000 | reference hits %d | unresolved %d | missed %d | false %d | response cases %d | unsafe samples %d | minimum %.12g m | budget holds %d\n",hits,unknown,miss,extra,tested,unsafe,low,held);
 return miss||extra||unknown||unsafe;
}
