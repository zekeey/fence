// Compile against each revision with tools/pressure.sh. This file only
// reads public state shared with 0.4.0. It never changes the forces.
#include "pressure_pose.hpp"
#include <cassert>
#include <cstdio>
using namespace misura;

static double momentum(Fighter& f){
 physics::BodyState b(f);
 double p=0.;
 for(int a=0;a<N;a++)p+=b.mass[a]*b.v[a].y;
 return p;
}

int main(){
 State s=pressure_pose();
 int count=0,longest=0,peak_tick=0;
 double peak=0.,floor=0.,opponent=0.;
 for(int t=s.tick+1;t<=2450;t++){
  double before[]={momentum(s.players[0]),momentum(s.players[1])};
  step(s,pressure_commands(t));
  auto& f=s.players[1];
  double sole=1e9;
  for(int a:physics::feet)sole=min(sole,f.rig.joints[a].y-physics::radius[a]);
  count=f.dynamics.support?0:count+1;
  longest=max(longest,count);
  if(sole>peak){peak=sole;peak_tick=t;}
  if(t==2400)
   printf("Tick 2400    sole %.3f mm    body floor load %.1f N    vertical speed %+.3f m/s\n",
          sole*1000,f.dynamics.load,f.dynamics.velocity_cm.y);
  if(t<2318||t>2426)continue;
  // Vertical impulse balance for the full figure, including the held
  // object. It never contacts the floor here. Opposing forces must cancel.
  double exchange[2];
  for(int i:{0,1}){
   physics::BodyState b(s.players[i]);
   for(int a=Butt;a<N;a++)assert(b.x[a].y>physics::radius[a]+.01);
   exchange[i]=momentum(b.f)-before[i]+(b.total*gravity-b.d.load)*dt;
  }
  assert(std::abs(exchange[0]+exchange[1])<1.e-7);
  floor+=f.dynamics.load*dt;
  opponent+=exchange[1];
 }
 printf("Longest unsupported interval    %d ticks    peak gap %.3f mm",longest,peak*1000);
 if(peak_tick)printf(" at tick %d",peak_tick);
 puts("");
 printf("Ticks 2318-2426    vertical impulse from floor %+.3f N s    from opponent %+.3f N s\n",
        floor,opponent);
}
