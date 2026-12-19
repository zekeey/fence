#include "scenes.hpp"
#include <cassert>
#include <cstdio>
#include <random>
using namespace misura;

// Use two free, orthogonal segments in the game's articulated solver. Keep
// both bodies far away so the only impulses on the pair come from each other.
static void place(Fighter& f,int i,double gap,double speed,double angle,double slide){
 auto& x=f.rig.joints;auto& d=f.dynamics;
 d.limp=true;d.attached=false;
 V axis{std::sin(angle),0,std::cos(angle)};
 V side{axis.z,0,-axis.x};
 V mid{0,2.+(i?gap:0.),0};
 x[Butt]=mid-axis*(length*.5);x[Tip]=mid+axis*(length*.5);
 x[GuardR]=mix(x[Butt],x[Tip],guard_at)+side*.143;
 x[GuardL]=mix(x[Butt],x[Tip],guard_at)-side*.143;
 for(int a=Butt;a<N;a++)d.velocity[a]={i?slide:0.,i?-speed:speed,0.};
 physics::BodyState(f).measure();
}

static V momentum(State& s){
 V sum{};
 for(auto& f:s.players){
  physics::BodyState body(f);
  for(int a=Butt;a<N;a++)sum=sum+body.v[a]*body.mass[a];
 }
 return sum;
}

static void fast(){
 std::mt19937 gen(34034);
 auto random=[&](){return double(gen())/gen.max();};
 State base(blank(6.));
 for(int trial=0;trial<2000;trial++){
  State s=base;
  double speed=1.+random()*120.;
  double gap=2.*surfaces[steel].r+2.*speed*dt*(.05+.9*random());
  double slide=random()*1.6-.8;
  double yaw=2*pi*random();
  place(s.players[0],0,gap,speed,yaw,slide);
  place(s.players[1],1,gap,speed,yaw+pi*.5+random()-.5,slide);
  V before=momentum(s);
  auto fr=step(s);
  auto g=distance(shape(s.players[0].rig.joints,steel),shape(s.players[1].rig.joints,steel));
  assert(s.bind_age==1&&fr.hits.empty()&&s.touch_count==0);
  assert(g.n.y<-.8&&g.d>=-.000001);
  V change=momentum(s)-before;
  assert(planar(change).len()<1e-7);
  double mass=2*(physics::kg[Butt]+physics::kg[Tip]+physics::kg[GuardR]+physics::kg[GuardL]);
  assert(std::abs(change.y+mass*gravity*dt)<1e-7);
 }
 puts("PASS 2000 randomized opposing sweeps in the live solver, no side swaps, conserved momentum");
}

static void near_miss(){
 std::mt19937 gen(34044);
 auto random=[&](){return double(gen())/gen.max();};
 State base(blank(6.));
 int false_contacts=0;
 for(int trial=0;trial<1000;trial++){
  State s=base;
  double speed=1.+random()*120.;
  double clearance=.00001+.00199*random();
  double gap=2.*surfaces[steel].r+2.*speed*dt+clearance;
  double yaw=2*pi*random();
  place(s.players[0],0,gap,speed,yaw,0.);
  place(s.players[1],1,gap,speed,yaw+pi*.5+random()-.5,0.);
  auto frame=step(s);
  assert(std::abs(s.clearance-clearance)<1e-9);
  if(s.bind_age||s.cues||!frame.path.contacts.empty())false_contacts++;
  assert(!s.touch_count&&frame.hits.empty());
  assert(s.players[0].pressure==0&&s.players[1].pressure==0);
 }
 if(false_contacts)fprintf(stderr,"%d of 1000 clear passes triggered feedback\n",false_contacts);
 assert(!false_contacts);
 puts("PASS 1000 close passes with 0.01 to 2 mm clearance, no crossing, pressure or damage");
}

