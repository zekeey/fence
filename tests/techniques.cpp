// Cuts from the fencing books, made the way the Point controls make them:
// Fine steering held and the aim carried along a line at a steady rate, so
// that only physics limits the blade. Every trial starts clean: the aim is
// put at the start of the stroke before the first tick, so nothing crosses
// him on the way there.
//
//  techniques        the checks, for tools/test.sh
//  techniques full   the checks, then every stroke at every rate against a
//                    man standing still and against each opponent level,
//                    also written to docs/checks/techniques.txt
#include "scenes.hpp"
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <string>
using namespace misura;

static FILE* sheet=nullptr;
static void say(const char* f,...){
 va_list a;va_start(a,f);vprintf(f,a);va_end(a);
 if(sheet){va_start(a,f);vfprintf(sheet,f,a);va_end(a);}
 fflush(stdout);
}

// The aim plane: +x is the sword side, +y up. His belly is at about y -.2
// to -.35, his chest at about 0.
struct Stroke{const char* name;double x0,y0,x1,y1;};
const Stroke strokes[]={
 // Marozzo's rising backhand, from a low guard on the left up through the
 // belly under his sword hand.
 {"riverso ridoppio",-.55,-.75,.55,.05},
 // Capoferro's wrist cut: only the last hand-span of the blade crosses the
 // navel, left to right, at the edge of measure.
 {"stramazzone",-.2,-.25,.2,-.30},
 {"mandritto tondo",.75,-.22,-.65,-.30},
 {"riverso tondo",-.7,-.22,.7,-.30},
 {"fendente",.1,.6,.1,-.6}};
constexpr int kinds=5;
// Aim units a second. The last is the whole stroke in one tick.
const double rates[]={2.6,6,12,20,24,1000};
constexpr int speeds=6;
static const char* rate_name(double r){static char b[16];if(r>=1000)return "instant";snprintf(b,16,"%g/s",r);return b;}

static int order=0;
static void put(Commands& c,int tick,int key,double x=1,double y=0){
 Command k;k.slot=0;k.tick=tick;k.order=int(c.size());k.seq=++order;k.key=key;k.x=x;k.y=y;c.push_back(k);
}
// Put the aim somewhere before the first tick, as if it had always been there.
static void place(State& s,double x,double y,double face=0){
 auto& f=s.players[0];f.x=x;f.y=y;f.face=face;f.request=f.desired();f.rig.joints=targets(f);
 physics::BodyState body(f);body.ground(false);body.measure();
}
// How squarely an edge leads: the guard lies in the plane of the edges, so
// this is 1 with an edge in front and 0 with the flat.
static double lead(const Points& j,V motion){
 V axis=(j[Tip]-j[Butt]).unit();V across=motion-axis*motion.dot(axis);
 return across.len()<1e-9?0.:std::abs((j[GuardR]-j[GuardL]).unit().dot(across.unit()));
}

