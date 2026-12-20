#pragma once
#include <vector>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include "../combat/profile.hpp"
namespace misura {
enum Key {Motion=0,Forward,Back,Left,Right,Fine,Push,Pull,Leap,Clear,Release,LeanLeft,LeanRight};
struct Command {int slot=0,tick=0,order=0,seq=0,key=0; double x=0,y=0; int device=0;};
using Commands=std::vector<Command>;
struct Filter{
 bool held[9]={}; int wheel_at=-1000,last=-1000;
 double samples[9]={},ys[9]={}; int stamp[9]={};
 bool armed=true; double speed=0,stroke_x=0,stroke_y=0;
 void forget(){std::fill_n(samples,9,0);std::fill_n(ys,9,0);armed=true;last=-1000;speed=0;}
 bool edge(const Command&c){
  if(c.key==Clear){*this=Filter{};return false;}
  if(c.key<1||c.key>8)return false;
  if(c.device==1){
   int quiet=c.tick-wheel_at;wheel_at=c.tick;
   return quiet>=tune.wheel_quiet&&c.x>0;
  }
  if(held[c.key]==(c.x>0))return false;
  held[c.key]=c.x>0;
  if(c.key==Fine)forget();
  return c.x>0;
 }
 void idle(int tick){if(tick-last>tune.swipe_history){armed=true;speed=0;}}
 bool flick(int tick,double x,double y,double& slope){
  if(held[Fine])return false;
  int j=tick%9; if(stamp[j]!=tick){samples[j]=ys[j]=0;stamp[j]=tick;}
  if(x*samples[j]<0){samples[j]=ys[j]=0;}
  samples[j]+=x;ys[j]+=y;
  double dx=0,dy=0,path=0;int span=1;
  for(int i=0;i<9;++i)if(tick-stamp[i]<=tune.swipe_history){
   dx+=samples[i];dy+=ys[i];path+=std::abs(samples[i]);
   if(samples[i]!=0)span=std::max(span,tick-stamp[i]+1);
  }
  speed=std::abs(dx)*240./span;
  if(speed<tune.quiet_rate)armed=true;
  if(std::abs(x)>1e-5)last=tick;
  if(armed&&std::abs(dx)>=tune.swipe_travel&&std::abs(dx)>.81*path&&speed>=tune.swipe_rate){
   armed=false;stroke_x=dx;stroke_y=dy;slope=dy/dx;return true;
  }
  return false;
 }
};
}
