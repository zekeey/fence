#pragma once
#include <algorithm>
#include <array>
#include <cmath>
namespace misura {
enum Result {Live=0,Death=4,Mutual=5,Loss=6};
struct Verdict{Result reason=Live;int winner=-1;bool final()const{return reason!=Live;}};
// Direct damage, wear on the affected region, and ongoing vitality loss are
// independent. A tick of existing loss must never create a second wound.
struct Damage{
 double amount=0;
 int region=0;
 double wear=0,rate=0;
 Damage()=default;
 Damage(double amount,int region=0):amount(amount),region(region),wear(amount*2.8),rate(amount*.012){}
 Damage(double amount,int region,double wear,double rate):amount(amount),region(region),wear(wear),rate(rate){}
};
struct Score{
 double hp[2]={100,100},bleed[2]={},condition[2][6]={{100,100,100,100,100,100},{100,100,100,100,100,100}};
 // Strength that is left right now. It drains towards the condition.
 double function[2][6]={{100,100,100,100,100,100},{100,100,100,100,100,100}};
 Verdict verdict;
 Verdict apply(std::array<Damage,2> lost,bool drain=false){
  if(verdict.final())return verdict;
  // A wound on the last point of vitality still opens and weakens.
  for(int i:{0,1})if(lost[i].amount>0||lost[i].rate>0||lost[i].wear>0){
   hp[i]=std::max(0.,hp[i]-lost[i].amount);
   if(!drain){
    auto&h=condition[i][lost[i].region];h=std::max(0.,h-lost[i].wear);
    bleed[i]+=lost[i].rate;
   }
  }
  if(hp[0]<=0||hp[1]<=0)
   verdict=hp[0]<=0&&hp[1]<=0?Verdict{Mutual,-1}:Verdict{drain?Loss:Death,hp[0]<=0?1:0};
  return verdict;
 }
};
struct CountOnly{
 int total=0;
 Verdict apply(std::array<Damage,2>d,bool=false){total+=(d[0].amount>0)+(d[1].amount>0);return {};}
};
}
