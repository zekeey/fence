#include "duel.hpp"
#include <chrono>
#include <cstdio>
#include <memory>
#include <cstring>
#include <thread>
#include <vector>
using namespace misura;
// For whoever draws attacks: from which distances each meets a man standing open, when, where and how
// deep, and how far the arm is from what was drawn. tools/reach.sh [0 sabre, 1 epee, 2 rapier]
// With `meets`: how much later than drawn each meets him, for core/meets.inc (that file must hold noughts meanwhile).
static int meets(){
  drawn(Sword::Sabre); static double a[3][8],b[3][8]; std::vector<std::thread> T;
  for(int s=0;s<3;++s)for(int k=0;k<8;++k)T.emplace_back([s,k]{
    const Sword w=carried[s]; const double far=k<6?school(w).line[k].far:(k==7?2.25:1.75)+sword_def(w).blade-0.93; double n=0,x=0,y=0,xx=0,xy=0;
    for(double g=far-0.45;g<far+0.16;g+=0.05){ auto D=std::make_unique<Duel>(); D->start(w,Sword::Sabre,1,5); D->minded[1]=false; D->order[1].guard=k==5?Guard::High:Guard::Low; D->beat.period=D->beat.slowest=D->beat.quickest=60;
      for(int t=0;t<90;++t){D->man[1].p.root={0,0,1.6-g};D->step();} D->events.clear();
      Order o; o.act=k==7?Act::Lunge:k==6?Act::Thrust:Act::Cut; o.cut=(Cut)(k>6?6:k); o.press=1; o.marked=true; o.mark=D->man[1].h.b(k==0?Head:Thorax).x; double drawn=0; bool hit=false;
      for(int t=0;t<300&&!hit;++t){D->order[0]=o;const double was=D->man[0].t;D->step();if(D->man[0].through()==0)drawn=D->man[0].swing.meets*D->man[0].takes;for(auto&e:D->events)if(e.kind==Event::Hit&&e.who==1){hit=true;const double q=was-drawn,z=g-far;++n;x+=z;y+=q;xx+=z*z;xy+=z*q;}D->events.clear();}}
    if(n>2){b[s][k]=(n*xy-x*y)/(n*xx-x*x);a[s][k]=(y-b[s][k]*x)/n;}});
  for(auto&t:T)t.join();
  for(int s=0;s<3;++s){printf("    {");for(int k=0;k<8;++k)printf("{%.3f, %.3f}%s",a[s][k],b[s][k],k<7?", ":"");puts("},");} return 0; }
int main(int c,char**v){
  if(c>1&&!strcmp(v[1],"meets"))return meets();
  auto t0=std::chrono::steady_clock::now(); drawn(Sword::Sabre);
  printf("worked out in %.2f s\n",std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count());
  for(int s=0;s<3;++s){ if(c>1&&s!=atoi(v[1]))continue;
    const Drawn&d=drawn(carried[s]); printf("== %s: worst pose off by %.3f (%s)\n",school(carried[s]).name,d.worst,d.worst_name);
    std::vector<std::thread> T; static char line[8][400]; for(int k=0;k<8;++k) T.emplace_back([&,k]{ double lo=9,hi=0; char seg[200]="";double when=0,dep=0; int n=0,all=0;
      for(double g=1.1;g<3.2;g+=0.1){ auto D=std::make_unique<Duel>(); D->start(carried[s],Sword::Sabre,1,5); D->minded[1]=false; D->order[1].guard=k==5?Guard::High:Guard::Low;
        for(int t=0;t<90;++t){D->man[1].p.root={0,0,1.6-g};D->step();} D->events.clear();
        Order o; o.act=k==7?Act::Lunge:k==6?Act::Thrust:Act::Cut; o.cut=(Cut)(k>6?6:k); o.press=1; o.marked=true; o.mark=D->man[1].h.b(k==0?Head:Thorax).x;
        long at=D->w.tick; bool hit=false; for(int t=0;t<300&&!hit;++t){D->order[0]=o;D->step();for(auto&e:D->events)if(e.kind==Event::Hit&&e.who==1){hit=true;lo=min2(lo,g);hi=max2(hi,g);when+=(e.tick-at)/240.;dep+=e.wound.depth;++n;char b[16];snprintf(b,16,"%d ",e.wound.seg);strcat(seg,b);}D->events.clear();}
        all+=hit;}
      snprintf(line[k],400," %d %-28.28s from %.1f to %.1f m (%d), %.2f s, depth %.3f, meant for %.2f; segments %s",k,k<6?school(carried[s]).line[k].name:k==6?"thrust":"lunge",lo,hi,n,when/max2(n,1),dep/max2(n,1),k<6?school(carried[s]).line[k].far:0,seg);
    }); for(auto&x:T)x.join(); for(auto&l:line)puts(l); }
}
