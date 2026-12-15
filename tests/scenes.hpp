#pragma once
#include "../native/record/tape.hpp"
namespace misura {
struct Trace{
 int t;Commands cmds;
 void key(int i,int key,double x=1,double y=0,int device=0){
  int n=int(cmds.size());cmds.push_back({i,t,n,t*16+n,key,x,y,device});
 }
 void tap(int i,int k){key(i,k);key(i,k,0);}
 void aim(int i,double x,double y){key(i,Fine);key(i,Motion,x/tune.fine,y/tune.fine);key(i,Fine,0);}
};
inline Settings blank(double gap){
 Settings c;c.gap=gap;c.levels[0]=c.levels[1]=0;return c;
}
inline Commands exchange(int t,int slot=0){
 Trace a{t};int j=1-slot;
 if(t==1)for(int i:{slot,j})a.key(i,Forward);
 if(t==119)for(int i:{slot,j})a.key(i,Forward,0);
 if(t==190){a.key(slot,Fine);a.key(slot,Right);}
 if(t==247)a.key(slot,Right,0);
 if(t>200&&t<400&&t%6==0)a.key(slot,Motion,0,.009);
 if(t==407)a.key(slot,Fine,0);
 if(t==412)a.key(slot,Motion,.22,-.022);
 if(t==513)a.tap(slot,Pull);
 if(t==590)a.tap(slot,Pull);
 if(t==610)a.aim(slot,-.22,-.095);
 if(t==665)a.tap(slot,Leap);
 if(t==687)a.key(slot,Back);
 if(t==739)a.key(slot,Back,0);
 if(t==780)a.aim(slot,-.02,-.18);
 if(t==815)a.tap(j,Push);
 if(t==945)a.aim(j,.77,.49);
 if(t==1052)a.aim(slot,.12,.04);
 if(t==1110)a.tap(slot,Leap);
 return a.cmds;
}
inline Commands finish(int t,int slot=0){
 Trace a{t};
 if(t==1){a.aim(1-slot,.74,.57);a.aim(slot,.098,-.127);}
 if(t==35)a.tap(slot,Pull);
 if(t==154)a.tap(slot,Push);
 return a.cmds;
}
}
