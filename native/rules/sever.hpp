#pragma once
#include "wounds.hpp"
#include "../physics/pieces.hpp"
namespace misura {
// Which part a cut takes, and how far along that part's link it passed.
struct Where{int part=-1,level=0,link=0;double at=0;};
inline Where locate(const Fighter& f,int link,double along){
 auto limb=[&](int part,int level,int l,double at){return Where{part,level,l,at};};
 if(link==1)return limb(1,1,1,.5);
 if(link==14)return limb(1,2,14,clamp(along,.15,.85));
 for(int i:{0,1}){
  if(link==2+2*i)return limb(2+i,2,link,clamp(along,.06,.97));
  if(link==3+2*i)return limb(2+i,1,link,clamp(along,.05,.97));
  if(link==10+i)return limb(2+i,1,3+2*i,.93);
  if(link==6+i)return limb(4+i,2,link,clamp(along,.10,.97));
  if(link==8+i)return limb(4+i,1,link,clamp(along,.05,.97));
  if(link==15+i)return limb(4+i,1,8+i,.95);
 }
 // Across the shoulders or the hips, the outer thirds are the limb.
 if(link==13)return along<.22?limb(2,2,2,.08):along>.78?limb(3,2,4,.08):limb(0,1,0,.90);
 if(link==12)return along<.20?limb(4,2,6,.12):along>.80?limb(5,2,7,.12):limb(0,1,0,.12);
 return limb(0,1,0,clamp(along,.10,.90));
}
// Attitude of a stump in the body it belongs to. The body axis furthest from
// the link at the time of the cut is the reference.
inline Frame3 stump(const Rig& rig,const Stump& loss,int link){
 auto& x=rig.joints;Surface s=surfaces[link];
 V axis=link==1?x[Head]-x[1]:link==0?x[0]-x[1]:x[s.b]-x[s.a];
 V refs[]={rig.forward,rig.across,rig.top};
 return frame3(axis,refs[loss.ref]);
}
// Take it off. The stump and the piece share the cut, the speed and the way
// the joints were bent.
inline bool sever(Fighter& f,Score& score,int i,int tick,const physics::Through& cut,Where w,Piece& out){
 auto& loss=f.lost[w.part];
 if(loss.level>w.level)return false;
 if(loss.level==w.level&&(w.part<2||loss.tick==tick||w.at*loss.keep<.04))return false;
 if(f.halved()&&(w.part==0||w.part>=4))return false;
 auto& x=f.rig.joints;auto& v=f.dynamics.velocity;
 using physics::kg;using physics::radius;
 Surface s=w.link==0?Surface{1,0,0}:w.link==1?Surface{1,Head,0}:surfaces[w.link];
 const bool again=loss.level==w.level;
 V line=(x[s.b]-x[s.a]).unit(),normal=cut.axis.cross(cut.motion).unit();
 if(line.sq()<.5)line=up;
 if(normal.dot(line)<0.)normal=normal*-1.;
 // Never along the link, or the cut would run its whole length.
 if(normal.dot(line)<.42)normal=(normal-line*normal.dot(line)).unit()*.907+line*.42;
 double share=w.part==0?1.-w.at:w.at,keep=again?share*loss.keep:share;
 V at=w.link==1?x[Head]:mix(x[s.a],x[s.b],share),speed=w.link==1?v[Head]:mix(v[s.a],v[s.b],share);
 V away=normal*.55+cut.motion*.8+up*.35;
 out={};out.kind=w.part;out.level=w.level;out.link=w.link;out.tick=tick;out.at=keep;out.again=again;
 auto whole=[&](int a,double weight=.8){return out.add(x[a],v[a]+away,radius[a],kg[a]*weight,a);};
 int b=2+6*(w.part%2);
 if(w.part==1&&w.level==1){
  // The top of the head. Small enough to be three points.
  out.add(x[Head],speed+away+up*.5,.035,1.2,-1);
  out.add(x[Head]+line*.085,speed+away+up*.5+cut.motion*.8,.022,.8,-1);
  out.add(x[Head]+f.rig.forward*.08,speed+away+up*.5,.022,.8,-1);
 }else{
  int c=out.add(at,speed+away,w.part==0?.10:surfaces[w.link].r*.85,w.part==0?5.:.8,-1);
  int e=whole(s.b);
  out.add(mix(at,x[s.b],.5)+(w.part<2?f.rig.forward:frame3(line,f.rig.forward).side)*.05,speed+away,.02,.4,-1);
  (void)c;(void)e;
 }
 out.join(0,1);out.join(0,2);out.join(1,2);
 if(w.part==0){
  for(int k:{0,1}){
   int h=5+6*k,level=f.lost[4+k].level;
   int hip=whole(h);out.join(1,hip);out.join(0,hip);out.join(2,hip);
   if(k)out.join(hip,out.last);
   out.last=hip;
   if(level==2)continue;
   int knee=whole(h+1);out.join(hip,knee);
   if(level==1)continue;
   int foot=whole(h+2);out.join(knee,foot);
  }
 }else if(w.part>=2&&w.part<4){
  if(w.level==2&&!loss.level){int hand=whole(b+2);out.join(1,hand);}
 }else if(w.part>=4&&!again){
  int a=1;
  if(w.level==2&&!loss.level){a=whole(b+5);out.join(1,a);}
  if(!loss.level){int toe=whole(15+w.part-4);out.join(a,toe);if(a==1){out.join(0,toe);}}
 }
 out.face=out.frame().in(normal);
 double best=2;V refs[]={f.rig.forward,f.rig.across,f.rig.top};
 for(int k=0;k<3;k++){double d=std::abs(refs[k].dot(line));if(d<best){best=d;loss.ref=k;}}
 loss.level=w.level;loss.keep=w.link==1?1.:keep;loss.link=w.link;loss.tick=tick;
 loss.face=stump(f.rig,loss,w.link).in(normal);
 // The far end of the stump goes to the cut.
 if(w.link!=1){x[s.b]=at;v[s.b]=speed;}
 auto fold=[&](int from,int to){x[from]=x[to];v[from]=v[to];};
 if(w.part>=2&&w.part<4&&w.level==2)fold(b+2,b+1);
 if(w.part>=4){if(w.level==2)fold(b+5,b+4);fold(15+w.part-4,b+5);}
 if(w.part==0)for(int k:{0,1})for(int a:{5+6*k,6+6*k,7+6*k,15+k})fold(a,0);
 if(w.part>=2){score.condition[i][w.part]=score.function[i][w.part]=0.;f.impaired|=1<<w.part;}
 // The hand that held the sword has gone, and the sword goes its own way.
 auto& d=f.dynamics;
 if(d.attached&&w.part==2+d.holding){d.attached=false;d.opening=physics::release_ticks;d.paired=false;f.begin=-1000;}
 if(w.part==3-d.holding)d.paired=false;
 d.shaken=max(d.shaken,.8);d.stunned=max(d.stunned,200);
 return true;
}
}
