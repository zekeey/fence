#include "contact.hpp"
#include <cassert>
#include <cstdio>
int main(){
 using namespace motion;
 Mesh a={{{0,-1,0},{0,1,0},.04}},b={{{-.6,0,0},{.6,0,0},.04}};
 Pair p={Pose{{0,0,.5}},Pose{}};
 int on=0;
 for(int i=0;i<600;i++){
  auto q=p;q[0].p.z+=i<480?-.003:.004;q[0].p.x+=.0006;
  Path path=solve(p,q,a,b);
  p=path.sample(1);on+=!path.contacts.empty();
  assert(closest(path.sample(.5),a,b).d>=-1e-8);
 }
 printf("slide: %d touching ticks, travel %.3f m, final clearance %.3f m\n",on,p[0].p.x,closest(p,a,b).d);
 assert(on>=330&&p[0].p.x>.34&&closest(p,a,b).d>.4);
}
