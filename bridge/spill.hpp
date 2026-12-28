#pragma once
// Blood on the floor of the court: a thick water on a height field. It lies where it falls, runs off downhill
// once there is enough of it, into the joints and the carved channels, and only puddles stay. It is for the
// eye alone: the duel does not know of it. The window says what falls where (view/blood.gd) and is given back
// the parts of the floor that have changed, for the paving (art/paving.gdshader), which draws the same relief.
//
// This is the floor of the game as it was before it was built anew, taken over as it stood.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace misura {
namespace blood {
// The courtyard floor, in millimetres, with the engraving cut into it. The
// paving shader draws the same relief, so blood lies where the stone is low.
inline float hash(float x,float y){
 float px=x*.1031f,py=y*.1030f,pz=x*.0973f;
 px-=std::floor(px);py-=std::floor(py);pz-=std::floor(pz);
 float d=px*(py+33.33f)+py*(pz+33.33f)+pz*(px+33.33f);
 px+=d;py+=d;pz+=d;
 float r=(px+py)*pz;return r-std::floor(r);
}
inline float noise(float x,float y){
 float fx=std::floor(x),fy=std::floor(y),u=x-fx,v=y-fy;
 u=u*u*(3.f-2.f*u);v=v*v*(3.f-2.f*v);
 float a=hash(fx,fy),b=hash(fx+1,fy),c=hash(fx,fy+1),d=hash(fx+1,fy+1);
 return (a+(b-a)*u)+((c+(d-c)*u)-(a+(b-a)*u))*v;
}
inline float smooth(float a,float b,float x){float t=std::fmin(1.f,std::fmax(0.f,(x-a)/(b-a)));return t*t*(3.f-2.f*t);}
// A carved channel: flat at the bottom, with sloping walls.
inline float groove(float dist,float half,float depth){
 if(dist>=half)return 0.f;
 return -depth*(1.f-smooth(.55f,1.f,dist/half));
}
constexpr float rings[]={.30f,.62f,1.55f,2.90f,4.30f};
constexpr int spokes=12;
inline float wrap(float a){const float tau=6.2831853f;a=std::fmod(a+3.14159265f,tau);if(a<0)a+=tau;return a-3.14159265f;}
// Distance to a meandering spoke of the rose: angle k*step plus a slow wave.
inline float spoke(float r,float a,float base,float phase,float from,float to){
 if(r<from-.02f||r>to)return 9.f;
 float ramp=smooth(from,from+.6f,r);
 float m=.15f*std::sin(2.4f*r+phase)*ramp;
 float dm=.36f*std::cos(2.4f*r+phase)*ramp;
 float d=std::fabs(wrap(a-base-m))*r/std::sqrt(1.f+r*r*dm*dm);
 if(r<from)d=std::fmax(d,from-r);
 return d;
}
// The engraving alone: depth below the paving, or 0 outside every channel.
inline float engraving(float x,float z){
 if(std::fmax(std::fabs(x),std::fabs(z))>5.25f)return 0.f;
 float r=std::sqrt(x*x+z*z),a=std::atan2(z,x),h=0.f;
 for(float R:rings)h=std::fmin(h,groove(std::fabs(r-R),R<.5f?.010f:.014f,5.5f));
 const float step=6.2831853f/spokes;
 float k=std::round(a/step);
 for(float j=k-1;j<=k+1;j+=1.f){
  float base=j*step;int n=int(j+spokes*4)%spokes;
  float main=spoke(r,a,base,1.3f*n,.62f,5.25f);
  float side=spoke(r,a,base+step*.5f,1.3f*n+2.1f,2.90f,5.25f);
  float deeper=5.5f+1.6f*std::fmax(0.f,r-.6f);
  h=std::fmin(h,groove(main,.013f,deeper));
  h=std::fmin(h,groove(side,.011f,deeper*.85f));
 }
 // Six straight cuts across the inner ring.
 if(r>.30f&&r<.62f)for(int j=0;j<6;j++){
  float b=j*1.0471976f+.2618f;
  float d=std::fabs(-std::sin(b)*x+std::cos(b)*z);
  if(std::cos(b)*x+std::sin(b)*z>0)h=std::fmin(h,groove(d,.009f,4.5f));
 }
 return h;
}
inline float relief(float x,float z){
 float r=std::sqrt(x*x+z*z);
 // The court is crowned and drains outwards, a few millimetres a metre.
 float h=-8.f*r;
 float ux=x/1.05f,uy=z/.61f;
 ux+=std::fmod(std::floor(uy),2.f)!=0.f?.5f:0.f;
 float cx=std::floor(ux),cy=std::floor(uy),fx=ux-cx,fy=uy-cy;
 float qx=.5f-std::fabs(fx-.5f),qy=.5f-std::fabs(fy-.5f);
 float joint=std::fmin(qx*1.05f,qy*.61f);
 // The joints are 2.4 mm deep but only 9 mm wide. A 3 cm cell that holds
 // one would hold far too much at full depth, so here they hold what the
 // narrow joint does; the shader draws them at full depth.
 h-=.75f*(1.f-smooth(0.f,.0045f,joint));
 // Each stone sits a little proud or sunk, and leans a little.
 float id=hash(cx,cy),lean=hash(cx+17.3f,cy-4.1f);
 h+=(id-.5f)*.5f+(lean-.5f)*1.8f*(fx-.5f)+(hash(cy,cx)-.5f)*1.4f*(fy-.5f);
 h+=(noise(x*16.f,z*16.f)-.5f)*.5f+(noise(x*61.f,z*61.f)-.5f)*.18f;
 return h+engraving(x,z);
}
constexpr int SIDE=384,TILE=16,TILES=SIDE/TILE;
constexpr float half=6.f,cell=2*half/SIDE,area=cell*cell;
// The lowest point of each cell, so a narrow channel stays connected.
// Blood behaves as a thick water: it wets the stone with a thin film that
// stays, and needs a little head to move. Rough stone holds a little more
// than the smooth carved channels.
struct Ground{std::vector<float> b,film,lift,ease;};
inline const Ground& ground_of(){
 static Ground g=[]{
  Ground out;out.b.resize(SIDE*SIDE);out.film.resize(SIDE*SIDE);out.lift.resize(SIDE*SIDE);out.ease.resize(SIDE*SIDE);
  for(int j=0;j<SIDE;j++)for(int i=0;i<SIDE;i++){
   float least=1e9f,carved=0.f;
   for(int v=0;v<3;v++)for(int u=0;u<3;u++){
    float x=-half+(i+(u+.5f)/3.f)*cell,z=-half+(j+(v+.5f)/3.f)*cell;
    least=std::fmin(least,relief(x,z));carved=std::fmin(carved,engraving(x,z));
   }
   int c=j*SIDE+i;out.b[c]=least;
   float channel=smooth(-.5f,-3.f,carved);
   out.film[c]=.03f-.01f*channel;out.lift[c]=.02f+.03f*channel;
   out.ease[c]=1.f/(1.9f-1.f*channel);
  }
  return out;
 }();
 return g;
}
inline const std::vector<float>& ground(){return ground_of().b;}
inline uint16_t to_half(float f){
 uint32_t x;std::memcpy(&x,&f,4);
 uint32_t sign=(x>>16)&0x8000;int e=int((x>>23)&0xff)-127+15;uint32_t m=x&0x7fffff;
 if(e<=0)return uint16_t(sign);
 if(e>=31)return uint16_t(sign|0x7c00);
 uint32_t r=sign|(uint32_t(e)<<10)|(m>>13);
 if(m&0x1000)r++;
 return uint16_t(r);
}
inline void base64(std::string& out,const void* data,size_t n){
 static const char* k="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
 auto p=static_cast<const unsigned char*>(data);
 size_t i=0;
 for(;i+2<n;i+=3){
  uint32_t v=(p[i]<<16)|(p[i+1]<<8)|p[i+2];
  out+=k[v>>18];out+=k[(v>>12)&63];out+=k[(v>>6)&63];out+=k[v&63];
 }
 if(i<n){
  uint32_t v=p[i]<<16;if(i+1<n)v|=p[i+1]<<8;
  out+=k[v>>18];out+=k[(v>>12)&63];out+=i+1<n?k[(v>>6)&63]:'=';out+='=';
 }
}
}


