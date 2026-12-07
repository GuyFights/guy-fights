#include "Gameplay/Simulation.hpp"
#include "Physics/ActorMasks.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
// Computer Guy Type (0.7.1 AI_LEVELS / aiBrain / advanceAiFireDecision). The web planner uses Math.random, so these
// checks are structural: levels, targeting, dodging, routing, fire timing, Area bounds and determinism per seed.
using namespace gf;
namespace {
constexpr double step=1.0/120;
TeamMatchSetup duel(Guy left,Guy right,int level,GuyType rightType=GuyType::Basic){TeamMatchSetup s;s.slots[0][0]=left;s.slots[1][0]=right;auto& a=s.stats[TeamMatchSetup::sourceIndex(0,0)];a.guyType=GuyType::Computer;a.aiLevel=level;s.stats[TeamMatchSetup::sourceIndex(1,0)].guyType=rightType;return s;}
Simulation start(const TeamMatchSetup& s,std::uint64_t seed=701){Simulation w;w.cactusUnlocked=w.packUnlocked=true;if(!w.configureTeams(s,seed))throw std::runtime_error("setup");for(auto& f:w.fighters)f.entering=false;w.start();return w;}
void run(Simulation& w,double seconds){for(int i=0,n=int(std::lround(seconds/step));i<n&&w.phase==Phase::Running;++i)w.tick(step);}
double firstShot(int level){auto w=start(duel(Guy::Throw,Guy::Dummy,level));for(int i=0;i<1200;++i){w.tick(step);if(w.fighters[0].shotsFired)return i*step;}return 1e9;}
}
int main(){int checks=0;auto check=[&](bool ok,const std::string& message){++checks;if(!ok)throw std::runtime_error(message);};
 try{
 check(aiLevels[1].reaction==.62&&aiLevels[2].reaction==.27&&aiLevels[3].reaction==.14&&aiLevels[3].fireDelayMax==.085&&aiLevels[1].threats==3&&aiLevels[3].threats==12,"0.7.1 AI_LEVELS");
 {auto w=start(duel(Guy::Throw,Guy::Dummy,2));check(w.fighters[0].guyType==GuyType::Computer&&w.fighters[0].aiLevel==2&&w.aiActive(w.fighters[0])&&!w.playerControlled(w.fighters[0]),"Computer Guy Type");check(!w.aiActive(w.fighters[1]),"Basic is not a Computer");}
 {auto s=duel(Guy::Throw,Guy::Dummy,2);s.stats[0].guyType=GuyType::Advanced;s.stats[0].advancedBase=GuyType::Computer;auto w=start(s);check(w.aiActive(w.fighters[0]),"Advanced follows its Behavior");}
 {auto s=duel(Guy::Throw,Guy::Dummy,2);s.stats[0].guyType=GuyType::Player;auto w=start(s);check(w.playerControlled(w.fighters[0])&&!w.aiActive(w.fighters[0]),"Player Guy Type is player-controlled in any mode");}
 {auto s=duel(Guy::Test,Guy::Dummy,2);s.stats[0].guyType=GuyType::Basic;s.stats[0].stationary=true;auto w=start(s);const auto p=w.fighters[0].position;run(w,1);check(length(w.fighters[0].position-p)<1e-9,"Basic \"Don't move\"");}
 // Fire timing follows the level: perception, then the trigger delay.
 {const double easy=firstShot(1),medium=firstShot(2),hard=firstShot(3);check(hard<medium&&medium<easy,"higher levels fire sooner");check(hard>=aiLevels[3].fireReaction+aiLevels[3].fireDelayMin-1e-6&&easy>=aiLevels[1].fireReaction+aiLevels[1].fireDelayMin-1e-6,"no shot before perception and trigger delay");}
 {auto basic=start(duel(Guy::Throw,Guy::Dummy,2));basic.fighters[0].aiLevel=0;run(basic,.05);check(basic.fighters[0].shotsFired==1,"Basic fires immediately");}
 // Targeting: the nearer, weaker opponent.
 {TeamMatchSetup s;s.counts={1,2,1,1};s.participation=Participation::All;s.slots[0][0]=Guy::Throw;s.slots[1][0]=Guy::Dummy;s.slots[1][1]=Guy::Dummy;s.stats[0].guyType=GuyType::Computer;s.stats[0].aiLevel=3;auto w=start(s);w.fighters[1].position={w.area.right-80,w.area.top+100};w.fighters[2].position={w.fighters[0].position.x+140,w.fighters[0].position.y};const auto* t=w.aiTarget(w.fighters[0]);check(t&&t->id==w.fighters[2].id,"nearest opponent targeted");}
 // Dodging: a projectile on a collision course is a threat and changes the plan.
 {auto w=start(duel(Guy::Test,Guy::Dummy,3));auto& f=w.fighters[0];f.position={300,300};f.velocity={0,0};Projectile p;p.owner=1;p.team=1;p.position={300,120};p.previous=p.position;p.velocity={0,840};p.radius=12;w.projectiles.push_back(p);const auto plan=w.aiPlanMovement(f);check(f.ai.evading,"incoming shot is a threat");check(std::abs(plan.x)>.15&&std::abs(plan.x)>std::abs(plan.y)*2,"dodge sideways (a Guy 1.2 times faster needs a smaller step to clear the shot)");}
 // Wall-aware routing: a melee Computer never enters a Wall zone and keeps chasing around it.
 {auto s=duel(Guy::Boxing,Guy::Dummy,3);s.terrain.zones.push_back({1,terrain::Type::Wall,46,40,8,20,1,0});auto w=start(s);w.fighters[0].position={120,280};w.fighters[1].position={440,280};const auto wall=terrain::bounds(s.terrain.zones[0],w.area);bool inside=false;double closest=1e9;
  for(int i=0;i<1200&&w.phase==Phase::Running;++i){w.tick(step);const auto& f=w.fighters[0];inside=inside||(f.position.x>wall.left&&f.position.x<wall.right&&f.position.y>wall.top&&f.position.y<wall.bottom);closest=std::min(closest,length(f.position-w.fighters[1].position));}
  check(!inside,"never inside the wall");check(closest<200,"routes around the wall to the target");}
 // Every Guy runs as a Computer at every level without leaving the Area or producing invalid state.
 for(std::size_t id=0;id<roster.size();++id){const auto& c=roster[id];if(c.summon||c.dummy||!c.available)continue;for(int level:{1,3}){auto w=start(duel(static_cast<Guy>(id),Guy::Test,level),900+id);run(w,4);for(const auto& f:w.fighters){check(std::isfinite(f.position.x)&&std::isfinite(f.position.y)&&std::isfinite(f.velocity.x),std::string(c.name)+" finite");if(f.alive()&&!f.entering){const auto b=actorBounds(f);check(b.left>=w.area.left-2&&b.right<=w.area.right+2&&b.top>=w.area.top-2&&b.bottom<=w.area.bottom+2,std::string(c.name)+" stays in the Area");}}}}
 // Determinism per seed; different seeds explore different plans.
 {auto a=start(duel(Guy::Drunk,Guy::Test,2),5),b=start(duel(Guy::Drunk,Guy::Test,2),5);run(a,3);run(b,3);check(a.stateHash()==b.stateHash(),"same seed, same Computer match");}
 std::cout<<checks<<" computer AI checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<'\n';return 1;}}
