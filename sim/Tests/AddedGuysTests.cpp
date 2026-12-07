#include "TestPack.hpp"
#include "Gameplay/Simulation.hpp"
#include "Gameplay/CombatReset.hpp"
#include "Physics/ActorMasks.hpp"
#include <cstdio>
#include <cstdlib>
#include "UI/GuyList.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
// The Guys added after 0.7.1: RC Car Guy, Weather Guy, Mouse Guy, Jackhammer Guy and the two hidden stubs. Values under test are the ones in Docs/Specs.
using namespace gf;
namespace {
int checks{};void check(bool ok,const std::string& message){++checks;if(!ok)throw std::runtime_error(message);}
constexpr double step=1.0/120;
void run(Simulation& w,double seconds){const int n=int(std::lround(seconds/step));for(int i=0;i<n;++i)w.tick(step);}
// Two Guys standing still on top of each other (or apart), so only the attack under test acts.
Simulation duel(Guy a,Guy b,Vec2 second={400,300},bool balanced=false){Simulation w;w.balanced=balanced;w.setup={a,b};w.setupSpeeds.clear();w.reset(5);w.start();
 for(auto& f:w.fighters){f.velocity={};f.speed=0;f.entering=false;f.stationary=true;}w.fighters[0].position=w.fighters[0].previous={300,300};w.fighters[1].position=w.fighters[1].previous=second;return w;}
const GuyDefinition& def(Guy g){return definition(g);}
// Sets RC Car Guy's linger for a scope: the measured value is 0 (the car goes with its owner), the mechanism still has to work if footage of vol 47 shows otherwise.
struct Linger{double old;explicit Linger(double v){auto& m=roster[std::size_t(Guy::RCCar)].values;old=m["carLinger"];m["carLinger"]=v;}~Linger(){roster[std::size_t(Guy::RCCar)].values["carLinger"]=old;}};
}
int main(){try{gf::test::loadPack();
 // --- Roster, order and the hidden stubs ---------------------------------------------------------------------------------
 check(roster.size()==51&&int(Guy::GuyInCharge)==45&&int(Guy::DrGuy)==46&&int(Guy::RCCar)==47&&int(Guy::Weather)==48&&int(Guy::Mouse)==49&&int(Guy::Jackhammer)==50,"the six Guys follow the 0.7.1 roster in the requested order");
 check(std::string(def(Guy::GuyInCharge).name)=="The Guy in Charge"&&std::string(def(Guy::DrGuy).name)=="Dr. Guy"&&std::string(def(Guy::RCCar).name)=="RC Car Guy"&&std::string(def(Guy::Weather).name)=="Weather Guy"&&std::string(def(Guy::Mouse).name)=="Mouse Guy"&&std::string(def(Guy::Jackhammer).name)=="Jackhammer Guy","display names");
 check(def(Guy::GuyInCharge).available,"The Guy in Charge is playable now");
 for(Guy g:{Guy::GuyInCharge,Guy::DrGuy,Guy::RCCar,Guy::Weather,Guy::Mouse,Guy::Jackhammer}){Simulation w;check(def(g).available&&w.configure(0,g),"the playable Guys are available from the start");check(def(g).hp==1000&&!def(g).secret&&!def(g).summon,"1,000 HP, not secret");}
 // --- Jackhammer Guy (she): drill, dive, floor, pin, hard hat ------------------------------------------------------------------
 { const double hit=def(Guy::Jackhammer).value("hitDamage");check(hit==50,"she deals 50 per hit");
  auto w=duel(Guy::Jackhammer,Guy::Test,{300,300});run(w,.5);const double first=1000-w.fighters[1].hp;check(first>0&&std::fmod(first,hit)<1e-9,"damage comes in whole hits of 50");
  check(int(std::lround(first/hit))==4,"four hits in the first half second (0, 0.125, 0.25, 0.375 s)");check(w.fighters[1].sleepRemaining<=0&&w.fighters[0].velocity.x==0,"the enemy is not frozen and neither is she");
  auto apart=duel(Guy::Jackhammer,Guy::Test,{700,300});run(apart,2);check(apart.fighters[1].hp==1000,"no damage without contact");
  auto beside=duel(Guy::Jackhammer,Guy::Test,{175,300});run(beside,.03);check(beside.fighters[1].hp==1000,"a Guy touching only the side of her body, not the drill, is not hurt");
  Simulation bal;bal.balanced=true;bal.setup={Guy::Jackhammer,Guy::Test};bal.setupSpeeds.clear();bal.reset(2);check(bal.fighters[0].hp==1000&&bal.fighters[0].attackDamage==50,"Balanced uses the same numbers"); }
 { // A Guy straight below her: she speeds up and goes straight down. She pins a Guy only against a wall.
  Simulation m;m.setup={Guy::Jackhammer,Guy::Test};m.setupSpeeds.clear();m.reset(9);m.start();for(auto& f:m.fighters)f.entering=false;
  m.fighters[0].velocity={80,100};m.fighters[0].position=m.fighters[0].previous={300,260};m.fighters[1].velocity={};m.fighters[1].speed=0;m.fighters[1].position=m.fighters[1].previous={310,520};
  run(m,.05);check(m.fighters[0].velocity.x==0&&std::abs(m.fighters[0].velocity.y-m.fighters[0].speed*def(Guy::Jackhammer).value("diveFactor"))<1,"she dives straight down, not at an angle, at the dive speed");
  bool pinned=false,hurt=false;for(int i=0;i<60;++i){m.tick(step);pinned=pinned||m.fighters[1].sleepRemaining>0;hurt=hurt||m.fighters[1].hp<1000;}check(hurt&&!pinned,"a Guy in the middle of the area is hurt but not pinned");
  Simulation g;g.setup={Guy::Jackhammer,Guy::Test};g.setupSpeeds.clear();g.reset(9);g.start();for(auto& f:g.fighters)f.entering=false;
  g.fighters[0].velocity={0,100};g.fighters[0].position=g.fighters[0].previous={300,280};g.fighters[1].velocity={};g.fighters[1].speed=0;g.fighters[1].position=g.fighters[1].previous={300,g.area.bottom-81};
  bool held=false,damaged=false;for(int i=0;i<240;++i){g.tick(step);held=held||g.fighters[1].sleepRemaining>0;damaged=damaged||g.fighters[1].hp<1000;}check(damaged&&held,"a Guy against a wall is pinned while the drill works");
  {Simulation g2;g2.setup={Guy::Jackhammer,Guy::Test};g2.setupSpeeds.clear();g2.reset(9);g2.start();for(auto& f:g2.fighters)f.entering=false;
   g2.fighters[0].velocity={0,100};g2.fighters[0].position=g2.fighters[0].previous={300,280};g2.fighters[1].velocity={};g2.fighters[1].speed=0;g2.fighters[1].position=g2.fighters[1].previous={300,g2.area.bottom-81};
   int creep=0,flash=0;const double want=g2.fighters[0].speed*def(Guy::Jackhammer).value("pinCreep");for(int i=0;i<240;++i){g2.tick(step);if(g2.fighters[1].sleepRemaining>0&&g2.fighters[0].velocity.x==0&&std::abs(g2.fighters[0].velocity.y-want)<1e-6)++creep;if(g2.fighters[1].whiteFlash>0)++flash;}
   check(creep>20,"while she holds a Guy against a wall she sinks slowly onto him instead of diving on: "+std::to_string(creep));check(flash>20,"the Guy under the drill is a white silhouette while the hits land: "+std::to_string(flash));}
  Simulation n;n.setup={Guy::Jackhammer,Guy::Test};n.setupSpeeds.clear();n.reset(9);n.start();for(auto& f:n.fighters)f.entering=false;n.fighters[0].velocity={0,-100};n.fighters[0].position=n.fighters[0].previous={300,500};n.fighters[1].velocity={};n.fighters[1].speed=0;n.fighters[1].position=n.fighters[1].previous={310,300};
  run(n,.1);check(n.fighters[0].velocity.y<0&&n.fighters[1].sleepRemaining<=0,"a Guy above her gets no dive and no pin"); }
 { // The floor: the drill goes in, then pushes her out slightly faster than she came.
  Simulation f;f.setup={Guy::Jackhammer,Guy::Test};f.setupSpeeds.clear();f.reset(9);f.start();for(auto& g:f.fighters)g.entering=false;
  f.fighters[0].velocity={0,300};f.fighters[0].position=f.fighters[0].previous={300,f.area.bottom-110};f.fighters[1].velocity={};f.fighters[1].speed=0;f.fighters[1].position=f.fighters[1].previous={f.area.right-100,300};
  bool embedded=false;for(int i=0;i<120&&!embedded;++i){f.tick(step);embedded=f.fighters[0].added.phase==1;}check(embedded&&f.fighters[0].velocity.x==0&&f.fighters[0].velocity.y==0,"at the floor the drill goes in and she is held for a moment");
  run(f,def(Guy::Jackhammer).value("drillInSeconds")+.05);check(f.fighters[0].added.phase==0&&f.fighters[0].velocity.y<=-f.fighters[0].speed*1.1,"then she is pushed out, faster than her default speed");
  const double out=std::hypot(f.fighters[0].velocity.x,f.fighters[0].velocity.y);check(std::abs(out-f.fighters[0].speed*def(Guy::Jackhammer).value("launchFactor"))<1,"by exactly the launch factor"); }
 { // The hard hat: nothing from above gets through; hits from the side or below do.
  Simulation h;h.setup={Guy::Jackhammer,Guy::Test,Guy::Test};h.setupSpeeds.clear();h.reset(4);h.start();for(auto& g:h.fighters){g.velocity={};g.speed=0;g.entering=false;g.stationary=true;}
  h.fighters[0].position=h.fighters[0].previous={400,550};h.fighters[1].position=h.fighters[1].previous={400,300};h.fighters[2].position=h.fighters[2].previous={400,650};
  check(!h.damage(0,100,h.fighters[1].team,false,1)&&h.fighters[0].hp==1000,"an attack from above is blocked by the hard hat");
  check(h.damage(0,100,h.fighters[1].team,false,2)&&h.fighters[0].hp==900,"an attack from below hurts");
  auto weather=duel(Guy::Weather,Guy::Jackhammer,{620,300});WeatherEvent hail;hail.owner=0;hail.kind=int(WeatherKind::Hail);hail.duration=3;weather.fighters[0].added.started=true;weather.fighters[0].added.cooldown=1000;weather.weatherEvents.push_back(hail);run(weather,3);check(weather.fighters[1].hp==1000,"hail, wind, heat and lightning come from above: she takes none"); }
 // --- Dr. Guy (vols 32 and 33) -------------------------------------------------------------------------------------------------
 { const auto& d=def(Guy::DrGuy);check(d.available&&d.value("syringeDamage")==125&&d.value("healAmount")==125&&d.value("syringeLength")==128&&d.value("stuckDamage")==65&&d.value("retrieveDelay")==.8,"Dr. Guy: syringe 125, size 128, a full syringe picked up heals 125, 65 every 2 s while it lies in a Guy, a new throw 0.8 s after a pickup");
  auto w=duel(Guy::DrGuy,Guy::Test,{620,300});run(w,.9);check(w.syringes.empty(),"no syringe before the first throw");run(w,.3);check(w.syringes.size()==1&&w.syringes[0].owner==0&&!w.syringes[0].filled,"the first syringe leaves at about 1.0 s and is empty");
  run(w,1.0);check(w.fighters[1].hp==875&&w.syringes.size()==1&&w.syringes[0].wall&&w.syringes[0].filled,"it stabs the first Guy it meets for 125, fills with green liquid and stays where it landed");
  run(w,1.6);check(w.fighters[1].hp==810,"a full syringe lying in a Guy hits it for 65 after 2 s, hp "+std::to_string(w.fighters[1].hp));run(w,8.0);check(w.syringes.size()==1,"he never has a second syringe out while the first one is");check(w.fighters[1].hp<810&&std::fmod(875-w.fighters[1].hp,65)<1e-6,"and it keeps hitting for 65");
  // Picking it up: a full syringe heals 125 (capped), an empty one heals nothing, and only then can he throw again, 0.8 s later.
  auto u=duel(Guy::DrGuy,Guy::Test,{620,300});run(u,1.7);check(u.syringes.size()==1&&u.syringes[0].filled,"a full syringe lies in the Guy");u.fighters[0].hp=500;u.fighters[0].position=u.fighters[0].previous={560,300};u.tick(step);check(u.fighters[0].hp==625&&u.syringes.empty(),"picking it up heals 125 and takes it");
  u.fighters[0].position=u.fighters[0].previous={300,300};run(u,.7);check(u.syringes.empty(),"he does not throw at once");run(u,.4);check(u.syringes.size()==1,"about 0.8 s after the pickup he throws again");
  Simulation e;e.setup={Guy::DrGuy,Guy::Test};e.setupSpeeds.clear();e.reset(5);e.start();for(auto& f:e.fighters){f.velocity={};f.speed=0;f.entering=false;f.stationary=true;}e.fighters[0].position=e.fighters[0].previous={500,300};e.fighters[1].position=e.fighters[1].previous={900,500};e.fighters[0].hp=500;e.fighters[0].added.started=true;e.fighters[0].added.cooldown=1e9;
  Syringe lying;lying.owner=0;lying.team=e.fighters[0].team;lying.position=lying.previous={850,300};lying.dir={1,0};lying.wall=true;e.syringes.push_back(lying);
  run(e,.1);check(e.fighters[0].hp==500&&e.syringes.size()==1,"a syringe out of his reach stays where it is and heals nobody");e.fighters[0].position=e.fighters[0].previous={840,300};e.tick(step);check(e.fighters[0].hp==500&&e.syringes.empty(),"an empty syringe is taken but heals nothing");
  auto full=lying;full.filled=true;full.timer=100;e.syringes.push_back(full);e.fighters[0].position=e.fighters[0].previous={840,300};e.fighters[0].hp=950;e.tick(step);check(e.fighters[0].hp<=e.fighters[0].maxHp&&e.fighters[0].hp>=950,"healing never exceeds his maximum HP");
  e.fighters[1].position=e.fighters[1].previous={900,300};e.fighters[0].position=e.fighters[0].previous={300,300};e.syringes.push_back(full);run(e,.2);check(e.syringes.size()==1&&e.fighters[1].hp==1000,"an enemy next to a lying syringe does not pick it up");
  // Switching: syringes go with their thrower.
  auto sw=duel(Guy::DrGuy,Guy::Test,{620,300});run(sw,1.3);check(!sw.syringes.empty(),"a syringe is in the air");sw.fighters[0].guy=Guy::Test;sw.tick(step);check(sw.syringes.empty(),"switching the thrower removes his syringes");
  auto dead=duel(Guy::DrGuy,Guy::Test,{620,300});run(dead,1.3);dead.fighters[0].hp=0;dead.tick(step);check(dead.syringes.empty(),"so does his defeat");
  auto rs=duel(Guy::DrGuy,Guy::Test,{620,300});run(rs,1.3);rs.reset(5);check(rs.syringes.empty(),"and a reset");
  Simulation a=duel(Guy::DrGuy,Guy::Test,{620,300}),b2=duel(Guy::DrGuy,Guy::Test,{620,300});run(a,6);run(b2,6);check(a.stateHash()==b2.stateHash(),"the same seed gives the same syringes");
  Simulation bal;bal.balanced=true;bal.setup={Guy::DrGuy,Guy::Test};bal.setupSpeeds.clear();bal.reset(2);check(bal.fighters[0].hp==1000,"Balanced uses the same numbers"); }
 // --- The Guy in Charge (Time Battle recording and vols 32 and 33) -------------------------------------------------------------
 { const auto& g=def(Guy::GuyInCharge);check(g.available&&g.value("caneDamage")==135&&g.value("rocketDamage")==112&&g.value("henchmanDamage")==50&&g.value("henchmanHp")==100&&g.value("firstAway")==4.3&&g.value("awaySeconds")==10&&g.value("henchmanDelay")==2,"cane 135, rocket 112, Henchmen 100 HP and 50 per hit; first away 4.3 s, away up to 10 s, Henchmen 2 s after he is gone");
  // Phase 0: the cane hits for 135 when an enemy is within reach, then waits caneInterval.
  auto w=duel(Guy::GuyInCharge,Guy::Test,{420,300});run(w,.1);check(w.fighters[1].hp==1000-135,"the cane hits for 135");run(w,.4);check(w.fighters[1].hp==1000-135,"and waits between hits");run(w,.4);check(w.fighters[1].hp==1000-270,"then hits again");
  // Session 101: he walks out through the left side, is away while three Henchmen walk in from the sides, and walks back in from the left side with the launcher.
  auto c=duel(Guy::GuyInCharge,Guy::Test,{900,300});c.fighters[1].hp=1e9;c.fighters[0].speed=300;run(c,g.value("firstAway")-.1);check(c.fighters[0].added.phase==0&&c.fighters[0].special.vanish<=0,"he is on the field for the first 4.3 s");
  run(c,.3);check(c.fighters[0].added.phase==3&&c.fighters[0].walk==1&&c.fighters[0].special.vanish<=0&&c.fighters[0].velocity.x<0,"then he walks out through the left side, still visible");
  for(int i=0;i<120*6&&c.fighters[0].added.phase==3;++i)c.tick(step);check(c.fighters[0].added.phase==1&&c.fighters[0].special.vanish>0&&!c.fighters[0].targetable(),"once he has walked out he is away (invisible, untargetable)");
  run(c,g.value("henchmanDelay")-.3);int henchmen=0;for(const auto& f:c.fighters)if(f.guy==Guy::Henchman&&f.alive()&&f.summoner==0)++henchmen;check(henchmen==0,"no Henchmen yet");
  for(int i=0;i<120&&henchmen<3;++i){c.tick(step);henchmen=0;for(const auto& f:c.fighters)if(f.guy==Guy::Henchman&&f.alive()&&f.summoner==0)++henchmen;}
  for(const auto& f:c.fighters)if(f.guy==Guy::Henchman&&f.alive()&&f.summoner==0)check(f.team==c.fighters[0].team&&f.maxHp==100&&f.walk==2&&(f.position.x<c.area.left||f.position.x>c.area.right),"a Henchman of his team with 100 HP, outside a side of the area, walking in");check(henchmen==3,"three Henchmen arrive");
  run(c,2.5);for(const auto& f:c.fighters)if(f.guy==Guy::Henchman&&f.alive()&&f.summoner==0)check(f.walk==0&&f.position.x>c.area.left&&f.position.x<c.area.right,"the Henchmen are inside the area after walking in");
  run(c,3.0);henchmen=0;for(const auto& f:c.fighters)if(f.guy==Guy::Henchman&&f.alive()&&f.summoner==0)++henchmen;check(henchmen==3&&c.fighters[0].added.phase==1,"the Henchmen stay while he is away (no 3 s limit any more)");
  for(int i=0;i<120*6&&c.fighters[0].added.phase==1;++i)c.tick(step);check(c.fighters[0].added.phase==4&&c.fighters[0].walk==2&&c.fighters[0].special.vanish<=0&&c.fighters[0].pose==1&&c.fighters[0].position.x<c.area.left,"after about 10 s he comes back, from outside the left side, with the launcher");
  bool leaving=false;for(const auto& f:c.fighters)if(f.guy==Guy::Henchman&&f.alive()&&f.summoner==0)leaving=leaving||f.walk==1;check(leaving,"and the Henchmen that are left walk out through a side");
  for(int i=0;i<120*5&&c.fighters[0].added.phase==4;++i)c.tick(step);check(c.fighters[0].added.phase==2&&c.fighters[0].position.x>c.area.left,"he is inside again, ready to fire");run(c,2.5);henchmen=0;for(const auto& f:c.fighters)if(f.guy==Guy::Henchman&&f.alive())++henchmen;check(henchmen==0,"the Henchmen have walked out");
  // He comes back earlier when all his Henchmen are gone.
  auto d2=duel(Guy::GuyInCharge,Guy::Test,{900,300});d2.fighters[1].hp=1e9;d2.fighters[0].speed=300;run(d2,g.value("firstAway")+.3);for(int i=0;i<120*6&&d2.fighters[0].added.phase==3;++i)d2.tick(step);run(d2,g.value("henchmanDelay")+.1);for(auto& f:d2.fighters)if(f.guy==Guy::Henchman&&f.summoner==0)f.hp=0;run(d2,.6);check(d2.fighters[0].added.phase==4,"he returns once his Henchmen are all defeated");
  // The volley: rockets 0.8 s apart, each exploding for 112 on the enemy.
  Simulation r=duel(Guy::GuyInCharge,Guy::Test,{420,300});r.fighters[1].hp=1e9;r.tick(step);r.fighters[1].hp=1e9;r.fighters[0].added.started=true;r.fighters[0].added.phase=2;r.fighters[0].added.target=0;r.fighters[0].added.timer=0;r.fighters[0].pose=1;
  const double start=r.fighters[1].hp;run(r,.3);check(!r.rockets.empty()||r.fighters[1].hp<start,"the first rocket flies");run(r,.5);double lost=start-r.fighters[1].hp;check(lost>=112&&std::fmod(lost,112)<1e-6,"a rocket explodes for 112, lost "+std::to_string(lost)+" rockets "+std::to_string(r.rockets.size())+" phase "+std::to_string(r.fighters[0].added.phase)+" target "+std::to_string(r.fighters[0].added.target));
  for(int i=0;i<120*8&&r.fighters[0].added.phase==2;++i)r.tick(step);lost=start-r.fighters[1].hp;check(std::abs(lost-4*112)<1e-6,"four rockets in a volley, 448 in all, got "+std::to_string(lost));check(r.fighters[0].added.phase==0&&r.fighters[0].pose==0,"then he puts the launcher away");
  check(r.rockets.empty()||std::all_of(r.rockets.begin(),r.rockets.end(),[](const Rocket& k){return k.exploded;}),"and no rocket is left flying");
  // Cleanup: switching or defeat removes his rockets and Henchmen; a reset leaves nothing.
  auto k=duel(Guy::GuyInCharge,Guy::Test,{900,300});k.fighters[1].hp=1e9;run(k,g.value("firstAway")+g.value("henchmanDelay")+4.0);k.fighters[0].hp=0;k.tick(step);check(std::none_of(k.fighters.begin(),k.fighters.end(),[](const Fighter& f){return f.guy==Guy::Henchman&&f.alive();}),"his defeat sends his Henchmen away");
  auto sw=duel(Guy::GuyInCharge,Guy::Test,{900,300});sw.fighters[1].hp=1e9;run(sw,g.value("firstAway")+.5);sw.fighters[0].guy=Guy::Test;sw.tick(step);check(sw.fighters[0].special.vanish<=0&&sw.fighters[0].targetable(),"switching him back to a normal Guy brings him back at once");
  auto rs=duel(Guy::GuyInCharge,Guy::Test,{900,300});run(rs,g.value("firstAway")+2);rs.reset(5);check(rs.rockets.empty()&&rs.fighters[0].special.vanish<=0,"a reset clears the state");
  Simulation x=duel(Guy::GuyInCharge,Guy::Test,{900,300}),y=duel(Guy::GuyInCharge,Guy::Test,{900,300});x.fighters[1].hp=y.fighters[1].hp=1e9;run(x,20);run(y,20);check(x.stateHash()==y.stateHash(),"the same seed gives the same fight"); }
  { bool seen[8]={};int kinds=0;for(int id=0;id<12;++id){const int look=henchmanLook(id);check(look>=0&&look<8,"a Henchman look is one of the eight frames");if(look>=0&&look<8&&!seen[look]){seen[look]=true;++kinds;}}check(kinds==8,"twelve Henchmen show all eight looks");check(roster[std::size_t(Guy::Henchman)].frames.size()==9,"the Henchman has eight looks and the punch arm (frame 8)"); }
  // Tennis Guy (Session 103): the series' racket swing sits alongside the projectile return: 50 to an enemy in reach, again every 0.55 s while it stays there.
  { const auto& tc=def(Guy::Tennis);check(tc.value("swingDamage")==50&&tc.value("swingInterval")==.55&&tc.value("swingTime")==.35&&tc.value("interval")==2.2,"Tennis Guy: swing 50 every 0.55 s while the enemy is in reach, the shot return keeps its 2.2 s");
   auto w=duel(Guy::Tennis,Guy::Test,{330,300});run(w,.1);check(w.fighters[1].hp==950&&w.fighters[0].swingTimer>0,"he swings at an enemy in reach for 50 and shows the swing pose");run(w,.4);check(w.fighters[0].swingTimer<=0,"the swing pose lasts 0.35 s");check(w.fighters[1].hp==950,"no second swing before 0.55 s");run(w,.2);check(w.fighters[1].hp==900,"the second swing about 0.55 s after the first");run(w,.6);check(w.fighters[1].hp==850,"and a third, one swing about every 0.55 s");
   auto far=duel(Guy::Tennis,Guy::Test,{900,300});run(far,3);check(far.fighters[1].hp==1000,"an enemy out of reach is not hit");
   auto mate=duel(Guy::Tennis,Guy::Test,{330,300});mate.fighters[1].team=mate.fighters[0].team;run(mate,.3);check(mate.fighters[1].hp==1000,"a teammate is never hit"); }
  // Variants (Session 104): Fly Swatter Guy is an electric Tennis Guy (92 per swing, a shock with sparks); Time Traveler Guy? is listed with nothing else changed.
  { check(variantsOf(Guy::Tennis).size()==1&&std::string(variantsOf(Guy::Tennis)[0].name)=="Fly Swatter Guy"&&variantsOf(Guy::Tennis)[0].sparks,"Tennis Guy has one variant, Fly Swatter Guy, with sparks");check(variantsOf(Guy::TimeTraveler).size()==1&&std::string(variantsOf(Guy::TimeTraveler)[0].name)=="Time Traveler Guy?","Time Traveler Guy has the variant Time Traveler Guy?");check(variantsOf(Guy::Drunk).empty(),"a Guy without a variant lists none");
   auto o=duel(Guy::Tennis,Guy::Test,{330,300});run(o,.1);check(o.fighters[1].hp==950&&o.fighters[1].shockTimer<=0,"the Original swings for 50 and shocks nobody");
   auto v=duel(Guy::Tennis,Guy::Test,{330,300});v.variantChoice[std::size_t(Guy::Tennis)]=1;run(v,.1);check(v.fighters[1].hp==908&&v.fighters[1].shockTimer>0,"the variant swings for 92 and the Guy it hits is shocked, hp "+std::to_string(v.fighters[1].hp));run(v,.4);check(v.fighters[1].shockTimer<=0,"the shock lasts a quarter of a second");
   v.variantChoice[std::size_t(Guy::Tennis)]=0;check(std::abs(v.guyValue(v.fighters[0],"swingDamage",0)-50)<1e-9,"without the variant the value is the Guy's own");
   // Session 107: the footage never shows a returned shot, so the variant has no parry; the base Guy keeps it (0.7.1).
   auto shot=[&](bool variant){auto w=duel(Guy::Tennis,Guy::Throw,{900,300});w.variantChoice[std::size_t(Guy::Tennis)]=variant?1:0;Projectile p;p.owner=1;p.team=w.fighters[1].team;p.position=p.previous={340,300};p.velocity={-840,0};p.damage=50;p.radius=15;return w.parry(p,w.fighters[0],{340,300});};
   check(!shot(true)&&shot(false),"Fly Swatter Guy returns no shot; Tennis Guy still does");check(v.guyValue(v.fighters[0],"parry",1)==1,"the base Guy's parry value is untouched");
   v.variantChoice[std::size_t(Guy::Tennis)]=1;check(v.guyValue(v.fighters[0],"parry",1)==0,"the variant's parry is off"); }
  // Session 110: Time Traveler Guy?: a visitor every 10 s with five clocks, the base Guy keeps his partner.
  { auto salvoWorld=[&](bool variant){auto w=duel(Guy::TimeTraveler,Guy::Test,{900,300});w.variantChoice[std::size_t(Guy::TimeTraveler)]=variant?1:0;return w;};
   auto w=salvoWorld(true);const double before=w.fighters[1].hp;std::size_t seen=w.fighters.size();double arrived=-1,gone=-1;double hpAtArrival=0;bool targetableWhileHere=true;
   for(int i=0;i<120*14;++i){w.tick(step);if(w.fighters.size()>seen&&arrived<0){arrived=w.elapsed;hpAtArrival=w.fighters.back().hp;targetableWhileHere=w.fighters.back().targetable();}if(arrived>=0&&gone<0&&w.fighters.size()>seen&&w.fighters.back().hp<=0)gone=w.elapsed;}
   check(arrived>2.4&&arrived<2.7,"the first visitor arrives after about 2.5 s");check(hpAtArrival==w.fighters[0].maxHp&&!targetableWhileHere,"it arrives at full health and cannot be fought");check(gone>arrived+1.0&&gone<arrived+1.4,"and is gone about a second later");
   auto d=salvoWorld(true);d.fighters[0].cooldown=1e9;d.fighters[0].speed=250;d.fighters[1].hp=d.fighters[1].maxHp=5000;for(int i=0;i<120*10;++i)d.tick(step);   /* the duel helper stops every Guy, so give him a walking speed: the clocks fly at 1.2 times it */check(std::abs((5000-d.fighters[1].hp)-440)<1e-6,"the first visitor's five clocks hit for 88 each, 440 together");
   const double firstArrival=arrived;auto e=salvoWorld(true);e.fighters[0].cooldown=1e9;e.fighters[1].hp=e.fighters[1].maxHp=9000;std::size_t n0=e.fighters.size();int arrivals=0;std::size_t last=n0;for(int i=0;i<120*24;++i){e.tick(step);if(e.fighters.size()>last){++arrivals;last=e.fighters.size();}}
   check(arrivals==3&&firstArrival>0,"visitors come about every 10 s (at 2.5, 12.5 and 22.5 s)");
   auto base=salvoWorld(false);std::size_t b0=base.fighters.size();bool partner=false;for(int i=0;i<120*9;++i){base.tick(step);if(base.fighters.size()>b0)partner=true;}check(partner&&base.fighters.back().special.futureSelf&&!base.fighters.back().special.visitor&&base.fighters.back().hp<=base.fighters.back().maxHp/2,"the base Guy still gets his injured partner, who stays");}
 // --- RC Car Guy -------------------------------------------------------------------------------------------------------------
 {auto w=duel(Guy::RCCar,Guy::Test,{620,300});run(w,.02);check(w.rcCars.size()==1&&w.rcCars[0].owner==0,"the car exists from the start of the fight");
  const auto& rc=def(Guy::RCCar);check(rc.value("ramMin")==30&&rc.value("ramMax")==120&&rc.value("honkDamage")==35,"ram 30 (slow) to 120 (top speed), honk 35");
  // It drives like a real car: it cannot turn while standing still, and it only ever moves along its own heading.
  auto d=duel(Guy::RCCar,Guy::Test,{500,520});const double heading0=0;d.tick(step);check(d.rcCars.size()==1&&std::abs(d.rcCars[0].heading-heading0)<1e-9,"a standing car does not turn");
  bool along=true;for(int i=0;i<120;++i){d.tick(step);const auto& car=d.rcCars[0];const Vec2 move=car.position-car.previous;const double side=std::abs(move.x*std::sin(car.heading)-move.y*std::cos(car.heading));if(side>1e-6)along=false;}check(along,"it only moves forwards or backwards along its heading (no sideways motion)");
  // Backwards: an enemy right behind it, so close that turning around is pointless.
  auto back=duel(Guy::RCCar,Guy::Test,{120,300});run(back,.4);check(back.rcCars.size()==1&&back.rcCars[0].speed<-20,"it drives backwards at an enemy right behind it");
  // Ram damage grows with speed: a long run-up hits for close to 120, a standing start for little more than 30.
  auto fast=duel(Guy::RCCar,Guy::Test,{900,300});fast.tick(step);fast.rcCars[0].honkCool=1e9;double fastHit=0;for(int i=0;i<120*3&&fastHit==0;++i){fast.tick(step);fastHit=1000-fast.fighters[1].hp;}
  check(fastHit>=100&&fastHit<=120+1e-9,"a ram at top speed deals about 120, got "+std::to_string(fastHit));
  auto slow=duel(Guy::RCCar,Guy::Test,{380,300});slow.tick(step);slow.rcCars[0].honkCool=1e9;double slowHit=0;for(int i=0;i<120*2&&slowHit==0;++i){slow.tick(step);slowHit=1000-slow.fighters[1].hp;}
  check(slowHit>=30&&slowHit<=60,"a ram from a standing start deals little more than 30, got "+std::to_string(slowHit));
  // The horn: 35 to every enemy close by, no matter the speed; not on the owner or his team.
  auto honk=duel(Guy::RCCar,Guy::Test,{520,300});run(honk,.3);honk.rcCars[0].honkCool=0;honk.rcCars[0].speed=0;const double before=honk.fighters[1].hp;honk.tick(step);check(before-honk.fighters[1].hp>=35&&honk.rcCars[0].honkFlash>0,"the horn deals 35");
  check(honk.fighters[0].hp==1000,"and never hurts the owner");
  auto far=duel(Guy::RCCar,Guy::Test,{900,300});run(far,.3);far.rcCars[0].honkCool=0;far.tick(step);check(far.fighters[1].hp==1000,"an enemy out of the horn's reach is not hurt by it");
  check(w.fighters[0].hp==1000,"the car does not hurt its own owner");
  // The measured behaviour (vol 64, 58.93 s to 58.97 s): the car goes in the same frame as its owner.
  check(def(Guy::RCCar).value("carLinger",-1)==0,"the measured linger is zero");
  { Simulation z;z.setup={Guy::RCCar,Guy::Test,Guy::Test};z.setupSpeeds.clear();z.reset(5);z.start();for(auto& f:z.fighters){f.velocity={};f.speed=0;f.entering=false;f.stationary=true;}z.fighters[2].position=z.fighters[2].previous={300,520};run(z,.5);check(z.rcCars.size()==1,"a car before the owner dies");z.fighters[0].hp=0;run(z,.02);check(z.rcCars.empty(),"the car is gone as soon as its owner is eliminated"); }
  // If a recording ever shows a linger, the mechanism holds the car for carLinger and then removes it.
  { Linger two(2.0);
  Simulation y;y.setup={Guy::RCCar,Guy::Test,Guy::Test};y.setupSpeeds.clear();y.reset(5);y.start();for(auto& f:y.fighters){f.velocity={};f.speed=0;f.entering=false;f.stationary=true;}y.fighters[0].position=y.fighters[0].previous={300,300};y.fighters[1].position=y.fighters[1].previous={620,300};y.fighters[2].position=y.fighters[2].previous={300,520};run(y,.5);y.fighters[0].hp=0;run(y,.1);check(y.rcCars.size()==1&&y.rcCars[0].orphan,"the car stays when its owner is eliminated");
  run(y,def(Guy::RCCar).value("carLinger")-.2);check(y.rcCars.size()==1,"and is still there just before the linger time ends");run(y,.4);check(y.rcCars.empty(),"then it is removed"); }
  auto mirror=duel(Guy::RCCar,Guy::RCCar,{620,300});run(mirror,.02);check(mirror.rcCars.size()==2&&mirror.rcCars[0].team!=mirror.rcCars[1].team,"a mirror match has one car per Guy");
  Simulation a=duel(Guy::RCCar,Guy::Test,{620,300}),b=duel(Guy::RCCar,Guy::Test,{620,300});run(a,2);run(b,2);check(a.stateHash()==b.stateHash(),"the same seed gives the same car path");}
 check(std::string(weatherCaption(0,0))=="Experts say Hailstorm"&&std::string(weatherCaption(2,1))=="Oh F***! Lightning!","the Breaking News captions are shared with the on-screen banner");
 // --- Weather Guy -------------------------------------------------------------------------------------------------------------
 {auto w=duel(Guy::Weather,Guy::Test,{620,300});const double first=def(Guy::Weather).value("firstEvent");int ticks=0;while(w.weatherEvents.empty()&&ticks<2000){w.tick(step);++ticks;}
  check(std::abs(ticks*step-first)<2*step,"the first weather report comes about 1.75 seconds into the fight");
  check(w.fighters[0].hp==1000&&w.fighters[1].hp==1000,"Weather Guy has no attack of his own");
  // Each event kind, started by hand, with the values from the spec.
  auto event=[&](WeatherKind kind){auto e=duel(Guy::Weather,Guy::Test,{620,300});e.tick(step);e.fighters[0].added.started=true;e.fighters[0].added.cooldown=1000;WeatherEvent ev;ev.owner=0;ev.kind=int(kind);ev.announce=def(Guy::Weather).value("announce");
   ev.duration=kind==WeatherKind::Hail?2.75:kind==WeatherKind::Wind?2.5:kind==WeatherKind::Heat?3:.5;e.weatherEvents.push_back(ev);return e;};
  {auto e=event(WeatherKind::Hail);run(e,1.9);check(e.fighters[1].hp==1000,"nothing happens during the announcement");run(e,3.0);const double lost=1000-e.fighters[1].hp;check(lost>=14*30&&lost<=16*30&&std::fmod(lost,30)<1e-9,"hail: about fifteen hits of 30");check(e.fighters[0].hp==1000,"hail does not hurt Weather Guy");}
  {auto e=event(WeatherKind::Heat);run(e,5.2);const double lost=1000-e.fighters[1].hp;check(lost>=14*25&&lost<=16*25&&std::fmod(lost,25)<1e-9,"heatwave: about fifteen ticks of 25");check(e.fighters[0].hp==1000,"the heatwave does not hurt Weather Guy");}
  {auto e=event(WeatherKind::Wind);run(e,5);check(e.fighters[1].hp==1000-2*def(Guy::Weather).value("windDamage"),"wind: two pulses of 65");}
  {auto e=event(WeatherKind::Lightning);run(e,3);const double a=1000-e.fighters[0].hp,b=1000-e.fighters[1].hp;check((a==300&&b==0)||(a==0&&b==300),"lightning strikes exactly one Guy for 300");}
  {auto e=event(WeatherKind::Hail);e.fighters[1].team=0;e.fighters[1].hp=1000;run(e,5);check(e.fighters[1].hp==1000,"hail spares Weather Guy's own team");}
  // Over many seconds the reports keep coming 5 to 8 seconds apart.
  Simulation c=duel(Guy::Weather,Guy::Dummy,{620,300});c.fighters[1].hp=1e9;std::vector<double> starts;for(int i=0;i<120*70;++i){c.tick(step);if(!c.weatherEvents.empty()&&c.weatherEvents.back().age<=step*1.01&&(starts.empty()||c.elapsed-starts.back()>1))starts.push_back(c.elapsed);}
  check(starts.size()>=6,"the reports keep coming");for(std::size_t i=1;i<starts.size();++i){const double gap=starts[i]-starts[i-1];check(gap>=5-2*step&&gap<=8+2*step,"reports are 5 to 8 seconds apart");}
  Simulation d1=duel(Guy::Weather,Guy::Test,{620,300}),d2=duel(Guy::Weather,Guy::Test,{620,300});run(d1,30);run(d2,30);check(d1.stateHash()==d2.stateHash(),"the same seed gives the same weather");}
  // --- Mouse Guy: a spear (Session 069; Session 111 adds the pole that always points at the enemy and the right-click menu) -----------------------------------------------------------
 {const auto& mouse=def(Guy::Mouse);const double stab=mouse.value("clickDamage");check(stab==65,"65 per stab");
  auto w=duel(Guy::Mouse,Guy::Test,{440,300});run(w,.05);check(w.fighters[0].added.phase==1&&w.fighters[1].hp==1000,"the spear is thrusting, the tip has not arrived yet");   // 0.05 s: with the lunge the tip arrives a little earlier than 0.1 s
  run(w,.45);check(w.fighters[1].hp==1000-stab,"a stab deals 65");{auto fl=duel(Guy::Mouse,Guy::Test,{440,300});int guard=0;while(fl.fighters[1].hp>=1000&&guard++<600)fl.tick(step);check(fl.fighters[1].hp<1000&&std::abs(fl.fighters[1].whiteFlash-mouse.value("flashSeconds"))<step*2,"the click is shown by a white flash of the Guy it hits");}
  run(w,3);const double total=1000-w.fighters[1].hp;check(std::fmod(total,stab)<1e-9&&total>=3*stab&&total<=5*stab,"about one stab per second afterwards");
  const double spearLength=mouse.value("spearLength")*162.4;check(std::abs(spearLength-1.2*162.4)<1e-9,"the spear is 1.2 Guy lengths long");
  auto far=duel(Guy::Mouse,Guy::Test,{300+spearLength+120,300});run(far,2);check(far.fighters[1].hp==1000&&far.fighters[0].added.phase==0,"an enemy beyond the spear is not stabbed");
  check(std::abs(length(far.fighters[0].added.point)-spearLength)<1.0&&far.fighters[0].added.point.x>0,"but the pole still points at him, at full length");
  auto near=duel(Guy::Mouse,Guy::Test,{300+spearLength-40,300});run(near,2);check(near.fighters[1].hp<1000,"an enemy within the spear is stabbed");
  {auto w2=duel(Guy::Mouse,Guy::Test,{300+spearLength-40,300});double longest=0,shortest=1e9;for(int i=0;i<240;++i){w2.tick(step);if(w2.fighters[0].added.phase!=0){const double l=length(w2.fighters[0].added.point);longest=std::max(longest,l);shortest=std::min(shortest,l);}}check(std::abs(longest-spearLength)<1.0&&std::abs(shortest-spearLength)<1.0,"every stab is the same fixed length");}
  // Movement (Session 111, from the series): with the natural movement he goes for his target while the spear is ready, keeps going through the thrust and moves back from it for the hold and the pull back;
  // about one click a second, and never from far away. A Guy that stands still (stationary) is not moved by the spear.
  {Simulation m;m.setup={Guy::Mouse,Guy::Test};m.setupSpeeds.clear();m.reset(5);m.start();auto& me=m.fighters[0];auto& en=m.fighters[1];for(auto& f:m.fighters)f.entering=false;
   en.velocity={};en.speed=0;en.stationary=true;me.position=me.previous={150,300};en.position=en.previous={620,300};me.speed=300;me.velocity={0,-300};me.cooldown=0;
   int clicks=0;int phasePrev=0;double dClick=0,dAfter=0,approachStart=length(en.position-me.position),dFirstClick=0;bool movedBack=false;double clickTime=0;
   for(int i=0;i<int(7/step);++i){m.tick(step);const double d=length(en.position-me.position);const int ph=me.added.phase;
    if(ph==2&&phasePrev==1){++clicks;dClick=d;clickTime=i*step;if(clicks==1)dFirstClick=d;}
    if(clicks>=1&&ph==0&&phasePrev==3&&!movedBack){dAfter=d;movedBack=true;}phasePrev=ph;}
   check(approachStart>400&&dFirstClick>0&&dFirstClick<=mouse.value("spearLength")*162.4+60,"he comes to the target before the first click: from "+std::to_string(approachStart)+" to "+std::to_string(dFirstClick));
   check(movedBack&&dAfter>dFirstClick+25,"and moves back from it after the click: "+std::to_string(dFirstClick)+" -> "+std::to_string(dAfter));
   check(clicks>=4&&clicks<=8,"about one click a second while he does it: "+std::to_string(clicks)+" in 7 s");(void)dClick;(void)clickTime;
   auto still=duel(Guy::Mouse,Guy::Test,{300+mouse.value("spearLength")*162.4-40,300});run(still,2);check(length(still.fighters[0].velocity)<1e-9,"a Guy that stands still is not moved by the spear");}
  // The right-click menu: it opens at the click that is a multiple of menuEvery, stays menuSeconds, hurts nobody.
  {auto m=duel(Guy::Mouse,Guy::Test,{300+spearLength-40,300});const int every=int(mouse.value("menuEvery"));bool opened=false;double seen=0;int clicksAtOpen=0;for(int i=0;i<1800&&!opened;++i){m.tick(step);if(m.fighters[0].added.menuTimer>0){opened=true;clicksAtOpen=m.fighters[0].added.clicks;}}
   check(opened&&clicksAtOpen%every==0,"the menu opens on every "+std::to_string(every)+"th click");
   check(std::abs(m.fighters[0].added.menuTimer-mouse.value("menuSeconds"))<.05,"and stays about menuSeconds");
   const double hpBefore=m.fighters[1].hp;const int clicks=m.fighters[0].added.clicks;for(int i=0;i<30;++i)m.tick(step);check(m.fighters[1].hp>=hpBefore-stab*double(m.fighters[0].added.clicks-clicks+1),"the menu itself does no damage");(void)seen;
   for(int i=0;i<600;++i)m.tick(step);check(m.fighters[0].added.menuTimer>=0,"the timer never goes below zero");}
  // The spear goes through every enemy on its line, once each, and spares the teammate.
  Simulation t;t.setup={Guy::Mouse,Guy::Test,Guy::Test,Guy::Test};t.setupSpeeds.clear();t.reset(5);t.start();for(auto& f:t.fighters){f.velocity={};f.speed=0;f.entering=false;f.stationary=true;}
  t.fighters[0].position=t.fighters[0].previous={300,300};t.fighters[1].position=t.fighters[1].previous={400,300};t.fighters[3].position=t.fighters[3].previous={520,300};t.fighters[2].position=t.fighters[2].previous={300,560};
  run(t,.8);check(t.fighters[1].hp==1000-stab&&t.fighters[3].hp==1000-stab,"one stab hurts both enemies on the line for 65 each, once: "+std::to_string(t.fighters[1].hp)+" "+std::to_string(t.fighters[3].hp)+" phase "+std::to_string(t.fighters[0].added.phase));check(t.fighters[2].hp==1000,"and not the teammate");}
 // Diagnostic (GF_MOUSE_DUMP=1): a free fight of Mouse Guy against Sentient Guy, position and velocity every 1/30 s, to compare with the series (Tools/SeriesAudit/arena_track.py).
 if(std::getenv("GF_MOUSE_DUMP")){for(unsigned seed:{5u,7u,11u}){Simulation d;d.setup={Guy::Mouse,Guy::Sentient};d.setupSpeeds.clear();d.reset(seed);d.start();std::printf("seed %u\n",seed);
   for(int i=0;i<30*14;++i){for(int k=0;k<4;++k)d.tick(step);const auto& m=d.fighters[0];const auto& e=d.fighters[1];std::printf("%.2f mouse %.1f %.1f v %.1f %.1f phase %d prog %.2f | enemy %.1f %.1f hp %.0f\n",(i+1)/30.0,m.position.x,m.position.y,m.velocity.x,m.velocity.y,m.added.phase,m.added.progress,e.position.x,e.position.y,e.hp);}}}
 // --- Hit shapes follow the picture size (Session 111): the roster "hitScale" scales the hit shape about the centre of the picture frame ----------------------------------------
 for(Guy g:{Guy::Knight,Guy::Fireworks,Guy::Guitar,Guy::Camera,Guy::Pirate,Guy::Jackhammer}){Simulation w;w.configure(0,g);const auto& f=w.fighters[0];const double k=def(g).value("hitScale");const auto base=baseActorShape(f);const auto a=bodyRect(base.bounds,f.position,base),b=actorBounds(f);
  check(k>1&&std::abs((b.right-b.left)/(a.right-a.left)-k)<1e-9&&std::abs((b.bottom-b.top)/(a.bottom-a.top)-k)<1e-9,std::string(def(g).name)+": the hit shape is the old one times hitScale");}
 // --- Whole roster: the new state is part of the state hash and every Guy is finite ------------------------------------------------
 for(Guy g:{Guy::RCCar,Guy::Weather,Guy::Mouse,Guy::Jackhammer})for(Guy other:{Guy::Test,Guy::Knight,Guy::Party1,Guy::Ghost,g}){Simulation s;s.packUnlocked=true;s.setup={g,other};s.setupSpeeds.clear();s.reset(11);s.start();auto t=s;run(s,20);run(t,20);
   check(s.stateHash()==t.stateHash(),"replay is deterministic");for(const auto& f:s.fighters)check(std::isfinite(f.hp)&&std::isfinite(f.position.x)&&std::isfinite(f.position.y),"finite state");}
 // --- The 40-slot team system: all slots filled with the added Guys, in relay and all-at-once modes ----------------------------------------
 for(Participation mode:{Participation::All,Participation::Relay})for(bool balancedMode:{false,true}){
  TeamMatchSetup t;t.teamCount=4;t.participation=mode;t.counts={10,10,10,10};const Guy cycle[]={Guy::RCCar,Guy::Weather,Guy::Mouse,Guy::Jackhammer};
  for(int team=0;team<4;++team)for(int slot=0;slot<10;++slot)t.slots[std::size_t(team)][std::size_t(slot)]=cycle[(team+slot)%4];
  Simulation w;w.balanced=balancedMode;check(w.configureTeams(t,77),"a 40-slot setup of added Guys is accepted");w.start();
  const std::size_t expected=mode==Participation::All?40:4;check(w.fighters.size()>=expected,"the expected number of fighters take part");
  Simulation twin=w;run(w,30);run(twin,30);check(w.stateHash()==twin.stateHash(),"the 40-slot match replays identically");
  for(const auto& f:w.fighters)check(std::isfinite(f.hp)&&std::isfinite(f.position.x)&&std::isfinite(f.position.y),"finite state in the 40-slot match");
  check(w.rcCars.size()<=40,"at most one live car per RC Car Guy");}
 // Saved slot picks use roster numbers: the new Guys are 45-50 and a stored pick of one of them is a valid Guy.
 for(int pick=45;pick<=50;++pick)check(static_cast<std::size_t>(pick)<roster.size()&&std::string(roster[std::size_t(pick)].name).size()>0,"saved picks 45-50 name the added Guys");
 // --- Resets clear cars and events ------------------------------------------------------------------------------------------------
 {auto w=duel(Guy::RCCar,Guy::Test,{620,300});run(w,.1);check(!w.rcCars.empty(),"there is a car to clear");clearRoundCombat(w);check(w.rcCars.empty()&&w.weatherEvents.empty(),"a new round clears cars and weather");}
 // --- Session 065: switching a Guy removes what it owned; the car spawns on its owner ------------------------------------------------
 { // Spawn: the car starts exactly where RC Car Guy is, and does not hurt or push its owner.
  auto w=duel(Guy::RCCar,Guy::Test,{620,300});w.tick(step);check(w.rcCars.size()==1&&length(w.rcCars[0].position-w.fighters[0].position)<1e-9,"the car spawns at RC Car Guy's position");
  run(w,3);check(w.fighters[0].hp==1000&&length(w.fighters[0].position-Vec2{300,300})<1e-9,"the car never hurts or pushes its own owner");
  // First-hit delay: a car spawned on top of an enemy waits carArm seconds, then hits.
  auto close=duel(Guy::RCCar,Guy::Test,{400,300});const double arm=def(Guy::RCCar).value("carArm",.25);run(close,arm-.02);check(close.fighters[1].hp==1000,"no hit during the arming delay, even though the car passes the enemy in that time");run(close,3);check(close.fighters[1].hp<1000,"the car hits once the delay is over");
  // The same holds for a car made after a round reset and after a relay swap-in (see below).
  auto again=duel(Guy::RCCar,Guy::Test,{620,300});run(again,.5);again.reset(5);again.start();again.tick(step);check(again.rcCars.size()==1&&length(again.rcCars[0].position-again.fighters[0].position)<1e-9,"the car spawns on its owner again after a reset");}
 { // Switch at every moment of the car's life: the car is gone at once, and the replay is identical.
  for(double moment:{0.0,.01,.3,.5,1.0,2.5,4.0}){auto w=duel(Guy::RCCar,Guy::Test,{620,300});run(w,moment);w.fighters[0].guy=Guy::Test;w.tick(step);check(w.rcCars.empty(),"switching the owner's Guy removes the car at once (t="+std::to_string(moment)+")");
   auto twin=duel(Guy::RCCar,Guy::Test,{620,300});run(twin,moment);twin.fighters[0].guy=Guy::Test;twin.tick(step);run(w,1);run(twin,1);check(w.stateHash()==twin.stateHash()&&w.rcCars.empty(),"and the replay is identical");}
  // After the owner dies the car lingers, but a switch during the linger still removes it.
  { Linger two(2.0);for(double wait:{0.0,.5,1.5}){auto w=duel(Guy::RCCar,Guy::Test,{620,300});run(w,.5);w.fighters[0].hp=0;run(w,.05);check(w.rcCars.size()==1&&w.rcCars[0].orphan,"the car stays when the owner dies");run(w,wait);w.fighters[0].guy=Guy::Test;w.tick(step);check(w.rcCars.empty(),"a switch during the linger removes it");} }
  // Mirror match: two cars, switch one owner, the other car is untouched.
  auto mirror=duel(Guy::RCCar,Guy::RCCar,{620,300});run(mirror,.5);check(mirror.rcCars.size()==2,"the mirror match has two cars");mirror.fighters[0].guy=Guy::Test;mirror.tick(step);check(mirror.rcCars.size()==1&&mirror.rcCars[0].owner==1,"only the switched owner's car is removed");
  // Both owners switched, and the lingering car of a dead owner in the mirror match.
  { Linger two(2.0);auto both=duel(Guy::RCCar,Guy::RCCar,{620,300});run(both,.5);both.fighters[0].hp=0;run(both,.05);check(both.rcCars.size()==1&&both.rcCars[0].owner==0&&both.rcCars[0].orphan,"when the match ends the winner's car goes and the dead owner's car lingers");run(both,def(Guy::RCCar).value("carLinger",2)+.1);check(both.rcCars.empty(),"after the linger no car is left"); }
  { auto both=duel(Guy::RCCar,Guy::RCCar,{620,300});run(both,.5);both.fighters[0].hp=0;run(both,.02);check(both.rcCars.empty(),"at the measured zero linger a finished mirror match leaves no car"); }
  // A reset clears cars and weather events even when nobody called clearRoundCombat.
  auto r=duel(Guy::RCCar,Guy::Test,{620,300});run(r,.5);WeatherEvent e;e.owner=0;r.weatherEvents.push_back(e);r.reset(5);check(r.rcCars.empty()&&r.weatherEvents.empty(),"Simulation::reset removes cars and weather events");
  // The state hash after a reset is the same as on a fresh simulation.
  auto fresh=[&](double dirty){Simulation x;x.setup={Guy::RCCar,Guy::Test};x.setupSpeeds.clear();x.reset(5);x.start();if(dirty>0){run(x,dirty);x.reset(5);x.start();}run(x,.5);return x.stateHash();};
  check(fresh(0)==fresh(1.3)&&fresh(0)==fresh(.2),"a reset leaves no hidden car state: the replay hashes match");
  // Match end: when the fight is over the car is gone.
  auto done=duel(Guy::RCCar,Guy::Test,{620,300});run(done,.5);done.fighters[1].hp=0;run(done,.2);done.tick(step);check(done.rcCars.empty(),"no car survives the end of a match");
  // Other owned state: weather events and Mouse Guy's cursor go too.
  auto weather=duel(Guy::Weather,Guy::Test,{620,300});run(weather,.1);WeatherEvent hail;hail.owner=0;hail.kind=int(WeatherKind::Hail);hail.duration=3;weather.weatherEvents.push_back(hail);weather.fighters[0].guy=Guy::Test;weather.tick(step);check(weather.weatherEvents.empty(),"a switched Weather Guy's event is removed");
  auto mouse=duel(Guy::Mouse,Guy::Test,{440,300});run(mouse,.2);check(mouse.fighters[0].added.phase!=0,"the cursor is out");mouse.fighters[0].guy=Guy::Jackhammer;mouse.tick(step);check(mouse.fighters[0].added.phase==0&&mouse.fighters[0].added.target==-1&&mouse.fighters[0].cooldown==0,"a switched Mouse Guy leaves no cursor state to the new Guy");}
 { Linger two(2.0); // Relay with a linger: the dead RC Car Guy's car lingers, then goes; the next RC Car Guy gets its own car on its own position.
  TeamMatchSetup t;t.teamCount=2;t.participation=Participation::Relay;t.counts={2,2,1,1};t.slots[0][0]=Guy::RCCar;t.slots[0][1]=Guy::RCCar;t.slots[1][0]=Guy::Test;t.slots[1][1]=Guy::Test;
  Simulation w;check(w.configureTeams(t,41),"a relay setup of two RC Car Guys is accepted");w.start();run(w,1);
  auto slot=[&](int team,int index){for(auto& f:w.fighters)if(f.team==team&&f.rosterSlot==index)return &f;return static_cast<Fighter*>(nullptr);};
  Fighter* first=slot(0,0);Fighter* second=slot(0,1);check(first&&second&&first->active&&!second->active,"only the first Guy of the team is on the field");check(w.rcCars.size()==1&&w.rcCars[0].owner==first->id,"one car, owned by the first Guy");
  first->hp=0;run(w,.05);check(second->active&&second->entering,"the next Guy steps in");check(w.rcCars.size()==1&&w.rcCars[0].orphan&&w.rcCars[0].owner==first->id,"the old car lingers on its own");
  run(w,def(Guy::RCCar).value("carLinger",2)+.2);for(const auto& car:w.rcCars)check(car.owner==second->id&&!car.orphan,"after the linger the old car is gone for good");
  check(std::none_of(w.rcCars.begin(),w.rcCars.end(),[&](const RcCar& c){return c.owner==first->id;}),"no car belongs to the dead Guy");
  check(w.rcCars.size()==1&&w.rcCars[0].owner==second->id,"the second RC Car Guy has exactly one car");
  // The new car began at its owner's position when it was made (entering Guys make theirs only once on the field).
  check(w.rcCars.size()==1&&w.rcCars[0].age>0,"and it is a fresh car");
  second->hp=0;run(w,def(Guy::RCCar).value("carLinger",2)+.3);check(std::none_of(w.rcCars.begin(),w.rcCars.end(),[&](const RcCar& c){return c.orphan;}),"no orphaned car stays after the last Guy is out");}
 { // Relay at the measured zero linger: the car goes with its owner and the next Guy gets its own at once.
  TeamMatchSetup t;t.teamCount=2;t.participation=Participation::Relay;t.counts={2,2,1,1};t.slots[0][0]=Guy::RCCar;t.slots[0][1]=Guy::RCCar;t.slots[1][0]=Guy::Test;t.slots[1][1]=Guy::Test;
  Simulation w;w.configureTeams(t,41);w.start();run(w,1);Fighter* first=nullptr;Fighter* second=nullptr;for(auto& f:w.fighters)if(f.team==0&&f.rosterSlot==0)first=&f;else if(f.team==0&&f.rosterSlot==1)second=&f;
  check(first&&second&&w.rcCars.size()==1,"one car on the field");first->hp=0;run(w,.02);check(std::none_of(w.rcCars.begin(),w.rcCars.end(),[&](const RcCar& c){return c.owner==first->id;}),"the dead Guy's car is gone at once");run(w,1.5);check(w.rcCars.size()==1&&w.rcCars[0].owner==second->id&&!w.rcCars[0].orphan,"the next Guy has exactly one car of its own"); }
 { // The six added Guys are original Guys, not mod Guys.
  for(int id=45;id<=50;++id)check(isOriginalGuy(id)&&!isModGuy(id),"Guys 45-50 are original Guys");check(isModGuy(51)&&!isOriginalGuy(51),"mod Guys start at 51");check(!isOriginalGuy(-1),"-1 is no Guy");
  GuyList list;const auto all=list.available(true,true,true);for(int id=45;id<=50;++id)check(std::find(list.custom.begin(),list.custom.end(),id)!=list.custom.end()&&(id<47||std::find(all.begin(),all.end(),id)!=all.end()),"the default Guy list holds Guys 45-50 as original Guys");}
 std::cout<<checks<<" added Guy checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"After "<<checks<<" checks: "<<e.what()<<'\n';return 1;}}
