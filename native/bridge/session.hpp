#pragma once
#include "../record/trace.hpp"
#include "../combat/forecast.hpp"
#include "../view/spill.hpp"
#include <cstdio>
#include <cstdlib>
#include <string>
namespace misura {
struct Json {
 std::string buf;
 void v(V a){add("[%.9g,%.9g,%.9g]",a.x,a.y,a.z);}
 void add(const char*s){buf+=s;}
 template<class...A>void add(const char*fmt,A...args){
  char s[2048];std::snprintf(s,sizeof s,fmt,args...);buf+=s;
 }
};
struct Session{
 Tape tape;
 Spills spills;
 // The state as the view sees it, with the blood that goes with it.
 std::string show(const State& s,const Spill& p){
  std::string v=view(s);v.pop_back();
  return v+",\"blood\":"+spills.json(p,s.tick/240.)+"}";
 }
 std::string view(const State&s)const{
  Json j;const auto&sc=s.score;
  j.add("{\"t\":%d,\"end\":%d,\"age\":%d,\"round\":%d,\"pause\":%d,\"finish\":%d,\"reason\":%d,\"winner\":%d,\"bind\":%d,\"cues\":%d,\"last\":%d,\"slide\":%.7g,\"gap\":%.8g,\"stalls\":%d,\"cross\":",
   s.tick,tape.duration(),s.age,s.round,s.pause,s.finish,int(sc.verdict.reason),sc.verdict.winner,s.bind_age,s.cues,s.last,s.sliding,s.clearance,s.stalls);
  j.v(s.crossing);
  j.add(R"(,"touch":%d,"touch_count":%d,"touch_slot":%d,"touch_region":%d,"touch_point":)",
        s.touch_tick,s.touch_count,s.touch_slot,s.touch_region);
  j.v(s.touch_point);
  j.add(",\"p\":[");
  for(int i=0;i<2;i++){
   const auto&f=s.players[i];
   j.add("%s{\"pos\":",i?",":"");j.v(f.pos);j.add(",\"vel\":");j.v(f.vel);
   j.add(",\"hand\":");j.v(f.actual.p);j.add(",\"tip\":");j.v(f.actual.at({0,0,f.weapon().point}));j.add(",\"want\":");j.v(f.request.at({0,0,f.weapon().point}));
   j.add(",\"face\":%.10g,\"yaw\":%.10g,\"pitch\":%.10g,\"x\":%.6f,\"y\":%.6f,\"win\":%d,\"hp\":%.4f,\"st\":%.5f,\"reserve\":%d,\"draw\":%.5g,\"ext\":%.5g,\"grip\":%.6g,\"stride\":%.7g,\"press\":%.7g,\"speed\":%.6g,\"slope\":%.5g,\"act\":%d,\"start\":%d,\"launch\":%d,\"returning\":%d,\"lock\":%d,\"deny\":%d,\"block\":%d,\"check\":%d,\"feint\":%d,\"retract\":%d,\"stop\":%d,\"fine\":%d,\"serial\":%d,\"armour\":%d,\"bleed\":%.4g,\"health\":[",
    f.face,f.actual.yaw,f.actual.pitch,f.x,f.y,0,sc.hp[i],f.stamina,f.preparing()?20:0,f.draw,f.extension,f.grip,f.stride,f.pressure,f.filter.speed,f.slope,
    int(f.act),f.begin,f.launch,f.return_tick,f.unlock,f.denied,f.blocked,f.checked,f.feint,f.retract,int(f.stopped),int(f.filter.held[Fine]),f.serial,int(f.armour),sc.bleed[i]);
   for(int k=0;k<6;k++)j.add("%s%.4g",k?",":"",sc.condition[i][k]);
   j.add(R"(],"last_move":%d,"intercepted":%d,"fine_arc":%.8g,"arc":%.8g,"stroke_x":%.8g,"stroke_y":%.8g,"peak":%.8g,"early":%d,"full":%d,"released":%d,"touching":%d,"rig":[)",
         int(f.last_move),f.intercepted,f.fine_arc,f.arc,f.stroke_x,f.stroke_y,f.peak,f.early,f.full,f.released,int(f.in_body));
   bool comma=false;
   for(auto v:f.rig.joints){if(comma)j.add(",");j.v(v);comma=true;}
   const auto&d=f.dynamics;
   j.add(R"(],"arm":%d,"limp":%d,"down":%d,"support":%d,"attached":%d,"load":%.6g,"balance":%.6g,"control":%.6g,"stun":%d,"com":)",
         f.arm,int(d.limp),int(d.down),d.support,int(d.attached),d.load,d.balance,d.control,d.stunned);
   j.v(d.centre);
   j.add(R"(,"holding":%d,"sole_load":%.6g)",d.holding,d.sole_load);
   auto& e=s.players[1-i].held();
   auto& o=s.opening[i];
   j.add(R"(,"impaired":%d,"ready_hand":%d,"pulling":%d,"embedded":%d,"entry":%d,"depth":%.6g,"opened":%d,"increase":%.6g)",
         f.impaired,int(f.ready_hand()),int(f.pulling),e.lodged()?e.id:0,e.start,e.depth,o.tick,o.increase);
   j.add(R"(,"shaken":%.5g,"vigor":%.4g,"air":%.4g,"sunk":%d,"out":%d,"offer":%d,"driven":%d,"brace":%.4g,"commit":%.4g,"resist":%.4g,"paired":%d,"countered":%d,"freed":%d,"kneel":%.4g,"function":[)",d.shaken,f.vitals.vigor,f.vitals.air,int(f.vitals.sunk),int(f.vitals.out),int(f.offer),int(f.driven),f.brace,f.commit,f.resist,int(f.dynamics.paired&&f.dynamics.slack<=0.),f.countered,f.freed,f.dynamics.kneel);
   for(int k=0;k<6;k++)j.add("%s%.4g",k?",":"",sc.function[i][k]);
   j.add("],\"wounds\":[");bool comma2=false;
   for(auto& w:s.players[1-i].passages)if(w.lodged()&&w.id){j.add("%s%d",comma2?",":"",w.id);comma2=true;}
   j.add(R"(],"closing":%.4g,"near_sword":%d,"can_fetch":%d,"fetching":%d,"cuts":[)",f.dynamics.closing,int(f.near_sword),int(can_fetch(f)),f.fetching);comma2=false;
   for(int k=0;k<6;k++)if(auto& c=f.lost[k];c.level){
    j.add(R"(%s{"part":%d,"level":%d,"link":%d,"keep":%.5g,"t":%d,"n":)",comma2?",":"",k,c.level,c.link,c.keep,c.tick);
    j.v(stump(f.rig,c,c.link).out(c.face));j.add("}");comma2=true;
   }
   j.add("],\"pieces\":[");comma2=false;
   for(auto& q:s.pieces[i]){
    j.add(R"(%s{"part":%d,"level":%d,"link":%d,"keep":%.5g,"again":%d,"t":%d,"n":)",comma2?",":"",q.kind,q.level,q.link,q.at,int(q.again),q.tick);j.v(q.normal());
    j.add(",\"from\":[");for(int k=0;k<q.n;k++)j.add("%s%d",k?",":"",q.from[k]);
    j.add("],\"x\":[");for(int k=0;k<q.n;k++){if(k)j.add(",");j.v(q.x[k]);}
    j.add("]}");comma2=true;
   }
   j.add("]");
   // An opened trunk: each gash in the world, and the bowel that hangs out.
   auto& vis=s.viscera[i];auto& rig=f.rig;
   j.add(",\"gashes\":[");
   for(size_t k=0;k<vis.gashes.size();k++){
    auto& g=vis.gashes[k];
    j.add("%s{\"at\":",k?",":"");j.v(rig.joints[0]+viscera::world(rig,g.at));
    j.add(",\"n\":");j.v(viscera::world(rig,g.normal));
    j.add(",\"along\":");j.v(viscera::world(rig,g.along));
    j.add(",\"length\":%.4g,\"kind\":%d,\"t\":%d}",g.length,g.kind,g.tick);
   }
   j.add("],\"guts\":[");
   for(size_t k=0;k<vis.guts.size();k++){
    auto& u=vis.guts[k];j.add("%s[",k?",":"");
    for(int n=0;n<u.out;n++){if(n)j.add(",");j.v(u.x[n]);}
    j.add("]");
   }
   j.add("]}");
  }
  j.add("],\"marks\":[");bool comma=false;
  for(auto&m:tape.marks){
   if(m.tick>s.tick)continue;
   auto&h=m.hit;
   j.add("%s{\"t\":%d,\"round\":%d,\"id\":%d,\"who\":%d,\"part\":%d,\"move\":%d,\"amount\":%.5g,\"speed\":%.6g,\"sub\":%.8f,\"angle\":%.8g,\"pos\":",comma?",":"",m.tick,m.round,h.id,h.attacker,h.region,int(h.move),h.amount,h.speed,h.time,m.face);
   j.v(h.point);j.add(",\"radial\":");j.v(h.boneNormal);j.add(",\"bone\":%d,\"along\":%.6g",h.bone,h.along);j.add(",\"anchor\":");j.v(m.anchor);
   bool opened=m.opened.tick>=0&&m.opened.tick<=s.tick;
   j.add(R"(,"injury":%d,"tip_hit":%d,"disabled":%d,"bleed":%.6g,"opened":%d,"increase":%.6g)",
         int(h.kind),int(h.endpoint),int(h.disabled),h.rate,opened?m.opened.tick:-1,opened?m.opened.increase:0.);
   // How far this wound had gone by the displayed tick.
   double depth=0,chord=0;bool through=false;int organ=h.organ;
   if(opened){depth=m.opened.depth;chord=m.opened.chord;through=m.opened.through;organ=m.opened.organ;}
   else for(auto& e:s.players[h.attacker].passages)if(e.id==h.id&&e.active()){depth=e.peak;chord=e.chord;through=e.through;organ=e.organ;}
   j.add(R"(,"deep":%.6g,"chord":%.6g,"through":%d,"organ":%d)",depth,chord,int(through),organ);
   if(h.bone==0){
    j.add(R"(,"chest_point":)");j.v(m.chest_point);
    j.add(R"(,"chest_normal":)");j.v(m.chest_normal);
    j.add(R"(,"chest_heading":)");j.v(m.chest_heading);
    j.add(R"(,"chest_flat":)");j.v(m.chest_flat);
   }
   // A wound on a limb that is gone went with it. On a stump it keeps its
   // place, although the link is shorter now.
   auto& holder=s.players[1-h.attacker];double along=h.along;bool off=holder.gone(h.bone);
   for(auto& c:holder.lost)if(c.level&&c.link==h.bone&&c.link!=1&&m.tick<c.tick){
    along=c.link==0?1.-(1.-along)/c.keep:along/c.keep;
    off=off||along<0.||along>1.;
   }
   j.add(R"(,"off":%d)",int(off));
   auto seg=shape(holder.rig.joints,h.bone);
   V axis=(seg.a-seg.b).unit(),side=axis.cross(std::abs(axis.z)<.95?V{0,0,-1}:V{1,0,0}).unit();
   V normal=axis.sq()<.1?h.local.unit():side*h.boneNormal.x+axis*h.boneNormal.y+side.cross(axis)*h.boneNormal.z;
   // The heading follows the link, like the surface point.
   V entry=axis.sq()<.1?h.heading:side*h.boneAxis.x+axis*h.boneAxis.y+side.cross(axis)*h.boneAxis.z;
   j.add(R"(,"heading":)");j.v(entry);
   V edge=axis.sq()<.1?h.flat:side*h.boneFlat.x+axis*h.boneFlat.y+side.cross(axis)*h.boneFlat.z;
   j.add(R"(,"flat":)");j.v(edge);
   // The way blood runs from it now, fixed to the link as it moves.
   V fall=h.bone==0?V{}:axis.sq()<.1?m.fall:side*m.fall.x+axis*m.fall.y+side.cross(axis)*m.fall.z;
   if(h.bone==0){auto& r=holder.rig;fall=r.across*m.fall.x+r.top*m.fall.y-r.forward*m.fall.z;}
   j.add(R"(,"fall":)");j.v(fall);
   j.add(R"(,"surface":)");j.v(s.tick==m.tick?h.point:mix(seg.a,seg.b,clamp(along,0.,1.))+normal*seg.r);
   // Where the blade has worked the wound open, and while it is in, where
   // it crosses the skin now and which way it runs.
   {
    const Engagement* in=nullptr;
    if(!opened)for(auto& e:s.players[h.attacker].passages)if(e.id==h.id&&e.lodged()&&e.marked)in=&e;
    const std::array<V,4>* tear=in?&in->tear:opened&&m.opened.tear[0].sq()+m.opened.tear[1].sq()>0.?&m.opened.tear:nullptr;
    if(tear){
     LinkFrame lf=link_frame(holder.rig,h.bone);
     bool exits=in?in->exits:m.opened.exits;
     j.add(",\"tear\":[");for(int k=0;k<(exits?4:2);k++){if(k)j.add(",");j.v(lf.out((*tear)[k]));}j.add("]");
    }
    double from,to;auto& a=s.players[h.attacker].rig.joints;
    if(in&&crossing(a,holder.rig.joints,in->part,from,to)){
     Shape blade=shape(a,steel);
     j.add(",\"line\":[");j.v(mix(blade.a,blade.b,from));j.add(",");j.v((blade.b-blade.a).unit());
     j.add(",");j.v((a[GuardR]-a[GuardL]).unit());j.add("]");
     j.add(",\"inside\":%.5g",(to-from)*(blade.b-blade.a).len());
    }
   }
   j.add(",\"local\":");j.v(h.local);j.add(",\"velocity\":");j.v(h.velocity);j.add("}");comma=true;
  }
  j.add("],\"events\":[");
  for(unsigned k=0;k<tape.contacts.size();k++)j.add("%s%d",k?",":"",tape.contacts[k]);
  j.add("]}");return j.buf;
 }
 std::string run(const char*data){
  const char*cur=data+1;
  auto number=[&](){char*end=nullptr;double d=std::strtod(cur,&end);cur=end;return d;};
  if(!*data)return "{}";
  switch(*data){
   case 'N':{
    Settings cfg;cfg.levels[0]=number();cfg.levels[1]=number();cfg.gap=clamp(number(),1.4,8.);
    cfg.target=clamp(int(number()),1,9);cfg.continuous=number();cfg.seed=number();cfg.scenario=clamp(int(number()),0,2);
    cfg.armour=number();cfg.style=number();cfg.arms=clamp(int(number()),0,3);tape=Tape(cfg);spills.reset();spills.forget();break;
   }
   case 'S':{const State& s=spills.at(tape,int(number()));return show(s,spills.shown);}
   case 'P':{
    // Preview a stroke for one player. Nothing is recorded or advanced.
    int who=clamp(int(number()),0,1);double v[5];for(double& n:v)n=number();
    auto& s=tape.state;
    auto plan=forecast(s.players[who],s.players[1-who],v[0],v[1],v[2],v[3],clamp(v[4],0.,.4),s.bind_age>0);
    Json out;
    out.add(R"({"hit":%d,"part":%d,"blocked":%d,"point":)",plan.hit,plan.part,int(plan.blocked));out.v(plan.point);
    out.add(",\"tip\":[");for(auto& p:plan.tip){if(&p!=&plan.tip[0])out.add(",");out.v(p);}
    out.add("],\"root\":[");for(auto& p:plan.root){if(&p!=&plan.root[0])out.add(",");out.v(p);}
    out.add("]}");return out.buf;
   }
   case 'B':{int t=int(number());tape.branch(t);spills.branch(tape,tape.state.tick);break;}
   case 'A':{
    int n=clamp(int(number()),1,240);int count=clamp(int(number()),0,4096);
    std::vector<Commands> batch(n);
    for(int i=0;i<count;i++){
     int o=clamp(int(number()),0,n-1);
     Command c;c.tick=tape.state.tick+o+1;c.slot=number();c.order=i;c.seq=number();c.key=number();c.x=number();c.y=number();c.device=number();batch[o].push_back(c);
    }
    for(auto&b:batch){tape.advance(b);spills.advanced(tape);}
    break;
   }
   case 'L':{
    spills.reset();spills.forget();
    if(const char*error=load_trace(cur,tape)){
     return std::string(R"({"error":")")+error+R"("})";
    }
    Json out;
    out.add(R"({"target":%d,"continuous":%s,"duration":%d})",tape.state.cfg.target,
            tape.state.cfg.continuous?"true":"false",tape.duration());
    return out.buf;
   }
   case 'T':{
    Json out;auto&cfg=tape.state.cfg;
    // A loaded recording keeps which side the computer played.
    int lv[2];for(int i:{0,1})lv[i]=cfg.levels[i]?cfg.levels[i]:cfg.faces[i]?2:0;
    out.add("MISURA %d %d %u %d %.17g %d %d %d %d %d %d %d %d\n",Tape::version,tune.version,cfg.seed,tape.duration(),cfg.gap,lv[0],lv[1],cfg.target,cfg.continuous?1:0,cfg.scenario,cfg.armour,cfg.style,cfg.arms);
    for(auto&cs:tape.all)for(auto&c:cs)out.add("%d %d %d %d %d %.17g %.17g %d\n",c.tick,c.slot,c.order,c.seq,c.key,c.x,c.y,c.device);
    return out.buf;
   }
  }
  return show(tape.state,spills.live);
 }
};
}
