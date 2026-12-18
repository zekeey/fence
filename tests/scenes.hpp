#pragma once
#include "../native/record/tape.hpp"
namespace misura {
struct Trace{
 int t;Commands cmds;
 void key(int i,int key,double x=1,double y=0,int device=0){
  int n=int(cmds.size());cmds.push_back({i,t,n,t*16+n,key,x,y,device});
 }
 void tap(int i,int k){key(i,k);key(i,k,0);}
 void aim(int i,double x,double y){key(i,Fine);key(i,Motion,x/tune.fine,y/tune.fine);key(i,Fine,0);}
};
inline Settings blank(double gap){
 Settings c;c.gap=gap;c.levels[0]=c.levels[1]=0;return c;
}
inline Commands exchange(int t,int slot=0){
 Trace a{t};int j=1-slot;
 if(t==1)for(int i:{slot,j})a.key(i,Forward);
 if(t==119)for(int i:{slot,j})a.key(i,Forward,0);
 if(t==190){a.key(slot,Fine);a.key(slot,Right);}
 if(t==247)a.key(slot,Right,0);
 if(t>200&&t<400&&t%6==0)a.key(slot,Motion,0,.009);
 if(t==407)a.key(slot,Fine,0);
 if(t==412)a.key(slot,Motion,.22,-.022);
 if(t==513)a.tap(slot,Pull);
 if(t==590)a.tap(slot,Pull);
 if(t==610)a.aim(slot,-.22,-.095);
 if(t==665)a.tap(slot,Leap);
 if(t==687)a.key(slot,Back);
 if(t==739)a.key(slot,Back,0);
 if(t==780)a.aim(slot,-.02,-.18);
 if(t==815)a.tap(j,Push);
 if(t==945)a.aim(j,.77,.49);
 if(t==1052)a.aim(slot,.12,.04);
 if(t==1110)a.tap(slot,Leap);
 return a.cmds;
}
inline Commands finish(int t,int slot=0){
 Trace a{t};
 if(t==1){a.aim(1-slot,.74,.57);a.aim(slot,.098,-.127);}
 if(t==35)a.tap(slot,Pull);
 if(t==154)a.tap(slot,Push);
 return a.cmds;
}
inline double body_clearance(const Fighter& f){
 double gap=1e9;
 for(int a=0;a<Butt;a++)gap=min(gap,f.rig.joints[a].y-physics::radius[a]);
 return gap;
}
struct Overlap {double opposing=0,self=0;};
inline Overlap measure_overlap(const State& s){
 // Independently sample all opposing and enabled self contacts at the end
 // of the tick. Do not reuse the candidate list or the reported contacts.
 std::array<Shape,surfaces.size()> parts[2];
 std::array<physics::Bounds,surfaces.size()> boxes[2];
 for(int i:{0,1})for(size_t a=0;a<surfaces.size();a++){
  parts[i][a]=shape(s.players[i].rig.joints,int(a));
  boxes[i][a]=physics::Bounds::enclose(parts[i][a]);
 }
 Overlap worst;
 for(size_t a=0;a<surfaces.size();a++)for(size_t b=0;b<surfaces.size();b++)
  if(boxes[0][a].shares(boxes[1][b])){
   if(s.players[0].gone(int(a))||s.players[1].gone(int(b)))continue;
   if(a==steel&&s.players[0].slicing(int(b)))continue;
   if(b==steel&&s.players[1].slicing(int(a)))continue;
   // A blade may share space only with a region it has actually entered.
   if(a==steel&&b<steel&&s.players[0].pierces(region(int(b))))continue;
   if(b==steel&&a<steel&&s.players[1].pierces(region(int(a))))continue;
   auto first=parts[0][a],second=parts[1][b];
   worst.opposing=max(worst.opposing,-distance(first,second).d);
  }
 for(int i:{0,1}){
  auto& d=s.players[i].dynamics;
  for(int a=0;a<steel;a++)for(int b=a+1;b<int(surfaces.size());b++){
   if(s.players[i].gone(a)||s.players[i].gone(b))continue;
   if(!boxes[i][a].shares(boxes[i][b])||!physics::self_pair(a,b,d.attached))continue;
   double depth=-distance(parts[i][a],parts[i][b]).d;
   // Only the palm/forearm and released handle have a temporary allowance.
   if(d.opening&&physics::grip_pair(a,b))
    depth-=(surfaces[a].r+surfaces[b].r)*d.opening/physics::release_ticks;
   worst.self=max(worst.self,depth);
  }
 }
 return worst;
}
}
