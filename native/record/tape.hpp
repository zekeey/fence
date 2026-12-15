#pragma once
#include "../simulation.hpp"
namespace misura {
struct Mark{int tick,round,kind;Impact hit;V anchor;double face;};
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
  if(state.onset)contacts.push_back(state.tick);
  for(auto&h:f.hits){
   auto&v=state.players[1-h.attacker];
   marks.push_back({state.tick,round,int(state.score.verdict.reason),h,v.pos,v.face});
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
  while(!contacts.empty()&&contacts.back()>tick)contacts.pop_back();
 }
};
}
