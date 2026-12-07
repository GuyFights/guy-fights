#include "Gameplay/Simulation.hpp"
#include "Gameplay/CombatReset.hpp"
#include "Physics/ActorMasks.hpp"
#include <limits>
namespace gf {
int Simulation::timeoutWinner()const{
 std::array<double,4> totals{};std::array<int,4> present{};std::array<bool,4> remaining{};
 for(const auto& f:fighters)if(f.hp>0&&f.summoner<0){remaining[f.team]=true;if(hpMode)totals[f.team]+=(definition(f.guy).dummy?std::numeric_limits<double>::infinity():f.hp);else if(f.alive()){totals[f.team]+=f.percent;++present[f.team];}}
 if(!hpMode)for(int team=0;team<4;++team)if(present[team])totals[team]/=present[team];
 int best=-1;bool tied=false;for(int team=0;team<4;++team)if(remaining[team]){const double difference=best<0?0:totals[team]-totals[best];if(best<0||(hpMode?difference>1e-7:difference< -1e-7)){best=team;tied=false;}else if(std::abs(difference)<1e-7)tied=true;}
 return tied?-1:best;
}
void Simulation::advanceRoundTimer(double wallTime,double played){
 if(!teamMatch_||(!teamMatch_->timer.enabled&&hpMode)||timer.expired)return;
 timer.remaining=std::max(0.0,timer.remaining-played);
 if(timer.remaining>1e-9&&timer.remaining<5){const int second=int(std::ceil(timer.remaining));if(second!=timer.lastCountdown){timer.lastCountdown=second;soundEvents.push_back("countdown");}}
 if(timer.remaining>1e-9)return;timer.remaining=0;timer.expired=true;timer.slowing=true;timer.scoredWinner=timeoutWinner();if(challenge&&challenge->definition->limit>0)for(const auto& f:fighters)if(f.team!=0&&f.hp>0&&f.summoner<0){timer.scoredWinner=f.team;break;}std::array<bool,4> active{};for(const auto& f:fighters)if(f.alive()&&f.summoner<0)active[f.team]=true;timer.nextSudden=hpMode?teamMatch_->timer.action==TimeoutAction::SuddenDeath:teamMatch_->timer.percentTieSudden&&timer.scoredWinner<0&&std::count(active.begin(),active.end(),true)>1;timer.velocities.clear();for(const auto& f:fighters)timer.velocities.push_back(f.alive()?f.velocity:Vec2{});
 soundEvents.push_back("roundEnd");clearRoundCombat(*this);
 advanceTimeout(std::max(0.0,wallTime-played));
}
void Simulation::advanceTimeout(double dt){
 if(!timer.slowing)return;const double before=std::clamp(timer.slowAge,0.0,1.0),used=std::min(dt,1-before),after=before+used;
 const double travel=(dm::pow(1-before,5)-dm::pow(1-after,5))/5,factor=dm::pow(1-after,4);timer.slowAge=after;
 for(std::size_t i=0;i<fighters.size();++i){auto& f=fighters[i];if(!f.alive())continue;f.previous=f.position;f.animationTime+=travel;f.position=f.position+timer.velocities[i]*travel;f.velocity=timer.velocities[i]*factor;keepActorInside(f,area);if(factor>0){timer.velocities[i].x=std::copysign(std::abs(timer.velocities[i].x),f.velocity.x);timer.velocities[i].y=std::copysign(std::abs(timer.velocities[i].y),f.velocity.y);}if(f.sleepRemaining>0){f.sleepRemaining=std::max(0.0,f.sleepRemaining-used);if(f.sleepRemaining<=1e-9){f.sleepRemaining=0;f.sleeping=false;}}}
 if(after<1-1e-9)return;timer.slowing=false;for(auto& f:fighters){f.velocity={};if(f.entering){f.entering=false;keepActorInside(f,area);}}
 if(timer.nextSudden){timer.sudden=true;for(std::size_t i=0;i<fighters.size();++i){auto& f=fighters[i];if(f.alive()&&!definition(f.guy).dummy&&!f.sleeping)f.velocity=normalized(timer.velocities[i])*f.speed;}soundEvents.push_back("suddenDeath");return;}
 timer.stopped=true;winner=timer.scoredWinner;phase=Phase::Finished;victoryAge=std::max(0.0,dt-used);if(victoryReady())settleVictory();
}
}
