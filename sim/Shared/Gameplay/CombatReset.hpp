#pragma once
#include "Gameplay/Simulation.hpp"
namespace gf {
// Mirrors clearProjectiles and its role cleanup in the original main game.
inline void clearRoundCombat(Simulation& world){
 world.projectiles.clear();world.effects.clear();world.nextEffects.clear();world.rcCars.clear();world.syringes.clear();world.rockets.clear();world.weatherEvents.clear();world.referenceEffects.clear();world.contacts.clear();world.guitarPulls.clear();
 for(auto& f:world.fighters){
  f.burstRemaining=0;f.burstCooldown=0;
  if(f.guy==Guy::NecromancerSkeleton){f.hp=0;f.active=false;f.velocity={};}
  if(isAdded(f.guy)){f.added={};f.cooldown=0;f.pose=0;if(f.guy==Guy::GuyInCharge)f.special.vanish=0;}
  if(isNext(f.guy)){f.next={};f.next.cooldown=definition(f.guy).value("initialCooldown",0);f.pose=0;}
  if(isReference(f.guy)){f.spriteAngle=0;f.flipped=false;f.reference={};if(f.guy==Guy::Shotgun)f.reference.phase=ReferencePhase::Ready;if(f.guy==Guy::Blacksmith)f.reference.phase=ReferencePhase::Forge;f.pose=0;}
  if(f.guy==Guy::Magician){auto& r=f.special;if(r.vanish>0)f.velocity=r.savedVelocity;r.magicShots=r.rabbitAt=0;r.pose=r.wait=r.vanish=0;f.pose=0;}
  if(f.guy==Guy::Boxing){f.special={};f.pose=0;f.facing=f.team%2==0?1:-1;}
  if(f.guy==Guy::Dealer){f.special.handActive=false;f.special.handRevealed=false;f.special.noticeActive=false;f.special.discards.clear();f.special.handAge=0;f.special.pose=0;f.pose=0;}
  if(f.guy==Guy::GuywithNoName||f.guy==Guy::Sentient||f.guy==Guy::TrafficConductor){auto& e=f.encounter;e.firing=false;e.phase=0;e.pending=e.pose=e.flash=0;e.shots=0;e.cleanShots=3;f.pose=0;}
 }
}
}
