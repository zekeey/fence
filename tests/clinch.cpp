// The two-handed drive, the ways out of it, and what each one costs.
#include "scenes.hpp"
#include "injury_audit.hpp"
#include "../native/bridge/session.hpp"
#include <cassert>
#include <cstdio>
using namespace misura;

struct Scene{
 State s;int who,arm=0;InjuryAudit audit;std::vector<Commands> sent;double level=0;
 Fighter& top(){return s.players[who];}
 Fighter& low(){return s.players[1-who];}
 Scene(int who,int heavy=0,int arm=0):s([&]{auto c=blank(arm?1.45:1.80);c.style=heavy;c.arms=arm<<who;return c;}()),who(who),arm(arm){}
 void go(Trace& r){
  if(level>0.&&!low().vitals.out)weaken_to(level);
  auto old=s.score;auto f=step(s,r.cmds);audit.check(s,old,f);sent.push_back(r.cmds);
  auto g=measure_overlap(s);
  if(max(g.opposing,g.self)>=.00001)fprintf(stderr,"overlap %.6f %.6f tick %d\n",g.opposing,g.self,s.tick);
  assert(max(g.opposing,g.self)<.00001);
  for(auto& p:s.players)for(int a=0;a<N;a++)assert(std::isfinite(p.rig.joints[a].sq())&&p.rig.joints[a].y>=physics::radius[a]-1e-6);
 }
 void wait(int n){for(int k=0;k<n;k++){Trace r{s.tick+1};go(r);}}
 void press(int i,int key,bool on=true){Trace r{s.tick+1};r.key(i,key,on);go(r);}
 // Run him through and bring him to his knees.
 bool open(double vigor=.40){
  // His guard comes up over the first 100 ticks. Put there in one tick it
  // would be a stroke at 1.45 m, and from profile 22 the last of a fast
  // blade cuts.
  Trace r{1};r.aim(1-who,.0074,.0057);r.aim(who,.098,-.2);go(r);
  for(int k=1;k<100;k++){Trace g{s.tick+1};g.aim(1-who,.0074,.0057);go(g);}
  wait(53);Trace q{s.tick+1};q.tap(who,arm?Push:Leap);go(q);
  for(int k=0;k<160&&!top().lodged();k++)wait(1);
  if(!top().lodged())return false;
  wait(30);
  weaken_to(vigor);
  for(int k=0;k<240&&!top().offer;k++){weaken_to(vigor);wait(1);}
  return top().offer;
 }
 // Set how much the one below has left.
 void weaken_to(double vigor){
  auto& v=low().vitals;level=vigor;
  v.flow=clamp(v.flow*vigor/max(.02,v.vigor),.02,1.);
 }
 bool brace(){
  press(who,Push);
  for(int k=0;k<260&&!(top().dynamics.paired&&top().dynamics.slack<=0.);k++)wait(1);
  if(!top().dynamics.paired){auto& f=top();fprintf(stderr,"no pair: who %d offer %d brace %.2f lodged %d shaken %.2f ctl %.2f depth %.2f holding %d transfer %d stamina %.0f off %.3f\n",who,f.offer,f.brace,f.lodged(),f.dynamics.shaken,f.dynamics.control,depth(),f.dynamics.holding,f.transfer,f.stamina,(f.rig.joints[10-6*f.dynamics.holding]-mix(f.rig.joints[Butt],f.rig.joints[Tip],palm_at(f.grip,1-f.dynamics.holding,f.weapon()))).len());}
  return top().dynamics.paired;
 }
 double depth(){auto e=chest_passage(top());return e?e->depth:0.;}
};

