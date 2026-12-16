#pragma once
#include "../record/trace.hpp"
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
   j.add(",\"hand\":");j.v(f.actual.p);j.add(",\"tip\":");j.v(f.actual.at({0,0,1.13}));j.add(",\"want\":");j.v(f.request.at({0,0,1.13}));
   j.add(",\"face\":%.10g,\"yaw\":%.10g,\"pitch\":%.10g,\"x\":%.6f,\"y\":%.6f,\"win\":%d,\"hp\":%.4f,\"st\":%.5f,\"reserve\":%d,\"draw\":%.5g,\"ext\":%.5g,\"grip\":%.6g,\"stride\":%.7g,\"press\":%.7g,\"speed\":%.6g,\"slope\":%.5g,\"act\":%d,\"start\":%d,\"launch\":%d,\"returning\":%d,\"lock\":%d,\"deny\":%d,\"block\":%d,\"check\":%d,\"feint\":%d,\"retract\":%d,\"stop\":%d,\"fine\":%d,\"serial\":%d,\"armour\":%d,\"bleed\":%.4g,\"health\":[",
    f.face,f.actual.yaw,f.actual.pitch,f.x,f.y,sc.wins[i],sc.hp[i],f.stamina,f.preparing()?20:0,f.draw,f.extension,f.grip,f.stride,f.pressure,f.filter.speed,f.slope,
    int(f.act),f.begin,f.launch,f.return_tick,f.unlock,f.denied,f.blocked,f.checked,f.feint,f.retract,int(f.stopped),int(f.filter.held[Fine]),f.serial,int(f.armour),sc.bleed[i]);
   for(int k=0;k<6;k++)j.add("%s%.4g",k?",":"",sc.condition[i][k]);
   j.add(R"(],"last_move":%d,"intercepted":%d,"fine_arc":%.8g,"arc":%.8g,"stroke_x":%.8g,"stroke_y":%.8g,"peak":%.8g,"early":%d,"full":%d,"released":%d,"touching":%d,"rig":[)",
         int(f.last_move),f.intercepted,f.fine_arc,f.arc,f.stroke_x,f.stroke_y,f.peak,f.early,f.full,f.released,int(f.in_body));
   bool comma=false;
   for(auto v:f.rig.joints){if(comma)j.add(",");j.v(v);comma=true;}
   j.add("]}");
  }
  j.add("],\"marks\":[");bool comma=false;
  for(auto&m:tape.marks){
   if(m.tick>s.tick|| (m.kind==Double&&m.round<s.round))continue;
   auto&h=m.hit;
   j.add("%s{\"t\":%d,\"round\":%d,\"id\":%d,\"who\":%d,\"part\":%d,\"move\":%d,\"amount\":%.5g,\"speed\":%.6g,\"sub\":%.8f,\"angle\":%.8g,\"pos\":",comma?",":"",m.tick,m.round,h.id,h.attacker,h.region,int(h.move),h.amount,h.speed,h.time,m.face);
   j.v(h.point);j.add(",\"radial\":");j.v(h.boneNormal);j.add(",\"bone\":%d,\"along\":%.6g",h.bone,h.along);j.add(",\"anchor\":");j.v(m.anchor);
   if(h.bone==0){
    j.add(R"(,"chest_point":)");j.v(m.chest_point);
    j.add(R"(,"chest_normal":)");j.v(m.chest_normal);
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
    cfg.armour=number();cfg.style=number();tape=Tape(cfg);break;
   }
   case 'S':return view(tape.restore(int(number())));
   case 'B':tape.branch(int(number()));break;
   case 'A':{
    int n=clamp(int(number()),1,240);int count=clamp(int(number()),0,4096);
    std::vector<Commands> batch(n);
    for(int i=0;i<count;i++){
     int o=clamp(int(number()),0,n-1);
     Command c;c.tick=tape.state.tick+o+1;c.slot=number();c.order=i;c.seq=number();c.key=number();c.x=number();c.y=number();c.device=number();batch[o].push_back(c);
    }
    for(auto&b:batch)tape.advance(b);
    break;
   }
   case 'L':{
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
    out.add("MISURA %d %d %u %d %.17g %d %d %d %d %d %d %d\n",Tape::version,tune.version,cfg.seed,tape.duration(),cfg.gap,cfg.levels[0],cfg.levels[1],cfg.target,cfg.continuous?1:0,cfg.scenario,cfg.armour,cfg.style);
    for(auto&cs:tape.all)for(auto&c:cs)out.add("%d %d %d %d %d %.17g %.17g %d\n",c.tick,c.slot,c.order,c.seq,c.key,c.x,c.y,c.device);
    return out.buf;
   }
  }
  return view(tape.state);
 }
};
}
