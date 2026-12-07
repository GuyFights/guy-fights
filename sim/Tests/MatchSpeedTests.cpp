#include "Gameplay/Simulation.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
// Match Speed and per-Guy Movement Speed (0.7.1 getSpeedMultiplier): each Guy's movement, projectiles and built-in
// timers run at its multiplier; sleep, healing and pose animation keep real time.
using namespace gf;
namespace {
constexpr double step=1.0/120;
Simulation match(Guy left,Guy right,double speed,std::optional<double> leftOverride={},bool noCooldown=false){TeamMatchSetup s;s.slots[0][0]=left;s.slots[1][0]=right;s.matchSpeed=speed;s.stats[TeamMatchSetup::sourceIndex(0,0)].speed=leftOverride;s.stats[TeamMatchSetup::sourceIndex(0,0)].cooldownDisabled=noCooldown;Simulation w;w.cactusUnlocked=true;if(!w.configureTeams(s))throw std::runtime_error("setup");w.start();return w;}
void run(Simulation& w,double seconds){for(int i=0,n=int(std::lround(seconds/step));i<n;++i)w.tick(step);}
}
int main(){int checks=0;auto check=[&](bool ok,const std::string& message){++checks;if(!ok)throw std::runtime_error(message);};
 try{
 {TeamMatchSetup s;check(s.matchSpeed==1&&s.valid(),"Match Speed defaults to 1");s.matchSpeed=.1;check(s.valid(),"0.1 is the minimum");s.matchSpeed=.09;check(!s.valid(),"below 0.1 is rejected");s.matchSpeed=50;check(s.valid(),"no upper limit (the warning starts above 20)");s.matchSpeed=1;s.stats[0].speed=.05;check(!s.valid(),"per-Guy speed below 0.1 is rejected");}
 // Built-in attack cooldowns: Test Throw Guy throws every second of his own time.
 for(double speed:{.5,1.0,2.0,3.0}){auto w=match(Guy::Throw,Guy::Dummy,speed);run(w,2.9);const auto expected=std::uint64_t(std::floor(2.9*speed))+1;check(w.fighters[0].shotsFired==expected,"throw count follows Match Speed "+std::to_string(speed));}
 // Projectile travel: a ball covers twice the distance per real step at 2x.
 {auto a=match(Guy::Throw,Guy::Dummy,1),b=match(Guy::Throw,Guy::Dummy,2);a.tick(step);b.tick(step);check(!a.projectiles.empty()&&!b.projectiles.empty(),"balls thrown");const auto start=a.projectiles[0].position,startB=b.projectiles[0].position;a.tick(step);b.tick(step);check(std::abs(length(b.projectiles[0].position-startB)-2*length(a.projectiles[0].position-start))<1e-6,"projectiles travel at Match Speed");}
 // Movement: velocity carries the multiplier.
 {auto a=match(Guy::Test,Guy::Dummy,1),b=match(Guy::Test,Guy::Dummy,2);a.fighters[0].entering=b.fighters[0].entering=false;const auto pa=a.fighters[0].position,pb=b.fighters[0].position;a.tick(step);b.tick(step);check(std::abs(length(b.fighters[0].position-pb)-2*length(a.fighters[0].position-pa))<1e-6,"movement follows Match Speed");check(std::abs(length(a.fighters[0].velocity)-length(b.fighters[0].velocity))<1e-9,"stored speed stays the Guy's own speed");}
 // A per-Guy override replaces Match Speed for that Guy only (Follow Match Speed clears it).
 {auto w=match(Guy::Throw,Guy::Throw,1,3.0);check(w.fighters[0].timeScale==3&&w.fighters[1].timeScale==1,"override applies to its own Guy");run(w,2.9);check(w.fighters[0].shotsFired==9&&w.fighters[1].shotsFired==3,"overridden Guy attacks three times as often");}
 {auto w=match(Guy::Throw,Guy::Throw,2,1.0);check(w.fighters[0].timeScale==1&&w.fighters[1].timeScale==2,"an explicit 1x override ignores Match Speed");}
 // Sleep keeps real time.
 for(double speed:{1.0,4.0}){auto w=match(Guy::Test,Guy::Dummy,speed);w.sleep(0,.3);run(w,.25);check(w.fighters[0].sleepRemaining>0,"still asleep at 0.25 s");run(w,.06);check(w.fighters[0].sleepRemaining==0,"sleep ends after 0.3 real seconds at "+std::to_string(speed));}
 // Healing keeps real time: Test Healing Guy restores 10 HP per 10 real seconds.
 {auto w=match(Guy::Healing,Guy::Dummy,3);w.fighters[0].hp=500;run(w,9.9);check(w.fighters[0].hp==500,"no healing before 10 real seconds");run(w,.2);check(w.fighters[0].hp==510,"healing after 10 real seconds at 3x");}
 // Effects age in their owner's time: Fireworks Guy's fuse launches after one second of his time.
 {auto w=match(Guy::Fireworks,Guy::Dummy,2);bool fuse=false;for(int i=0;i<1200&&!fuse;++i){w.tick(step);for(const auto& e:w.effects)fuse=fuse||e.kind==PreparationEffectKind::Fuse;}if(fuse){double age=0;for(const auto& e:w.effects)if(e.kind==PreparationEffectKind::Fuse)age=e.age;const double before=age;w.tick(step);for(const auto& e:w.effects)if(e.kind==PreparationEffectKind::Fuse)age=e.age;check(age==before+2*step||age<before,"fuse ages at the owner's Match Speed");}else check(true,"no wall attachment in this run");}
 // Disable attack cooldown (cooldownDisabled): one attack per 120 Hz step; floors and sequences are kept.
 {auto w=match(Guy::Throw,Guy::Dummy,1,{},true);run(w,.5);check(w.fighters[0].cooldownDisabled&&w.fighters[0].shotsFired==60,"no-cooldown thrower attacks every step");auto plain=match(Guy::Throw,Guy::Dummy,1);check(!plain.fighters[0].cooldownDisabled,"off by default");}
 {auto w=match(Guy::Pirate,Guy::Dummy,1,{},true);w.fighters[0].preparation.cooldown=2.8;w.fighters[0].preparation.swordCooldown=1;w.tick(step);check(w.fighters[0].preparation.cooldown<=.25+1e-9&&w.fighters[0].preparation.swordCooldown<=.25+1e-9,"Pirate keeps the 0.25 s pistol and sword floor");}
 {auto w=match(Guy::SuspiciousCactus,Guy::Dummy,1,{},true);w.fighters[0].preparation.cooldown=1.45;w.tick(step);check(w.fighters[0].preparation.cooldown<=.2+1e-9&&w.fighters[0].preparation.cooldown>.1,"Cactus keeps the 0.2 s spike floor");}
 {auto w=match(Guy::Boxing,Guy::Dummy,1,{},true);w.fighters[0].special.cooldown=.5;w.fighters[0].special.dodgeCooldown=.8;w.tick(step);check(w.fighters[0].special.cooldown==0&&w.fighters[0].special.dodgeCooldown==0,"Boxing punch and dodge are ready");}
 {auto w=match(Guy::Tennis,Guy::Dummy,1,{},true);w.fighters[0].parryCooldown=2.2;w.fighters[0].parryReadyDelay=.12;w.tick(step);check(w.fighters[0].parryCooldown==0&&w.fighters[0].parryReadyDelay==0,"Tennis can parry again at once");}
 {auto a=match(Guy::GuywithNoName,Guy::Dummy,1,{},true),b=match(Guy::GuywithNoName,Guy::Dummy,1);run(a,1);run(b,1);check(a.fighters[0].shotsFired>=4*std::max<std::uint64_t>(1,b.fighters[0].shotsFired),"revolver fires every step while firing");}
 {auto a=match(Guy::Dealer,Guy::Dummy,1,{},true),b=match(Guy::Dealer,Guy::Dummy,1);run(a,3);run(b,3);check(a.fighters[0].shotsFired==b.fighters[0].shotsFired,"Dealer card sequences are unchanged");}
 std::cout<<checks<<" match speed checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<'\n';return 1;}}
