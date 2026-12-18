// Where the organs are, how exactly a blade cuts them, and how each one fails.
#include "scenes.hpp"
#include <cassert>
#include <cstdio>
#include <random>
using namespace misura;

struct Placed{V c,x,y,z;};
static Placed place(const Anatomy& b,const Organ& o){
 V y=o.part==Part::Torso?b.top:b.neck,x=b.wide;
 if(o.part==Part::Torso){x=mix(b.low,b.high,clamp(o.at.y/.434,0.,1.));x=(x-y*x.dot(y)).unit();}
 V z=y.cross(x),from=o.part==Part::Torso?b.hips:o.part==Part::Neck?b.chest:b.head;
 return {from+x*o.at.x+y*o.at.y+z*o.at.z,x,y,z};
}
static bool within(const Placed& p,const Organ& o,V q){
 V d=q-p.c;double x=d.dot(p.x)/o.half.x,y=d.dot(p.y)/o.half.y,z=d.dot(p.z)/o.half.z;
 return o.tube?std::abs(y)<=1.&&x*x+z*z<=1.:x*x+y*y+z*z<=1.;
}

static void anatomy(){
 // Litres in a living adult, including the blood or air inside.
 struct{int id;double low,high;} real[]={{Brain,1.1,1.45},{Heart,.50,.80},{LungR,2.2,3.3},{LungL,1.9,2.8},
  {Liver,1.3,1.9},{Spleen,.10,.25},{KidneyR,.11,.19},{KidneyL,.11,.19},{Stomach,.3,1.}};
 for(auto& r:real){
  V h=organs[r.id].half;double litres=4./3.*pi*h.x*h.y*h.z*1000.;
  assert(litres>=r.low&&litres<=r.high);
 }
 // Heart left of the middle, liver right, spleen left, right kidney lower.
 assert(organs[Heart].at.x<0&&organs[Liver].at.x>0&&organs[Spleen].at.x<0&&organs[KidneyR].at.y<organs[KidneyL].at.y);
 // Every organ lies under the skin, in guard and while turning.
 double thinnest=1;int poses=0;
 for(int slot:{0,1})for(double aim:{-.8,0.,.8}){
  State s(blank(6.));Trace row{1};row.aim(slot,aim,.1);step(s,row.cmds);for(int t=0;t<200;t++)step(s);
  Anatomy b(s.players[slot].rig.joints);auto skin=body(s.players[slot]);poses++;
  for(auto& o:organs){
   auto p=place(b,o);
   for(int i=0;i<24;i++)for(int k=0;k<=12;k++){
    double a=i*pi/12,e=-pi/2+k*pi/12;
    V d=o.tube?V{std::cos(a),-1.+k/6.,std::sin(a)}:V{std::cos(e)*std::cos(a),std::sin(e),std::cos(e)*std::sin(a)};
    V q=p.c+p.x*(d.x*o.half.x)+p.y*(d.y*o.half.y)+p.z*(d.z*o.half.z);
    double depth=-1;
    for(auto& l:skin)depth=max(depth,-distance({q,q,0.},l).d);
    if(depth<.004)fprintf(stderr,"%s %.4f\n",organ_names[&o-&organs[0]],depth);
    assert(depth>=.004);thinnest=min(thinnest,depth);
   }
  }
 }
 printf("PASS 9 organ volumes in the human range, all 19 parts at least %.0f mm under the skin in %d poses\n",thinnest*1000,poses);
}

static void exact(){
 // Compare with walking along the blade in 0.1 mm steps.
 std::mt19937 random(7);std::uniform_real_distribution<double> u(-1.,1.);
 State s(blank(6.));Anatomy b(s.players[1].rig.joints);
 double worst=0;int touched=0,total=0;
 for(int n=0;n<6000;n++){
  auto& o=organs[n%Organs];auto p=place(b,o);
  V axis=V{u(random),.6*u(random),u(random)}.unit();
  V aim=p.c+p.x*(1.3*u(random)*o.half.x)+p.y*(1.3*u(random)*o.half.y)+p.z*(1.3*u(random)*o.half.z);
  V tip=aim+axis*(.15*u(random));
  V edge=V{u(random),u(random),u(random)};edge=(edge-axis*edge.dot(axis)).unit();
  double got=b.cut(o,tip,axis,edge);
  double w=half_width(max(0.,(tip-p.c).dot(axis))),best=0;
  for(double k:{0.,w,-w}){
   double sum=0;
   for(double d=.00005;d<.6;d+=.0001)sum+=within(p,o,tip-axis*d+edge*k)*.0001;
   best=max(best,sum);
  }
  worst=max(worst,std::abs(best-got));total++;touched+=got>0;
 }
 assert(worst<.0003&&touched>total/4);
 printf("PASS %d random blades against a 0.1 mm walk, %d reached an organ, largest difference %.2f mm\n",total,touched,worst*1000);
}

