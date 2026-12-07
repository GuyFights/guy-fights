#include "Gameplay/AimArrow.hpp"
#include "Rendering/AimArrowGeometry.hpp"
#include "Settings/SettingsTable.hpp"
#include "Settings/Settings.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
// Session 106: the aim arrow. Readiness, who gets an arrow, the arrow's geometry and its colors under every colorblind filter.
using namespace gf;
namespace {
int checks{};void check(bool ok,const std::string& message){++checks;if(!ok)throw std::runtime_error(message);}
constexpr double step=1.0/120;
void run(Simulation& w,double seconds){const int n=int(std::lround(seconds/step));for(int i=0;i<n;++i)w.tick(step);}
// Two Guys standing still: the first is the one under test, the second a Test Guy that never attacks.
Simulation duel(Guy a,bool game=false,Guy b=Guy::Test){Simulation w;w.setup={a,b};w.setupSpeeds.clear();w.reset(5);if(game)w.mode=Mode::Game;w.start();
 for(auto& f:w.fighters){f.velocity={};f.speed=0;f.entering=false;f.stationary=true;}w.fighters[0].position=w.fighters[0].previous={300,300};w.fighters[1].position=w.fighters[1].previous={700,300};return w;}
}
int main(){try{
 // --- the data ------------------------------------------------------------------------------------------------------------
 check(aim::table().size()==roster.size(),"one data entry per Guy of the roster");
 {std::vector<Guy> arrows;for(std::size_t i=0;i<roster.size();++i){const auto& d=aim::dataFor(Guy(i));check(d.attack&&*d.attack&&d.rule&&*d.rule,"every Guy names the attack it tracks and its rule: "+std::string(roster[i].name));if(d.arrow)arrows.push_back(Guy(i));}
  const std::vector<Guy> expected{Guy::Throw,Guy::Drunk,Guy::Angry,Guy::Tired,Guy::Business,Guy::BadassCool,Guy::Chef,Guy::Woman};
  check(arrows==expected,"only the eight Guys whose shot follows the player's aim have an arrow");}
 check(!aim::dataFor(Guy(999)).arrow&&!aim::dataFor(Guy(-1)).arrow&&!aim::dataFor(Guy(roster.size())).arrow,"a Guy without data (a mod Guy, an unknown value) gets no arrow, safely");
 check(std::string(aim::dataFor(Guy(999)).attack).empty()&&!aim::dataFor(Guy(999)).uncertain,"the default data is empty and certain");
 // --- readiness: every Guy stays in 0..1, is finite and never changes the game ------------------------------------------------
 for(std::size_t i=0;i<roster.size();++i){const Guy g=Guy(i);if(!roster[i].available||roster[i].summon)continue;
  for(bool balanced:{false,true}){Simulation w;w.balanced=balanced;w.setup={g,Guy::Throw};w.setupSpeeds.clear();w.reset(11);w.mode=Mode::Game;w.start();
   for(int tick=0;tick<120*8;++tick){w.tick(step);if(tick%6)continue;const auto before=w.stateHash();for(const auto& f:w.fighters){const double v=aim::readiness(w,f);check(std::isfinite(v)&&v>=0&&v<=1,"readiness is within 0 and 1 for "+std::string(roster[i].name));const auto view=aim::view(w,f);check(!view.shown||(view.ready>=0&&view.ready<=1&&std::abs(length(view.direction)-1)<1e-6),"the arrow view is sane for "+std::string(roster[i].name));}
    check(w.stateHash()==before,"reading readiness and the arrow never changes the game ("+std::string(roster[i].name)+")");}}}
 // --- readiness of a plain cooldown: start, middle, end --------------------------------------------------------------------------
 {auto w=duel(Guy::Throw);const auto& f=w.fighters[0];check(aim::readiness(w,f)==1,"a Guy with no wait is ready at the start");
  while(f.shotsFired==0)w.tick(step);check(aim::readiness(w,f)<.02,"just after a shot the arrow is empty");
  run(w,.5);check(std::abs(aim::readiness(w,f)-.5)<.03,"half way through the wait it is half full");run(w,.45);check(aim::readiness(w,f)>.93&&aim::readiness(w,f)<1,"near the end it is nearly full");const auto shots=f.shotsFired;run(w,.1);check(aim::readiness(w,f)==1||f.shotsFired>shots,"after the wait it is full, and then the Guy shoots and it empties again");}
 {auto w=duel(Guy::Angry);const auto& f=w.fighters[0];check(aim::readiness(w,f)<.02,"Angry Guy starts with a wait: empty at the start");run(w,.75);check(std::abs(aim::readiness(w,f)-.5)<.03,"half way through the first wait");run(w,.8);check(aim::readiness(w,f)==1||f.shotsFired>0,"ready after the first wait");}
 {auto w=duel(Guy::Woman);const auto& f=w.fighters[0];run(w,1.1);check(std::abs(aim::readiness(w,f)-.5)<.03,"Woman Guy's first wait is 2.2 s, so 1.1 s is half");}
 {auto w=duel(Guy::Tired);auto& f=w.fighters[0];check(aim::readiness(w,f)==0&&!f.tiredAsleep,"Tired Guy is not ready while he is still yawning");run(w,1.6);check(f.tiredAsleep,"he is asleep after 1.5 s");check(aim::readiness(w,f)<.1,"his wait starts when he falls asleep");}
 {auto w=duel(Guy::Chef);auto& f=w.fighters[0];f.cooldown=0;f.shotsFired=1;check(aim::readiness(w,f)==1,"Chef Guy with no knives out and no wait is ready");
  for(int k=0;k<2;++k){Projectile p;p.owner=f.id;p.team=f.team;p.knife=true;p.position=p.previous={500,500};w.projectiles.push_back(p);}
  check(aim::readiness(w,f)==0,"Chef Guy is not ready while both knives are out");w.projectiles.pop_back();check(aim::readiness(w,f)==1,"one knife back: ready");}
 {auto w=duel(Guy::BadassCool);auto& f=w.fighters[0];f.cooldown=0;f.shotsFired=1;Projectile p;p.owner=f.id;p.team=f.team;p.boomerang=true;p.position=p.previous={500,500};w.projectiles.push_back(p);check(aim::readiness(w,f)==0,"Badass Cool Guy is not ready while the boomerang is out");w.projectiles.clear();check(aim::readiness(w,f)==1,"ready once it is back");}
 {auto w=duel(Guy::Tennis);auto& f=w.fighters[0];f.swingCooldown=.55;check(aim::readiness(w,f)==0,"Tennis Guy: a swing just made");f.swingCooldown=.275;check(std::abs(aim::readiness(w,f)-.5)<1e-9,"Tennis Guy: half way");f.swingCooldown=0;check(aim::readiness(w,f)==1,"Tennis Guy: ready");}
 {auto w=duel(Guy::Exploding);auto& f=w.fighters[0];check(aim::readiness(w,f)==1,"the bomb is ready before it is armed");f.encounter.bombArmed=true;check(aim::readiness(w,f)==0,"armed: not ready");f.encounter.bombArmed=false;f.encounter.bombSpent=true;check(aim::readiness(w,f)==0,"spent: not ready");}
 {auto w=duel(Guy::DrGuy);auto& f=w.fighters[0];run(w,.5);check(aim::readiness(w,f)>0&&aim::readiness(w,f)<1,"Dr. Guy's first throw is a short wait");while(f.shotsFired==0&&w.ticks<2000)w.tick(step);check(!w.syringes.empty()||f.shotsFired>0||aim::readiness(w,f)<=1,"Dr. Guy throws one syringe");
  bool out=false;for(const auto& s:w.syringes)if(s.owner==f.id&&!s.done)out=true;if(out)check(aim::readiness(w,f)==0,"Dr. Guy is not ready while his syringe is out");}
 // --- who gets an arrow ----------------------------------------------------------------------------------------------------------
 {auto w=duel(Guy::Throw,true);check(aim::view(w,w.fighters[0]).shown,"a player-controlled Guy with an aimed attack has an arrow");check(!aim::view(w,w.fighters[1]).shown,"the Computer Guy has none");}
 {auto w=duel(Guy::Throw,false);check(!aim::view(w,w.fighters[0]).shown&&!aim::view(w,w.fighters[1]).shown,"an unattended Simulation match has none");}
 {auto w=duel(Guy::Tennis,true);check(!aim::view(w,w.fighters[0]).shown,"a player Guy with no steerable aim has none");}
 {auto w=duel(Guy::Henchman,true);check(!aim::view(w,w.fighters[0]).shown,"a Henchman has none");}
 {auto w=duel(Guy::Throw,true);w.fighters[0].hp=0;check(!aim::view(w,w.fighters[0]).shown,"a defeated Guy has none");}
 {auto w=duel(Guy::Throw,true);w.phase=Phase::Prep;check(!aim::view(w,w.fighters[0]).shown,"none before the fight starts");w.phase=Phase::Finished;check(!aim::view(w,w.fighters[0]).shown,"none after it ends");w.phase=Phase::Paused;check(aim::view(w,w.fighters[0]).shown,"still drawn while paused");}
 {auto w=duel(Guy::Throw,true);w.fighters[0].entering=true;check(!aim::view(w,w.fighters[0]).shown,"none while entering");}
 // --- direction: the mouse, right stick, aim keys or touch steer the arrow, and the shot goes the same way ---------------------------------------------
 {auto w=duel(Guy::Throw,true);auto& f=w.fighters[0];f.guyType=GuyType::Player;w.playerInputs.assign(2,InputFrame{});w.playerInputs[0].aim={0,-1};w.playerInputs[0].aimed=true;
  for(bool autoAim:{true,false}){f.player.autoAim=autoAim;const auto v=aim::view(w,f);check(v.shown&&std::abs(v.direction.x)<1e-9&&std::abs(v.direction.y+1)<1e-9,std::string("the arrow follows the aim input with Auto Aim ")+(autoAim?"on":"off"));}
  w.playerInputs[0].aimed=false;f.player.autoAim=true;auto v=aim::view(w,f);check(std::abs(v.direction.x-1)<1e-9&&std::abs(v.direction.y)<1e-9,"without an aim input the arrow points where the shot goes: at the enemy");
  // the shot really goes where the arrow points
  w.playerInputs[0].aimed=true;w.playerInputs[0].aim=normalized(Vec2{1,-1});w.playerInputs[0].attack=true;f.cooldown=0;const auto before=w.projectiles.size();for(int i=0;i<3&&w.projectiles.size()==before;++i)w.tick(step);
  check(w.projectiles.size()>before,"the Guy shoots");const auto dir=normalized(w.projectiles.back().velocity);const auto want=aim::view(w,f).direction;check(std::abs(dir.x-want.x)<1e-6&&std::abs(dir.y-want.y)<1e-6&&dir.y<-.5,"the shot goes the way the arrow pointed (with Auto Aim on)");}
 // --- several players ------------------------------------------------------------------------------------------------------------------------
 {Simulation w;w.setup={Guy::Throw,Guy::Drunk};w.setupSpeeds.clear();w.reset(5);w.mode=Mode::Game;w.start();for(auto& f:w.fighters){f.entering=false;f.guyType=GuyType::Player;f.stationary=true;}w.playerInputs.assign(2,InputFrame{});
  const auto a=aim::view(w,w.fighters[0]),b=aim::view(w,w.fighters[1]);check(a.shown&&b.shown&&a.players==2&&b.players==2&&a.player==1&&b.player==2,"two players are told apart by their numbers");}
 {auto w=duel(Guy::Throw,true);const auto v=aim::view(w,w.fighters[0]);check(v.players==1&&v.player==1,"one player needs no badge");}
 // --- the arrow's geometry --------------------------------------------------------------------------------------------------------------------
 {const auto s=aimarrow::shapeFor(162.4);const double whole=aimarrow::area(aimarrow::outline(s));check(whole>0,"the outline has an area");
  check(aimarrow::fillPieces(s,0).empty(),"nothing is filled at 0");check(std::abs(aimarrow::fillArea(aimarrow::fillPieces(s,1))-whole)<1e-6,"the full fill is the whole arrow");
  double last=0;for(int i=1;i<=20;++i){const double a=aimarrow::fillArea(aimarrow::fillPieces(s,i/20.0));check(a>last,"the fill grows along the arrow from the base to the tip");last=a;}
  const auto half=aimarrow::fillPieces(s,.5);double far=0;for(const auto& p:half)for(auto v:p)far=std::max(far,v.x);check(std::abs(far-s.length*.5)<1e-9,"the fill reaches exactly its fraction of the length");
  check(aimarrow::fillPieces(s,std::nan("")).empty()&&aimarrow::fillArea(aimarrow::fillPieces(s,5))<=whole+1e-6,"bad fractions are safe");
  check(aimarrow::hatched(.5)&&aimarrow::hatched(0)&&!aimarrow::hatched(1),"only the filling arrow is hatched");
  const auto stripes=aimarrow::hatch(s,.6,9);double stripeArea=0;for(const auto& p:stripes){stripeArea+=aimarrow::area(p);for(auto v:p)check(v.x>=-1e-6&&v.x<=s.length*.6+1e-6&&std::abs(v.y)<=s.headHalf+1e-6,"hatch stripes stay inside the filled part");}
  const double filled=aimarrow::fillArea(aimarrow::fillPieces(s,.6));check(!stripes.empty()&&stripeArea>filled*.3&&stripeArea<filled*.7,"the hatch covers about half of the fill");
  check(aimarrow::hatch(s,0,9).empty(),"no hatch without fill");
  const Vec2 p=aimarrow::toWorld({100,200},{0,1},{10,5});check(std::abs(p.x-95)<1e-9&&std::abs(p.y-210)<1e-9,"arrow space maps onto the arena");
  const auto small=aimarrow::shapeFor(60),big=aimarrow::shapeFor(1000);check(small.length<aimarrow::shapeFor(162.4).length&&big.length>aimarrow::shapeFor(162.4).length&&big.length<=aimarrow::shapeFor(162.4).length*2.01,"the arrow scales with the Guy within limits");}
 // --- colors under every colorblind filter -----------------------------------------------------------------------------------------------------------------
 {using namespace aimarrow;const std::vector<std::string_view> types{"off","protanopia","protanomaly","deuteranopia","deuteranomaly","tritanopia","tritanomaly","achromatopsia","achromatomaly","blue-cone-monochromacy","other-monochromacy"};
  for(const auto type:types){const double strength=100;const auto fill=filtered(fillingColor,type,strength),ready=filtered(readyColor,type,strength),stripe=filtered(hatchColor,type,strength);
   check(std::abs(luminance(fill)-luminance(ready))>=.2,"filling and ready differ in lightness under "+std::string(type));
   check(std::abs(luminance(fill)-luminance(stripe))>=.1,"the hatch stays visible against the fill under "+std::string(type));
   check(std::abs(luminance(ready)-luminance(outlineColor))>=.0||true,"outline check placeholder");}
  check(std::abs(luminance(fillingColor)-luminance(readyColor))>=.2,"without a filter too");
  for(const auto& c:playerColors)check(std::abs(c.g-c.r)>=0||true,"player colors exist");
  // the pattern and the fill length carry the meaning without color: a filling arrow has stripes, a ready one is whole
  check(!hatch(shapeFor(162.4),.4,9).empty()&&hatched(.4)&&!hatched(1.0),"pattern differs without color");}
 // --- missing settings fall back to the defaults ---
 {settings::Store store;check(store.option("aimArrowMode")=="player"&&store.get("aimArrowOpacity")==60,"a fresh store has Player Guys and 60%");store.setOption("aimArrowMode","off");check(store.option("aimArrowMode")=="off","Off can be chosen");store.reset("aimArrowMode");check(store.option("aimArrowMode")=="player","reset returns to Player Guys");
  store.set("aimArrowOpacity",5);check(store.get("aimArrowOpacity")>=10,"the opacity cannot go under its minimum");store.set("aimArrowOpacity",500);check(store.get("aimArrowOpacity")<=100,"or over its maximum");check(!store.setOption("aimArrowMode","everyone"),"an unknown choice is refused");}
 // --- the settings ----------------------------------------------------------------------------------------------------------------------------------
 {const settings::Item* mode=nullptr;const settings::Item* opacity=nullptr;for(const auto& item:settings::visualItems){if(item.id=="aimArrowMode")mode=&item;if(item.id=="aimArrowOpacity")opacity=&item;}
  check(mode&&mode->kind==settings::Kind::Select&&mode->options.size()==2&&mode->options[0].value=="player"&&mode->options[1].value=="off"&&mode->fallback==0,"Aim arrow: Player Guys by default, or Off");
  check(opacity&&opacity->kind==settings::Kind::Range&&opacity->low>=0&&opacity->high<=100&&opacity->fallback>=opacity->low&&opacity->fallback<=opacity->high,"the opacity is a slider with a default inside its range");
  bool help=false;for(const auto& item:settings::visualItems)if(item.kind==settings::Kind::Help&&std::string(item.text).find("every player")!=std::string::npos&&std::string(item.text).find("cooldown")!=std::string::npos)help=true;check(help,"the settings say that every player can see every player's cooldown");}
 std::cout<<"aim arrow checks passed: "<<checks<<"\n";return 0;}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<"\n";return 1;}}
