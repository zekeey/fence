#pragma once
#include "rig.hpp"
namespace misura {
// A sword on the ground, as its owner sees it.
inline int free_hand(const Fighter& f){
 int best=-1;
 for(int k:{0,1})if(!f.lost[2+k].level&&!f.disabled(2+k)&&(best<0||f.strength[2+k]>f.strength[2+best]*1.4))best=k;
 return best;
}
inline bool can_fetch(const Fighter& f){
 return !f.dynamics.attached&&!f.dynamics.limp&&!f.vitals.out&&!f.lodged()&&!f.halved()&&!f.lost[1].level&&free_hand(f)>=0;
}
// From the body to the grip, flat along the floor, in the figure's own frame.
inline V to_sword(const Fighter& f){
 auto& x=f.rig.joints;V gap=pivot(x)-mix(x[0],x[1],.6);
 return {gap.dot(f.side()),pivot(x).y,gap.dot(f.front())};
}
inline bool sword_near(const Fighter& f){
 V at=to_sword(f);
 return at.y<.75&&std::hypot(at.x,at.z)<(f.stoop>0.?.86:.68)&&at.z>-.36;
}
}
