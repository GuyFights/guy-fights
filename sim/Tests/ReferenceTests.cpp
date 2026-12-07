#include "Gameplay/Simulation.hpp"
#include <iostream>
#include <stdexcept>
using namespace gf;
int checks{};void check(bool b,const char* m){++checks;if(!b)throw std::runtime_error(m);}
Simulation pair(Guy g,Guy b=Guy::Test){Simulation w;check(w.configure(0,g),"select reference controller");check(w.configure(1,b),"select opponent");w.start();for(auto& f:w.fighters)f.velocity={};return w;}
void steps(Simulation& w,int n){for(int i=0;i<n;++i)w.tick(1.0/120);}
int main(){try{
 {auto w=pair(Guy::Shotgun);steps(w,1);check(w.fighters[0].shotsFired==14,"shotgun sight fires fourteen pellets");steps(w,500);check(w.fighters[0].shotsFired==14,"post-shot delay and reload cannot be skipped");check(w.fighters[0].reference.phase==ReferencePhase::Reload,"reload begins after post-shot delay");}
 {auto w=pair(Guy::Blacksmith);steps(w,120);check(w.fighters[0].reference.bonus==10,"first forging adds ten after one second");steps(w,108);check(w.fighters[0].reference.bonus==20,"forging interval shortens by one tenth");check(w.projectiles.empty(),"blacksmith never throws sword");w.balanced=true;w.fighters[1].position={500,300};steps(w,1);const auto bonus=w.fighters[0].reference.bonus;steps(w,130);check(w.fighters[0].reference.bonus>=bonus+20,"balanced readied sword keeps forging nearby");}
 {auto w=pair(Guy::Detective);auto& f=w.fighters[0];w.referenceWall(f,{w.area.left,400},{1,0});check(f.reference.tapeActive&&f.reference.tapeSetup,"first wall anchors unfinished tape");w.referenceWall(f,{w.area.right,400},{-1,0});check(!f.reference.tapeSetup,"next sufficiently distant wall finishes tape");w.fighters[1].position=w.fighters[1].previous={600,400};w.referenceEffectsStep(.01);check(w.fighters[1].hp==800&&!f.reference.tapeActive,"finished tape deals 200 once and is removed");}
 {auto w=pair(Guy::Megaphone,Guy::Megaphone);w.fighters[1].position={500,300};w.damage(0,100,1);check(w.hits==3,"retaliation cascade visits each megaphone once");check(std::abs(w.fighters[1].hp-933.3)<1e-6,"megaphone instantly returns 66.7 percent");const double hp=w.fighters[1].hp;steps(w,20);check(w.fighters[1].hp==hp,"wave ring adds no delayed damage");}
 {auto w=pair(Guy::Bowling);auto& f=w.fighters[0];f.reference.phase=ReferencePhase::Roll;f.reference.rollVelocity={100,0};f.reference.streak=2;w.stopBowling(f,true);check(f.reference.streak==3&&f.reference.cooldown==2.2,"successful roll advances streak and waits");check(f.velocity.x==100,"roll restores natural velocity");f.reference.phase=ReferencePhase::Roll;w.stopBowling(f,false);check(f.reference.streak==0,"miss resets streak");}
 std::cout<<checks<<" reference checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"After "<<checks<<" checks: "<<e.what()<<'\n';return 1;}}