// Both ends of the substep are clear. Between them, pass through the
// outer edge of a parallel capsule, or clear it by the same distance.
static void glancing(){
 std::mt19937 gen(34056);
 auto random=[&](){return double(gen())/gen.max();};
 State base(blank(6.));
 int missed=0,false_contacts=0;
 for(int trial=0;trial<1000;trial++){
  double speed=.6+random()*35.;
  int steps=int(std::ceil(speed*dt/.007)),index=gen()%steps;
  double offset=speed*dt/steps;
  double radius=surfaces[steel].r*2.;
  double depth=(radius-std::sqrt(radius*radius-offset*offset))*(.05+.9*random());
  double start=(2*index+1)*offset;
  for(bool miss:{false,true}){
   State s=base;
   for(int i:{0,1}){
    auto& f=s.players[i];
    place(f,i,start,speed,i*pi,0.);
    for(int a=Butt;a<N;a++){
     f.rig.joints[a].x+=(i?1.:-1.)*(radius+(miss?depth:-depth))*.5;
     f.rig.joints[a].z+=(i?.45:-.45);
    }
    physics::BodyState(f).measure();
   }
   assert(measure_overlap(s).opposing==0.);
   V before=momentum(s);
   auto frame=step(s);
   assert(frame.hits.empty()&&s.touch_count==0);
   if(miss&&s.cues)false_contacts++;
   if(!miss&&!s.cues)missed++;
   if(miss)assert(frame.path.contacts.empty());
   else if(s.cues){
    double expected=(start-std::sqrt(depth*(2.*radius-depth)))/(2.*speed*dt);
    assert(frame.path.contacts.size()==1);
    auto& contact=frame.path.contacts.front();
    assert(contact.i==0&&contact.j==0&&std::abs(contact.time-expected)<1e-6);
    assert(contact.gap.d<=0.&&contact.gap.d>-1.e-7);
   }
   assert(measure_overlap(s).opposing<.0000011);
   assert(planar(momentum(s)-before).len()<1e-7);
  }
 }
 assert(!missed&&!false_contacts);
 puts("PASS 1000 substep grazes with verified impact times and 1000 matching clear passes");
}

// The nearest ends move past one another while the far ends turn.
// Construct the path analytically, independently of the interval search.
static void moving_limbs(){
 std::mt19937 gen(34009);
 auto random=[&](){return double(gen())/gen.max();};
 State base(blank(6.));
 for(int slot:{0,1})for(int link:{3,10})for(int k=0;k<250;k++){
  double angle=random()*2.*pi;
  V n{std::cos(angle),std::sin(angle),0.},tangent{-n.y,n.x,0.};
  V drift{.002*random(),-.003*random(),.001*random()};
  double radius=surfaces[steel].r+surfaces[link].r;
  double offset=.001+.006*random();
  double depth=(radius-std::sqrt(radius*radius-offset*offset))*(.04+.92*random());
  double expected=.5*(1.-std::sqrt(depth*(2.*radius-depth))/offset);
  for(bool miss:{false,true}){
   State s=base;
   physics::BodyState both[]={physics::BodyState(s.players[0]),physics::BodyState(s.players[1])};
   auto& a=both[slot];auto& b=both[1-slot];
   for(int j:{0,1}){
    auto& p=j?a.x:a.old;auto& q=j?b.x:b.old;
    q[4]=up+drift*j;
    q[3]=q[4]-n*.14+V{0,0,.286}+tangent*(.004*j);
    p[Tip]=q[4]+n*(radius+(miss?depth:-depth))+tangent*((2*j-1)*offset);
    p[Butt]=p[Tip]+n*.25-V{0,0,1.24}-tangent*(.005*j);
   }
   physics::Patch patch{both,both+1,slot?link:steel,slot?steel:link};
   physics::ActionReport report;
   assert(patch.contact().d>0.);
   bool touched=patch.resolve(both,dt,0,report,physics::Patch::Sweep);
   assert(touched==!miss&&patch.contact().d>0.);
   assert(report.touched[slot]==(miss?-1:link)&&report.touched[1-slot]==-1);
   assert((report.press[slot]>0.)==!miss&&report.hit[slot].amount==0.);
   if(!miss){
    V centre=up+drift*expected;
    assert(std::abs((report.point[slot]-centre).len()-surfaces[link].r)<1e-8);
   }
  }
 }
 puts("PASS 1000 rotating contacts against moving forearms and palms, 1000 near misses, both slots");
}

