#include "Gameplay/Simulation.hpp"
#include "Physics/ActorMasks.hpp"
#include <iterator>
namespace gf {
void Simulation::showCombatNumber(const Fighter& f,double amount,bool healing){
 if(!combatNumbers||!std::isfinite(amount)||amount<0)return;const bool percent=!healing&&!hpMode&&f.guy!=Guy::NecromancerSkeleton;
 auto found=std::find_if(combatIndicators.begin(),combatIndicators.end(),[&](const auto& item){return item.fighter==f.id&&item.percent==percent&&item.healing==healing;});
 if(found==combatIndicators.end()){combatIndicators.push_back({f.id,percent,healing});found=std::prev(combatIndicators.end());}
 found->amount=std::round((found->amount+amount)*10)/10;found->age=0;const auto body=actorShape(f);found->point={f.position.x+(healing?-30:30),std::max(area.top+24,f.position.y-body.height/2+30)};
}
void Simulation::advanceCombatNumbers(double dt){for(auto& item:combatIndicators)item.age+=dt;std::erase_if(combatIndicators,[](const auto& item){return item.age+1e-9>=.85;});}
}
