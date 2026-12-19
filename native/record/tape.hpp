#pragma once
#include "../simulation.hpp"
namespace misura {
struct Mark{
 int tick,round,kind;Impact hit;V anchor;double face;V chest_point,chest_normal,chest_heading,chest_flat;
 Opening opened;
 // Which way was down at the hit, in the frame of the link that was hit.
 // Blood that runs from the wound keeps to that line as the body moves.
 // For the view only.
 V fall;
};
struct Tape {
 static constexpr int version=1;
 State state;
 std::vector<State> checkpoints;
 std::vector<Commands> inputs,all;
 std::vector<Mark> marks;
 std::vector<int> contacts;
 int duration()const{return int(inputs.size());}
 explicit Tape(Settings cfg={}):state(cfg),checkpoints{state}{}
 Frame advance(Commands cmds={}){
  int round=state.round;
  inputs.push_back(cmds);Frame f=step(state,cmds);all.push_back(f.commands);
  if(state.onset||state.touch_tick==state.tick)contacts.push_back(state.tick);
  for(auto&h:f.hits){
   auto&v=state.players[1-h.attacker];
   // Save the impact in the chest frame at the hit, even when the
   // first rendered frame is later or the user seeks past the contact.
   auto local=[&](V d){return V{d.dot(v.rig.across),d.dot(v.rig.top),-d.dot(v.rig.forward)};};
   marks.push_back({state.tick,round,int(state.score.verdict.reason),h,v.pos,v.face,
                    local(h.point-v.rig.joints[0]),local(h.local.unit()),local(h.heading),local(h.flat)});
   V down{0,-1,0};
   if(h.bone==0)marks.back().fall=local(down);
   else{
    auto seg=shape(v.rig.joints,h.bone);
    V axis=(seg.a-seg.b).unit(),side=axis.cross(std::abs(axis.z)<.95?V{0,0,-1}:V{1,0,0}).unit();
    marks.back().fall=axis.sq()<.1?down:V{down.dot(side),down.dot(axis),down.dot(side.cross(axis))};
   }
   if(contacts.empty()||contacts.back()!=state.tick)contacts.push_back(state.tick);
  }
  // Withdrawal is a change to an existing wound, not a second impact.
  for(auto& event:state.opening)if(event.tick==state.tick){
   if(event.id>0&&event.id<=int(marks.size()))marks[event.id-1].opened=event;
   if(contacts.empty()||contacts.back()!=state.tick)contacts.push_back(state.tick);
  }
  if(state.tick%48==0)checkpoints.push_back(state);
  return f;
 }
 State restore(int tick)const{
  tick=clamp(tick,0,duration()); State result=checkpoints[tick/48];
  while(result.tick<tick)step(result,inputs[result.tick]);
  return result;
 }
 void branch(int tick){
  state=restore(tick);tick=state.tick;
  inputs.resize(tick);all.resize(tick);checkpoints.resize(tick/48+1);
  while(!marks.empty()&&marks.back().tick>tick)marks.pop_back();
  for(auto& m:marks)if(m.opened.tick>tick)m.opened={};
  while(!contacts.empty()&&contacts.back()>tick)contacts.pop_back();
 }
};
}