static void friction(){
 State s(blank(6.));auto& f=s.players;
 for(int i:{0,1})place(f[i],i,2.*surfaces[steel].r+.00001,.02,i*pi*.5,.42);
 double slip=0;
 for(int t=1;t<=120;t++){
  // Reapply normal pressure only. No tangential force or drag.
  if(t>1)for(int i:{0,1})for(int a=Butt;a<N;a++)
   f[i].dynamics.velocity[a].y=i?-.03:.03;
  V before=momentum(s);
  auto frame=step(s);
  assert(frame.hits.empty()&&!s.touch_count&&s.bind_age==t);
  assert(planar(momentum(s)-before).len()<1e-8);
  auto g=distance(shape(f[0].rig.joints,steel),shape(f[1].rig.joints,steel));
  assert(g.d>=-.000001&&g.d<.0001);
  V relative=physics::Patch::mix_at(f[0].dynamics.velocity,surfaces[steel],g.u)
            -physics::Patch::mix_at(f[1].dynamics.velocity,surfaces[steel],g.v);
  slip=(relative-g.n*relative.dot(g.n)).len();
  if(t==1)assert(slip>.30&&slip<.42);
  // Steel on steel slides a while under light pressure before friction
  // stops it; from profile 21 it is not stopped dead.
  if(t==15)assert(slip>.05);
  if(t>40)assert(slip<.002);
 }
 printf("PASS live friction under sustained pressure, slip 0.42 to %.6f m/s in %d ticks\n",slip,s.tick);
}

static bool crossing(int slot,unsigned seed){
 auto cfg=blank(5.85);cfg.seed=seed;cfg.levels[0]=cfg.levels[1]=2;
 Tape tape(cfg);auto& s=tape.state;
 for(int t=1;t<=4500;t++){
  int age=s.bind_age,touches=s.touch_count;
  auto frame=tape.advance();
  // Look for a first body hit made while the blades are still crossed.
  if(frame.hits.size()!=1||frame.hits[0].attacker!=slot||age<=25||s.bind_age!=age+1)continue;
  const auto& hit=frame.hits[0];
  const auto marks=tape.marks.size();
  assert(!s.onset);
  assert(s.touch_count==touches+1&&s.touch_tick==t&&s.touch_slot==slot);
  assert(s.touch_region==hit.region&&s.players[slot].in_body);
  if(hit.kind==Injury::Scratch)continue;
  int duration=0;
  while(duration<120&&s.players[slot].in_body){
   auto following=tape.advance();++duration;
   // Going on into another region is a new wound, the same one is not.
   for(auto& h:following.hits)assert(h.attacker!=slot||h.region!=hit.region);
  }
  assert(duration>=2);
  tape.branch(t-1);
  assert(tape.marks.size()==marks-1&&s.bind_age==age);
  auto repeated=tape.advance();
  assert(repeated.hits.size()==1&&repeated.hits[0].id==hit.id);
  assert((repeated.hits[0].point-hit.point).sq()==0&&tape.marks.size()==marks);
  printf("PASS slot %d, one body event during crossing at tick %d, held for %d ticks before impact\n",slot,t,age);
  return true;
 }
 return false;
}
int main(){
 fast();near_miss();glancing();moving_limbs();friction();
 for(int slot:{0,1}){
  unsigned seed=34000;
  while(!crossing(slot,seed))assert(++seed<34040);
 }
}
