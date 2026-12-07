#pragma once
#include "Gameplay/Simulation.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
// Aim arrow (Session 106): which Guys show an aim arrow, which attack it tracks and how ready that attack is (0 to 1).
// Everything here only READS the game state; nothing changes the simulation, the random numbers or the state hash.
// A Guy without an entry (a mod Guy, an unknown value) gets no arrow and the readiness 1, safely.
namespace gf::aim {
struct Data {
 bool arrow{};            // the Guy aims with the player's aim input, so an arrow tells the truth
 const char* attack{""};  // the attack the readiness tracks (the main attack unless noted)
 const char* rule{""};    // what "ready" means, in a few words
 bool uncertain{};        // true when the rule is a judgement the owner should review
};
inline const std::vector<Data>& table(){
 static const std::vector<Data> t=[]{
  std::vector<Data> d(std::size_t(Guy::Jackhammer)+1);
  auto set=[&](Guy g,bool arrow,const char* attack,const char* rule,bool uncertain=false){d[std::size_t(g)]=Data{arrow,attack,rule,uncertain};};
  const char* plain="Plain cooldown: ready when the wait since the last shot is over";
  set(Guy::Test,false,"none","No attack: always ready");
  set(Guy::Contact,false,"contact","No cooldown: always ready");
  set(Guy::Throw,true,"throw",plain);
  set(Guy::Healing,false,"none","No attack: always ready");
  set(Guy::Dummy,false,"none","No attack: always ready");
  set(Guy::Drunk,true,"bottle throw",plain);
  set(Guy::Angry,true,"throw",plain);
  set(Guy::Tired,true,"sleepy throw","Plain cooldown, but not ready while the Guy is still yawning (he cannot attack before falling asleep)");
  set(Guy::Business,true,"piercing throw",plain);
  set(Guy::BadassCool,true,"boomerang","Plain cooldown, and not ready while his boomerang is still out (he waits for it to return)");
  set(Guy::Chef,true,"knife throw","Plain cooldown, and not ready while both knives are out (he holds two)");
  set(Guy::Woman,true,"emoji throw","Plain cooldown (the first wait is longer than the later ones)");
  set(Guy::Tennis,false,"racket swing","Swing cooldown (0.55 s). The return of a shot (2.2 s) is a second attack and is not tracked",true);
  set(Guy::Boxing,false,"punch","Punch cooldown: 0.5 s, 0.2 s inside a flurry. Needs an enemy in reach",true);
  set(Guy::Magician,false,"item or rabbit throw","Cooldown 2.2 s; not ready while he is posing, waiting or vanished");
  set(Guy::Gravity,false,"grab","Grab cooldown: its length is random (5 to 10 s), so the bar uses the longest",true);
  set(Guy::Dealer,false,"card hand","Cooldown 0.3 s; not ready while a hand is being dealt",true);
  set(Guy::PingPong,false,"none","No attack of his own (the ball): always ready");
  set(Guy::TimeTraveler,false,"clock throw","Plain 3 s cooldown");
  set(Guy::GuywithNoName,false,"side fire","Fires continuously (0.125 s); after a stop he waits 4 s; the bar uses the cooldown left",true);
  set(Guy::Sentient,false,"finger shot","Cooldown 0.36 s (varies by 8%)");
  set(Guy::TrafficConductor,false,"car","Cooldown 2.5 s; not ready while the car is being called");
  set(Guy::Ghost,false,"touch","Touches hurt every 0.1 s: always ready",true);
  set(Guy::Football,false,"charge","Cooldown 2 s after a rush; not ready during the charge or the rush");
  set(Guy::Exploding,false,"explosion","Single use: ready until the bomb is armed or spent");
  set(Guy::Blind,false,"cane","Cooldown 0.7 s; also needs the enemy to be touching him",true);
  set(Guy::Necromancer,false,"raise skeleton","Cooldown 1.5 s; not ready while he already has the most skeletons he may have");
  set(Guy::Priest,false,"smite","Cooldown 3 s; not ready during the 1 s wind-up");
  set(Guy::Chess,false,"chess piece","Cooldown 1 s; not ready during the wind-up");
  set(Guy::NecromancerSkeleton,false,"none","A summoned unit with no cooldown: always ready");
  set(Guy::Shotgun,false,"shotgun blast","Cooldown 5.4 s; the spin-up and reload follow the blast",true);
  set(Guy::Blacksmith,false,"hammer","Next hammer: the forge clock while he is hammering (its interval shrinks), else the swing cooldown",true);
  set(Guy::Detective,false,"tape","Tape trail with no cooldown of its own: ready except during the throw pose",true);
  set(Guy::Megaphone,false,"sound wave","Wave with no cooldown of its own: ready except during the shout pose",true);
  set(Guy::Bowling,false,"roll","Cooldown 2.2 s; not ready while preparing, rolling or recovering");
  set(Guy::Knight,false,"axe swing","Swing cooldown 0.8 s");
  set(Guy::Fireworks,false,"rocket","Cooldown (0.28 s, 2.2 s in Balanced) after a launch; a player must also press the button",true);
  set(Guy::Guitar,false,"notes","Rhythm notes with no cooldown: always ready",true);
  set(Guy::Camera,false,"flash","Cooldown 5 s");
  set(Guy::SuspiciousCactus,false,"spike","Cooldown 1.45 s (contact has its own 0.8 s)",true);
  set(Guy::Pirate,false,"flintlock","The flintlock (2.8 s). The cutlass (0.65 s) is a second attack and is not tracked",true);
  set(Guy::Party1,false,"act","Cooldown 3 s; not ready while acting");
  set(Guy::Party2,false,"act","Cooldown 3 s; not ready while acting");
  set(Guy::Party3,false,"act","Cooldown 3 s; not ready while acting");
  set(Guy::Henchman,false,"punch","Contact attack with no cooldown: always ready");
  set(Guy::GuyInCharge,false,"cane","Cane cooldown 0.7 s; the rocket volley and the away phases are not tracked",true);
  set(Guy::DrGuy,false,"syringe","Ready when his one syringe is back in hand and the wait is over");
  set(Guy::RCCar,false,"ram","Rams on contact: always ready",true);
  set(Guy::Weather,false,"weather event","Time to the next event: its gap is random (5 to 8 s), so the bar uses the longest",true);
  set(Guy::Mouse,false,"spear click","Cooldown after a thrust; not ready while the spear is out");
  set(Guy::Jackhammer,false,"drill","Hits repeat per target: always ready",true);
  // Only the Guys whose shot follows the player's aim input (Simulation.cpp: fin.aim) get an arrow.
  return d;}();
 return t;}
inline const Data& dataFor(Guy g){static const Data none{};const auto i=int(g);return i>=0&&std::size_t(i)<table().size()?table()[std::size_t(i)]:none;}
inline double fill(double remaining,double total){if(!std::isfinite(remaining)||!std::isfinite(total))return 1;if(total<=1e-9)return remaining<=1e-9?1.0:0.0;return std::clamp(1.0-remaining/total,0.0,1.0);}
// 0 = just used, 1 = ready. Reads state only.
inline double readiness(const Simulation& w,const Fighter& f){
 const auto& c=definition(f.guy);const auto& s=f.special;const auto& e=f.encounter;const auto& n=f.next;const auto& r=f.reference;const auto& p=f.preparation;const auto& d=f.party;const auto& a=f.added;
 const double interval=w.guyValue(f,"interval",c.interval);
 double v=1;
 switch(f.guy){
  case Guy::Throw:case Guy::Drunk:case Guy::Angry:case Guy::Business:case Guy::Woman:case Guy::Tired:case Guy::BadassCool:case Guy::Chef:{
   const double initial=c.value("initialCooldown",0);const double total=(f.shotsFired==0&&initial>0)?initial:c.interval;v=fill(f.cooldown,total);
   if(f.guy==Guy::Tired&&!f.tiredAsleep)v=0;
   if(f.guy==Guy::Chef||f.guy==Guy::BadassCool){std::ptrdiff_t owned=0;for(const auto& shot:w.projectiles)if(shot.owner==f.id&&(f.guy==Guy::Chef?shot.knife:shot.boomerang))++owned;if(owned>=(f.guy==Guy::Chef?2:1))v=0;}
   break;}
  case Guy::Tennis:v=fill(f.swingCooldown,w.guyValue(f,"swingInterval",.55));break;
  case Guy::Boxing:v=fill(s.cooldown,s.flurry?.2:.5);break;
  case Guy::Magician:v=(s.pose>0||s.wait>0||s.vanish>0)?0:fill(s.cooldown,2.2);break;
  case Guy::Gravity:v=fill(f.gravityCooldown,w.balanced?11.0:10.0);break;
  case Guy::Dealer:v=s.handActive?0:fill(s.cooldown,.3);break;
  case Guy::TimeTraveler:v=fill(f.cooldown,3.0);break;
  case Guy::GuywithNoName:v=e.cooldown<=1e-9?1.0:fill(e.cooldown,std::max(e.cooldown,e.cooldown>.2?4.0:.125));break;
  case Guy::Sentient:v=fill(e.cooldown,.36*1.08);break;
  case Guy::TrafficConductor:v=e.pending>0?0:fill(e.cooldown,2.5);break;
  case Guy::Football:v=e.phase!=0?0:fill(e.cooldown,2.0);break;
  case Guy::Exploding:v=(!e.bombArmed&&!e.bombSpent)?1.0:0.0;break;
  case Guy::Blind:v=n.pending?0:fill(n.cooldown,.7);break;
  case Guy::Necromancer:{int count=0;for(const auto& t:w.fighters)if(t.alive()&&t.summoner==f.id)++count;v=(n.pending||count>=(w.balanced?2:3))?0:fill(n.cooldown,1.5);break;}
  case Guy::Priest:v=n.pending?0:fill(n.cooldown,3.0);break;
  case Guy::Chess:v=n.pending?0:fill(n.cooldown,1.0);break;
  case Guy::Shotgun:v=fill(r.cooldown,5.4);if(r.phase==ReferencePhase::Aftershot||r.phase==ReferencePhase::Reload)v=std::min(v,.99);break;
  case Guy::Blacksmith:v=r.phase==ReferencePhase::Armed?fill(r.forgeClock,std::max(1.0/3,r.forgeInterval)):r.phase==ReferencePhase::Swing?0.0:fill(r.cooldown,.65);break;
  case Guy::Detective:case Guy::Megaphone:v=r.pose>0?0:1;break;
  case Guy::Bowling:v=(r.phase==ReferencePhase::Prepare||r.phase==ReferencePhase::Roll||r.phase==ReferencePhase::Recover)?0:fill(r.cooldown,2.2);break;
  case Guy::Knight:v=fill(p.swordCooldown,.8);break;
  case Guy::Fireworks:v=fill(p.cooldown,w.balanced?2.2:.28);break;
  case Guy::Camera:v=fill(p.cooldown,5.0);break;
  case Guy::SuspiciousCactus:v=fill(p.cooldown,1.45);break;
  case Guy::Pirate:v=fill(p.cooldown,2.8);break;
  case Guy::Party1:case Guy::Party2:case Guy::Party3:v=d.act?0:fill(d.cooldown,3.0);break;
  case Guy::GuyInCharge:v=a.phase==0?fill(a.cooldown,c.value("caneInterval",.7)):0.0;break;
  case Guy::DrGuy:{bool out=false;for(const auto& sy:w.syringes)if(sy.owner==f.id&&!sy.done){out=true;break;}v=out?0:fill(a.cooldown,f.shotsFired==0?c.value("firstThrow",1.0):c.value("retrieveDelay",.8));break;}
  case Guy::Weather:v=a.started?fill(a.cooldown,c.value("maxGap",8.0)):0.0;break;
  case Guy::Mouse:v=a.phase!=0?0:fill(f.cooldown,std::max(.05,c.value("interval",1.0)-c.value("thrustSeconds",.25)));break;
  default:v=1;break;}
 (void)interval;
 if(!std::isfinite(v))v=1;
 return std::clamp(v,0.0,1.0);}
inline const InputFrame* inputFor(const Simulation& w,const Fighter& f){return f.id>=0&&std::size_t(f.id)<w.playerInputs.size()&&f.guyType==GuyType::Player?&w.playerInputs[std::size_t(f.id)]:nullptr;}
// What the arrow shows for one Guy this frame. `shown` is false for every Guy that must not have one.
struct View {bool shown{};Vec2 direction{1,0};double ready{};int player{1},players{1};};
inline View view(const Simulation& w,const Fighter& f,const InputFrame* shared=nullptr){
 View out;const auto& d=dataFor(f.guy);
 if(!d.arrow||!f.alive()||f.entering||f.walk!=0||f.special.vanish>0)return out;
 if(w.phase!=Phase::Running&&w.phase!=Phase::Paused)return out;
 if(!w.playerControlled(f)||definition(f.guy).dummy)return out;
 int players=0,rank=0;for(const auto& g:w.fighters)if(g.guyType==GuyType::Player&&!definition(g.guy).dummy){++players;if(g.id<f.id)++rank;}
 out.players=std::max(1,players);out.player=f.guyType==GuyType::Player?rank+1:1;if(out.player>out.players)out.player=out.players;
 const InputFrame* in=inputFor(w,f);if(!in)in=shared;
 const bool steered=in&&in->aimed&&(!f.player.autoAim||!w.challenge)&&length(in->aim)>1e-6;   // the same rule the shot uses
 if(steered)out.direction=normalized(in->aim);
 else{const Fighter* best=nullptr;double distance=1e30;for(const auto& t:w.fighters){if(&t==&f||!t.targetable()||t.team==f.team)continue;const double l=length(t.position-f.position);if(l<distance){distance=l;best=&t;}}
  out.direction=best?normalized(best->position-f.position):Vec2{double(f.facing>=0?1:-1),0};}
 out.ready=readiness(w,f);out.shown=true;return out;}
}