static void drive(){
 double slowest=0,deepest=0,gap=0;
 for(int who:{0,1})for(int heavy:{0,1})for(int hurt:{0,1}){
  Scene c(who,heavy);assert(c.open());
  if(hurt)c.s.score.condition[who][2]=c.s.score.function[who][2]=0.; // The sword arm goes.
  // A tap only thrusts. Nothing starts on its own.
  c.wait(170);assert(c.top().brace==0.&&!c.top().dynamics.paired);
  if(!hurt)assert(c.low().dynamics.kneel>.9&&c.low().rig.joints[1].y>.70);
  int from=c.s.tick;assert(c.brace());int joined=c.s.tick-from;
  double start=c.depth(),bleed=c.s.score.bleed[1-who],breath=c.top().stamina;
  c.wait(60);assert(c.depth()<start+.12); // Braced, but not pushing yet.
  c.press(who,Forward);int t=0;
  double last=start;
  for(;t<1200&&c.depth()<.86&&c.s.finish<0;t++){
   if(t>120&&t%90==0){if(c.depth()<last+.015)break;last=c.depth();}
   c.wait(1);auto& x=c.top().rig.joints;auto& f=c.top();
   if(f.dynamics.paired)for(int i:{0,1})gap=max(gap,(x[4+6*i]-mix(x[Butt],x[Tip],palm_at(f.grip,i,f.weapon()))).len());
   assert(!f.dynamics.down);
  }
  printf("slot %d %s%s hands joined in %.2f s, %.0f to %.0f cm in %.1f s, loss %.2f to %.2f, stamina %.0f to %.0f, holding %d\n",who,heavy?"weighted":"light",hurt?", sword arm gone,":",",
         joined*dt,start*100,c.depth()*100,t*dt,bleed,c.s.score.bleed[1-who],breath,c.top().stamina,c.top().dynamics.holding);
  if(hurt)assert(c.top().dynamics.holding==1);
  auto e=chest_passage(c.top());
  // Driven deeper, unless the thrust had already gone most of the way in.
  bool deep=start>.75;
  assert(e&&e->through&&c.depth()>.45&&(c.depth()>start+.05||deep)&&c.s.score.bleed[1-who]>=bleed&&(c.top().stamina<breath||deep));
  slowest=max(slowest,t*dt);deepest=max(deepest,c.depth());
  // Let go, and it is an ordinary lodged sword again.
  c.press(who,Forward,false);c.press(who,Push,false);c.wait(120);
  assert(c.top().brace==0.&&!c.top().dynamics.paired&&c.top().lodged());
 }
 // From profile 21 a drive pushes harder against a body the blade can no
 // longer hang on its wound, and the second hand trails by up to 8 mm.
 assert(gap<.008);
 printf("PASS 8 drives right through him within %.1f s, both palms within %.1f mm of the grip\n",slowest,gap*1000);
}

static void sabre(){
 // The short grip leaves little room, but the second hand still finds it.
 for(int who:{0,1}){
  Scene c(who,0,1);
  if(!c.open()){auto& f=c.top();printf("not open: lodged %d offer %d depth %.2f gap %.2f\n",f.lodged(),f.offer,c.depth(),(f.pos-c.low().pos).len());assert(false);}
  c.wait(120);bool ok=c.brace();
  // Distance from the guard to the nearest part of him.
  auto room=[&]{double g=9;for(int k=0;k<steel;k++)g=min(g,distance(shape(c.top().rig.joints,steel+1),shape(c.low().rig.joints,k)).d);return g;};
  // From profile 22 his guard comes up slowly and he stands squarer, so
  // the drive takes longer than the 440 ticks it took before.
  double start=room();c.press(who,Forward);c.wait(700);
  printf("slot %d scimitar, hands joined, guard from %.0f to %.0f cm away from him\n",who,start*100,room()*100);
  assert(ok&&c.top().dynamics.paired&&start>.15&&room()<.06);
 }
 puts("PASS the scimitar drives too");
}