struct Trial{Stroke k;double gap=1.45,rate=6;int level=0;unsigned seed=5;int fire=150,after=260;};
struct Outcome{
 int kind=-1,bone=-1,region=-1;bool endpoint=false;double quality=0,align=0;
 int opened=0;       // trunks opened by this stroke
 int chest_tip=0;    // ribs opened by the last of the blade, which must never happen
 int tipcuts=0;      // cuts made with the last of the blade
 int before=0;       // his wounds from this blade before the stroke began
 int his=0;          // he wounded me first
 bool reached=false; // the blade met him at cutting speed during the stroke
 double turn=0;      // degrees the feet came round
};
static Outcome trial(const Trial& p){
 Settings cfg;cfg.levels[0]=0;cfg.levels[1]=p.level;cfg.gap=p.gap;cfg.seed=p.seed;
 State s(cfg);Outcome o;place(s,p.k.x0,p.k.y0);
 auto& f=s.players[0];
 double hx=f.x,hy=f.y,face=0;bool arrived=false;int last_move=-1;
 Points j=f.rig.joints,v=f.dynamics.velocity;V cm=f.dynamics.velocity_cm;
 for(int t=0;t<p.fire+p.after;t++){
  Commands c;int tk=s.tick+1;
  if(t==0)put(c,tk,Fine);
  if(t==p.fire)face=f.face;
  if(t>=p.fire&&!arrived){
   double gx=p.k.x1-hx,gy=p.k.y1-hy,L=std::hypot(gx,gy),m=std::min(p.rate/240.,L);
   if(L>1e-9){put(c,tk,Motion,gx/L*m/tune.fine,gy/L*m/tune.fine);hx+=gx/L*m;hy+=gy/L*m;last_move=t;}
   arrived=L<=p.rate/240.;
  }
  auto fr=step(s,c);
  // The first touch on him in the stroke, at the speed the blade had
  // coming in. A blade still travelling at cutting speed is in reach.
  if(t>=p.fire&&!o.reached&&s.touch_slot==0&&s.touch_tick==s.tick&&last_move>=0&&t<=last_move+60){
   V axis=j[Tip]-j[Butt];double u=clamp((s.touch_point-j[Butt]).dot(axis)/axis.sq(),0.,1.);
   o.reached=(mix(v[Butt],v[Tip],u)-cm).len()>=tune.slide_speed*1.5;
  }
  for(auto& h:fr.hits){
   if(h.attacker==1){if(o.kind<0&&h.kind!=Injury::Scratch)o.his++;continue;}
   if(t<p.fire){o.before++;continue;}
   if(h.kind==Injury::Cut&&h.endpoint)o.tipcuts++;
   if(o.kind>=0)continue;
   o.kind=int(h.kind);o.bone=h.bone;o.region=h.region;o.endpoint=h.endpoint;o.quality=h.quality;
   o.align=lead(j,h.velocity-cm);
  }
  for(auto& g:s.viscera[1].gashes)if(g.tick==s.tick&&t>=p.fire){
   o.opened++;
   bool tip=false;for(auto& h:fr.hits)tip=tip||(h.attacker==0&&h.kind==Injury::Cut&&h.endpoint);
   if(tip&&g.kind==2)o.chest_tip++;
  }
  j=f.rig.joints;v=f.dynamics.velocity;cm=f.dynamics.velocity_cm;
 }
 o.turn=std::abs(std::remainder(f.face-face,2*pi))*180/pi;
 return o;
}

// Where the first scored contact landed.
enum Landed{Trunk,Above,SwordArm,FreeArm,Legs,Nothing};
static Landed part(const Outcome& o){
 if(o.kind<0)return Nothing;
 if(o.bone==0||o.bone==12)return Trunk;
 if(o.bone==1||o.bone==13||o.bone==14)return Above;
 if(o.bone==2||o.bone==3||o.bone==10)return SwordArm;
 if(o.bone==4||o.bone==5||o.bone==11)return FreeArm;
 return Legs;
}
struct Tally{
 int n=0,opened=0,parts[6]={},reach_lost=0,reached=0,before=0,his=0,cut_first=0,chest_tip=0,tipcuts=0;
 double turn=0,align=0;int aligned=0;
 void add(const Outcome& o){
  n++;opened+=o.opened>0;parts[part(o)]++;before+=o.before>0;his+=o.his>0;chest_tip+=o.chest_tip;tipcuts+=o.tipcuts;
  reached+=o.reached;reach_lost+=o.reached&&o.kind<0;cut_first+=o.kind==int(Injury::Cut);
  turn=max(turn,o.turn);
  if(o.kind==int(Injury::Cut)){align+=o.align;aligned++;}
 }
};
// A man standing still: six distances from 1.25 to 1.75 m, three heights
// and three offsets of the stroke, 54 in all.
static Tally still(const Stroke& k,double rate){
 Tally t;
 for(double gap:{1.25,1.35,1.45,1.55,1.65,1.75})for(double dy:{-.06,0.,.06})for(double dx:{-.1,0.,.1}){
  Trial p;p.gap=gap;p.rate=rate;p.k={k.name,k.x0+dx,k.y0+dy,k.x1+dx,k.y1+dy};
  t.add(trial(p));
 }
 return t;
}
// An opponent at one level, 30 seeds, the stroke made 0.6 s after starting
// 1.45 m apart, wherever he has gone by then.
static Tally against(const Stroke& k,double rate,int level){
 Tally t;
 for(unsigned seed=1;seed<=30;seed++){Trial p;p.k=k;p.rate=rate;p.level=level;p.seed=seed;t.add(trial(p));}
 return t;
}

