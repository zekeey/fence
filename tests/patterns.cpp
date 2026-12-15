#include "scenes.hpp"
#include <cstdio>
using namespace misura;
int main(){
 puts("repetition,slot,trials,wins,losses,draws,timed_out");
 for(int pattern=0;pattern<4;pattern++)for(int i:{0,1}){
  int win=0,lose=0,draw=0,timeout=0;
  for(int test=0;test<12;test++){
   Settings c=blank(5.85);c.seed=1300+test;c.levels[1-i]=2;c.target=1;
   State s(c);
   while(s.finish<0&&s.tick<240*40){
    Trace a{s.tick+1};
    if(s.age==1){
     if(pattern==1)a.key(i,Back);
     if(pattern==0||pattern==3)a.key(i,Forward);
     if(pattern==3)a.aim(i,.11,-.12);
    }
    if(pattern==0&&s.age%90==0)a.key(i,Motion,s.age%180?.4:-.4);
    if(pattern==3){
     if(s.age%300==100)a.tap(i,Pull);
     if(s.age%300==202)a.tap(i,Push);
    }
    step(s,a.cmds);
   }
   if(s.finish<0)timeout++;
   else if(s.score.verdict.winner==i)win++;
   else if(s.score.verdict.winner<0)draw++;
   else lose++;
  }
  const char*names[]={"swipe","retreat","still","prepared"};
  printf("%s,%d,12,%d,%d,%d,%d\n",names[pattern],i,win,lose,draw,timeout);
 }
}
