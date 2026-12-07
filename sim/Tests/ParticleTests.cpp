#include "Gameplay/Simulation.hpp"
#include <iostream>
#include <stdexcept>
#include <cmath>
int main(){int checks=0;auto check=[&](bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);};auto near=[](double a,double b){return std::abs(a-b)<1e-8;};try{
{gf::fx::State state;int rolls=0;state.emit(static_cast<gf::fx::Kind>(0),{100,200},true,0,[&]{++rolls;return .25;});check(state.particles.size()==1,"Source particle emitted");const auto initial=state.particles[0];
check(near(initial.life,1.5),"Source smoke life");
check(near(initial.size,10),"Source smoke size");
check(near(initial.velocity.x,-7),"Source smoke velocity.x");
check(near(initial.velocity.y,-40),"Source smoke velocity.y");
check(near(initial.gravity,-12),"Source smoke gravity");
check(initial.color==0x6c6c75&&initial.rear==true&&initial.fighter==0,"Source particle style/owner");state.advance(.2);const auto after=state.particles[0];
check(near(after.position.x,98.6),"Source smoke integrated position.x");
check(near(after.position.y,192),"Source smoke integrated position.y");
check(near(after.velocity.y,-42.4),"Source smoke integrated velocity.y");
check(near(after.age,0.2),"Source smoke integrated age");
check(near(gf::fx::opacity(after),0.416),"Source fading opacity");check(near(gf::fx::radius(after),12.666666666666666),"Source changing radius");check(rolls==4,"Source random draw order/count");state.advance(2);check(state.particles.empty(),"Source particle expiration");}
{gf::fx::State state;int rolls=0;state.emit(static_cast<gf::fx::Kind>(1),{100,200},false,0,[&]{++rolls;return .25;});check(state.particles.size()==1,"Source particle emitted");const auto initial=state.particles[0];
check(near(initial.life,0.65),"Source fire life");
check(near(initial.size,4.75),"Source fire size");
check(near(initial.velocity.x,-11.25),"Source fire velocity.x");
check(near(initial.velocity.y,-43.75),"Source fire velocity.y");
check(near(initial.gravity,-10),"Source fire gravity");
check(initial.color==0xff8b25&&initial.rear==false&&initial.fighter==0,"Source particle style/owner");state.advance(.2);const auto after=state.particles[0];
check(near(after.position.x,97.75),"Source fire integrated position.x");
check(near(after.position.y,191.25),"Source fire integrated position.y");
check(near(after.velocity.y,-45.75),"Source fire integrated velocity.y");
check(near(after.age,0.2),"Source fire integrated age");
check(near(gf::fx::opacity(after),0.6923076923076923),"Source fading opacity");check(near(gf::fx::radius(after),4.019230769230769),"Source changing radius");check(rolls==4,"Source random draw order/count");state.advance(2);check(state.particles.empty(),"Source particle expiration");}
{gf::fx::State state;int rolls=0;state.emit(static_cast<gf::fx::Kind>(2),{100,200},false,0,[&]{++rolls;return .25;});check(state.particles.size()==1,"Source particle emitted");const auto initial=state.particles[0];
check(near(initial.life,0.8),"Source poison life");
check(near(initial.size,4.75),"Source poison size");
check(near(initial.velocity.x,-11.25),"Source poison velocity.x");
check(near(initial.velocity.y,-43.75),"Source poison velocity.y");
check(near(initial.gravity,-10),"Source poison gravity");
check(initial.color==0xbb7beb&&initial.rear==false&&initial.fighter==0,"Source particle style/owner");state.advance(.2);const auto after=state.particles[0];
check(near(after.position.x,97.75),"Source poison integrated position.x");
check(near(after.position.y,191.25),"Source poison integrated position.y");
check(near(after.velocity.y,-45.75),"Source poison integrated velocity.y");
check(near(after.age,0.2),"Source poison integrated age");
check(near(gf::fx::opacity(after),0.75),"Source fading opacity");check(near(gf::fx::radius(after),4.15625),"Source changing radius");check(rolls==4,"Source random draw order/count");state.advance(2);check(state.particles.empty(),"Source particle expiration");}
{gf::fx::State state;int rolls=0;state.emit(static_cast<gf::fx::Kind>(3),{100,200},false,0,[&]{++rolls;return .25;});check(state.particles.size()==1,"Source particle emitted");const auto initial=state.particles[0];
check(near(initial.life,0.8),"Source heal life");
check(near(initial.size,4.75),"Source heal size");
check(near(initial.velocity.x,-11.25),"Source heal velocity.x");
check(near(initial.velocity.y,-43.75),"Source heal velocity.y");
check(near(initial.gravity,-10),"Source heal gravity");
check(initial.color==0x78ee9b&&initial.rear==false&&initial.fighter==0,"Source particle style/owner");state.advance(.2);const auto after=state.particles[0];
check(near(after.position.x,97.75),"Source heal integrated position.x");
check(near(after.position.y,191.25),"Source heal integrated position.y");
check(near(after.velocity.y,-45.75),"Source heal integrated velocity.y");
check(near(after.age,0.2),"Source heal integrated age");
check(near(gf::fx::opacity(after),0.75),"Source fading opacity");check(near(gf::fx::radius(after),4.15625),"Source changing radius");check(rolls==4,"Source random draw order/count");state.advance(2);check(state.particles.empty(),"Source particle expiration");}
{gf::fx::State state;int rolls=0;state.emit(static_cast<gf::fx::Kind>(4),{100,200},false,0,[&]{++rolls;return .25;});check(state.particles.size()==1,"Source particle emitted");const auto initial=state.particles[0];
check(near(initial.life,0.32),"Source impact life");
check(near(initial.size,3),"Source impact size");
check(near(initial.velocity.x,-60),"Source impact velocity.x");
check(near(initial.velocity.y,-60),"Source impact velocity.y");
check(near(initial.gravity,180),"Source impact gravity");
check(initial.color==0xffe8a3&&initial.rear==false&&initial.fighter==0,"Source particle style/owner");state.advance(.2);const auto after=state.particles[0];
check(near(after.position.x,88),"Source impact integrated position.x");
check(near(after.position.y,188),"Source impact integrated position.y");
check(near(after.velocity.y,-24),"Source impact integrated velocity.y");
check(near(after.age,0.2),"Source impact integrated age");
check(near(gf::fx::opacity(after),0.375),"Source fading opacity");check(near(gf::fx::radius(after),2.0625),"Source changing radius");check(rolls==3,"Source random draw order/count");state.advance(2);check(state.particles.empty(),"Source particle expiration");}
{gf::fx::State state;auto random=[]{return .25;};state.settings.limit=2;for(int i=0;i<4;++i)state.emit(gf::fx::Kind::Heal,{},false,0,random);check(state.particles.size()==2,"Source particle cap");state.settings.particles=false;state.sync();check(state.particles.empty(),"Disabled particles clear immediately");state.settings.particles=true;state.settings.limit=300;state.settings.hitParticles=false;state.emit(gf::fx::Kind::Impact,{},false,0,random);check(state.particles.empty(),"Impact switch suppresses emission");state.settings.hitParticles=true;state.hit({100,200},2,400,true,random);check(state.particles.size()==6&&state.shakePower==7&&state.shakeRemaining==.16,"Source six impacts and capped shake");check(state.offset(0,true).x==0&&near(state.offset(0,true).y,4.55),"Source shake displacement");check(gf::length(state.offset(1,false))==0,"Stopped fight has no shake");state.settings.hitParticles=false;state.sync();check(state.particles.empty(),"Disabling hit particles removes existing impacts");}
{gf::Simulation world;world.setup={gf::Guy::Angry,gf::Guy::Dummy};world.reset();for(auto& f:world.fighters){f.position={300,300};f.velocity={};}world.start();world.fighters[0].hp=100;gf::terrain::Zone z;z.x=z.y=0;z.w=z.h=100;z.type=gf::terrain::Type::Lava;world.terrainSetup.zones={z};z.type=gf::terrain::Type::Poison;world.terrainSetup.zones.push_back(z);z.type=gf::terrain::Type::Healing;world.terrainSetup.zones.push_back(z);world.fighters[0].sleepRemaining=2;world.tick(.071);int kinds[5]{};for(const auto& p:world.visualEffects.particles)++kinds[int(p.kind)];check(kinds[0]==1&&kinds[1]==2&&kinds[2]==2&&kinds[3]==2,"Terrain emissions include sleeping Guy and Dummy; smoke behind Angry");const auto age=world.visualEffects.particles[0].age;world.togglePause();world.tick(.2);check(world.visualEffects.particles[0].age==age,"Pause freezes particles");world.togglePause();world.tick(.1);check(world.visualEffects.particles[0].age>age,"Running ages particles");world.reset();check(world.visualEffects.particles.empty()&&world.visualEffects.shakeRemaining==0,"Round reset clears particles and shake");}
{gf::Simulation a,b;a.reset(55);b.reset(55);a.visualEffects.settings.particles=false;a.start();b.start();a.damage(0,50,1);b.damage(0,50,1);for(int i=0;i<300;++i){a.tick(1.0/120);b.tick(1.0/120);}check(a.stateHash()==b.stateHash(),"Visual particle randomness does not alter gameplay randomness");check(!b.visualEffects.particles.empty()||b.visualEffects.shakePower>0,"Actual damage invokes visual effects");}
{gf::Simulation world;gf::TeamMatchSetup setup;setup.slots[0][0]=gf::Guy::Test;setup.slots[1][0]=gf::Guy::Dummy;world.configureTeams(setup);world.start();world.damage(0,2000,1);check(world.visualEffects.particles.size()==6,"Finishing hit emits before defeat processing");world.tick(.001);check(world.visualEffects.particles.empty(),"Defeat clears particles owned by eliminated Guy");}
{gf::Simulation world;world.setup={gf::Guy::NecromancerSkeleton,gf::Guy::Dummy};world.reset();world.start();world.damage(0,1,1);check(world.visualEffects.particles.empty()&&world.visualEffects.shakeRemaining==0,"Summoned Skeleton damage bypasses enhanced hit effects");}
{gf::Simulation world;gf::TeamMatchSetup setup;setup.slots[0][0]=gf::Guy::Throw;setup.slots[1][0]=gf::Guy::Dummy;world.configureTeams(setup);world.start();world.damage(1,10,0);world.fighters[0].hp=0;world.checkVictory();check(world.phase==gf::Phase::Finished&&!world.visualEffects.particles.empty(),"Surviving Dummy keeps its visual particles into winner focus");world.tick(.1);check(near(world.visualEffects.particles[0].age,.1),"Winner focus ages existing particles");world.togglePause();world.tick(.1);check(near(world.visualEffects.particles[0].age,.1),"Paused winner focus freezes particles");}
std::cout<<checks<<" arena particle checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<checks<<": "<<e.what()<<'\n';return 1;}}
