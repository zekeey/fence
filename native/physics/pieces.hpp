#pragma once
#include "body.hpp"
namespace misura {
// Directions in the frame of a link, with any other vector for reference.
struct Frame3{V side,axis,back;
 V in(V d)const{return {side.dot(d),axis.dot(d),back.dot(d)};}
 V out(V d)const{return side*d.x+axis*d.y+back*d.z;}
};
inline Frame3 frame3(V axis,V ref){
 axis=axis.unit();V side=(ref-axis*ref.dot(axis)).unit();
 if(side.sq()<.5)side=axis.cross(std::abs(axis.z)<.95?V{0,0,1}:V{1,0,0}).unit();
 return {side,axis,side.cross(axis)};
}
// Something that has come off. The first three points are the cut, the next
// joint and a marker to one side, which together give its whole attitude.
// It keeps the points and the speed it had, and
// from then on only gravity, its own joints, the floor and the wall act on it.
struct Piece{
 struct Bar{int a=0,b=0;double len=0;};
 int n=0,bars=0,kind=0,level=0,link=0,tick=0; // kind as in Fighter::lost.
 std::array<V,12> x{},v{};
 std::array<double,12> r{},inv{};
 std::array<Bar,20> bar{};
 std::array<int,12> from{};  // The body point each one was, or -1 for the cut.
 double at=0;V face;        // Where along the link, and the cut in its own frame.
 int last=-1;bool again=false;
 int add(V where,V speed,double radius,double mass,int point){
  x[n]=where;v[n]=speed;r[n]=radius;inv[n]=1./mass;from[n]=point;return n++;
 }
 void join(int a,int b,double len=-1.){bar[bars++]={a,b,len<0.?(x[a]-x[b]).len():len};}
 Frame3 frame()const{return frame3(x[1]-x[0],x[2]-x[0]);}
 V normal()const{return frame().out(face);}
 void step(){
  constexpr int parts=4;double h=dt/parts;
  for(int s=0;s<parts;s++){
   auto old=x;
   for(int a=0;a<n;a++){v[a]=v[a]-up*(gravity*h);x[a]=x[a]+v[a]*h;}
   for(int pass=0;pass<8;pass++){
    for(int k=0;k<bars;k++){
     auto& b=bar[k];V line=x[b.b]-x[b.a];double len=line.len();
     if(len<1e-9)continue;
     V c=line*((len-b.len)/(len*(inv[b.a]+inv[b.b])));
     x[b.a]=x[b.a]+c*inv[b.a];x[b.b]=x[b.b]-c*inv[b.b];
    }
    for(int a=0;a<n;a++){
     double deep=r[a]-x[a].y;
     if(deep>0.){V slip=planar(x[a]-old[a]);x[a].y=r[a];x[a]=x[a]-slip.limited(deep*.9);}
     V flat=planar(x[a]);double wall=6.08-r[a];
     if(flat.sq()>wall*wall)x[a]=x[a]-flat+flat.limited(wall);
    }
   }
   bool down=false;double pace=0;
   for(int a=0;a<n;a++){v[a]=(x[a]-old[a])/h;pace=max(pace,v[a].len());down=down||x[a].y<r[a]+.002;}
   // Loose limbs do not bounce, and stop rolling before long.
   if(down)for(int a=0;a<n;a++){
    if(x[a].y<r[a]+.002)v[a].y=min(v[a].y,.25);
    v[a]=v[a]*(1.-(pace<.3?9.:2.2)*h);
   }
  }
 }
};
}
