#pragma once
#include <algorithm>
#include <array>
#include <cmath>
namespace misura {
enum Result{Live,Point,Double,Points,Death,Mutual,Loss};
struct Verdict {Result reason=Live;int winner=-1;bool final()const{return reason>=Points;}};
struct Damage{double amount=0;int region=0;};
struct Score {
 int wins[2]={},target=3;
 double hp[2]={100,100},bleed[2]={},condition[2][6]={{100,100,100,100,100,100},{100,100,100,100,100,100}};
 Verdict verdict;
 bool continuous=false;
 Verdict apply(std::array<Damage,2> lost,bool drain=false){
  if(verdict.reason!=Live||(!lost[0].amount&&!lost[1].amount))return verdict;
  bool fatal[2]={hp[0]<=lost[0].amount,hp[1]<=lost[1].amount};
  if(fatal[0]||fatal[1])verdict=fatal[0]&&fatal[1]?Verdict{Mutual,-1}:Verdict{drain?Loss:Death,fatal[0]?1:0};
  else if(!continuous){
   if(lost[0].amount&&lost[1].amount)return verdict={Double,-1};
   int w=lost[0].amount?1:0;verdict={++wins[w]>=target?Points:Point,w};
  }
  for(int i=0;i<2;i++){
   hp[i]=std::max(0.,hp[i]-lost[i].amount);
   if(continuous&&!drain){
    auto&h=condition[i][lost[i].region];h=std::max(0.,h-lost[i].amount*2.8);
    bleed[i]+=lost[i].amount*.012;
   }
  }
  return verdict;
 }
};
struct CountOnly{
 int total=0;
 Verdict apply(std::array<Damage,2>d,bool=false){total+=(d[0].amount>0)+(d[1].amount>0);return {};}
};
}
