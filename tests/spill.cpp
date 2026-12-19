// Blood on the floor: it is all accounted for, it is the same however the
// tick was reached, and it costs little. Writes the floor of the example
// duel as an image for a person to look at.
#include "../native/bridge/session.hpp"
#include <chrono>
#include <fstream>
#include <sstream>
using namespace misura;
static double floor_ml(const Spill& p){
 double v=0;for(float d:p.depth)v+=d*1e-3*blood::area*1e6;
 for(float d:p.perch)v+=d*1e-3*blood::area*1e6;return v;
}
static double air_ml(const Spill& p){double v=0;for(auto& d:p.drops)v+=d.ml;return v;}
static double blade_ml(const Spill& p){return p.wet[0]+p.wet[1];}
int main(int argc,char**argv){
 std::ifstream in(argc>1?argv[1]:"game/training/exchange.misura");
 std::stringstream text;text<<in.rdbuf();
 Session session;
 std::string loaded=session.run(("L"+text.str()).c_str());
 int end=session.tape.duration();
 printf("example duel %d ticks\n",end);
 int failed=0;
 auto check=[&](bool ok,const char* what){printf("%s %s\n",ok?"PASS":"FAIL",what);failed+=!ok;};
 // Play it through the way a review does, timing each step.
 auto t0=std::chrono::steady_clock::now();
 session.run("S 0");
 double worst=0;int worst_at=0;
 for(int t=8;t<=end;t+=8){
  auto a=std::chrono::steady_clock::now();
  session.spills.at(session.tape,t);
  double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count();
  if(ms>worst){worst=ms;worst_at=t;}
 }
 double total=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
 const Spill& last=session.spills.shown;
 double shed=0;for(float s:last.shed)shed+=s;
 double ground=floor_ml(last),air=air_ml(last);
 printf("played through in %.2f s, worst step %.2f ms at tick %d\n",total,worst,worst_at);
 printf("shed by wounds %.0f ml: floor %.0f ml, in the air %.0f ml, on the swords %.1f ml, %zu drops\n",shed,ground,air,blade_ml(last),last.drops.size());
 check(shed>200,"the wounds of the example lose a good deal of blood");
 check(ground>shed*.5,"most of it reaches the floor");
 int wet=0,channel=0;
 auto& b=blood::ground();
 for(int c=0;c<blood::SIDE*blood::SIDE;c++)if(last.depth[c]>.05f){
  wet++;
  float x=-blood::half+(c%blood::SIDE+.5f)*blood::cell,z=-blood::half+(c/blood::SIDE+.5f)*blood::cell;
  if(blood::engraving(x,z)<-1.f)channel++;
 }
 printf("wet cells %d (%.2f m2), %d of them in the engraving\n",wet,wet*blood::area,channel);
 // Where the blood has gone: the carved channels, puddles on open stone,
 // or the thin film it leaves wherever it has been.
 double in_channels=0,in_puddles=0,in_film=0;int puddle_cells=0;
 auto& g=blood::ground_of();
 for(int c=0;c<blood::SIDE*blood::SIDE;c++){
  float x=-blood::half+(c%blood::SIDE+.5f)*blood::cell,z=-blood::half+(c/blood::SIDE+.5f)*blood::cell;
  double ml=last.depth[c]*1e-3*blood::area*1e6;
  if(g.ease[c]>1.f)in_channels+=ml;
  else{double film=std::min<double>(last.depth[c],g.film[c]);in_film+=film*1e-3*blood::area*1e6;in_puddles+=ml-film*1e-3*blood::area*1e6;if(last.depth[c]>g.film[c]+.1f)puddle_cells++;}
 }
 printf("in the channels %.0f ml, in the joints and hollows %.0f ml over %d cells (%.2f m2), film %.0f ml, %zu splatter marks\n",in_channels,in_puddles,puddle_cells,puddle_cells*blood::area,in_film,last.splats.size());
 // Left a minute with no more blood, most of it drains into the channels.
 {
  Spill settled=last;
  for(int k=0;k<1800;k++){settled.tick+=Spill::every;settled.flow_floor();}
  double ch=0,rest=0;
  for(int c=0;c<blood::SIDE*blood::SIDE;c++){
   double ml=(settled.depth[c]+settled.perch[c])*1e-3*blood::area*1e6;
   if(g.ease[c]>1.f)ch+=ml;else rest+=ml;
  }
  printf("a minute later: in the channels %.0f ml, elsewhere %.0f ml\n",ch,rest);
  check(ch>rest,"left alone, most of the liquid runs into the channels");
 }
 check(channel>0,"blood finds the engraved channels");
 // Seek back and forward: the same tick gives the same floor.
 int probe=end*3/4;
 session.run(("S "+std::to_string(probe)).c_str());
 Spill a=session.spills.shown;
 session.run("S 0");
 session.run(("S "+std::to_string(probe)).c_str());
 Spill c=session.spills.shown;
 check(a.depth==c.depth&&a.perch==c.perch&&a.drops.size()==c.drops.size(),"a seek gives the same floor as playing through");
 // Recording live gives the same as seeking afterwards.
 Session live;
 live.run(("N "+std::to_string(session.tape.state.cfg.levels[0])+" "+std::to_string(session.tape.state.cfg.levels[1])+" 5.85 1 1 1 0 0 0 0").c_str());
 Settings cfg=session.tape.state.cfg;
 live.tape=Tape(cfg);live.spills.reset();
 for(int t=0;t<probe;t++){live.tape.advance(session.tape.inputs[t]);live.spills.advanced(live.tape);}
 check(live.spills.live.depth==a.depth&&live.spills.live.drops.size()==a.drops.size(),"the live floor matches the replayed floor");
 // An image of the floor for a person to look at.
 const char* out=argc>2?argv[2]:"build/spill.ppm";
 FILE* f=std::fopen(out,"wb");
 std::fprintf(f,"P6 %d %d 255\n",blood::SIDE,blood::SIDE);
 for(int j=0;j<blood::SIDE;j++)for(int i=0;i<blood::SIDE;i++){
  int k=j*blood::SIDE+i;float h=b[k];
  float stone=std::fmin(1.f,std::fmax(0.f,.55f+h*.012f));
  if(blood::engraving(-blood::half+(i+.5f)*blood::cell,-blood::half+(j+.5f)*blood::cell)<-1.f)stone*=.55f;
  float d=last.depth[k],s=0;
  float r=stone*200,g=stone*190,bl=stone*170;
  if(s>0){r=r*(1-s*.6f)+110*s*.6f;g*=1-s*.75f;bl*=1-s*.75f;}
  float held=blood::ground_of().film[k];if(d>held+.02f){float w=std::fmin(1.f,(d-held)/.6f);r=r*(1-w)+150*w;g=g*(1-w)+8*w;bl=bl*(1-w)+6*w;}
  unsigned char px[3]={(unsigned char)r,(unsigned char)g,(unsigned char)bl};
  std::fwrite(px,1,3,f);
 }
 std::fclose(f);
 printf("floor image %s\n",out);
 printf("Checks failed %d\n",failed);
 return failed?1:0;
}
