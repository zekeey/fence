#pragma once
#include "rig.hpp"
namespace misura {
struct Impact{
 int attacker=0,region=0; Action move=Idle;
 double time=2,speed=0,amount=0; V point,local,velocity; Pose pose;int id=0,bone=0;double along=0;V boneNormal;
};
inline double body_gap(Pose pose,const Body&links){
 double gap=1e9;
 Shape blade=world(pose,solids()[0]);
 for(auto&s:links)gap=min(gap,distance(blade,s).d);
 return gap;
}
}
