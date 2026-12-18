// How each kind of injury changes the way a figure stands, moves and fights.
#include "scenes.hpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace misura;
struct Seen{double lean=0,roll=0,hand=9,speed=0,head=0,thrust=0,breath=0,stamina=0;int cough=0;bool fell=false;};
static Seen look(int slot,int organ,double harm){
 auto set=[&](State& s){auto& v=s.players[slot].vitals;if(organ>=0){v.harm[organ]=harm;if(organ==LungR||organ==LungL)v.air=min(v.air,.62);}v.pain=0.;};
 Seen out;State s(blank(7.));auto& f=s.players[slot];auto& x=f.rig.joints;
 double low=9,high=0;
 for(int t=1;t<=900;t++){
  set(s);step(s);out.fell|=f.dynamics.down;
  auto m=measure_overlap(s);assert(m.self<.00001);
  if(t>400){
   V spine=x[1]-x[0];out.lean+=spine.dot(f.front())/500.;out.roll+=spine.dot(f.side())/500.;out.head+=(x[Head]-x[1]).dot(f.front())/500.;
   low=min(low,x[1].y);high=max(high,x[1].y);
   if(f.vitals.cough>.5)out.cough++;
   if(organ>=0){
    Anatomy a(x);auto& o=organs[organ];V from=o.part==Part::Torso?a.hips:a.chest,y=o.part==Part::Torso?a.top:a.neck,r=o.part==Part::Torso?a.high:a.wide;
    V at=from+r*o.at.x+y*o.at.y+y.cross(r)*o.at.z;
    out.hand=min(out.hand,(x[10]-at).len());
   }
  }
 }
 out.breath=high-low;out.stamina=f.stamina;
 for(int t=0;t<360;t++){set(s);Trace r{s.tick+1};if(!t)r.key(slot,Forward);step(s,r.cmds);if(t>240)out.speed+=planar(f.dynamics.velocity_cm).len()/119.;}
 return out;
}
int main(){
 setvbuf(stdout,nullptr,_IONBF,0);
 struct{const char* name;int organ;}list[]={{"unhurt",-1},{"right lung",LungR},{"left lung",LungL},{"stomach",Stomach},{"liver",Liver},{"left kidney",KidneyL},{"heart",Heart},{"windpipe",Airway}};
 puts("                 lean   to the side  head   hand to wound  walks     chest moves");
 for(int slot:{0,1}){
  Seen well=look(slot,-1,0.);
  for(auto& q:list){
   Seen a=q.organ<0?well:look(slot,q.organ,q.organ==Heart?.30:.55);
   if(!slot)printf("%-12s  %5.1f cm  %+5.1f cm  %5.1f cm     %s  %.2f m/s  %4.1f mm%s\n",q.name,a.lean*100,a.roll*100,a.head*100,q.organ<0?"   -  ":(std::to_string(int(a.hand*100+.5))+" cm  ").c_str(),a.speed,a.breath*1000,a.cough?"  coughs":"");
   if(q.organ<0){assert(!a.fell&&a.breath<.004);continue;}

   assert(!a.fell&&a.lean>well.lean+.025&&a.speed<well.speed*.90&&a.hand<.29);
   if(q.organ==LungR)assert(a.roll>well.roll+.02&&a.cough&&a.breath>.005&&a.stamina<70.);
   if(q.organ==LungL)assert(a.roll<well.roll-.02&&a.cough);
   if(q.organ==Liver)assert(a.roll>well.roll+.02);
   if(q.organ==KidneyL)assert(a.roll<well.roll-.02);
   if(q.organ==Stomach)assert(a.lean>well.lean+.06);
  }
 }
 puts("PASS seven injuries, each held, carried and walked with in its own way, from both sides, without falling or overlapping");
 // Brought down, the body stops on its knees, and topples once too weak.
 for(int slot:{0,1}){
  State s(blank(7.));auto& f=s.players[slot];double least=9;
  for(int t=1;t<=1000;t++){if(t>60){f.vitals.flow=.36/(1.-.62*f.vitals.pain);}step(s);if(t>500)least=min(least,f.rig.joints[1].y);}
  assert(f.dynamics.kneel==1.&&least>.80&&f.rig.joints[6].y<.14&&f.rig.joints[12].y<.14&&f.ready_hand());
  V tip=f.rig.joints[Tip];double moved=0;
  for(int t=0;t<160;t++){f.vitals.flow=.36/(1.-.62*f.vitals.pain);Trace r{s.tick+1};if(t==5)r.tap(slot,Push);step(s,r.cmds);moved=max(moved,(f.rig.joints[Tip]-tip).len());}
  assert(moved>.12);
  for(int t=0;t<900;t++){f.vitals.flow=.13;step(s);}
  assert(f.rig.joints[1].y<.70&&f.dynamics.kneel<.1);
  if(!slot)printf("PASS kneels with the chest at %.2f m, still thrusts %.0f cm, and topples when too weak\n",least,moved*100);
 }
}
