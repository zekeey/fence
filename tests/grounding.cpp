#include "scenes.hpp"
#include <cassert>
#include <cstdio>
using namespace misura;
static V centre(Fighter&f,bool velocity){
 physics::BodyState b(f);
 V sum{};
 for(int i=0;i<N;i++)sum=sum+(velocity?b.v[i]:b.x[i])*b.mass[i];
 return sum/b.total;
}
static void drop(){
 for(bool powered:{true,false}){
  State s(blank(5.85));
  for(int t=0;t<160;t++)step(s);
  auto&f=s.players[0];auto&d=f.dynamics;
  for(auto&x:f.rig.joints)x.y+=1.5;
  for(auto&v:d.velocity)v={.75,0,0};
  d.limp=!powered;physics::BodyState(f).measure();
  for(int t=1;t<=75;t++){
   Trace row{s.tick+1}; // issue advance while entirely off the ground
   if(t==1)row.key(0,Forward);
   step(s,row.cmds);
   V v=centre(f,true);
   assert(!d.support&&d.load==0);
   assert(std::abs(v.x-.75)<1e-8&&std::abs(v.y+gravity*t*dt)<1e-8);
  }
 }
 puts("PASS airborne momentum and gravitational acceleration with muscles on and off");
}
static void recovery(){
 for(int i:{0,1}){
  State s(blank(5.85));
  double lowest=2.,high=0;
  auto&f=s.players[i];
  for(int t=1;t<=1850;t++){
   Trace row{t};
   if(t==1)row.key(i,Forward);
   if(t==201||t==700)row.key(i,Release);
   if(t==211)row.key(i,Forward,0);
   step(s,row.cmds);
   auto&j=f.rig.joints;
   lowest=min(lowest,j[1].y);high=max(high,j[0].y);
   for(int n=0;n<N;n++)assert(j[n].y>=physics::radius[n]-1e-9);
   if(t==690)assert(f.dynamics.down&&f.dynamics.limp);
  }
  assert(lowest<.6&&high<1.12&&f.rig.joints[1].y>1.25);
  assert(!f.dynamics.down&&f.dynamics.support&&f.dynamics.attached);
  assert(std::abs(f.dynamics.load-physics::BodyState(f).total*gravity)<60);
 }
 puts("PASS moving collapse, return through foot support, stable resting load, both slots");
}
static void fatal(){
 State base(blank(5.85));
 for(int t=0;t<220;t++)step(base);
 V landed[2];
 for(int i:{0,1}){
  State s=base;auto&f=s.players[0];auto&d=f.dynamics;
  for(auto&v:d.velocity)v.x=i?1.7:-1.7;
  s.score.hp[0]=.01;s.score.bleed[0]=3.;
  for(int t=0;t<960;t++){
   step(s);
   assert(s.finish==221&&s.score.verdict.reason==Loss&&!d.attached&&d.limp&&d.control==0);
   if(t==0)assert(std::abs(centre(f,true).x)>1.35);
  }
  landed[i]=f.rig.joints[1];
  assert(landed[i].y<.5&&f.rig.joints[Tip].y<.30);
  assert((pivot(f.rig.joints)-f.rig.joints[4]).len()>.07);
 }
 assert(landed[1].x-landed[0].x>.65);
 puts("PASS opposing initial velocities produce different landings, continued gravity and independent equipment");
}
int main(){drop();recovery();fatal();}