// The same stroke in the air: how squarely the edge leads while the point
// moves fast, weighted by its speed, and what the stroke costs.
struct Air{double align=0,cost=0,fastest=0;};
static Air air(const Stroke& k,double rate){
 State s(blank(4.));place(s,k.x0,k.y0);auto& f=s.players[0];
 double hx=f.x,hy=f.y,weight=0,sum=0,before=0;Air o;
 for(int t=0;t<400;t++){
  Commands c;int tk=s.tick+1;
  if(t==0)put(c,tk,Fine);
  if(t>=150){
   double gx=k.x1-hx,gy=k.y1-hy,L=std::hypot(gx,gy),m=std::min(rate/240.,L);
   if(L>1e-9){put(c,tk,Motion,gx/L*m/tune.fine,gy/L*m/tune.fine);hx+=gx/L*m;hy+=gy/L*m;}
  }
  if(t==150)before=f.stamina;
  step(s,c);
  V motion=f.dynamics.velocity[Tip]-f.dynamics.velocity_cm;
  V axis=(f.rig.joints[Tip]-f.rig.joints[Butt]).unit();
  double across=(motion-axis*motion.dot(axis)).len();
  if(t>=150&&t<230){o.fastest=max(o.fastest,across);if(across>2.){sum+=across*lead(f.rig.joints,motion);weight+=across;}}
  if(t==290)o.cost=before-f.stamina;
 }
 o.align=weight>0?sum/weight:0;
 return o;
}

// Circles of the point, round and round for five seconds at a given rate:
// the stamina left, and how fast the point really went. Past about two
// turns a second the arm cannot follow and the point goes round slower.
struct Round{double left=0,pace=0;};
static Round circles(double rate,double radius=.4){
 State s(blank(4.));place(s,radius,-.1);auto& f=s.players[0];
 double angle=0,hx=f.x,hy=f.y,sum=0;Round o;
 for(int t=0;t<150+1200;t++){
  Commands c;int tk=s.tick+1;
  if(t==0)put(c,tk,Fine);
  if(t>=150){
   angle+=rate/240./radius;
   double x=radius*std::cos(angle),y=-.1+radius*std::sin(angle);
   put(c,tk,Motion,(x-hx)/tune.fine,(y-hy)/tune.fine);hx=x;hy=y;
  }
  step(s,c);
  if(t>=150)sum+=(f.dynamics.velocity[Tip]-f.dynamics.velocity_cm).len();
 }
 o.left=f.stamina;o.pace=sum/1200;
 return o;
}
// Back and forth across the guard, slowly, for two seconds, from half
// stamina: what is left, against standing still for the same time.
static double guard_moves(double rate){
 State s(blank(4.));place(s,-.2,-.1);auto& f=s.players[0];
 double hx=f.x;int way=1;
 for(int t=0;t<150+480;t++){
  Commands c;int tk=s.tick+1;
  if(t==0)put(c,tk,Fine);
  if(t==150)f.stamina=50;
  if(t>=150&&rate>0){
   double m=rate/240.*way;if(hx+m>.2||hx+m<-.2){way=-way;m=-m;}
   put(c,tk,Motion,m/tune.fine,0);hx+=m;
  }
  step(s,c);
 }
 return f.stamina;
}
// A classic flick cut in the air: what it costs.
static double flick_cost(){
 State s(blank(4.));auto& f=s.players[0];double before=0;
 for(int t=0;t<400;t++){
  Commands c;int tk=s.tick+1;
  if(t==150){before=f.stamina;put(c,tk,Motion,-.9,-.1);}
  step(s,c);
  if(t==290)return before-f.stamina;
 }
 return 0;
}

// Walk a blade that is not being swung into him. Either the aim was set
// long ago, or it has only just come to rest. Count every mark it makes.
static int walk_in(double x,double y,bool settled_just_now){
 State s(blank(2.4));auto& f=s.players[0];int marks=0;
 if(!settled_just_now)place(s,x,y);
 double hx=f.x,hy=f.y;
 for(int t=0;t<150+600;t++){
  Commands c;int tk=s.tick+1;
  if(t==0)put(c,tk,Fine);
  if(settled_just_now&&t<150){
   // Slowly into place, arriving just before the walk.
   double gx=x-hx,gy=y-hy,L=std::hypot(gx,gy),m=std::min(1.5/240.,L);
   if(L>1e-9){put(c,tk,Motion,gx/L*m/tune.fine,gy/L*m/tune.fine);hx+=gx/L*m;hy+=gy/L*m;}
  }
  if(t==150)put(c,tk,Forward);
  for(auto& h:step(s,c).hits)marks+=h.attacker==0&&t>=150;
 }
 return marks;
}

// Turned away from him with the blade out, carry the aim to the edge and
// let the feet bring the body and blade round through where he stands.
static bool turn_in(double gap,double y,double away){
 State s(blank(gap));double side=away>0?-1.:1.;
 place(s,side*.79,y,away);auto& f=s.players[0];
 double hx=f.x;bool cut=false;
 for(int t=0;t<150+480;t++){
  Commands c;int tk=s.tick+1;
  if(t==0)put(c,tk,Fine);
  if(t>=150&&std::abs(hx)<1.){double m=side*std::min(6./240.,1.-std::abs(hx));put(c,tk,Motion,m/tune.fine,0);hx+=m;}
  for(auto& h:step(s,c).hits)cut=cut||(h.attacker==0&&h.kind==Injury::Cut);
 }
 return cut;
}

