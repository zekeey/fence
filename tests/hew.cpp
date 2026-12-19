// A strong cut: a flick out of a drawn-back, ready sword swings faster and
// harder than an ordinary flick, costs more, and a strong cut across the
// belly opens it where an ordinary one of the same grade would not.
#include "scenes.hpp"
#include <cassert>
#include <cstdio>
using namespace misura;
struct Swing{double fastest=0;int serial=0;bool hew=false;double stamina=0;};
static Swing swing(int slot,bool strong){
 State s(blank(1.6));
 auto& f=s.players[slot];
 auto send=[&](int key,double x,double y){Commands c;Command k;k.tick=s.tick+1;k.slot=slot;k.key=key;k.x=x;k.y=y;c.push_back(k);step(s,c);};
 for(int t=0;t<120;t++)step(s);
 // Out to the sword's side and a little up, slowly, then wait.
 for(int t=0;t<60;t++)send(Motion,.012,.006);
 for(int t=0;t<40;t++)step(s);
 if(strong){send(Pull,1,0);send(Pull,0,0);for(int t=0;t<92;t++)step(s);}
 double before=f.stamina;
 send(Motion,-1.4,-.5);
 Swing out;out.hew=f.hew;out.serial=f.serial;out.stamina=before-f.stamina;
 V last=f.rig.joints[Tip];
 for(int t=0;t<40;t++){step(s);V now=f.rig.joints[Tip];out.fastest=max(out.fastest,(now-last).len()*240.);last=now;}
 return out;
}
int main(){
 int failed=0;
 auto check=[&](bool ok,const char* what){printf("%s %s\n",ok?"PASS":"FAIL",what);failed+=!ok;};
 for(int slot:{0,1}){
  Swing plain=swing(slot,false),strong=swing(slot,true);
  printf("slot %d: an ordinary cut's point reaches %.1f m/s, a strong one %.1f m/s; it costs %.0f stamina against %.0f\n",slot,plain.fastest,strong.fastest,strong.stamina,plain.stamina);
  check(plain.serial==1&&!plain.hew&&strong.serial==1&&strong.hew,"a flick cuts, and out of a drawn-back sword it is a strong cut");
  check(strong.fastest>plain.fastest*1.15,"a strong cut is faster");
  check(strong.stamina>plain.stamina,"and dearer");
 }
 // Opening the belly: the same cut, ordinary and strong.
 State s(blank(1.6));
 Impact h;h.kind=Injury::Cut;h.bone=0;h.attacker=0;h.quality=.42;h.speed=3.;
 auto& v=s.players[1];auto& r=v.rig;
 h.point=r.joints[0]+r.top*.12+r.forward*.13;h.local=r.forward*.144;h.flat=r.across;
 Viscera a,b;Fighter plain=s.players[0],strong=s.players[0];strong.hew=true;
 bool by_plain=viscera::open(a,v,plain,h,100),by_strong=viscera::open(b,v,strong,h,100);
 check(!by_plain&&by_strong&&b.gashes[0].kind==0&&b.guts.size()==1,"a strong cut of grade 0.42 opens the belly, an ordinary one does not");
 printf("Checks failed %d\n",failed);
 return failed?1:0;
}
