#pragma once
#include "../combat/dropped.hpp"
namespace misura {
struct Sight{
 double gap=10,reach=.4,tip=0,height=1.4;bool contact=false,pressed=false;double commit=0,chest=1.35;
 // A stroke on its way out, the arm coming back from one, a thrust being
 // made ready, and someone still catching his balance after a blow.
 bool attacking=false,spent=false,winding=false,reeling=false;
};
inline Sight observe(const Fighter&self,const Fighter&other,bool bind){
 V tip=other.actual.at({0,0,1.13});
 return {(other.pos-self.pos).len(),(other.actual.p-other.pos).dot(other.front()),(tip-self.pos).dot(self.side()),tip.y,bind,self.in_body,other.commit,other.rig.joints[1].y,
  other.act!=Idle&&other.return_tick<0,other.act!=Idle&&other.return_tick>=0,other.preparing(),other.dynamics.shaken>.25};
}
// One snapshot every 12 ticks. No access to the other slot's command stream.
struct Agent {
 Sight history[9]; int at=0,decision=0,release=-1,cycle=0,until=0,mode=0,habits=0;
 double aimx=0,aimy=0;int f=0,s=0,crowded=0,escapes=0;int stuck=0,hew=-1,again=0,grim=-1,turn_at=0,give_up=0,reply=0;bool shove_in=false;bool fine=true;unsigned seed=13;
 int pounce=0;
 double random(){seed=1664525u*seed+1013904223u;return (seed>>8)/16777216.;}
 // A master keeps just out of reach until there is something to take. He
 // goes in when the other is busy getting his sword back, making a thrust
 // ready or catching his balance, and meets someone who walks into reach.
 // In reach, he strikes at once rather than wait there.
 void master(int age,double g,const Fighter&self,const Sight&view,bool sabre){
  if(mode==1){double bias=self.vel.dot(self.front())*.19;f=g-bias>2.62?1:(g-bias<2.36?-1:0);}
  bool ready=self.act==Idle&&!self.preparing()&&!self.lodged()&&self.available()>24;
  bool open=view.spent||view.winding||view.reeling;
  bool met=mode==1&&g<2.2&&!view.attacking;
  if(ready&&release<0&&mode!=4&&mode!=5&&age>=pounce&&((open&&g<2.45)||met)){
   mode=3;release=age;until=age+120;pounce=age+90;aimx=.105;aimy=-.12;
  }
  if(ready&&mode==3&&release>age&&g<2.1&&!sabre)release=age;
 }
 Commands drive(int tick,int age,int i,int level,const Fighter&self,Sight now,bool contest=true){
  Commands out;
  auto key=[&](int k,double x=1,double y=0){out.push_back({i,tick,int(out.size()),tick*32+int(out.size()),k,x,y});};
  auto pulse=[&](int k){key(k);key(k,0);};
  if(level==0)return out;
  if(age%12==0){history[at]=now;at=(at+1)%9;}
  // An apprentice is slow to see what happens.
  int lag=level==1?8:level==2?5:3;
  Sight view=history[(at+8-lag)%9];
  // On his feet with the blade in a man who has gone down. Some press on,
  // the better ones nearly always, with pushes and pauses that are hard to
  // read. Otherwise pull free as usual.
  if(!self.lodged())grim=-1;
  if(self.offer&&grim<0&&level<4){
   grim=random()<(level==1?.35:level==2?.65:.88);
   give_up=age+430+int(random()*330);turn_at=age+50;shove_in=false;
  }
  if(grim>0&&(self.offer||self.brace>0.)&&age<give_up&&self.stamina>9.){
   for(int k:{int(Back),int(Left),int(Right)})if(self.filter.held[k])key(k,0);
   if(!self.filter.held[Push])key(Push);
   if(self.dynamics.paired&&age>=turn_at){
    shove_in=!shove_in;
    turn_at=age+(shove_in?55+int(random()*110):22+int(random()*(level==3?55:34)));
   }
   if(shove_in!=self.filter.held[Forward])key(Forward,shove_in);
   stuck=0;release=-1;return out;
  }
  if(grim>0&&self.filter.held[Push]){key(Push,0);grim=0;release=-1;}
  // Underneath. Hold the blade, read the weight behind it and answer. The
  // reading is as old as the eyes are slow, and sometimes simply wrong.
  if(self.driven&&level<4){
   for(int k=1;k<=4;k++)if(self.filter.held[k])key(k,0);
   if(!self.filter.held[Push])key(Push);
   if(reply<age-900)reply=age+125+int(random()*110);
   if(age>=reply&&(view.commit>.65||view.commit<.15)){
    bool pushing=view.commit>.5;
    if(random()<(level==1?.42:level==2?.24:.08))pushing=!pushing;
    pulse(pushing?(random()<.5?Left:Right):Back);
    reply=age+tune.counter_rest+10+int(random()*60);
   }
   release=-1;return out;
  }
  // Without a sword, go and get it. Circle in if it is to one side.
  if(level<4&&can_fetch(self)){
   V at=to_sword(self);double away=std::hypot(at.x,at.z);
   bool here=self.stoop>0.?self.near_sword:self.near_sword&&away<.50&&at.z>.02;
   auto hold=[&](int k,bool on){if(on!=self.filter.held[k])key(k,on);};
   hold(Push,here);
   hold(Forward,!here&&at.z>.30);hold(Back,!here&&at.z<.06);
   hold(Right,!here&&at.x>.16);hold(Left,!here&&at.x<-.16);
   release=hew=-1;again=0;
   return out;
  }
  if(self.filter.held[Push]){key(Push,0);return out;}
  // Free, and the other is off balance. Strike back at once.
  if(self.freed==tick-1||(self.freed>tick-4&&release<0&&mode!=3)){mode=3;cycle+=1;until=age+230;release=age+34;}
  const bool revenge=tick-self.freed<840&&view.chest<1.05;
  if(revenge&&mode!=3&&release<0&&self.available()>18){mode=3;until=age+150;release=age+40;}
  // With a short blade, play the same distances from closer in.
  const bool sabre=self.weapon().sabre;
  if(sabre)view.gap+=.50;
  if(age>=decision){
   decision=age+12;
   double g=view.gap;
   if(level==4){ // repeatable training pulse
    f=g>2.25?1:0;s=0;aimx=.105;aimy=-.05;
    if(age>until&&g<2.3){pulse(Leap);until=age+620;}
   }else if(level==5){ // gentle moving partner
    f=g>2.46?1:(g<1.78?-1:0);s=0;
    aimx=.015*std::sin(age*.012);aimy=.08*std::sin(age*.018);
   }else if(level==6){
    f=g>2.49?1:0;aimx=.12;aimy=-.10;
    if(age>until&&g<2.55){pulse(Pull);release=age+108;until=age+670;}
   }else{
    // A held advance can crowd both arms out of their useful range.
    // Use only delayed observations and ordinary locomotion to disengage.
    crowded=(view.pressed||g<1.64)?min(80,crowded+1):max(0,crowded-2);
    // Remember failed attempts until there is room to move freely again.
    if(g>2.10)escapes=0;
    if(crowded>=46&&mode!=5&&mode!=4){
     ++escapes;mode=5;until=age+345;release=-1;s=random()<.5?-1:1;crowded=0;
     // Avoid repeatedly backing into the boundary under sustained pressure.
     if(planar(self.pos).len()>3.8)s=self.pos.dot(self.side())>0?-1:1;
    }
    double error=level==1?.30:(4-level)*.065;
    if(view.reach<.265)habits=min(24,habits+1);else habits=max(0,habits-1);
    if(age>=until){
     ++cycle;fine=true;
     double choice=random();
     double dist=contest?3.09:1.8;
     if(self.available()<14&&!self.preparing()){mode=4;until=age+305;release=-1;}
     else if(g>dist+.20){mode=0;until=age+36;}
     else if(contest&&mode==0&&choice>.057){mode=1;until=age+(sabre?240:830)+int(random()*(sabre?320:850))+(3-level)*75;}
     else if(contest&&choice<.135&&g>1.95){mode=1;until=age+156+int(random()*167);}
     else if(choice<.16){mode=2;until=age+45+int(random()*70);}
     else if(choice<.32&&contest){mode=1;until=age+114+int(random()*96);}
     else{mode=3;until=age+104+int(random()*85)+(3-level)*34;}
     // A short blade does its work close in, and leaves the middle distance.
     if(sabre&&(mode==1||mode==2)&&g<2.9&&random()<.62){mode=3;until=age+150+int(random()*70);}
     s=mode==1?(random()<.5?-1:1):mode==3&&random()<.37?(random()<.5?1:-1):0;
     aimx=(random()-.5)*error;aimy=(random()-.5)*error;
     if(mode==3){
      aimx+=.107;aimy-=.125;
      if(g>2.07||choice>.84)release=age+44+int(random()*39);
      else if(choice>.55&&self.available()>39){pulse(Pull);release=age+86+int(random()*54);until=max(until,release+125);}
      else release=age+42+int(random()*40);
     }
    }
    constexpr double retreat_gap=2.72;
    if(mode==4){
     // Moving the target against a loaded contact keeps restarting the
     // stamina delay. Rest the arms and use ordinary footwork to get clear.
     f=g<retreat_gap?-1:0;s=0;aimx=self.x;aimy=self.y;
    }
    if(mode==0)f=g>(contest?3.27:1.88)?1:0;
    if(mode==1){
     double bias=self.vel.dot(self.front())*.19;
     f=g-bias>2.27?1:(g-bias<1.96?-1:0);
     aimx=clamp(-view.tip*.12,-.16,.16)+.03*std::sin(age*.016+i);
     aimy=clamp((view.height-1.39)*.36,-.31,.31)+.036*std::sin(age*.012+i);
     if(age%108==0)s=random()<.52?0:random()<.5?1:-1;
     if(view.reach>.53&&random()<.33)until=age+32;
    }
    if(mode==2){f=-1;aimx=(cycle%2?.43:-.36);aimy=(cycle%3?.20:-.43);}
    if(mode==3){
     f=g>1.70?1:g<1.55?-1:0;
     if(view.contact&&release-age>26){aimx=cycle%2?.45:-.4;aimy=-.33;}
     else if(sabre&&release>0&&release-age<=48){
      // Draw the edge back to one side, then cut across.
      aimx=.05+(cycle%2?.46:-.46);aimy=(cycle%3?.10:-.22)+error*(random()-.5);
     }
     else if(release>0&&release-age<=26){aimx=.10+error*(random()-.5);aimy=-.112+error*(random()-.5);}
    }
    if(level==3)master(age,g,self,view,sabre);
    // A short reach can persist after a fall or a change of hands.
    // Once clear, let the normal approach resume even if it persists.
    if(habits>=5&&level>1&&mode!=3&&g<retreat_gap){f=-1;aimx=.05;aimy=-.12;}
    if(view.contact&&mode==1&&age%168==0&&random()<.045){mode=2;until=age+101;}
    if(!contest&&mode==0){aimx=.37;aimy=.23;}
    if(mode==5){
     // Vary the aim on a repeated escape instead of circling the same bind.
     f=-1;aimx=s>0?.72:-.76;aimy=(escapes%2)?.43:-.46;
     if(planar(self.pos).len()>4.25&&s)f=0;
     if(age+135>until)s=0;
     // Answer a crowding opponent with a thrust while giving ground.
     int left=until-age;
     if(release<0&&left<250&&left>50&&self.available()>18&&random()<.15+.05*level)release=age+30;
     if(release>=0){aimx=.104+error*(random()-.5);aimy=-.12+error*(random()-.5);s=0;}
    }
   }
  }
  // Strike down at someone on the floor.
  if(revenge&&release>=0)aimy=-.12-.62*clamp((1.15-view.chest)/.65,0.,1.);
  // Out of reach, a master keeps the stroke and closes first.
  if(level==3&&age>=release&&release>=0&&view.gap>2.2&&age<until&&!self.lodged()&&!revenge){release=age+12;f=1;}
  if(age>=release&&release>=0){
   release=-1;
   if(self.lodged()){}
   else if(sabre&&!self.preparing()&&(view.gap>1.80||random()<.9)){
    // Step in with the cut when he is too far, otherwise cut from here.
    if(view.gap>1.80&&self.available()>=32){pulse(Leap);hew=age+20;}
    else hew=age;
    again=random()<.30+.15*level?1+int(random()<.35):0;
   }
   else if(self.preparing())pulse(level==6||random()>.12?Push:Pull);
   else if(view.gap>1.96&&self.available()>=24)pulse(Leap);
   else if(random()<.43){
    if(self.filter.held[Fine])key(Fine,0);
    key(Motion,self.x>.05?-.45:.45,(random()-.5)*.16);fine=false;
   }else pulse(Push);
  }
  if(hew>=0&&age>=hew){
   hew=-1;
   if(self.filter.held[Fine])key(Fine,0);
   key(Motion,self.x>.05?-1.:1.,(random()-.5)*.5);fine=true;
   aimx=self.x>.05?-.4:.5;
   // Forehand, then backhand, for as long as there is breath.
   if(again>0&&self.available()>26){--again;hew=age+58+(3-min(level,3))*8;decision=max(decision,hew+30);until=max(until,hew+40);release=-1;}
   return out;
  }
  if(fine!=self.filter.held[Fine])key(Fine,fine);
  // Feel the blade catch, then pull it clear and step away from it.
  stuck=self.lodged()?stuck+1:0;
  int patience=34+(3-min(level,3))*22;
  if(stuck==patience||(stuck>patience&&!self.pulling&&stuck%60==0))pulse(Pull);
  if(stuck>patience){f=-1;s=0;}
  for(int k=1;k<=4;k++){bool on=k==Forward?f>0:k==Back?f<0:k==Left?s<0:s>0;if(on!=self.filter.held[k])key(k,on);}
  if(fine&&age%3==0)key(Motion,clamp((aimx-self.x)*2.5,-.088,.088),clamp((aimy-self.y)*2.5,-.085,.085));
  return out;
 }
};
}