struct Spill{
 int tick=0;                    // Of 1/30 s, eight of the duel's.
 // Depth of liquid above the stone, blood lying on top of a channel, and
 // when the cell was first reached, in seconds. Tiles with nothing are skipped.
 std::vector<float> depth,perch,first;
 std::vector<uint8_t> used,perched;
 // What was last told of each tile that has been: depth, then what lies on top.
 std::vector<std::vector<float>> sent;
 Spill():depth(blood::SIDE*blood::SIDE),perch(blood::SIDE*blood::SIDE),first(blood::SIDE*blood::SIDE,-1.f),used(blood::TILES*blood::TILES),perched(blood::TILES*blood::TILES),sent(blood::TILES*blood::TILES){}
 int index(float x,float z)const{
  if(!(std::fabs(x)<blood::half)||!(std::fabs(z)<blood::half))return -1;
  int i=int(std::floor((x+blood::half)/blood::cell)),j=int(std::floor((z+blood::half)/blood::cell));
  if(i<0||j<0||i>=blood::SIDE||j>=blood::SIDE)return -1;
  return j*blood::SIDE+i;
 }
 // Blood that lands on a channel first lies on top of it, at the level of
 // the stone, and sinks into the groove over a second or so (perch).
 void pour(int c,float ml){
  if(c<0||ml<=0)return;
  float mm=ml*1e-6f/blood::area*1e3f;
  int tile=(c/blood::SIDE/blood::TILE)*blood::TILES+(c%blood::SIDE)/blood::TILE;
  if(blood::ground_of().ease[c]>1.f){perch[c]+=mm;perched[tile]=1;}else depth[c]+=mm;
  if(first[c]<0)first[c]=tick/240.f;
  used[(c/blood::SIDE/blood::TILE)*blood::TILES+(c%blood::SIDE)/blood::TILE]=1;
 }
 // A drop does not stay in one cell: it lands as a splash, wider the bigger
 // and faster it is, so a stream makes a pool on the stone around where it
 // strikes, and that pool then drains away into any channel close by.
 void splash(float x,float z,float ml,float speed){
  using namespace blood;
  float reach=std::fmin(.12f,.012f+.016f*speed*std::cbrt(ml/.1f));
  int n=std::min(4,int(reach/cell));
  if(n<=0){pour(index(x,z),ml);return;}
  float total=0,w[9][9];
  for(int v=-n;v<=n;v++)for(int u=-n;u<=n;u++){
   float r2=(u*u+v*v)*cell*cell/(reach*reach);
   w[v+n][u+n]=r2<1.f?1.f-r2*r2:0.f;total+=w[v+n][u+n];
  }
  for(int v=-n;v<=n;v++)for(int u=-n;u<=n;u++)if(w[v+n][u+n]>0)
   pour(index(x+u*cell,z+v*cell),ml*w[v+n][u+n]/total);
 }
 // Blood runs from each cell to its lower neighbours, as water does over a
 // height field, four times a step. It leaves a thin film and needs a
 // fraction of a millimetre of head to move, so a pool on open stone runs off
 // downhill once there is enough of it, into the joints and the carved
 // channels, and only small puddles stay in the hollows.
 void flow_floor(){
  using namespace blood;
  auto& g=ground_of();auto& b=g.b;
  constexpr float k=.23f;
  // What lies on top of a channel sinks into it, most of it within about
  // a second and a half.
  for(int t=0;t<TILES*TILES;t++)if(perched[t]){
   int x0=(t%TILES)*TILE,y0=(t/TILES)*TILE;bool left=false;
   for(int j=y0;j<y0+TILE;j++)for(int i=x0;i<x0+TILE;i++){
    int c=j*SIDE+i;
    if(perch[c]>0.f){float m=std::fmin(perch[c],perch[c]*.022f+.003f);perch[c]-=m;depth[c]+=m;left=left||perch[c]>0.f;}
   }
   perched[t]=left;
  }
  std::vector<uint8_t> live(TILES*TILES,0),touch(TILES*TILES,0);
  for(int t=0;t<TILES*TILES;t++)if(used[t]){
   int x0=(t%TILES)*TILE,y0=(t/TILES)*TILE;
   for(int j=y0;j<y0+TILE&&!live[t];j++)for(int i=x0;i<x0+TILE;i++){int c=j*SIDE+i;if(depth[c]>g.film[c]+g.lift[c]){live[t]=1;break;}}
  }
  for(int t=0;t<TILES*TILES;t++)if(live[t]){
   int tx=t%TILES,ty=t/TILES;
   for(int v=-1;v<=1;v++)for(int u=-1;u<=1;u++){int x=tx+u,y=ty+v;if(x>=0&&y>=0&&x<TILES&&y<TILES)touch[y*TILES+x]=1;}
  }
  static thread_local std::vector<float> change;
  change.assign(SIDE*SIDE,0.f);
  for(int sub=0;sub<4;sub++){
   for(int t=0;t<TILES*TILES;t++)if(live[t]){
    int x0=(t%TILES)*TILE,y0=(t/TILES)*TILE;
    for(int j=y0;j<y0+TILE;j++)for(int i=x0;i<x0+TILE;i++){
     int c=j*SIDE+i;float d=depth[c],film=g.film[c],lift=g.lift[c];
     if(d<=film+lift)continue;
     // A thin layer flows far more slowly than a thick one: the flux of a
     // viscous film grows as the cube of its depth. A fresh pool is thick
     // and moves; as it drains it thins and all but stops.
     float h=d*g.ease[c],mobility=std::fmin(1.f,h*h*h);
     float level=b[c]+d,out[4]={0,0,0,0},sum=0;
     int next[4]={i>0?c-1:-1,i<SIDE-1?c+1:-1,j>0?c-SIDE:-1,j<SIDE-1?c+SIDE:-1};
     for(int q=0;q<4;q++)if(next[q]>=0){
      float drop=level-b[next[q]]-depth[next[q]]-lift;
      if(drop>0){out[q]=drop*k*mobility;sum+=out[q];}
     }
     if(sum<=0)continue;
     float scale=std::fmin(1.f,(d-film)/sum);
     for(int q=0;q<4;q++)if(out[q]>0){float m=out[q]*scale;change[next[q]]+=m;change[c]-=m;}
    }
   }
   for(int t=0;t<TILES*TILES;t++)if(touch[t]){
    int x0=(t%TILES)*TILE,y0=(t/TILES)*TILE;bool any=false;
    for(int j=y0;j<y0+TILE;j++)for(int i=x0;i<x0+TILE;i++){
     int c=j*SIDE+i;
     if(change[c]!=0.f){
      depth[c]=std::fmax(0.f,depth[c]+change[c]);change[c]=0.f;
      if(depth[c]>0.f&&first[c]<0)first[c]=tick/240.f;
     }
     if(depth[c]>0.f||perch[c]>0.f)any=true;
    }
    if(any)used[t]=1;
   }
  }
 }