// Short strong cuts across the belly from out of line, as in the cut
// physics survey: the aim swept to the start over half a second, a draw,
// then a flick left to right of .3 to .9, at 1.45 to 1.85 m.
static int strong_flicks(bool hew,int& chest_tip){
 int opened=0;
 for(double len:{.3,.45,.6,.9})for(double x0:{.45,.6,.75})for(double y0:{-.45,-.6,-.75})for(double gap:{1.45,1.55,1.65,1.75,1.85}){
  State s(blank(gap));auto& f=s.players[0];
  double sx=len,sy=-.1*len,cx=-x0,cy=y0,hx=f.x,hy=f.y;
  for(int t=0;t<390;t++){
   Commands c;int tk=s.tick+1;
   if(t==0)put(c,tk,Fine);
   if(t<120){double k=1./(120-t),dx=(cx-hx)*k,dy=(cy-hy)*k;put(c,tk,Motion,dx/tune.fine,dy/tune.fine);hx+=dx;hy+=dy;}
   if(hew&&t==100){put(c,tk,Pull);put(c,tk,Pull,0);}
   if(t==190){put(c,tk,Fine,0);put(c,tk,Motion,sx,sy);put(c,tk,Fine);}
   auto fr=step(s,c);
   for(auto& g:s.viscera[1].gashes)if(g.tick==s.tick){
    bool tip=false;for(auto& h:fr.hits)tip=tip||(h.attacker==0&&h.kind==Injury::Cut&&h.endpoint);
    if(tip&&g.kind==2)chest_tip++;
   }
  }
  // Counted as the survey counted them, whatever opened it.
  opened+=!s.viscera[1].gashes.empty();
 }
 return opened;
}

static void row(const char* who,const Stroke& k,double rate,const Tally& t){
 say("%-17s %-8s %-6s opened %2d/%-2d  first: trunk %2d above %2d sword arm %2d free arm %2d legs %2d nothing %2d  reached-unscored %2d/%-2d  cuts-before %d  he-first %2d  turn %3.0f  edge at cut %.2f  tip cuts %d\n",
  k.name,rate_name(rate),who,t.opened,t.n,t.parts[Trunk],t.parts[Above],t.parts[SwordArm],t.parts[FreeArm],t.parts[Legs],t.parts[Nothing],
  t.reach_lost,t.reached,t.before,t.his,t.turn,t.aligned?t.align/t.aligned:0.,t.tipcuts);
}

