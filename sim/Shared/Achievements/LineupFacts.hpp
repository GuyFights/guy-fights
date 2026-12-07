#pragma once
#include "Achievements/Achievements.hpp"
#include "Gameplay/TeamMatchSetup.hpp"
#include <vector>
namespace gf::achievements {
// What the achievements look at in a lineup. `setup` is the match being played, not a saved setup.
inline MatchFacts lineupFacts(const TeamMatchSetup& setup,bool balanced){
 MatchFacts facts;std::vector<std::vector<Guy>> filled(std::size_t(setup.teamCount));
 for(int team=0;team<setup.teamCount;++team)for(int slot=0;slot<setup.counts[std::size_t(team)];++slot)if(const auto pick=setup.slots[std::size_t(team)][std::size_t(slot)])filled[std::size_t(team)].push_back(*pick);
 for(const auto& team:filled)if(team.size()>1)facts.teams=true;
 if(setup.teamCount==2&&filled[0].size()==1&&filled[1].size()==1){const Guy a=filled[0][0],b=filled[1][0];facts.duel=true;facts.boxingBoxing=a==Guy::Boxing&&b==Guy::Boxing;facts.boxingGravityClassic=!balanced&&((a==Guy::Boxing&&b==Guy::Gravity)||(a==Guy::Gravity&&b==Guy::Boxing));}
 return facts;}
}
