// Place a pair just inside the circular boundary, already moving outwards.
// Test angled collisions, loss of muscle power and a released object.
#include "scenes.hpp"
#include <cassert>
#include <cstdio>
using namespace misura;
int main(){
 int runs=0,contacts=0,falls=0,steps=0;
 double opposing=0.,self=0.,wall=0.,floor=0.,grip=0.;
 for(int side:{0,1})for(int equipment=0;equipment<4;equipment++)
 for(int angle=-6;angle<=6;angle++)for(int action=0;action<3;action++){
  Settings cfg=blank(1.75);
  cfg.armour=equipment&1; cfg.style=equipment>>1;
  State s(cfg);
  double theta=angle*pi/15.;
  V outward{std::sin(theta),0.,(side?-1.:1.)*std::cos(theta)};
  double shift=6.08;
  for(auto& f:s.players)for(int a=0;a<N;a++){
   V p=planar(f.rig.joints[a]);
   double b=p.dot(outward),r=6.08-physics::radius[a];
   shift=min(shift,std::sqrt(b*b+r*r-p.sq())-b);
  }
  for(auto& f:s.players){
   for(int a=0;a<N;a++){
    f.rig.joints[a]=f.rig.joints[a]+outward*(shift-.008);
    f.dynamics.velocity[a]=outward*1.8;
   }
   physics::BodyState(f).measure();
  }
  if(action==2){s.score.hp[side]=.001;s.score.bleed[side]=5.;}
  bool reached=false,down=false;
  for(int t=1;t<=1200;t++){
   Trace row{t};
   if(t==1){row.key(1-side,Forward);row.key(side,Back);}
   if(action==1&&(t==2||t==395))row.key(side,Release);
   if(t==470){row.key(1-side,Clear);row.key(side,Clear);}
   step(s,row.cmds);
   steps++;
   down|=s.players[side].dynamics.down;
   auto gaps=measure_overlap(s);
   opposing=max(opposing,gaps.opposing);self=max(self,gaps.self);
   for(auto& f:s.players){
    auto& d=f.dynamics;auto& x=f.rig.joints;
    for(int a=0;a<N;a++){
     assert(std::isfinite(x[a].sq())&&std::isfinite(d.velocity[a].sq()));
     double depth=planar(x[a]).len()+physics::radius[a]-6.08;
     reached|=depth>=-1.e-6;
     wall=max(wall,depth);
     floor=max(floor,physics::radius[a]-x[a].y);
    }
    if(d.attached)grip=max(grip,(x[4+6*d.holding]-mix(x[Butt],x[Tip],palm_at(f.grip,d.holding))).len());
   }
   if(max(opposing,self)>1.e-5||wall>1.e-8||floor>1.e-8||grip>.006){
    printf("ERROR side %d equipment %d angle %d action %d tick %d, gaps %.6f %.6f wall %.6f floor %.6f grip %.6f mm\n",
     side,equipment,angle,action,t,opposing*1000,self*1000,wall*1000,floor*1000,grip*1000);
    return 1;
   }
  }
  if(action==2)assert(s.finish==1&&!s.players[side].dynamics.attached);
  contacts+=reached;falls+=down;runs++;
 }
 assert(contacts==runs&&falls>0);
 printf("PASS %d cases, %d ticks, %d reached the wall, %d included a fall\n",runs,steps,contacts,falls);
 printf("Peak depths in mm, opposing %.6f, self %.6f, wall %.6f, floor %.6f, grip error %.3f\n",
        opposing*1000,self*1000,wall*1000,floor*1000,grip*1000);
}