int main(int argc,char** argv){
 bool full=argc>1&&!strcmp(argv[1],"full");
 if(full)sheet=fopen("docs/checks/techniques.txt","w");
 int failed=0;
 auto check=[&](bool ok,const char* what){say("%s %s\n",ok?"PASS":"FAIL",what);failed+=!ok;};
 say("Techniques, cut with Fine steering held and the aim carried at a steady rate. Clean starts. Profile %d.\n\n",tune.version);

 // Against a man standing still, every stroke at every rate.
 Tally table[kinds][speeds];int lost=0,reached=0,chest_tip=0,before=0;
 say("A man standing still, 54 placements a row: 1.25 to 1.75 m, three heights, three offsets.\n");
 for(int k=0;k<kinds;k++)for(int r=0;r<speeds;r++){
  auto& t=table[k][r]=still(strokes[k],rates[r]);
  row("still",strokes[k],rates[r],t);
  lost+=t.reach_lost;reached+=t.reached;chest_tip+=t.chest_tip;before+=t.before;
 }
 say("\n");
 auto at=[&](int k,double rate){for(int r=0;r<speeds;r++)if(rates[r]==rate)return table[k][r].opened;return -1;};
 say("Riverso ridoppio opens %d/54 at 6 aim/s and %d/54 at 20; stramazzone %d/54 at 6 and %d/54 at 20.\n",at(0,6),at(0,20),at(1,6),at(1,20));
 check(before==0,"clean starts: nothing is cut before the stroke");
 say("A blade arriving at cutting speed scored nothing in %d of %d strokes that reached him.\n",lost,reached);
 check(lost==0,"within reach, every stroke at every rate scores");
 check(at(0,20)>=19&&at(0,6)>=19,"the riverso ridoppio opens the belly of a man standing still in at least 19 of 54, at 6 and at 20 aim/s");
 // The design hoped for 11. Most that miss meet his sword arm first. In
 // 0.17.0 it opened 2 at 6 aim/s and none at 20.
 check(at(1,20)>=8&&at(1,6)>=8,"the stramazzone opens it in at least 8 of 54");

 // In the air: the edge leads, and the arm pays for speed.
 double worst=1;Air ridoppio[3];
 for(int k=0;k<kinds;k++)for(double rate:{6.,12.,24.}){
  Air a=air(strokes[k],rate);worst=min(worst,a.align);
  say("in the air: %-17s %-6s point up to %4.1f m/s, edge leading %.2f, costs %4.1f stamina\n",strokes[k].name,rate_name(rate),a.fastest,a.align,a.cost);
  if(k==0)ridoppio[rate==6.?0:rate==12.?1:2]=a;
 }
 check(worst>=.9,"in every stroke the edge leads, by at least 0.9 weighted by speed");
 double flick=flick_cost();
 say("A classic flick cut costs %.1f. A riverso ridoppio costs %.1f at 6 aim/s, %.1f at 12 and %.1f at 24.\n",flick,ridoppio[0].cost,ridoppio[1].cost,ridoppio[2].cost);
 check(ridoppio[1].cost>=5.&&ridoppio[1].cost<=12.,"a riverso ridoppio at 12 aim/s costs about what a flick cut does");
 Round flail;
 for(double radius:{.25,.4,.6}){
  say("Five seconds of circles of the point, radius %.2f:",radius);
  for(double rate:{3.,4.,5.,6.,8.}){Round o=circles(rate,radius);say("  %g aim/s, point %.1f m/s, stamina %.0f",rate,o.pace,o.left);if(rate==5.&&radius==.4)flail=o;}
  say("\n");
 }
 check(flail.left<30.,"five seconds of circles at two turns a second leave him tired, below 30");
 double rest=guard_moves(0),slow=guard_moves(1.),slow2=guard_moves(1.5);
 say("Two seconds from half stamina: standing still ends at %.1f, guard moves at 1 aim/s at %.1f, at 1.5 aim/s at %.1f.\n",rest,slow,slow2);
 check(rest-slow<1.&&rest-slow2<2.,"slow guard moves cost next to nothing and do not stop him getting his breath back");

 // A blade that is not being swung.
 int walked=0,settled=0;
 for(auto& k:strokes)for(int end:{0,1}){double x=end?k.x1:k.x0,y=end?k.y1:k.y0;walked+=walk_in(x,y,false);settled+=walk_in(x,y,true);}
 say("Walking a still blade into him from ten guards: %d marks, %d when the aim had only just come to rest.\n",walked,settled);
 check(walked==0&&settled==0,"walking a blade that is not being swung into him never marks him");
 int turned=0,turns=0;
 for(double gap:{1.2,1.35,1.5,1.65})for(double y:{-.3,-.1,.1})for(double away:{-1.6,-1.,1.,1.6}){turns++;turned+=turn_in(gap,y,away);}
 say("Turning in place with the blade out, from 57 or 92 degrees away, through where he stands: %d of %d cut him.\n\n",turned,turns);

 // Strong cuts from the cut survey, and tip cuts never open the ribs.
 int plain=strong_flicks(false,chest_tip),strong=strong_flicks(true,chest_tip);
 say("Short flicks left to right across the belly from out of line, 180 each: ordinary %d opened, strong %d.\n",plain,strong);
 // 0.17.0 opened 24, every one with the last of the blade, which a strong
 // cut then did whichever way the edge faced. Now the edge has to lead,
 // and turning it into the stroke costs three of them; ordinary flicks,
 // which opened none, open as many.
 check(strong>=20&&plain>=15,"short cuts open the belly, strong at least 20 times in 180 and ordinary 15");

 if(full){
  say("\nAgainst each opponent, 30 seeds a level, the stroke made 0.6 s after starting 1.45 m apart.\n");
  for(int k=0;k<kinds;k++)for(int r=0;r<speeds;r++)for(int level:{1,2,3}){
   Tally t=against(strokes[k],rates[r],level);chest_tip+=t.chest_tip;
   char who[8];snprintf(who,8,"L%d",level);row(who,strokes[k],rates[r],t);
  }
 }
 check(chest_tip==0,"no cut with the last of the blade ever opens the ribs");
 say("Checks failed %d\n",failed);
 if(sheet)fclose(sheet);
 return failed?1:0;
}
