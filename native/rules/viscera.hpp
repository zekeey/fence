#pragma once
#include "wounds.hpp"
namespace misura {
// A trunk opened by a hard cut from a long blade, and what comes out of it.
// It only follows the body: nothing here pushes on either fighter, so a
// duel plays the same with it or without it. It is kept in the state, with
// the bodies, so that a hand can later take hold of it.
//
// Places are in the frame of the trunk, as a mark's chest point is: across
// to the figure's right, up from the pelvis, and back.
struct Gash{
 // 0 the belly, which lets the bowel out; 1 the upper belly, where the
 // stomach and liver show; 2 the chest, opened through the ribs onto the
 // lungs and heart.
 int tick=-1,kind=0;
 V at,normal,along;
 double length=0;
};
// The bowel, as a loop of short links. Both ends stay in the wound, so it
// comes out as a loop that sags, swings and grows as more slides out, and
// lies on the floor once it is long enough.
struct Gut{
 static constexpr int nodes=28;
 static constexpr double link=.045,radius=.018;
 int gash=-1,out=0,born=0,next=0;
 std::array<V,nodes> x{},old{};
};
struct Viscera{
 std::vector<Gash> gashes;
 std::vector<Gut> guts;
};
namespace viscera {
inline V local(const Rig& r,V d){return {d.dot(r.across),d.dot(r.top),-d.dot(r.forward)};}
inline V world(const Rig& r,V l){return r.across*l.x+r.top*l.y-r.forward*l.z;}
// Open the trunk if the cut is hard enough. Returns whether it did.
inline bool open(Viscera& in,const Fighter& victim,const Fighter& attacker,const Impact& h,int tick){
 if(h.kind!=Injury::Cut||(h.bone!=0&&h.bone!=12))return false;
 // A strong cut is made for this, and needs less.
 double need=attacker.hew?.35:.5;
 if(attacker.weapon().length<1.||h.quality<need||h.speed<1.5||in.gashes.size()>=3)return false;
 auto& r=victim.rig;
 Gash g;g.tick=tick;
 g.at=local(r,h.point-r.joints[0]);g.normal=local(r,h.local.unit()).unit();g.along=local(r,h.flat).unit();
 // Only across the front or the side of the trunk, above the pelvis. The
 // spine and the muscles of the back hold, and a cut under the trunk is the
 // groin, not the belly.
 if(g.normal.z>-.1||std::abs(g.normal.y)>.65||g.at.y<.02)return false;
 double up=g.at.y;
 g.kind=h.bone==12||up<.20?0:up<.30?1:2;
 // The ribs take a harder blow to open.
 if(g.kind==2&&h.quality<.75)return false;
 g.length=.12+.12*h.quality;
 in.gashes.push_back(g);
 if(g.kind==0&&in.guts.size()<2){
  Gut u;u.gash=int(in.gashes.size())-1;u.born=tick;u.next=tick;
  in.guts.push_back(u);
 }
 return true;
}
// One tick. The bowel comes out quickly at first, then as its own weight
// draws it. Verlet links, the floor, and the trunk it came from.
inline void step(Viscera& in,const Fighter& f,int tick){
 constexpr double h=1./240.,g=-9.81;
 auto& r=f.rig;
 V pelvis=r.joints[0],chest=r.joints[1];
 for(auto& u:in.guts){
  auto& gash=in.gashes[u.gash];
  V centre=pelvis+world(r,gash.at),out=world(r,gash.normal).unit(),along=world(r,gash.along);
  along=(along-out*along.dot(out)).unit();
  // The two places where the loop leaves the wound.
  V a=centre-along*(gash.length*.18),b=centre+along*(gash.length*.18);
  if(u.out==0){u.x[0]=u.old[0]=a;u.x[1]=u.old[1]=b;u.out=2;}
  if(u.out<Gut::nodes&&tick>=u.next){
   // More slides out next to the second end, which moves along to stay last.
   V vel=f.dynamics.velocity[0]+out*.40;
   int k=u.out-1;
   u.x[u.out]=u.x[k];u.old[u.out]=u.old[k];
   u.x[k]=b+out*.015;u.old[k]=u.x[k]-vel*h;
   u.out++;
   bool hanging=u.out>4&&u.x[u.out/2].y<centre.y-.08;
   u.next=tick+(u.out<8?6:hanging?22:60);
  }
  int last=u.out-1;
  u.x[0]=a;u.old[0]=a;u.x[last]=b;u.old[last]=b;
  for(int k=1;k<last;k++){
   V v=(u.x[k]-u.old[k])*.993;
   u.old[k]=u.x[k];
   u.x[k]=u.x[k]+v+V{0,g*h*h,0};
  }
  for(int pass=0;pass<12;pass++){
   for(int k=1;k<=last;k++){
    V d=u.x[k]-u.x[k-1];double len=d.len();
    if(len<1e-9)continue;
    V fix=d*((len-Gut::link)/len);
    bool fa=k-1==0,fb=k==last;
    if(fa&&fb)continue;
    if(fa)u.x[k]=u.x[k]-fix;
    else if(fb)u.x[k-1]=u.x[k-1]+fix;
    else{u.x[k]=u.x[k]-fix*.5;u.x[k-1]=u.x[k-1]+fix*.5;}
   }
   for(int k=1;k<last;k++){
    // Out of the trunk it came from, once clear of the wound.
    if((u.x[k]-centre).len()>.05){
     V axis=chest-pelvis;double t=clamp((u.x[k]-pelvis).dot(axis)/max(axis.sq(),1e-9),0.,1.);
     V near=pelvis+axis*t,off=u.x[k]-near;double reach=.125+Gut::radius;
     if(off.sq()<reach*reach&&off.sq()>1e-12)u.x[k]=near+off.unit()*reach;
    }
    // And on the floor, where it grips a little.
    if(u.x[k].y<Gut::radius){
     u.x[k].y=Gut::radius;
     V slide=u.x[k]-u.old[k];
     u.old[k]=u.x[k]-V{slide.x*.6,0,slide.z*.6};
    }
   }
  }
 }
}
}
}
