#include "Gameplay/Simulation.hpp"
#include "Physics/ActorMasks.hpp"
namespace gf {
void Simulation::settleVictory(){if(victorySettled_||!teamMatch_)return;victorySettled_=true;for(auto& f:fighters){f.previous=f.position;f.sleeping=false;f.sleepRemaining=0;if(f.guy==Guy::Tired)f.tiredAsleep=false;if(isParty(f.guy)){f.pose=0;f.party.act=0;f.party.guard=0;}f.encounter.blast=false;}effects.clear();nextEffects.clear();referenceEffects.clear();}
void Simulation::advanceVictory(double dt,const InputFrame& input){
 if(victoryPaused)return;if(!victoryReady())visualEffects.advance(dt);advanceCombatNumbers(dt);const double activeFocus=victoryReady()?0:std::min(dt,std::max(0.0,victoryDuration()-victoryAge));victoryAge+=dt;
 if(timer.stopped){if(victoryReady())settleVictory();return;}for(auto& f:fighters){if(f.encounter.blast)f.encounter.blastAge+=dt;if(!f.alive()||activeFocus<=0)continue;f.previous=f.position;if(f.guy==Guy::NecromancerSkeleton){f.summonAge+=activeFocus;if(f.summoner<0||f.summoner>=static_cast<int>(fighters.size())||!fighters[f.summoner].alive()||fighters[f.summoner].guy!=Guy::Necromancer||f.summonAge>=f.summonLife){f.hp=0;continue;}}const auto& c=definition(f.guy);const double active=std::max(0.0,activeFocus-f.sleepRemaining);f.sleepRemaining=std::max(0.0,f.sleepRemaining-activeFocus);if(f.sleepRemaining<=1e-9){f.sleepRemaining=0;if(f.sleeping){f.velocity=f.sleepingVelocity;f.sleeping=false;}}if(active<=0)continue;f.animationTime+=active;if(f.guy==Guy::NecromancerSkeleton&&length(f.velocity)>1){const auto count=definition(f.guy).frames.size();if(count>1)f.pose=static_cast<int>(std::floor((f.animationTime+1e-9)/.05))%static_cast<int>(count);}if(c.healing&&hpMode){f.healElapsed+=active;const double count=std::floor((f.healElapsed+1e-9)/10);if(count>0){f.healElapsed-=count*10;heal(f.id,count*10);}}
 if(c.dummy||isParty(f.guy)){f.velocity={};continue;}const bool controlled=playerControlled(f);if(controlled)f.velocity=length(input.movement)>1?normalized(input.movement)*f.speed:input.movement*f.speed;
 if(c.drunk){f.drunkPhase+=active*3.5;f.drunkTurnRemaining-=active;double angle=dm::atan2(f.velocity.y,f.velocity.x)+dm::sin(f.drunkPhase)*active*1.8;if(f.drunkTurnRemaining<=0){if(controlled)f.drunkSteerBias=(rng_.unit()-.5)*.96;else angle+=(rng_.unit()-.5)*3.141592653589793*1.6;f.drunkTurnRemaining=.2+rng_.unit()*.5;f.drunkSpeedFactor=.65+rng_.unit()*.6;}
   if(controlled){const double speed=length(f.velocity),heading=dm::atan2(f.velocity.y,f.velocity.x)+dm::sin(f.drunkPhase)*.32+f.drunkSteerBias,blend=-dm::expm1(-active*(speed>1e-6?4.8:11));const Vec2 desired{dm::cos(heading)*speed*f.drunkSpeedFactor,dm::sin(heading)*speed*f.drunkSpeedFactor};f.velocity=f.drunkControlVelocity+(desired-f.drunkControlVelocity)*blend;if(speed<=1e-6&&length(f.velocity)<.05)f.velocity={};f.drunkControlVelocity=f.velocity;}
   else f.velocity={dm::cos(angle)*f.speed*f.drunkSpeedFactor,dm::sin(angle)*f.speed*f.drunkSpeedFactor};}

 moveTerrain(f,active);keepActorInside(f,area,controlled);
 }
 if(activeFocus>0)resolveContacts(false,input);
 for(auto& e:effects)e.age+=dt;std::erase_if(effects,[](const auto& e){return e.age>=e.duration;});for(auto& e:nextEffects)e.age+=dt;std::erase_if(nextEffects,[](const auto& e){return e.age>=e.duration;});for(auto& e:referenceEffects)e.age+=dt;std::erase_if(referenceEffects,[](const auto& e){return e.age>=e.duration;});if(victoryReady())settleVictory();
}
}