static int answer(int who,bool push,int key,double vigor,double* moved=nullptr){
 Scene c(who);if(!c.open(.40))return -1;c.wait(120);if(!c.brace())return -1;
 c.level=vigor;
 if(push)c.press(who,Forward);
 for(int k=0;k<110;k++)c.wait(1);
 if(!c.low().driven){printf("not driven: brace %.2f offer %d lodged %d out %d vigor %.2f down %d lock %d\n",c.top().brace,c.top().offer,c.top().lodged(),c.low().vitals.out,c.low().vitals.vigor,c.top().dynamics.down,c.top().brace_lock);return -1;}
 V total{};auto sum=[&]{V m{};for(auto& f:c.s.players){physics::BodyState b(f);for(int a=0;a<N;a++)m=m+f.dynamics.velocity[a]*b.mass[a];}return m;};
 V before=sum();State copy=c.s;
 counter(copy.players,1-who,key,copy.tick+1);
 {V m{};for(auto& f:copy.players){physics::BodyState b(f);for(int a=0;a<N;a++)m=m+f.dynamics.velocity[a]*b.mass[a];}total=m-before;}
 assert(total.len()<1e-6);
 V at=c.top().pos;
 c.press(1-who,key);c.press(1-who,key,false);
 int broke=0;double far=0;
 for(int k=0;k<200;k++){c.wait(1);if(c.top().brace_lock>c.s.tick)broke=1;far=max(far,planar(c.top().pos-at).len());}
 if(moved)*moved=far;
 return broke;
}

static void choices(){
 puts("Left below         drive: shove  twist     feet set: shove  twist");
 int right=0,wrong=0,last=0;
 for(double vigor:{.40,.32,.25,.18,.12}){
  int r[2][2];
  for(int push:{1,0})for(int twist:{0,1}){
   int a=answer(0,push,twist?Left:Back,vigor),b=answer(1,push,twist?Right:Back,vigor);
   assert(a>=0&&a==b);r[push][twist]=a;
  }
  printf("%3.0f%%                      %d      %d               %d      %d\n",vigor*100,r[1][0],r[1][1],r[0][0],r[0][1]);
  right+=r[1][1]+r[0][0];wrong+=r[1][0]+r[0][1];
  if(vigor>.3)assert(r[1][1]&&r[0][0]);
  if(vigor<.13)last=r[1][1]+r[0][0];
 }
 assert(right>=5&&wrong==0&&last==0);
 puts("PASS the right answer breaks the drive while enough strength is left, the wrong one never does, and nothing helps at the end");
}

static void holding(){
 // A hand on the blade buys time and costs the hand.
 for(int who:{0,1}){
  double gone[2];double hand=0;
  for(int hold:{0,1}){
   Scene c(who);assert(c.open(.40)&&c.brace());
   if(hold)c.press(1-who,Push);
   c.wait(60);double start=c.depth();c.press(who,Forward);c.wait(300);gone[hold]=c.depth()-start;
   if(hold){hand=c.s.score.condition[1-who][3];assert(c.low().resist>.9&&c.low().stamina<95.);}
  }
  printf("slot %d, 1.3 s of pushing goes in %.0f cm, or %.0f cm against a hand on the blade, which keeps %.0f%%\n",who,gone[0]*100,gone[1]*100,hand);
  assert(gone[1]<.75*gone[0]&&hand<97.);
 }
 puts("PASS holding the blade slows the drive");
}

static void tired(){
 // Breath runs out, and then so does the drive.
 for(int who:{0,1}){
  Scene c(who);assert(c.open(.40)&&c.brace());c.top().stamina=8.;c.press(who,Forward);
  int t=0;for(;t<900&&c.top().brace_lock<c.s.tick;t++)c.wait(1);
  assert(t>60&&t<900);c.wait(60);assert(!c.top().dynamics.paired);
 }
 puts("PASS a drive ends when the breath does");
}

static void record(){
 Scene c(0);assert(c.open()&&c.brace());c.press(0,Forward);c.wait(120);c.press(1,Left);c.wait(400);
 // The staged weakness is not an input, so replay a plain recording instead.
 Session a,b;auto cfg=blank(1.80);a.tape=Tape(cfg);
 for(auto& x:c.sent)a.tape.advance(x);
 assert(b.run(("L"+a.run("T")).c_str()).find("error")==std::string::npos);
 for(int t:{int(c.sent.size()),300,200,420,int(c.sent.size())-3}){auto q="S "+std::to_string(t);assert(a.run(q.c_str())==b.run(q.c_str()));}
 puts("PASS the same inputs replay and seek exactly");
}
int main(){setvbuf(stdout,nullptr,_IONBF,0);drive();sabre();choices();holding();tired();record();}