 // "floor STEPS [X Z ML SPEED]...": what has fallen, and so many thirtieths of a second. The tiles that changed.
 std::string run(const char* line){
  char* p;
  int steps=int(std::strtol(line,&p,10));
  for(;;){
   char* q;
   float v[4];int n=0;
   for(;n<4;n++){v[n]=std::strtof(p,&q);if(q==p)break;p=q;}
   if(n<4)break;
   if(std::isfinite(v[2])&&std::isfinite(v[3]))splash(v[0],v[1],std::fmin(v[2],20.f),std::fmin(std::fmax(v[3],0.f),12.f));
  }
  for(int k=0;k<steps&&k<8;k++){tick+=8;flow_floor();}
  using namespace blood;
  std::string out="[";
  auto& b=ground();
  std::vector<uint16_t> raw(TILE*TILE*4);
  char buf[48];
  for(int t=0;t<TILES*TILES;t++){
   if(!used[t])continue;
   int x0=(t%TILES)*TILE,y0=(t/TILES)*TILE;
   // Told only if something has moved that could be seen, since it was last told: 0.02 mm.
   bool moved=sent[t].empty();
   if(moved)sent[t].assign(TILE*TILE*2,-1.f);
   for(int j=0;j<TILE&&!moved;j++)for(int i=0;i<TILE;i++){
    int c=(y0+j)*SIDE+x0+i,k=(j*TILE+i)*2;
    if(std::fabs(depth[c]-sent[t][k])>.02f||std::fabs(perch[c]-sent[t][k+1])>.02f||((sent[t][k]>0.f)!=(depth[c]>0.f)&&depth[c]>.004f)){moved=true;break;}
   }
   if(!moved)continue;
   for(int j=0;j<TILE;j++)for(int i=0;i<TILE;i++){
    int c=(y0+j)*SIDE+x0+i;uint16_t* o=&raw[(j*TILE+i)*4];
    sent[t][(j*TILE+i)*2]=depth[c];sent[t][(j*TILE+i)*2+1]=perch[c];
    o[0]=to_half(b[c]+depth[c]);o[1]=to_half(depth[c]);o[2]=to_half(perch[c]);o[3]=to_half(first[c]);
   }
   std::snprintf(buf,sizeof buf,"%s[%d,%d,\"",out.size()>1?",":"",x0,y0);out+=buf;
   base64(out,raw.data(),raw.size()*2);out+="\"]";
  }
  return out+"]";
 }
};

}  // namespace misura
