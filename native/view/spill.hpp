#pragma once
#include "../record/tape.hpp"
#include <cstdint>
#include <cstring>
#include <string>
namespace misura {
// Blood that leaves the bodies. It is only for the eye: nothing here is read
// by the duel, so recordings, replays and the opponent are unchanged. It is
// worked out every eighth tick from the displayed state alone, so the same
// tick always shows the same blood, whether it was played, seeked or loaded.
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

struct Drop{float x,y,z,vx,vy,vz,ml;};
// Where a drop struck the floor: the mark it leaves, stretched the way it
// was going. The blood itself goes into the floor's water. Each carries a
// hash of every mark before it, so the view can be sent only the new ones.
struct Splat{float x,z,dx,dz,size,stretch,t,seed;uint32_t chain;};
struct Spill{
 static constexpr int every=8;
 static constexpr float dt=every/240.f;
 int tick=0;
 uint64_t seed=0x9e3779b97f4a7c15ull;
 // Depth of liquid above the stone, blood lying on top of a channel, and
 // when the cell was first reached, in seconds. Tiles with nothing are skipped.
 std::vector<float> depth,perch,first;
 std::vector<uint8_t> used,perched;
 std::vector<Drop> drops;
 std::vector<Splat> splats;
 // Per wound, by mark id: what it is losing now and all it has lost, in ml.
 std::vector<float> flow,shed;
 // Each sword: how far back from the point it is red, the liquid still on
 // it in ml, and when it was last wetted. The previous ends give its speed.
 float coat[2]={0,0},wet[2]={0,0},wetted[2]={-99,-99};
 V tip[2],butt[2];bool known[2]={false,false};
 Spill():depth(blood::SIDE*blood::SIDE),perch(blood::SIDE*blood::SIDE),first(blood::SIDE*blood::SIDE,-1.f),used(blood::TILES*blood::TILES),perched(blood::TILES*blood::TILES){}

