#pragma once
#include "Challenges/Challenges.hpp"
#include "Core/FixedStep.hpp"
#include "Core/Math.hpp"
#include <optional>
#include <string>
#include <vector>
// Live state of a running Challenge (story-challenges.js `model` and the challenge-runtime.js session stats).
// The Simulation owns it; every rule is scoped to the session and gone once `Simulation::challenge` is reset.
namespace gf::challenge {
struct Blast {Vec2 point{};double radius{},age{};bool hit{};};
struct Live {
 const Definition* definition{};Tier tier{Tier::Normal};bool assist{};double time{};Run stats;std::vector<Blast> blasts;double nextBlast{};
 std::optional<Vec2> treasure;int claims{};double nextTreasure{};int wave{};bool started{},reported{};Random random{733};
 explicit Live(const Definition& d,std::uint64_t seed=733,Tier t=Tier::Normal,bool assisted=false):definition(&d),tier(t),assist(assisted),random(seed){if(const auto& b=tuning().blasts)nextBlast=b->interval;}
 const Tuning& tuning()const{return definition->tuning(tier);}
 Rule rule()const{return definition->rule;}
 // Restores the state a fresh attempt starts with (manager.restart rebuilds the session model).
 void restart(std::uint64_t seed){*this=Live(*definition,seed,tier,assist);}
 bool lights()const{const auto& r=tuning().lights;return r&&pulse(time,r->interval,r->duration);}
 bool volume()const{const auto& r=tuning().volume;return r&&pulse(time,r->interval,r->duration);}
 double coneWidth()const{return lights()?tuning().lights->cone:1;}
 double noteSpeed()const{return lights()?tuning().lights->noteSpeed:1;}
 int claimsLeft()const{const auto& r=tuning().treasure;return r?std::max(0,r->claims-claims):0;}
 std::string label()const{
  switch(rule()){
   case Rule::Lights:return lights()?"Stage Lights · ON":"Stage Lights";
   case Rule::Volume:return volume()?"Volume War · +"+std::to_string(int(std::lround((tuning().volume->multiplier-1)*100)))+"%":"Volume War";
   case Rule::Stress:return "Armor Stress Test · "+std::to_string(int(std::lround(stress(time,tuning().stress.value_or(StressRule{}))*100)))+"%";
   case Rule::Treasure:return claimsLeft()>0?"Buried Treasure · "+std::to_string(claimsLeft())+" left":"Buried Treasure · empty";
   case Rule::Waves:return "No Reinforcements · "+std::to_string(wave+1)+"/"+std::to_string(tuning().waves?tuning().waves->groups:1);
   default:return std::string(definition->modifier);}}
 // Abusive Relationship and Family Traditions have no rule overlay; the ten story Challenges do.
 bool overlay()const{return !definition->modifier.empty();}
};
}
