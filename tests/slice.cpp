// The greatsword takes off all it goes through. The rapier takes nothing.
#include "scenes.hpp"
#include "injury_audit.hpp"
#include "../native/bridge/session.hpp"
#include <cassert>
#include <cstdio>
#include <set>
using namespace misura;
static const char* PART[]={"torso","head","right arm","left arm","right leg","left leg"};

struct Try{int arm=2,way=1,slot=0,wind=1;double height=0,start=1.9,near=1.6,rise=0,out=.74,low=.57;int thrust=0;};
struct Seen{int parts=0,count=0,end=0,reason=0;bool down=false;};
static Seen swing(const Try& c,InjuryAudit& audit,Session* keep=nullptr,int ticks=1100){
 auto g=blank(c.near);g.arms=c.arm<<2*c.slot;Session z;z.tape=Tape(g);auto& s=z.tape.state;int o=1-c.slot;Seen out;
 for(int t=1;t<=ticks;t++){
  Trace r{t};
  if(t==1){r.aim(o,c.out,c.low);r.key(c.slot,Fine);r.key(c.slot,Motion,0,c.height/tune.fine);r.key(c.slot,Forward);}
  if((s.players[0].pos-s.players[1].pos).len()<c.near&&s.players[c.slot].filter.held[Forward])r.key(c.slot,Forward,0);
  auto& f_=s.players[c.slot];
  if(t>1&&t<330&&t%3==0)r.key(c.slot,Motion,clamp((-c.way*.45-f_.x)*2.5,-.06,.06),clamp((c.height-f_.y)*2.5,-.06,.06));
  if(c.thrust&&t==c.thrust)r.tap(o,Push);
  if(t==340){r.key(c.slot,Fine,0);r.key(c.slot,Motion,c.way*.95,c.rise);r.key(c.slot,Fine);}
  auto old=s.score;
  auto f=z.tape.advance(r.cmds);audit.check(s,old,f);
  for(auto& h:f.hits)if(h.kind==Injury::Sever){out.parts|=1<<h.region;out.count++;}
  auto m=measure_overlap(s);assert(max(m.opposing,m.self)<.00001);
  for(auto& p:s.players)for(int a=0;a<N;a++){assert(std::isfinite(p.rig.joints[a].sq()));if(p.dynamics.velocity[a].len()>=24.)fprintf(stderr,"fast %.1f point %d t %d arm %d attached %d act %d limp %d slot %d height %.2f way %d near %.2f\n",p.dynamics.velocity[a].len(),a,s.tick,p.arm,p.dynamics.attached,p.act,p.dynamics.limp,c.slot,c.height,c.way,c.near);}
  for(auto& list:s.pieces)for(auto& p:list){
   for(int a=0;a<p.n;a++){assert(std::isfinite(p.x[a].sq())&&p.x[a].y>p.r[a]-.001&&planar(p.x[a]).len()<6.1);
    assert(p.v[a].len()<13.);}
   for(int k=0;k<p.bars;k++)assert(std::abs((p.x[p.bar[k].a]-p.x[p.bar[k].b]).len()-p.bar[k].len)<.004);
   assert(std::abs(p.normal().len()-1.)<1e-6);
  }
 }
 // A knee left standing may still tip over late. Nothing else moves.
 static int late=0;
 for(auto& p:s.pieces[o])if(p.tick<s.tick-500){double v=0;for(int a=0;a<p.n;a++)v=max(v,p.v[a].len());late+=v>.3;assert(v<4.);}
 assert(late<=3);
 out.end=s.finish;out.reason=s.score.verdict.reason;out.down=s.players[o].dynamics.down;
 if(keep)*keep=std::move(z);
 return out;
}
static void everywhere(){
 int made[2]={},swings=0,most=0;std::set<int> seen;int by[6]={};
 for(int arm:{1,2})for(int slot:{0,1})for(int way:{-1,1})for(double near:{1.6,1.75,1.9})for(int guard:{0,1,2,3})for(double height:{-.8,-.6,-.4,-.2,0.,.1,.2,.3}){
  InjuryAudit a;Try c;c.arm=arm;c.slot=slot;c.way=way;c.height=height;c.near=near;c.thrust=guard==3?322:0;c.out=guard==3?-.3:guard==0?.74:guard==1?.1:-.95;c.low=guard==3?-.3:guard==0?.57:guard==1?-.8:.0;
  auto r=swing(c,a);made[arm-1]+=r.count;if(arm==2)swings++;
  if(r.count>most)most=r.count;
  for(int k=0;k<6;k++)if(r.parts>>k&1){seen.insert(k);by[k]++;}
  if(r.parts&3)assert(r.end>0&&r.reason==Death);
 }
 printf("%d swings took off:",swings);for(int k=0;k<6;k++)printf(" %s %d%s",PART[k],by[k],k<5?",":"\n");
 // Arms stay behind the sword until someone reaches out, so look at duels too.
 int duels=0,arms[2]={},pieces=0;
 for(int n=0;n<40;n++){
  auto g=blank(5.85);g.seed=90000+n;g.levels[0]=g.levels[1]=2;g.arms=n%2?2:2<<2;State s(g);InjuryAudit a;
  while(s.finish<0&&s.tick<40000){auto old=s.score;auto f=step(s);a.check(s,old,f);for(auto& h:f.hits)if(h.kind==Injury::Sever&&h.region/2==1)arms[h.region-2]++;}
  for(int k=0;k<500;k++)step(s);
  assert(s.finish>0);duels++;pieces+=int(s.pieces[0].size()+s.pieces[1].size());
  for(int i:{0,1})assert(s.pieces[i].size()<10);
 }
 printf("%d duels between Rivals with one of each: %d parts came off, %d right arms and %d left\n",duels,pieces,arms[0],arms[1]);
 assert(made[0]==0&&made[1]>=20&&seen.size()>=5&&most>=2&&arms[0]+by[2]>0&&arms[1]+by[3]>0);
 printf("PASS every part can come off, up to %d in one swing, and the rapier takes off nothing\n",most);
}
static void modest(){
 // Waving the aim about is not a swing, and a thrust cuts nothing off.
 for(int kind:{0,1})for(int slot:{0,1}){
  auto g=blank(1.9);g.arms=2|2<<2;State s(g);InjuryAudit audit;
  for(int t=1;t<=1500;t++){
   Trace r{t};if(t==1){r.aim(1-slot,.74,.57);r.key(slot,Fine);r.key(slot,Forward);}
   if(t==120)r.key(slot,Forward,0);
   if(kind==0&&t>150&&t%3==0)r.key(slot,Motion,(t/90%2?1.:-1.)*.030/tune.fine,0);
   if(kind==1&&t>150&&t%200==0)r.tap(slot,Push);
   auto old=s.score;auto f=step(s,r.cmds);audit.check(s,old,f);
  }
  assert(!audit.severed);
 }
 puts("PASS steering slowly across him, or thrusting, takes nothing off");
}
static void exact(){
 // Every place, on each kind of link, straight and slanted.
 int made=0;double worst=0;
 for(int link:{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16})for(double along:{.03,.3,.5,.7,.97})for(double slant:{0.,.6,-.9}){
  auto g=blank(5.85);g.arms=2;State s(g);for(int t=0;t<60;t++)step(s);
  auto& f=s.players[1];auto seg=shape(f.rig.joints,link);
  V line=(seg.b-seg.a).unit();if(line.sq()<.5)line=up;
  V across=line.cross(f.front()).unit();if(across.sq()<.5)across=f.side();
  V motion=(line.cross(across).unit()+line*slant).unit();
  physics::Through cut{0,link,along,8.,mix(seg.a,seg.b,along),motion,across,true};
  auto w=locate(f,link,along);Piece p;
  V before=f.rig.joints[w.link==1?Head:surfaces[w.link].a];
  assert(sever(f,s.score,1,s.tick,cut,w,p));s.pieces[1].push_back(p);made++;
  V n=p.normal(),m=stump(f.rig,f.lost[w.part],w.link).out(f.lost[w.part].face);
  assert(n.dot(m)>.999&&p.n>=3&&p.n<=12&&p.bars<=20);
  if(w.part)assert((f.rig.joints[w.link==1?Head:surfaces[w.link].a]-before).len()<1e-9);
  if(w.part<2)s.score.hp[1]=0;
  for(int t=0;t<700;t++){
   step(s);for(auto& q:s.players)for(int a=0;a<N;a++){assert(std::isfinite(q.rig.joints[a].sq()));worst=max(worst,q.dynamics.velocity[a].len());}
   for(auto& q:s.pieces[1])for(int a=0;a<q.n;a++){assert(q.x[a].y>q.r[a]-.001);worst=max(worst,q.v[a].len());}
   if(t%20==0){auto o=measure_overlap(s);assert(max(o.opposing,o.self)<.00001);}
  }
  for(auto& q:s.pieces[1])for(int a=0;a<q.n;a++)assert(q.v[a].len()<.3);
 }
 printf("PASS %d cuts along every link: both faces match, nothing faster than %.1f m/s, and every piece comes to rest\n",made,worst);
 assert(worst<14.);
}
static void fight_on(){
 for(int part:{2,3,4,5}){
  auto g=blank(3.);g.arms=2|2<<2;State s(g);auto& f=s.players[0];
  for(int t=0;t<30;t++)step(s);
  int link=part==2?3:part==3?5:part==4?8:9;auto seg=shape(f.rig.joints,link);
  Piece p;physics::Through cut{1,link,.5,8.,mix(seg.a,seg.b,.5),f.side(),f.front(),true};
  assert(sever(f,s.score,0,s.tick,cut,locate(f,link,.5),p));s.pieces[0].push_back(p);
  assert((part==2)==!f.dynamics.attached);
  double tip=0;V was;int rose=0;
  for(int t=1;t<=1400;t++){
   Trace r{t+30};if(t==700)r.key(0,Fine);if(t>700&&t<900&&t%3==0)r.key(0,Motion,0,.04);
   step(s,r.cmds);if(t==700)was=f.rig.joints[Tip];if(t>700)tip=max(tip,(f.rig.joints[Tip]-was).len());
   rose+=!f.dynamics.down;
  }
  if(part>=4){if(!(f.dynamics.down&&f.dynamics.attached&&tip>.10))printf("part %d down %d attached %d tip %.3f rose %d hp %.0f\n",part,f.dynamics.down,f.dynamics.attached,tip,rose,s.score.hp[0]);assert(f.dynamics.down&&rose<200&&f.dynamics.attached&&tip>.10);}
  if(part==3)assert(!f.dynamics.down&&f.dynamics.attached&&f.ready_hand()&&tip>.2);
  assert(s.finish<0);
 }
 puts("PASS without a leg he cannot stand but still wields the sword, without the left arm he fights on");
}
static void pick_up(){
 double first=99,last=0;int n=0;
 for(int arm:{0,1,2})for(int slot:{0,1})for(int lose:{0,1})for(double gap:{3.,4.5}){
  auto g=blank(gap);g.arms=arm<<2*slot;State s(g);auto& f=s.players[slot];int asked=0,got=0,stood=0;
  for(int t=1;t<=3600;t++){
   Trace r{t};
   if(t==60){
    if(lose){auto seg=shape(f.rig.joints,3);Piece p;physics::Through cut{1-slot,3,.6,8.,mix(seg.a,seg.b,.6),f.side(),f.front(),true};
     assert(sever(f,s.score,slot,t,cut,locate(f,3,.6),p));s.pieces[slot].push_back(p);s.score.bleed[slot]=0;}
    else{f.dynamics.attached=false;f.dynamics.opening=physics::release_ticks;}
   }
   if(t>260&&!got){
    V a=to_sword(f);bool here=f.stoop>0.?f.near_sword:f.near_sword&&std::hypot(a.x,a.z)<.52&&a.z>.02;
    auto hold=[&](int k,bool on){if(f.filter.held[k]!=on)r.key(slot,k,on);};
    hold(Forward,!here&&a.z>.3);hold(Back,!here&&a.z<.04);hold(Right,!here&&a.x>.17);hold(Left,!here&&a.x<-.17);hold(Push,here);
    if(here&&!asked)asked=t;
   }
   step(s,r.cmds);
   auto m=measure_overlap(s);assert(max(m.opposing,m.self)<.00001);
   for(int a=0;a<N;a++)assert(f.dynamics.velocity[a].len()<24.);
   if(t>260&&!got&&f.dynamics.attached)got=t;
   if(got&&!stood&&!f.dynamics.down&&f.rig.joints[0].y>.86)stood=t;
  }
  if(!(got&&stood&&f.dynamics.holding==lose&&f.ready_hand()))printf("arm %d slot %d lose %d gap %.1f asked %d got %d stood %d\n",arm,slot,lose,gap,asked,got,stood);
  assert(got&&stood&&f.dynamics.holding==lose&&f.ready_hand());
  first=min(first,(got-asked)*dt);last=max(last,(stood-asked)*dt);n++;
 }
 printf("PASS %d of %d dropped swords picked up again, in %.1f s at best and back on his feet within %.1f s\n",n,n,first,last);
}
static void recorded(){
 InjuryAudit audit;Session a,b;Seen r;
 for(double height:{-.75,-.6,-.45,-.3,-.15,0.,.15})for(int way:{-1,1})if(!r.count){Try c;c.height=height;c.way=way;c.out=.1;c.low=-.8;audit={};r=swing(c,audit,&a,900);}
 assert(r.count);int cut=0;for(auto& q:a.tape.state.pieces[1])cut=q.tick;
 auto text=a.run("T");assert(b.run(("L"+text).c_str()).find("error")==std::string::npos);
 bool seen=false;
 for(int t:{900,290,cut-1,cut,cut+20,500,200,900}){auto q="S "+std::to_string(t);auto x=a.run(q.c_str());assert(x==b.run(q.c_str()));seen|=x.find("\"pieces\":[{")!=std::string::npos;}
 assert(seen&&a.run("S 200").find("\"pieces\":[{")==std::string::npos);
 puts("PASS cuts and pieces replay exactly, and seeking back puts him together again");
}
int main(){setvbuf(stdout,nullptr,_IONBF,0);exact();modest();fight_on();pick_up();recorded();everywhere();}