 float random(){seed^=seed<<13;seed^=seed>>7;seed^=seed<<17;return float((seed>>11)&0xffffff)/16777216.f;}
 float spread(){return random()+random()+random()-1.5f;}
 int index(float x,float z)const{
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
 void splat(float x,float z,float vx,float vz,float ml){
  if(splats.size()>=8000||std::fabs(x)>blood::half||std::fabs(z)>blood::half)return;
  // A drop into a pool leaves no mark of its own.
  int c=index(x,z);
  // A drop into a pool on open stone leaves no mark of its own; on a
  // channel it always splashes on top.
  if(c>=0&&blood::ground_of().ease[c]<=1.f&&depth[c]>blood::ground_of().film[c]+.15f)return;
  float speed=std::sqrt(vx*vx+vz*vz);
  float size=.0042f*std::cbrt(ml/.05f)*(1.f+.12f*std::fmin(speed,4.f));
  // A drop into a mark already there only adds to it.
  for(size_t k=splats.size()>48?splats.size()-48:0;k<splats.size();k++){
   float ex=splats[k].x-x,ez=splats[k].z-z;
   if(ex*ex+ez*ez<splats[k].size*splats[k].size*.3f)return;
  }
  float dx=1,dz=0;
  if(speed>.05f){dx=vx/speed;dz=vz/speed;}
  else{float a=random()*6.2831853f;dx=std::cos(a);dz=std::sin(a);}
  uint32_t chain=splats.empty()?2166136261u:splats.back().chain;
  uint32_t bits[2];std::memcpy(&bits[0],&x,4);std::memcpy(&bits[1],&z,4);
  for(uint32_t b:bits){chain^=b;chain*=16777619u;}
  splats.push_back({x,z,dx,dz,size,1.f+std::fmin(2.2f,speed*.45f),tick/240.f,random()*97.f,chain});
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
 void emit(V at,V v,float ml,float size){
  if(ml<=0)return;
  // Split the volume into drops of about the given size.
  float count=ml/size;int n=int(count);if(random()<count-n)n++;
  for(int k=0;k<n&&drops.size()<4000;k++){
   float s=size*(.6f+.8f*random());
   V w=v+V{spread(),spread(),spread()}*(.06+.05*v.len());
   float t=random()*dt;
   drops.push_back({float(at.x+w.x*t),float(at.y+w.y*t),float(at.z+w.z*t),float(w.x),float(w.y),float(w.z),s});
  }
 }

 // The drawn body, as view/figure.gd builds it: the trunk is an oval shell,
 // each link a tapered shell and each joint a ball. A wound's place is
 // moved from the simulation's capsule to where its line meets this skin.
 static double taper(double t,double wide,double narrow){
  static const double row[8][2]={{.048,0},{.063,.74},{.119,1},{.30,1.025},{.71,-1.08},{.87,-1},{.932,-.8},{.943,0}};
  if(t<=row[0][0]||t>=row[7][0])return 0;
  for(int k=0;k<7;k++)if(t<=row[k+1][0]){
   double u=(t-row[k][0])/(row[k+1][0]-row[k][0]);
   double a=std::abs(row[k][1])*(row[k][1]<0?narrow:wide),b=std::abs(row[k+1][1])*(row[k+1][1]<0?narrow:wide);
   return a+(b-a)*u;
  }
  return 0;
 }
 static bool inside(const Fighter& f,int bone,V p){
  auto& x=f.rig.joints;
  struct L{int a,b;double w,n;};
  static const L links[]={{1,14,.070,.063},{5,11,.111,.111},{2,3,.081,.070},{3,4,.067,.049},{8,9,.081,.070},{9,10,.067,.049},
   {5,6,.097,.078},{6,7,.078,.051},{11,12,.097,.078},{12,13,.078,.051},{7,15,.060,.052},{13,16,.060,.052}};
  static const std::pair<int,double> balls[]={{2,.091},{8,.091},{3,.067},{9,.067},{4,.068},{10,.068},{5,.094},{11,.094},{6,.079},{12,.079},{7,.066},{13,.066},{15,.054},{16,.054}};
  static const int trunk[]={0,1,14,5,11,2,8};
  auto in_trunk=[&](int j){for(int t:trunk)if(t==j)return true;return false;};
  bool torso=bone==0||bone==12||bone==13||bone==14;
  if(bone==1)return (p-x[Head]).len()<.112;
  if(bone==0||bone==12||bone==13){
   static const double chest[11][3]={{-.15,.02,.028},{-.11,.134,.11},{.043,.157,.131},{.25,.13,.117},{.32,.135,.115},{.60,.18,.128},{.85,.217,.127},{.96,.211,.126},{1.08,.163,.099},{1.16,.082,.073},{1.17,0,0}};
   V top=(x[1]-x[0]).unit();double length=(x[1]-x[0]).len();
   V d=p-x[0];double t=d.dot(top)/max(length,.01);
   if(t>chest[0][0]&&t<chest[10][0])for(int k=0;k<10;k++)if(t<=chest[k+1][0]){
    double u=(t-chest[k][0])/(chest[k+1][0]-chest[k][0]);
    double rx=chest[k][1]+(chest[k+1][1]-chest[k][1])*u,rz=chest[k][2]+(chest[k+1][2]-chest[k][2])*u;
    double a=d.dot(f.rig.across)/max(rx,.001),b=d.dot(f.rig.forward)/max(rz,.001);
    if(a*a+b*b<1)return true;
    break;
   }
  }
  auto s=surfaces[bone];
  for(auto& l:links){
   bool touches=l.a==s.a||l.a==s.b||l.b==s.a||l.b==s.b;
   if(!touches||(torso&&!(in_trunk(l.a)&&in_trunk(l.b))))continue;
   V axis=x[l.b]-x[l.a];double t=(p-x[l.a]).dot(axis)/max(axis.sq(),1e-9);
   double r=taper(t,l.w,l.n);
   if(r>0&&(p-x[l.a]-axis*t).len()<r)return true;
  }
  for(auto& [k,r]:balls)if((k==s.a||k==s.b)&&(p-x[k]).len()<r)return true;
  return false;
 }
 static V skin(const Fighter& f,int bone,V at,V into){
  if(inside(f,bone,at-into*.12))return at;
  for(double s=-.12;s<.12;s+=.004)if(inside(f,bone,at+into*(s+.004))){
   double lo=s,hi=s+.004;
   for(int k=0;k<6;k++){double mid=(lo+hi)*.5;(inside(f,bone,at+into*mid)?hi:lo)=mid;}
   return at+into*hi;
  }
  return at;
 }
 // Where a wound is now and which way it faces out, as the view draws it.
 static bool place(const State& s,const Mark& m,V& at,V& out){
  bool found=locate(s,m,at,out);
  if(found)at=skin(s.players[1-m.hit.attacker],m.hit.bone,at,out*-1.);
  return found;
 }
 static bool locate(const State& s,const Mark& m,V& at,V& out){
  auto& h=m.hit;auto& f=s.players[1-h.attacker];
  if(h.bone==0){
   auto& r=f.rig;auto world=[&](V l){return r.across*l.x+r.top*l.y-r.forward*l.z;};
   at=r.joints[0]+world(m.chest_point);out=world(m.chest_normal).unit();
   return true;
  }
  if(f.gone(h.bone))return false;
  double along=h.along;
  for(auto& c:f.lost)if(c.level&&c.link==h.bone&&c.link!=1&&m.tick<c.tick){
   along=c.link==0?1.-(1.-along)/c.keep:along/c.keep;
   if(along<0.||along>1.)return false;
  }
  auto seg=shape(f.rig.joints,h.bone);
  V axis=(seg.a-seg.b).unit(),side=axis.cross(std::abs(axis.z)<.95?V{0,0,-1}:V{1,0,0}).unit();
  out=axis.sq()<.1?h.local.unit():(side*h.boneNormal.x+axis*h.boneNormal.y+side.cross(axis)*h.boneNormal.z).unit();
  at=mix(seg.a,seg.b,clamp(along,0.,1.))+out*seg.r;
  return true;
 }

 void wounds(const State& s,const std::vector<Mark>& marks){
  if(flow.size()<marks.size()){flow.resize(marks.size());shed.resize(marks.size());}
  const double now=s.tick/240.;
  for(int i:{0,1}){
   auto& f=s.players[i];
   double hp=s.score.hp[i];
   // A heart that has stopped no longer drives the blood out.
   double dead=hp>0?0.:(now-(s.finish>=0?s.finish:s.tick)/240.);
   double pressure=hp>0?clamp(.35+hp/90.,.35,1.):0.;
   double fade=hp>0?1.:std::exp(-dead/7.);
   double beat=now*(1.55+.5*(1.-hp/100.))+.37*i;beat-=std::floor(beat);
   double pulse=std::exp(-std::pow((beat-.12)/.07,2.))+.35*std::exp(-std::pow((beat-.34)/.06,2.));
   // Share the fighter's real loss among its open wounds by how bad each is.
   double total=0;
   std::vector<std::pair<int,double>> open;
   for(size_t k=0;k<marks.size();k++){
    auto& m=marks[k];auto& h=m.hit;
    if(m.tick>s.tick||1-h.attacker!=i||h.kind==Injury::Scratch||h.kind==Injury::Sever)continue;
    bool opened=m.opened.tick>=0&&m.opened.tick<=s.tick;
    int organ=opened?m.opened.organ:h.organ;
    double w=max(.02,h.rate);
    if(organ>=0&&organ<int(Organs))w+=organs[organ].bleed*clamp(f.vitals.harm[organ]*1.5,.15,1.);
    open.push_back({int(k),w});total+=w;
   }
   double loss=s.score.bleed[i];
   for(auto& [k,w]:open){
    auto& m=marks[k];auto& h=m.hit;
    V at,out;
    flow[k]=0;
    if(!place(s,m,at,out))continue;
    bool opened=m.opened.tick>=0&&m.opened.tick<=s.tick;
    int organ=opened?m.opened.organ:h.organ;
    bool held=false;
    for(auto& e:s.players[h.attacker].passages)if(e.id==h.id&&e.lodged())held=true;
    double ml=20.*max(loss,.05)*w/total*fade;
    bool artery=organ==Heart||organ==Aorta||organ==CarotidR||organ==CarotidL||(h.region>=2&&h.kind==Injury::Cut&&h.rate>=.18);
    bool heavy=organ==Cava||organ==Liver||organ==Spleen||organ==KidneyR||organ==KidneyL||h.region==1;
    double since=opened?now-m.opened.tick/240.:99.;
    // Pulling the blade out lets it go all at once.
    double gush=1.+3.*std::exp(-since/.6);
    if(held){
     // The blade holds most of it back. What gets past runs down the steel.
     double slip=ml*.15;
     wet[h.attacker]=float(min(4.,wet[h.attacker]+slip*dt));
     wetted[h.attacker]=float(now);
     flow[k]=float(slip);shed[k]+=float(slip*dt);
     emit(at+out*.01,out*.15,float(slip*dt*.4),.05f);
     continue;
    }
    // The worst places bleed visibly harder than the vitality they cost
    // suggests: an open artery spurts and a torn organ pours.
    if(artery)ml=max(ml,38.*pressure);
    else if(heavy)ml=max(ml,12.*fade);
    ml=min(ml*gush,260.);
    flow[k]=float(ml);shed[k]+=float(ml*dt);
    float step=float(ml*dt);
    if(artery&&pressure>0){
     // Over a whole beat this averages to one, so the volume is kept.
     double surge=(.25+1.6*pulse)/.51;
     double speed=(.9+2.8*pulse)*pressure*(organ>=0&&organ<CarotidL+1?1.:.8);
     // A jet leaves sideways from the body even from a wound facing down.
     V flat=V{out.x,0,out.z};
     if(flat.sq()<.01)flat=f.front();
     V dir=(out*.45+flat.unit()*.55+up*.32).unit();
     emit(at+out*.012,dir*speed+f.vel,float(step*surge),.06f);
    }else if((heavy||since<1.2)&&fade>.3){
     emit(at+out*.015,out*.45+V{0,-.2,0}+f.vel,step,.30f);
    }else{
     // It runs down the skin and falls from lower down.
     double run=min(.22,.02+shed[k]*.004);
     emit(at+out*.02-up*run,f.vel*.8,step,.05f);
    }
   }
   // A severed limb leaves an open vessel at the stump.
   for(int part=0;part<6;part++){
    auto& c=f.lost[part];if(!c.level)continue;
    double since=now-c.tick/240.;
    V at=c.link==1?f.rig.joints[Head]:f.rig.joints[c.link==0?0:surfaces[c.link].b];
    V out=stump(f.rig,c,c.link).out(c.face).unit();
    double ml=(part>=2?40.:120.)*std::exp(-since/9.)*(hp>0?1.:fade*.4);
    double speed=(1.+2.4*pulse)*max(pressure,.2);
    emit(at,(out*.8+up*.2).unit()*speed+f.vel,float(ml*dt*(.25+1.6*pulse)/.51),.14f);
   }
  }
 }

 void swords(const State& s,const std::vector<Mark>& marks){
  const double now=s.tick/240.;
  for(int a:{0,1}){
   auto& f=s.players[a];
   V t=f.rig.joints[Tip],b=f.rig.joints[Butt];
   double length=(t-b).len();
   for(auto& e:f.passages)if(e.active()){
    coat[a]=float(clamp(max(double(coat[a]),e.peak+.015),0.,length*.92));
    wet[a]=float(max(double(wet[a]),.5+min(1.,e.peak/.1)));wetted[a]=float(now);
   }
   for(auto& m:marks)if(m.tick>s.tick-every&&m.tick<=s.tick&&m.hit.attacker==a&&m.hit.kind==Injury::Cut){
    coat[a]=float(max(double(coat[a]),min(.30,length*.5)));
    wet[a]=max(wet[a],.7f);wetted[a]=float(now);
   }
   if(known[a]&&wet[a]>.02f&&coat[a]>0){
    V vt=(t-tip[a])/dt,vb=(b-butt[a])/dt;
    double speed=vt.len();
    V axis=(t-b).unit();
    if(speed>3.2&&!f.engaged()){
     // A quick stroke throws it off the steel.
     float lost=wet[a]*float(min(.5,(speed-3.2)*.12));
     wet[a]-=lost;
     int n=1+int(lost/.08f);
     for(int k=0;k<n;k++){
      double u=random()*coat[a]/length;
      V at=mix(t,b,u),v=mix(vt,vb,u)*1.08;
      emit(at,v,lost/n,.08f);
     }
    }else if(!f.engaged()){
     // Otherwise it runs to the lowest end and drips.
     V low=axis.y<-.15?t:mix(t,b,coat[a]/length);
     float drip=wet[a]*(axis.y<-.15?.35f:.12f)*dt;
     if(wet[a]>.08f){wet[a]-=drip;emit(low,vt*.3,drip,.05f);}
    }
   }
   tip[a]=t;butt[a]=b;known[a]=true;
  }
 }

 void fly(){
  const float h=dt/3.f;
  size_t keep=0;
  for(size_t k=0;k<drops.size();k++){
   Drop d=drops[k];bool landed=false;
   for(int sub=0;sub<3&&!landed;sub++){
    float drag=1.f-.35f*h;
    d.vx*=drag;d.vz*=drag;d.vy=d.vy*drag-9.81f*h;
    d.x+=d.vx*h;d.y+=d.vy*h;d.z+=d.vz*h;
    if(d.y<=0.f){
     landed=true;
     float speed=std::sqrt(d.vx*d.vx+d.vz*d.vz);
     float main=d.ml;
     // A fast drop throws smaller ones ahead of where it lands.
     if(speed>1.2f){
      int n=1+int(random()*min(4.f,speed*.9f));
      for(int s=0;s<n;s++){
       float part=d.ml*.08f;main-=part;
       float reach=(.015f+random()*.06f)*speed,ax=d.vx/speed,az=d.vz/speed,side=spread()*.012f;
       float sx=d.x+ax*reach-az*side,sz=d.z+az*reach+ax*side;
       splat(sx,sz,d.vx*.5f,d.vz*.5f,part);pour(index(sx,sz),part);
      }
     }
     splat(d.x,d.z,d.vx,d.vz,d.ml);
     splash(d.x,d.z,main,std::sqrt(d.vx*d.vx+d.vy*d.vy+d.vz*d.vz));
    }
   }
   if(!landed&&d.y>-1.f)drops[keep++]=d;
  }
  drops.resize(keep);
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

 void after(const State& s,const std::vector<Mark>& marks){
  if(s.tick%every)return;
  tick=s.tick;
  wounds(s,marks);
  swords(s,marks);
  fly();
  flow_floor();
 }
};

// The spill at any tick of a tape. Copies are kept every few seconds; from
// there the duel is played forward with the spill alongside it.
struct Spills{
 static constexpr int gap=960;
 Spill live;
 std::vector<Spill> saved{Spill{}};
 State shown_state;Spill shown;bool valid=false;
 std::vector<std::vector<uint16_t>> sent;
 bool clear=true;
 size_t sent_splats=0;uint32_t sent_chain=0;
 Spills():sent(blood::TILES*blood::TILES){}
 void reset(){live=Spill{};saved.assign(1,Spill{});valid=false;}
 // Called after each recorded tick.
 void advanced(const Tape& tape){
  live.after(tape.state,tape.marks);
  if(tape.state.tick%gap==0&&int(saved.size())==tape.state.tick/gap)saved.push_back(live);
 }
 void extend(const Tape& tape,int tick){
  while(int(saved.size())*gap<=min(tick,tape.duration())){
   int from=(int(saved.size())-1)*gap;
   State s=tape.restore(from);Spill p=saved.back();
   while(s.tick<from+gap){step(s,tape.inputs[s.tick]);p.after(s,tape.marks);}
   saved.push_back(p);
  }
 }
 const State& at(const Tape& tape,int tick){
  tick=clamp(tick,0,tape.duration());
  if(!valid||shown_state.tick>tick||tick-shown_state.tick>gap){
   extend(tape,tick);
   int k=min(tick/gap,int(saved.size())-1);
   shown=saved[k];shown_state=tape.restore(k*gap);valid=true;
  }
  while(shown_state.tick<tick){step(shown_state,tape.inputs[shown_state.tick]);shown.after(shown_state,tape.marks);}
  return shown_state;
 }
 void branch(const Tape& tape,int tick){
  if(tick<(int(saved.size())-1)*gap)saved.resize(tick/gap+1);
  valid=false;at(tape,tick);live=shown;valid=false;
 }
 // What the view needs: the drops in flight as MultiMesh transforms, the
 // swords and wounds, and the floor tiles that changed since last time.
 std::string json(const Spill& p,double now){
  using namespace blood;
  // The blood is worked out every eighth tick, but the duel is shown at
  // every tick. Carry each drop on along its path, under gravity, to the
  // tick on screen, so it moves smoothly between updates.
  double ahead=clamp(now-p.tick/240.,0.,double(Spill::dt));
  std::vector<float> m;m.reserve(p.drops.size()*12);
  for(auto& d:p.drops){
   V v{d.vx,d.vy-9.81*ahead,d.vz};
   V at{d.x+d.vx*ahead,d.y+d.vy*ahead-4.905*ahead*ahead,d.z+d.vz*ahead};
   if(at.y<=0.)continue;
   double speed=v.len();
   double r=.0023*std::cbrt(d.ml/.05);
   V a=speed>1e-4?v/speed:V{0,1,0};
   V s1=a.cross(std::abs(a.y)<.9?up:V{1,0,0}).unit(),s2=a.cross(s1);
   // A little longer along its path, so a fast one reads as moving.
   double l=r*(1.+min(2.5,speed*.8));
   V c0=s1*r,c1=a*l,c2=s2*r;
   float row[12]={float(c0.x),float(c1.x),float(c2.x),float(at.x),float(c0.y),float(c1.y),float(c2.y),float(at.y),float(c0.z),float(c1.z),float(c2.z),float(at.z)};
   m.insert(m.end(),row,row+12);
  }
  std::string out=clear?"{\"clear\":1,\"n\":":"{\"n\":";
  clear=false;
  out+=std::to_string(m.size()/12);
  out+=",\"drops\":\"";
  base64(out,m.data(),m.size()*4);
  char buf[256];
  std::snprintf(buf,sizeof buf,"\",\"blades\":[[%.4f,%.4f,%.3f],[%.4f,%.4f,%.3f]],\"wounds\":[",
   p.coat[0],p.wet[0],now-p.wetted[0],p.coat[1],p.wet[1],now-p.wetted[1]);
  out+=buf;
  bool comma=false;
  for(size_t k=0;k<p.shed.size();k++)if(p.shed[k]>0){
   std::snprintf(buf,sizeof buf,"%s[%d,%.3f,%.3f]",comma?",":"",int(k)+1,p.flow[k],p.shed[k]);out+=buf;comma=true;
  }
  out+="]";
  // Marks on the floor: only the new ones, unless the view's list is not
  // the start of this one (after a seek back), when all are sent again.
  size_t from=0;
  if(sent_splats<=p.splats.size()&&(sent_splats==0||p.splats[sent_splats-1].chain==sent_chain))from=sent_splats;
  std::vector<float> q;q.reserve((p.splats.size()-from)*16);
  for(size_t k=from;k<p.splats.size();k++){
   auto& a=p.splats[k];float l=a.size*a.stretch,w=a.size;
   float row[16]={a.dx*l,0,-a.dz*w,a.x, 0,1,0,.0009f, a.dz*l,0,a.dx*w,a.z, a.seed,a.t,a.stretch,0};
   q.insert(q.end(),row,row+16);
  }
  out+=",\"splat_from\":"+std::to_string(from)+",\"splats\":\"";
  base64(out,q.data(),q.size()*4);
  out+="\"";
  sent_splats=p.splats.size();sent_chain=p.splats.empty()?0:p.splats.back().chain;
  out+=",\"tiles\":[";
  comma=false;
  auto& b=ground();
  std::vector<uint16_t> raw(TILE*TILE*4);
  for(int t=0;t<TILES*TILES;t++){
   if(!p.used[t]&&sent[t].empty())continue;
   int x0=(t%TILES)*TILE,y0=(t/TILES)*TILE;
   if(!p.used[t])std::fill(raw.begin(),raw.end(),0);
   else for(int j=0;j<TILE;j++)for(int i=0;i<TILE;i++){
    int c=(y0+j)*SIDE+x0+i;uint16_t* o=&raw[(j*TILE+i)*4];
    o[0]=to_half(b[c]+p.depth[c]);o[1]=to_half(p.depth[c]);o[2]=to_half(p.perch[c]);o[3]=to_half(p.first[c]);
   }
   if(raw==sent[t])continue;
   if(p.used[t])sent[t]=raw;else sent[t].clear();
   std::snprintf(buf,sizeof buf,"%s[%d,%d,\"",comma?",":"",x0,y0);out+=buf;
   base64(out,raw.data(),raw.size()*2);out+="\"]";comma=true;
  }
  out+="]}";
  return out;
 }
 // After a new duel or a load the view starts from a clean floor.
 void forget(){for(auto& s:sent)s.clear();clear=true;sent_splats=0;sent_chain=0;}
};
}
