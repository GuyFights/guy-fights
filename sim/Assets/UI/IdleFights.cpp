#include "UI/IdleFights.hpp"
#include <algorithm>
namespace gf {
std::pair<Guy,Guy> IdleFights::pick(){
 std::vector<Guy> fresh;for(Guy g:pool_)if(!used_.count(int(g)))fresh.push_back(g);
 if(fresh.size()<2){   // everyone has had a turn: start over, but never open with the two who just fought
  used_.clear();if(started>0){used_.insert(int(pair.first));used_.insert(int(pair.second));}
  fresh.clear();for(Guy g:pool_)if(!used_.count(int(g)))fresh.push_back(g);
  if(fresh.size()<2){used_.clear();fresh=pool_;}}
 const int a=random_.below(int(fresh.size()));int b=random_.below(int(fresh.size())-1);if(b>=a)++b;
 pair={fresh[std::size_t(a)],fresh[std::size_t(b)]};used_.insert(int(pair.first));used_.insert(int(pair.second));return pair;}
// A fresh decorative fight in the player's current gameplay mode (Classic or Balanced) with the Simulation's own movement.
void IdleFights::begin(const Simulation& live){
 pick();world=std::make_unique<Simulation>();world->balanced=live.balanced;world->cactusUnlocked=live.cactusUnlocked;world->packUnlocked=live.packUnlocked;world->mode=Mode::Simulation;
 // Session 111: set up like a Simulation Mode match (the standard square arena of a two Guy team match), not as the bare two Guy list that gave a wide strip
 TeamMatchSetup match;match.slots[0][0]=pair.first;match.slots[1][0]=pair.second;world->configureTeams(match,random_.next());world->start();fightTime=dwell=accumulator=0;++started;}
bool IdleFights::wake(){
 switch(phase){
  case Phase::Off:return false;
  case Phase::FadeToDark:phase=Phase::MenuIn;return true;
  case Phase::Fight:case Phase::FadeToNext:phase=Phase::Waking;return true;
  case Phase::Waking:return true;
  case Phase::MenuIn:return false;}
 return false;}
void IdleFights::update(double dt,bool eligible,bool enabled,const Simulation& live){
 if(!(dt>=0))return;
 switch(phase){
  case Phase::Off:
   if(!enabled||!eligible||pool_.size()<2){idleTime=0;return;}
   idleTime+=dt;if(idleTime>=waitSeconds){phase=Phase::FadeToDark;fade=0;}
   return;
  case Phase::FadeToDark:
   fade=std::min(1.0,fade+dt/fadeSeconds);if(fade>=1){begin(live);phase=Phase::Fight;}
   return;
  case Phase::Fight:case Phase::FadeToNext:{
   if(!enabled){phase=Phase::Waking;return;}
   if(phase==Phase::Fight&&fade>0)fade=std::max(0.0,fade-dt/fadeSeconds);
   if(world){const double step=1.0/120;accumulator+=std::min(dt,.1);int guard=0;while(accumulator>=step&&guard++<24){world->tick(step);accumulator-=step;}fightTime+=dt;
    if(phase==Phase::Fight){if(world->phase==gf::Phase::Finished)dwell+=dt;if(dwell>=dwellSeconds||fightTime>=limitSeconds)phase=Phase::FadeToNext;}}
   if(phase==Phase::FadeToNext){fade=std::min(1.0,fade+dt/fadeSeconds);if(fade>=1){begin(live);phase=Phase::Fight;}}
   return;}
  case Phase::Waking:
   fade=std::min(1.0,fade+dt/wakeSeconds);if(fade>=1){world.reset();phase=Phase::MenuIn;}
   return;
  case Phase::MenuIn:
   fade=std::max(0.0,fade-dt/wakeSeconds);if(fade<=0){phase=Phase::Off;idleTime=0;}
   return;}
}
}