static void progress(){
 // Push a blade through, hold it, draw it back and push it in again.
 // Only new length does harm, and the loss adds up to the harm done.
 for(int slot:{0,1})for(int k=0;k<Organs;k++){
  State s(blank(6.));auto& holder=s.players[slot];auto& v=s.players[1-slot];int i=1-slot;
  auto& o=organs[k];auto p=place(Anatomy(v.rig.joints),o);
  Engagement e;e.part=o.part==Part::Head?1:0;e.id=1;
  V axis=(p.z*(-1.)+p.x*.1).unit();double loss=0,harm=0;
  auto put=[&](double past){
   auto& x=holder.rig.joints;x[Tip]=p.c+axis*past;x[Butt]=x[Tip]-axis*length;
   V c=mix(x[Butt],x[Tip],guard_at);x[GuardR]=c+p.y*.143;x[GuardL]=c-p.y*.143;
   Reached now;reach(e,holder,v,s.score,i,now);loss+=now.loss;
   assert(now.loss>=0&&v.vitals.harm[k]>=harm);harm=v.vitals.harm[k];
  };
  put(-.30);assert(harm==0.);
  for(double d=-.15;d<=.15;d+=.002)put(d);
  put(.15);
  double after=harm,lost=loss;assert(after>.25&&e.organ>=0&&e.organ<=k);
  for(int n=0;n<50;n++)put(.15);
  for(double d=.15;d>=-.15;d-=.002)put(d);
  for(double d=-.15;d<=.15;d+=.002)put(d);
  assert(harm-after<1e-6&&loss-lost<1e-6); // The loop counters drift by rounding.
  double all=0;for(int n=0;n<Organs;n++)all+=v.vitals.harm[n]*organs[n].bleed;
  assert(std::abs(loss+e.held-all)<1e-9&&std::abs(s.score.bleed[i]-loss)<1e-12);
 }
 puts("PASS 38 passages, harm only from new length, none at rest, on the way out or back through, loss matches the harm");
}

static void failing(){
 // One ruined part at a time, opened and left to run.
 puts("Ruined part        falls   passes out   dies   (seconds)");
 double dead[Organs]={};
 for(int k=0;k<Organs;k++){
  double times[2][3];
  for(int slot:{0,1}){
   State s(blank(6.));auto& f=s.players[slot];auto& o=organs[k];
   for(int t=0;t<120;t++)step(s);
   // Straight through from the front, then the blade is gone.
   auto& h=s.players[1-slot];auto saved=h;auto p=place(Anatomy(f.rig.joints),o);
   Engagement e;e.part=o.part==Part::Head?1:0;Reached now;
   f.vitals.harm.fill(1.);f.vitals.harm[k]=0.; // Count this part alone.
   V axis=p.z*(-1.);auto& x=h.rig.joints;
   // Enough length, whatever the shape.
   for(int n=0;n<40&&f.vitals.harm[k]<1.;n++){
    e.cuts.fill(0.);x[Tip]=p.c+axis*.2;x[Butt]=x[Tip]-axis*length;
    V c=mix(x[Butt],x[Tip],guard_at);x[GuardR]=c+p.y*.1;x[GuardL]=c-p.y*.1;
    reach(e,h,f,s.score,slot,now);
   }
   double full=f.vitals.harm[k];f.vitals.harm.fill(0.);f.vitals.harm[k]=full;
   s.score.bleed[slot]+=e.held+.56;h=saved;
   assert(std::abs(full-1.)<1e-9);
   int fall=0,out=0,start=s.tick;bool armed=false;
   while(s.finish<0&&s.tick<60000){
    step(s);
    if(!fall&&f.rig.joints[0].y<.6)fall=s.tick-start;
    if(!out&&f.vitals.out)out=s.tick-start;
    if(fall&&!out&&f.dynamics.down&&f.ready_hand())armed=true;
   }
   assert(s.finish>0&&s.score.verdict.winner==1-slot&&fall&&fall<=s.finish-start);
   assert(armed||k==Brain||k==HighCord||k==LowCord);
   times[slot][0]=fall*dt;times[slot][1]=out*dt;times[slot][2]=(s.finish-start)*dt;
  }
  auto& t=times[0];
  printf("%-16s  %6.1f  %s  %6.1f\n",organ_names[k],t[0],t[1]>0||k<2?(std::to_string(t[1]).substr(0,5)+"     ").c_str():"  -       ",t[2]);
  for(int n=0;n<3;n++)assert(std::abs(times[0][n]-times[1][n])<2.5);
  dead[k]=t[2];
  if(k<2)assert(t[0]<1.5&&t[1]<.1);
  else assert(t[2]>8.);
 }
 for(int slow:{LungR,LungL,Liver,Spleen,KidneyR,KidneyL,Stomach,Bowel})for(int fast:{Heart,Aorta,CarotidR,CarotidL,Cava})assert(dead[slow]>dead[fast]);
 puts("PASS only the brain and upper spine drop anyone on the spot, vessels before soft organs, the fallen keep their sword");
}

static void drawn(){
 // Nobody walks about with a sword its owner has lost. They draw it out,
 // and the hands and the blade push equally.
 double longest=0;
 for(int slot:{0,1})for(int action:{Quick,Lunge}){
  State s(blank(1.75));auto& f=s.players[slot];auto& v=s.players[1-slot];int hit=0,out=0;
  for(int t=1;t<=2400&&!out;t++){
   Trace row{t};
   if(t==1){row.aim(1-slot,.74,.57);row.aim(slot,.098,-.127);}
   if(t==154)row.tap(slot,action==Lunge?Leap:Push);
   step(s,row.cmds);
   if(f.lodged()&&!hit){hit=t;}
   if(hit&&t==hit+40){assert(f.lodged());f.dynamics.attached=false;f.dynamics.opening=physics::release_ticks;}
   if(hit&&t>hit+40&&!f.engaged())out=t-hit;
   assert(planar(v.dynamics.velocity_cm).len()<2.5);
  }
  assert(hit&&out&&s.score.hp[1-slot]>0);longest=max(longest,out*dt);
 }
 printf("PASS a lost sword is drawn out within %.1f s\n",longest);
}
int main(){anatomy();exact();progress();failing();drawn();}
