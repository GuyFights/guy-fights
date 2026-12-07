#include "Gameplay/Simulation.hpp"
#include "Physics/ActorMasks.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
// Every Challenge plays on its own layout; the Challenge itself (Guys, objectives, rules, records) is unchanged.
using namespace gf;
namespace {
double overlap(const Simulation& w,const Fighter& f){const auto shape=actorShape(f);double worst=0;for(const auto& z:w.terrainSetup.zones){if(z.type!=terrain::Type::Wall)continue;const auto b=terrain::bounds(z,w.area);const double x0=f.position.x-shape.width/2,x1=f.position.x+shape.width/2,y0=f.position.y-shape.height/2,y1=f.position.y+shape.height/2;const double dx=std::min(x1,b.right)-std::max(x0,b.left),dy=std::min(y1,b.bottom)-std::max(y0,b.top);if(dx>0&&dy>0)worst=std::max(worst,std::min(dx,dy));}return worst;}
bool nearWall(const Simulation& w,Vec2 p,double margin){for(const auto& z:w.terrainSetup.zones){if(z.type!=terrain::Type::Wall)continue;const auto b=terrain::bounds(z,w.area);if(p.x>b.left-margin&&p.x<b.right+margin&&p.y>b.top-margin&&p.y<b.bottom+margin)return true;}return false;}
}
int main(){
 int checks=0;
 try{
  auto check=[&](bool value,const std::string& text){++checks;if(!value)throw std::runtime_error(text);};
  for(const auto& d:challenge::catalog()){
   const std::string id(d.id);
   const auto setup=challenge::setup(d);check(setup&&setup->layout&&setup->layout->id=="challenge-"+id,"a layout for "+id);check(setup->layout->source==layout::Source::Challenge&&!setup->layout->classic&&layout::valid(*setup->layout),"it is an original, valid layout for "+id);
   check(setup->teamCount==2&&setup->participation==Participation::All&&setup->hpMode&&setup->victory.enabled==false&&setup->timer.enabled==(d.limit>0),"the Challenge's own setup is unchanged for "+id);
   check(setup->slots[0][0]==d.left,"the hero is still "+std::string(definition(d.left).name));
   check(setup->terrain.zones.empty(),"the Simulation's Area zones do not leak into "+id);
   Simulation w;w.cactusUnlocked=true;check(w.beginChallenge(d),"the Challenge begins: "+id);check(w.teamMatch()&&w.teamMatch()->layout&&w.terrainSetup.zones.size()>=1,"its walls and zones are in the Area");
   check(w.area.right==w.teamMatch()->layout->width*layout::tilePixels,"the Area has the layout's width for "+id);
   w.start();check(w.phase==Phase::Running,"it starts: "+id);
   for(const auto& f:w.fighters)if(f.active||d.rule!=challenge::Rule::Waves)check(overlap(w,f)<1,"nobody starts inside a wall in "+id);
   // Both sides start on their own sides of the layout (the duel is hero on the left, foe on the right).
   if(d.rule!=challenge::Rule::Waves&&d.rule!=challenge::Rule::Honor){const Fighter* hero=nullptr;const Fighter* foe=nullptr;for(const auto& f:w.fighters){if(f.team==0&&f.rosterSlot>=0)hero=&f;if(f.team==1&&f.rosterSlot>=0)foe=&f;}check(hero&&foe&&hero->position.x<foe->position.x,"the hero starts on the left of the foe in "+id);}
   double worst=0;for(int t=0;t<2400&&w.phase==Phase::Running;++t){w.tick(1.0/120);for(const auto& f:w.fighters)if(f.alive())worst=std::max(worst,overlap(w,f));}
   check(worst<6,"Guys stay out of the walls during "+id+" (deepest "+std::to_string(worst)+" px)");
   // The records belong to the Challenge, not to its Area.
   {challenge::Progress progress;challenge::Run run;run.elapsed=12.5;run.damageTaken=100;run.damageDealt=900;const bool first=progress.finish(d,true,run,123456.0);check(first==d.unlocks.has_value()||!d.unlocks.has_value(),"finishing records a win");check(progress.done(d.id)&&progress.completed.at(id).bestTime==12.5&&progress.completed.at(id).wins==1,"the record is stored under the Challenge's own id");
    check(!progress.finish(d,true,run,123457.0),"a second win is not a first win");check(progress.completed.at(id).wins==2,"wins add up");}}
  // ---- The treasure stays on open ground ----------------------------------------------------------------------------------------------------------------------
  {const auto* d=challenge::find("the-wrong-treasure");for(int seed=0;seed<12;++seed){Simulation w;w.cactusUnlocked=true;check(w.beginChallenge(*d),"treasure Challenge");w.reset(900+std::uint64_t(seed));w.start();Fighter* hero=nullptr;for(auto& f:w.fighters)if(f.team==0&&f.rosterSlot>=0)hero=&f;check(hero!=nullptr,"hero");
    int seen=0;for(int t=0;t<20000&&w.challenge->claims<d->tuning().treasure->claims&&w.phase==Phase::Running;++t){if(w.challenge->treasure){const Vec2 p=*w.challenge->treasure;check(!nearWall(w,p,30),"the treasure is not in or beside a wall (seed "+std::to_string(seed)+")");check(p.x>=w.area.left&&p.x<=w.area.right&&p.y>=w.area.top&&p.y<=w.area.bottom,"the treasure is inside the Area");++seen;hero->position=p;hero->previous=p;}w.tick(1.0/120);}
    check(w.challenge->claims==d->tuning().treasure->claims,"all five treasures can be claimed (seed "+std::to_string(seed)+", claimed "+std::to_string(w.challenge->claims)+")");(void)seen;}}
  // ---- The three waves come in on open ground ---------------------------------------------------------------------------------------------------------------------
  {const auto* d=challenge::find("last-line-of-defense");Simulation w;check(w.beginChallenge(*d),"waves Challenge");w.start();int groups=0;
   for(int step=0;step<4000&&w.phase==Phase::Running;++step){std::vector<Fighter*> active;for(auto& f:w.fighters)if(f.team==1&&f.rosterSlot>=0&&f.active&&f.hp>0)active.push_back(&f);
    if(!active.empty()&&step%50==0){check(active.size()==2,"two Henchmen at a time");for(auto* f:active)check(overlap(w,*f)<6,"Henchmen enter on open ground (group "+std::to_string(groups+1)+")");}
    if(!active.empty()&&step%200==199){++groups;for(auto* f:active)f->hp=0;}
    w.tick(1.0/120);}
   check(w.phase==Phase::Finished&&w.winner==0&&w.challenge->wave==2,"clearing three groups wins the Challenge");}
  // ---- The overload blasts and the Honor duel -------------------------------------------------------------------------------------------------------------------------
  {const auto* d=challenge::find("an-honorable-duel");Simulation w;check(w.beginChallenge(*d),"honor");w.start();const Fighter* hero=nullptr;const Fighter* foe=nullptr;for(const auto& f:w.fighters){if(f.team==0&&f.rosterSlot>=0)hero=&f;if(f.team==1&&f.rosterSlot>=0)foe=&f;}
   check(hero&&foe&&std::abs(hero->position.x-foe->position.x)<hero->bodyWidth*1.1&&std::abs(hero->position.y-foe->position.y)<1,"the duelists still start close together");check(overlap(w,*hero)<1&&overlap(w,*foe)<1,"and on open ground");}
  std::cout<<checks<<" challenge layout checks passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<"Challenge layout check "<<checks<<": "<<e.what()<<'\n';return 1;}
}
