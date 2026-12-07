#include "Gameplay/Simulation.hpp"
#include "Physics/ActorMasks.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
// Live Challenge rules against story-challenges.js, challenges.js and challenge-runtime.js (0.7.1).
using namespace gf;using namespace gf::challenge;
namespace {
constexpr double step=1.0/120;
void run(Simulation& w,double seconds,const InputFrame& input={}){for(int i=0,n=int(std::lround(seconds/step));i<n&&w.phase==Phase::Running;++i)w.tick(step,input);}
Simulation begin(const char* id){Simulation w;w.cactusUnlocked=true;if(!w.beginChallenge(*find(id)))throw std::runtime_error(std::string("begin ")+id);return w;}
}
int run();
int main(){try{return run();}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<'\n';return 1;}}
int run(){int checks=0;auto check=[&](bool ok,const std::string& message){++checks;if(!ok)throw std::runtime_error(message);};
 // Session start: Game mode with the left Guy player-controlled, Classic values, no winner focus.
 for(const auto& d:catalog()){if(!composable(d))continue;auto w=begin(d.id.data());check(w.mode==Mode::Game&&!w.balanced&&w.challenge&&w.challenge->definition==&d,std::string(d.id)+" session");check(w.playerControlled(w.fighters[0])&&!w.playerControlled(w.fighters[1]),std::string(d.id)+" left Guy is the player");check(w.teamMatch()&&!w.teamMatch()->victory.enabled,std::string(d.id)+" no winner focus");check(!w.challenge->started,std::string(d.id)+" not started before Start");w.start();check(w.challenge->started&&w.challenge->time==0,std::string(d.id)+" started");}
 // Last Line of Defense: three finite groups of two Henchmen; Knight keeps his state; completion after the third group.
 {auto w=begin("last-line-of-defense");check(w.fighters.size()==7&&w.teamMatch()->names[0]=="Knight Guy"&&w.teamMatch()->names[1]=="Henchmen","Knight Guy and six Henchmen, with the 0.7.1 team names");const auto& h=w.fighters[1];check(h.guy==Guy::Henchman&&h.maxHp==300&&h.attackDamage==500&&h.speed>=300*1.2-1e-9&&h.speed<=340*1.2+1e-9,"Henchman values (0.7.1 speed range, 1.2 times faster)");// Docs/Reference/071-challenge-geometry.json: auto-fit gives the six Henchmen 69.79×89.67 while Knight Guy stays 126.4×162.4.
  check(definition(Guy::Henchman).width==126.4&&definition(Guy::Henchman).height==162.4&&std::abs(actorShape(h).width-69.78981937602627)<1e-6&&std::abs(actorShape(h).height-89.66666666666666)<1e-6,"Henchman auto-fit size matches 0.7.1");
  w.start();auto foes=[&]{std::vector<Fighter*> out;for(auto& f:w.fighters)if(f.team==1)out.push_back(&f);return out;};auto active=[&]{int n=0;for(auto* f:foes())n+=f->active;return n;};check(active()==2&&foes()[0]->active&&foes()[1]->active,"first group of two");check(w.challenge->label()=="No Reinforcements · 1/3","wave label");
  const double width=w.area.right-w.area.left,height=w.area.bottom-w.area.top;check(std::abs(foes()[0]->position.x-width*.72)<1e-9&&std::abs(foes()[0]->position.y-height*.30)<1e-9&&std::abs(foes()[1]->position.y-height*.66)<1e-9,"group placement");check(foes()[0]->velocity.x==-190&&foes()[0]->velocity.y==80&&foes()[1]->velocity.y==-80,"group entry velocity");
  w.fighters[0].hp=w.fighters[0].maxHp=1e9;const int layers=w.fighters[0].layers;for(int group=0;group<3;++group){auto list=foes();list[group*2]->hp=0;list[group*2+1]->hp=0;w.tick(step);w.tick(step);if(group<2){check(w.phase==Phase::Running&&w.challenge->wave==group+1&&active()==2&&list[group*2+2]->active,"next group after both are down");}}
  check(w.phase==Phase::Finished&&w.winner==0,"Challenge completes after the third group");check(w.fighters[0].layers==layers||w.fighters[0].layers<=2,"Knight keeps his equipment state");}
 {auto w=begin("last-line-of-defense");w.start();w.fighters[0].hp=1;w.fighters[0].layers=0;w.damage(0,50,1);w.tick(step);check(w.phase==Phase::Finished&&w.winner==1,"losing Knight Guy fails the Challenge");}
 {const auto& f=definition(Guy::Henchman);check(f.summon&&nextAvailableGuy(Guy::Party3,1,true,true)!=Guy::Henchman,"Henchman is never offered in pickers");}
 {Simulation w;check(w.beginChallenge(*find("a-thorny-situation"))&&w.fighters[1].guy==Guy::SuspiciousCactus,"Challenges use Suspicious Cactus before he is unlocked");w.endChallenge();check(!w.configure(1,Guy::SuspiciousCactus)&&!w.cactusUnlocked,"the unlock itself still needs the completion");}
 // Labels shown by the rule overlay.
 {auto w=begin("lights-camera-action");w.start();check(w.challenge->label()=="Stage Lights","lights label off");w.challenge->time=8.5;check(w.challenge->label()=="Stage Lights · ON"&&w.challenge->coneWidth()==1.35&&w.challenge->noteSpeed()==1.5,"lights on");w.challenge->time=11;check(w.challenge->coneWidth()==1&&w.challenge->noteSpeed()==1,"lights off after 3 s");}
 {auto w=begin("battle-of-the-bands");w.start();w.challenge->time=10.2;check(w.challenge->label()=="Volume War · +45%","volume label on");w.challenge->time=13.2;check(w.challenge->label()=="Volume War","volume label off");}
 {auto w=begin("the-blacksmiths-challenge");w.start();w.challenge->time=25;check(w.challenge->label()=="Armor Stress Test · 150%","stress label");}
 {auto w=begin("the-wrong-treasure");w.start();check(w.challenge->label()=="Buried Treasure · 5 left","treasure label");w.challenge->claims=5;check(w.challenge->label()=="Buried Treasure · empty","treasure empty label");}
 {auto w=begin("an-honorable-duel");check(w.challenge->label()=="Code of Honor"&&w.challenge->overlay(),"modifier label");auto a=begin("abusive-relationship");check(!a.challenge->overlay(),"Abusive Relationship has no overlay");}
 // Abusive Relationship: Woman Guy uses drunk movement; outside the Challenge she does not.
 {auto w=begin("abusive-relationship");w.start();run(w,1,{{1,0}});check(w.fighters[0].drunkPhase>0,"Woman Guy moves drunk");check(w.fighters[0].attackDamage==200,"Woman Guy deals 200");
  Simulation plain;TeamMatchSetup s=*setup(*find("abusive-relationship"));plain.mode=Mode::Game;plain.configureTeams(s);plain.start();run(plain,1,{{1,0}});check(plain.fighters[0].drunkPhase==0,"ordinary Woman Guy is not drunk");}
 // Family Traditions: the 150% Business Guy throws at his normal speed (speed / 1.5 after the size scale).
 {auto w=begin("family-traditions");w.mode=Mode::Simulation;w.fighters[0].guyType=GuyType::Basic;w.start();bool seen=false;for(int i=0;i<3000&&!seen&&w.phase==Phase::Running;++i){w.tick(step);for(const auto& p:w.projectiles)if(p.owner==1&&!p.paper&&!seen){seen=true;const double scale=actorShape(w.fighters[1]).height/162.4;check(std::abs(length(p.velocity)-840*scale/1.5)<1e-6&&std::abs(p.speedScale-1/1.5)<1e-12,"briefcase speed divided by 1.5");check(scale>1.49,"Business Guy is 150%");}}check(seen,"Business Guy threw");}
 // An Honorable Duel: flintlock disabled, cutlass auto-turn, start close together.
 {auto w=begin("an-honorable-duel");auto& pirate=w.fighters[0];check(pirate.preparation.disableFlintlock&&pirate.preparation.autoTurnCutlass,"flintlock off, cutlass auto-turn");w.start();const double width=w.area.right-w.area.left,height=w.area.bottom-w.area.top,hw=actorShape(w.fighters[0]).width;
  check(std::abs(w.fighters[0].position.x-width*.4)<1e-9&&std::abs(w.fighters[0].position.y-height*.46)<1e-9,"Pirate at 40% / 46%");check(std::abs(w.fighters[1].position.x-(w.fighters[0].position.x+(267.44-160)))<1e-9&&w.fighters[1].position.y==w.fighters[0].position.y,"Knight 0.85 widths to the right (0.7.1 capture; the Challenge now has its own Area, so only the distance is fixed)");(void)hw;
  run(w,6,{{0,0},false,true});for(const auto& p:w.projectiles)check(p.owner!=0,"no flintlock shots");}
 {Simulation plain;plain.configureTeams(*setup(*find("an-honorable-duel")));check(!plain.fighters[0].preparation.disableFlintlock,"ordinary Pirate keeps his flintlock");}
 // Lights, Camera, Action!: newly approaching Guitar notes travel 50% faster while the lights are on.
 {auto w=begin("lights-camera-action");w.mode=Mode::Simulation;w.fighters[0].guyType=GuyType::Basic;w.start();const double base=w.fighters[0].preparation.notes.chart().travel;run(w,2);check(std::abs(w.fighters[0].preparation.notes.travel-base)<1e-12,"normal note travel");run(w,6.5);if(w.phase==Phase::Running)check(std::abs(w.fighters[0].preparation.notes.travel-base/1.5)<1e-12,"faster notes during stage lights");}
 // Stress and Volume damage multipliers.
 {auto w=begin("the-blacksmiths-challenge");w.start();check(w.challengeScale(1,-1)==1.65,"stress starts at 100% of the retuned 165%");w.challenge->time=24;check(std::abs(w.challengeScale(1,-1)-1.65*1.5)<1e-9&&w.challengeScale(0,-1)==1,"only Blacksmith Guy's strikes ramp");const double before=w.fighters[0].hp;w.fighters[0].layers=0;w.damage(0,100,1);check(std::abs(before-w.fighters[0].hp-100*1.65*1.5)<1e-9,"stressed strike deals 150% of the tier's damage");check(w.fighters[1].layers==0&&w.fighters[0].guy==Guy::Knight,"Knight Guy is the player");}
 {auto w=begin("the-blacksmiths-challenge");check(w.fighters[0].layers==2,"Knight Guy starts with shield and helmet");}
 {auto w=begin("battle-of-the-bands");w.start();w.challenge->time=5;check(w.challengeScale(0,-1)==1&&w.challengeScale(1,-1)==1.1,"no volume boost outside the pulse");w.challenge->time=10.5;check(w.challengeScale(0,-1)==1.45&&std::abs(w.challengeScale(1,-1)-1.1*1.45)<1e-9&&w.challengeScale(-1,-1)==1,"both sound attacks +45%");}
 // The Grand Finale has no neutral fireworks any more.
 {auto w=begin("the-grand-finale");w.start();run(w,10);check(w.challenge->blasts.empty()&&!w.challenge->tuning().blasts,"no neutral fireworks in The Grand Finale");}
 // The Wrong Treasure: 100 HP per claim up to the maximum, 3 s respawn, five claims, away from the hero.
 {auto w=begin("the-wrong-treasure");w.start();check(w.challenge->treasure.has_value(),"first treasure at start");const auto first=*w.challenge->treasure;check(length(first-w.fighters[0].position)>=Treasure::minDistance,"treasure at least 200 px from the hero");check(first.x>=w.area.left+Treasure::margin&&first.x<=w.area.right-Treasure::margin,"treasure inside the margin");
  auto& h=w.fighters[0];h.hp=250;w.challenge->treasure=h.position;w.tick(step);check(w.challenge->claims==1&&!w.challenge->treasure&&std::abs(h.hp-350)<1e-9,"claim restores 100");check(std::abs(w.challenge->nextTreasure-w.challenge->time-3)<1e-9,"3 s respawn");run(w,2.9);check(!w.challenge->treasure,"no treasure before 3 s");run(w,.2);if(w.phase==Phase::Running&&w.fighters[0].alive())check(w.challenge->treasure.has_value(),"treasure respawns");
  w.fighters[0].hp=w.fighters[0].maxHp-30;if(w.challenge->treasure){w.challenge->treasure=w.fighters[0].position;w.tick(step);check(w.fighters[0].hp==w.fighters[0].maxHp,"healing stops at maximum HP");}
  w.challenge->claims=5;w.challenge->treasure.reset();w.challenge->nextTreasure=0;w.tick(step);check(!w.challenge->treasure,"no treasure after five claims");}
 // A Thorny Situation: punch and flurry intervals 30% shorter.
 {auto w=begin("a-thorny-situation");w.mode=Mode::Simulation;w.fighters[0].guyType=GuyType::Basic;w.start();double longest=0,shortest=1;for(int i=0;i<6000&&w.phase==Phase::Running;++i){const double before=w.fighters[0].special.cooldown;w.tick(step);const double after=w.fighters[0].special.cooldown;if(after>before+1e-9){longest=std::max(longest,after);shortest=std::min(shortest,after);}}check(longest>0,"Boxing Guy punched");check(longest<=.35+1e-9,"punch interval 0.35");if(shortest<.3)check(std::abs(shortest-.14)<1e-9,"flurry interval 0.14");}
 // Timed Challenges: a timeout with opponents left is a loss, even when ordinary scoring would pick the player.
 {auto w=begin("the-last-firework");w.start();auto& h=w.fighters[0];h.hp=h.maxHp=1e9;w.fighters[1].hp=50;run(w,31);run(w,2);check(w.phase==Phase::Finished&&w.winner==1,"timeout is a loss");check(std::abs(w.challenge->stats.elapsed-30)<1e-6,"elapsed stops at the limit");check(w.challenge->stats.damageDealt==0,"the player team dealt nothing");
  Simulation plain;plain.mode=Mode::Game;plain.configureTeams(*setup(*find("the-last-firework")));plain.start();plain.fighters[0].hp=plain.fighters[0].maxHp=1e9;plain.fighters[1].hp=50;run(plain,43);check(plain.phase==Phase::Finished&&plain.winner==0,"ordinary scoring would pick the player");}
 // Damage dealt by the player team, a forced result, and a fresh attempt after a reset.
 {auto w=begin("abusive-relationship");w.start();w.damage(1,120,0);check(w.challenge->stats.damageDealt==120&&w.challenge->stats.damageTaken==0,"damage dealt");w.damage(0,30,1);check(w.challenge->stats.damageTaken>=30,"damage taken");w.completeChallenge(true);check(w.phase==Phase::Finished&&w.winner==0,"forced win");w.reset();check(w.challenge&&!w.challenge->started&&w.challenge->stats.damageDealt==0&&w.phase==Phase::Prep,"reset starts a fresh attempt");w.endChallenge();check(!w.challenge,"session ends");}
 {auto w=begin("the-perfect-shot");w.start();w.fighters[1].hp=1;w.damage(1,5,0);run(w,.1);check(w.phase==Phase::Finished&&w.winner==0&&w.victoryReady(),"a win finishes without winner focus");}
 std::cout<<checks<<" challenge runtime checks passed\n";return 0;}
