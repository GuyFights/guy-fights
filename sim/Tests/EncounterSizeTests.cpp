#include "Gameplay/Simulation.hpp"
#include "Guys/EncounterLayout.hpp"
#include "Physics/ActorMasks.hpp"
#include <iostream>
#include <stdexcept>
#include <cmath>
using namespace gf;int main(){int checks=0;auto check=[&](bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);};auto near=[](double a,double b){return std::abs(a-b)<1e-6;};try{
struct CarSample{bool balanced,left;int variant;double height,x,y,vx,vy,radius,damage,width,length;};const CarSample cars[]={
{false,false,0,81.2,418.5,678,0,-750,50,200,100,220},
{false,false,1,81.2,418.5,678,0,-750,50,200,100,220},
{false,false,2,81.2,418.5,678,0,-750,50,200,100,220},
{false,true,0,81.2,139.5,-120,0,750,50,200,100,220},
{false,true,1,81.2,139.5,-120,0,750,50,200,100,220},
{false,true,2,81.2,139.5,-120,0,750,50,200,100,220},
{false,false,0,162.4,418.5,798,0,-1500,100,200,200,440},
{false,false,1,162.4,418.5,798,0,-1500,100,200,200,440},
{false,false,2,162.4,418.5,798,0,-1500,100,200,200,440},
{false,true,0,162.4,139.5,-240,0,1500,100,200,200,440},
{false,true,1,162.4,139.5,-240,0,1500,100,200,200,440},
{false,true,2,162.4,139.5,-240,0,1500,100,200,200,440},
{false,false,0,243.60000000000002,418.5,825.8399999999999,0,-2250,111.6,200,223.2,491.04},
{false,false,1,243.60000000000002,418.5,825.8399999999999,0,-2250,111.6,200,223.2,491.04},
{false,false,2,243.60000000000002,418.5,825.8399999999999,0,-2250,111.6,200,223.2,491.04},
{false,true,0,243.60000000000002,139.5,-267.84,0,2250,111.6,200,223.2,491.04},
{false,true,1,243.60000000000002,139.5,-267.84,0,2250,111.6,200,223.2,491.04},
{false,true,2,243.60000000000002,139.5,-267.84,0,2250,111.6,200,223.2,491.04},
{true,false,0,81.2,418.5,666,0,-585,45,170,90,198},
{true,false,1,81.2,418.5,666,0,-585,45,170,90,198},
{true,false,2,81.2,418.5,666,0,-585,45,170,90,198},
{true,true,0,81.2,139.5,-108,0,585,45,170,90,198},
{true,true,1,81.2,139.5,-108,0,585,45,170,90,198},
{true,true,2,81.2,139.5,-108,0,585,45,170,90,198},
{true,false,0,162.4,418.5,774,0,-1170,90,170,180,396},
{true,false,1,162.4,418.5,774,0,-1170,90,170,180,396},
{true,false,2,162.4,418.5,774,0,-1170,90,170,180,396},
{true,true,0,162.4,139.5,-216,0,1170,90,170,180,396},
{true,true,1,162.4,139.5,-216,0,1170,90,170,180,396},
{true,true,2,162.4,139.5,-216,0,1170,90,170,180,396},
{true,false,0,243.60000000000002,418.5,825.8399999999999,0,-1755,111.6,170,223.2,491.04},
{true,false,1,243.60000000000002,418.5,825.8399999999999,0,-1755,111.6,170,223.2,491.04},
{true,false,2,243.60000000000002,418.5,825.8399999999999,0,-1755,111.6,170,223.2,491.04},
{true,true,0,243.60000000000002,139.5,-267.84,0,1755,111.6,170,223.2,491.04},
{true,true,1,243.60000000000002,139.5,-267.84,0,1755,111.6,170,223.2,491.04},
{true,true,2,243.60000000000002,139.5,-267.84,0,1755,111.6,170,223.2,491.04},
};for(const auto& sample:cars){Simulation world;world.balanced=sample.balanced;world.setup={Guy::TrafficConductor,Guy::Test};world.reset();world.area={0,0,558,558};world.start();auto& f=world.fighters[0];f.bodyHeight=sample.height;f.encounter.pending=.001;f.encounter.cooldown=100;f.encounter.left=sample.left;f.encounter.car=sample.variant+1;world.encounterStep(f,.001,{});check(world.projectiles.size()==1,"Original car spawned");const auto& car=world.projectiles[0];check(near(car.position.x,sample.x)&&near(car.position.y,sample.y)&&near(car.radius,sample.radius),"Original size-dependent car origin and radius");check(near(car.velocity.x,sample.vx)&&near(car.velocity.y,sample.vy)&&near(car.damage,sample.damage),"Original car velocity and damage");check(near(car.renderWidth,sample.width)&&near(car.renderHeight,sample.length)&&car.visualVariant==sample.variant,"All car variants share source geometry");}

check(near(encounterLayout::footballDamage(63.2,81.2,250,225,0),250),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(63.2,81.2,250,225,100),249),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(63.2,81.2,250,225,500),221),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(63.2,81.2,250,225,900),200),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(126.4,162.4,250,225,0),250),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(126.4,162.4,250,225,100),250),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(126.4,162.4,250,225,500),226),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(126.4,162.4,250,225,900),200),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(189.60000000000002,243.60000000000002,250,225,0),250),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(189.60000000000002,243.60000000000002,250,225,100),250),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(189.60000000000002,243.60000000000002,250,225,500),232),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(189.60000000000002,243.60000000000002,250,225,900),204),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(63.2,81.2,250,126,0),140),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(63.2,81.2,250,126,100),139.44),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(63.2,81.2,250,126,500),123.76),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(63.2,81.2,250,126,900),112),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(126.4,162.4,250,126,0),140),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(126.4,162.4,250,126,100),140),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(126.4,162.4,250,126,500),126.56),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(126.4,162.4,250,126,900),112),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(189.60000000000002,243.60000000000002,250,126,0),140),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(189.60000000000002,243.60000000000002,250,126,100),140),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(189.60000000000002,243.60000000000002,250,126,500),129.92),"Original body-size-dependent Football damage");
check(near(encounterLayout::footballDamage(189.60000000000002,243.60000000000002,250,126,900),114.24),"Original body-size-dependent Football damage");
struct BlastSample{bool balanced;double width,height,hpOverride,damageOverride,hp,damage,self,target,size;};const BlastSample blasts[]={
{false,63.2,81.2,-1,-1,1000,1000,1000,1000,324.8},
{false,63.2,81.2,-1,321,1000,321,321,321,324.8},
{false,63.2,81.2,1600,-1,1600,1000,1000,1000,324.8},
{false,63.2,81.2,1600,321,1600,321,321,321,324.8},
{false,126.4,162.4,-1,-1,1000,1000,1000,1000,558},
{false,126.4,162.4,-1,321,1000,321,321,321,558},
{false,126.4,162.4,1600,-1,1600,1000,1000,1000,558},
{false,126.4,162.4,1600,321,1600,321,321,321,558},
{false,189.60000000000002,243.60000000000002,-1,-1,1000,1000,1000,1000,558},
{false,189.60000000000002,243.60000000000002,-1,321,1000,321,321,321,558},
{false,189.60000000000002,243.60000000000002,1600,-1,1600,1000,1000,1000,558},
{false,189.60000000000002,243.60000000000002,1600,321,1600,321,321,321,558},
{true,63.2,81.2,-1,-1,1350,630,200,630,324.8},
{true,63.2,81.2,-1,321,1350,321,200,321,324.8},
{true,63.2,81.2,1600,-1,1600,630,200,630,324.8},
{true,63.2,81.2,1600,321,1600,321,200,321,324.8},
{true,126.4,162.4,-1,-1,1350,630,200,630,558},
{true,126.4,162.4,-1,321,1350,321,200,321,558},
{true,126.4,162.4,1600,-1,1600,630,200,630,558},
{true,126.4,162.4,1600,321,1600,321,200,321,558},
{true,189.60000000000002,243.60000000000002,-1,-1,1350,630,200,630,558},
{true,189.60000000000002,243.60000000000002,-1,321,1350,321,200,321,558},
{true,189.60000000000002,243.60000000000002,1600,-1,1600,630,200,630,558},
{true,189.60000000000002,243.60000000000002,1600,321,1600,321,200,321,558},
};for(const auto& sample:blasts){TeamMatchSetup config;config.slots[0][0]=Guy::Exploding;config.slots[1][0]=Guy::Test;if(sample.hpOverride>=0)config.stats[0].hp=sample.hpOverride;if(sample.damageOverride>=0)config.stats[0].damage=sample.damageOverride;Simulation world;world.balanced=sample.balanced;world.configureTeams(config);world.start();auto& f=world.fighters[0];f.bodyWidth=sample.width;f.bodyHeight=sample.height;check(near(f.hp,sample.hp)&&near(f.attackDamage,sample.damage),"Original actual explosion starting stats and overrides");check(near(encounterLayout::blastSize(sample.width,sample.height,world.area),sample.size),"Original explosion effect container size");for(auto& actor:world.fighters)actor.hp=100000;f.encounter.bombArmed=true;f.encounter.remaining=.001;world.encounterStep(f,.001,{});check(near(100000-f.hp,sample.self)&&near(100000-world.fighters[1].hp,sample.target),"Original actual explosion self/enemy damage");check(f.encounter.blast&&!f.encounter.bombArmed&&f.encounter.bombSpent==!sample.balanced,"Original blast and rearming state");}

{Simulation world;world.area={0,0,558,558};terrain::Zone wall;wall.type=terrain::Type::Wall;wall.x=40;wall.y=30;wall.w=10;wall.h=30;world.terrainSetup.zones.push_back(wall);Projectile car;car.traffic=true;car.radius=10;car.position={100,100};check(near(std::min(1.0,world.terrainShieldTime(car,{0,500})),1),"Original elongated car wall stop");car.traffic=false;check(!std::isfinite(world.terrainShieldTime(car,{0,500})),"Ordinary projectiles still pass through walls");}
{Simulation world;world.area={0,0,558,558};terrain::Zone wall;wall.type=terrain::Type::Wall;wall.x=40;wall.y=30;wall.w=10;wall.h=30;world.terrainSetup.zones.push_back(wall);Projectile car;car.traffic=true;car.radius=10;car.position={100,100};check(near(std::min(1.0,world.terrainShieldTime(car,{500,0})),1),"Original elongated car wall stop");car.traffic=false;check(!std::isfinite(world.terrainShieldTime(car,{500,0})),"Ordinary projectiles still pass through walls");}
{Simulation world;world.area={0,0,558,558};terrain::Zone wall;wall.type=terrain::Type::Wall;wall.x=40;wall.y=30;wall.w=10;wall.h=30;world.terrainSetup.zones.push_back(wall);Projectile car;car.traffic=true;car.radius=10;car.position={100,100};check(near(std::min(1.0,world.terrainShieldTime(car,{500,500})),0.2264),"Original elongated car wall stop");car.traffic=false;check(!std::isfinite(world.terrainShieldTime(car,{500,500})),"Ordinary projectiles still pass through walls");}
{Simulation world;world.area={0,0,558,558};terrain::Zone wall;wall.type=terrain::Type::Wall;wall.x=40;wall.y=30;wall.w=10;wall.h=30;world.terrainSetup.zones.push_back(wall);Projectile car;car.traffic=true;car.radius=40;car.position={100,100};check(near(std::min(1.0,world.terrainShieldTime(car,{0,500})),1),"Original elongated car wall stop");car.traffic=false;check(!std::isfinite(world.terrainShieldTime(car,{0,500})),"Ordinary projectiles still pass through walls");}
{Simulation world;world.area={0,0,558,558};terrain::Zone wall;wall.type=terrain::Type::Wall;wall.x=40;wall.y=30;wall.w=10;wall.h=30;world.terrainSetup.zones.push_back(wall);Projectile car;car.traffic=true;car.radius=40;car.position={100,100};check(near(std::min(1.0,world.terrainShieldTime(car,{500,0})),0.16639999999999996),"Original elongated car wall stop");car.traffic=false;check(!std::isfinite(world.terrainShieldTime(car,{500,0})),"Ordinary projectiles still pass through walls");}
{Simulation world;world.area={0,0,558,558};terrain::Zone wall;wall.type=terrain::Type::Wall;wall.x=40;wall.y=30;wall.w=10;wall.h=30;world.terrainSetup.zones.push_back(wall);Projectile car;car.traffic=true;car.radius=40;car.position={100,100};check(near(std::min(1.0,world.terrainShieldTime(car,{500,500})),0.16639999999999996),"Original elongated car wall stop");car.traffic=false;check(!std::isfinite(world.terrainShieldTime(car,{500,500})),"Ordinary projectiles still pass through walls");}
{Simulation world;world.area={0,0,558,558};terrain::Zone wall;wall.type=terrain::Type::Wall;wall.x=40;wall.y=30;wall.w=10;wall.h=30;world.terrainSetup.zones.push_back(wall);Projectile car;car.traffic=true;car.radius=100;car.position={100,100};check(near(std::min(1.0,world.terrainShieldTime(car,{0,500})),1),"Original elongated car wall stop");car.traffic=false;check(!std::isfinite(world.terrainShieldTime(car,{0,500})),"Ordinary projectiles still pass through walls");}
{Simulation world;world.area={0,0,558,558};terrain::Zone wall;wall.type=terrain::Type::Wall;wall.x=40;wall.y=30;wall.w=10;wall.h=30;world.terrainSetup.zones.push_back(wall);Projectile car;car.traffic=true;car.radius=100;car.position={100,100};check(near(std::min(1.0,world.terrainShieldTime(car,{500,0})),0.046399999999999976),"Original elongated car wall stop");car.traffic=false;check(!std::isfinite(world.terrainShieldTime(car,{500,0})),"Ordinary projectiles still pass through walls");}
{Simulation world;world.area={0,0,558,558};terrain::Zone wall;wall.type=terrain::Type::Wall;wall.x=40;wall.y=30;wall.w=10;wall.h=30;world.terrainSetup.zones.push_back(wall);Projectile car;car.traffic=true;car.radius=100;car.position={100,100};check(near(std::min(1.0,world.terrainShieldTime(car,{500,500})),0.046399999999999976),"Original elongated car wall stop");car.traffic=false;check(!std::isfinite(world.terrainShieldTime(car,{500,500})),"Ordinary projectiles still pass through walls");}
struct RushSample{bool balanced;double width,height,dt,tw,th,x,y,remaining,damage;bool rushing;};const RushSample rushes[]={
{false,63.2,81.2,0.03,126.4,162.4,133,279,0.62,0,true},
{false,63.2,81.2,0.08,126.4,162.4,188,279,0.5700000000000001,0,true},
{false,63.2,81.2,0.15,126.4,162.4,265,279,0.5,0,true},
{false,126.4,162.4,0.03,126.4,162.4,133,279,0.62,0,true},
{false,126.4,162.4,0.08,126.4,162.4,188,279,0.5700000000000001,0,true},
{false,126.4,162.4,0.15,126.4,162.4,240.140625,279,0,244,false},
{false,189.60000000000002,243.60000000000002,0.03,126.4,162.4,133,279,0.62,0,true},
{false,189.60000000000002,243.60000000000002,0.08,126.4,162.4,188,279,0.5700000000000001,0,true},
{false,189.60000000000002,243.60000000000002,0.15,126.4,162.4,208.54062499999998,279,0,250,false},
{true,63.2,81.2,0.03,126.4,162.4,133,279,0.62,0,true},
{true,63.2,81.2,0.08,126.4,162.4,188,279,0.5700000000000001,0,true},
{true,63.2,81.2,0.15,126.4,162.4,265,279,0.5,0,true},
{true,126.4,162.4,0.03,126.4,162.4,133,279,0.62,0,true},
{true,126.4,162.4,0.08,126.4,162.4,188,279,0.5700000000000001,0,true},
{true,126.4,162.4,0.15,126.4,162.4,240.140625,279,0,136.63999999999942,false},
{true,189.60000000000002,243.60000000000002,0.03,126.4,162.4,133,279,0.62,0,true},
{true,189.60000000000002,243.60000000000002,0.08,126.4,162.4,188,279,0.5700000000000001,0,true},
{true,189.60000000000002,243.60000000000002,0.15,126.4,162.4,208.54062499999998,279,0,140,false},
};for(const auto& sample:rushes){Simulation world;world.setup={Guy::Football,Guy::Test};world.balanced=sample.balanced;world.reset();world.area={0,0,558,558};world.start();auto& f=world.fighters[0];auto& target=world.fighters[1];f.bodyWidth=sample.width;f.bodyHeight=sample.height;f.position=f.previous={100,279};target.position=target.previous={350,279};target.bodyWidth=sample.tw;target.bodyHeight=sample.th;f.hp=target.hp=100000;f.speed=250;f.encounter.phase=2;f.encounter.remaining=.65;f.encounter.distance=250;f.encounter.direction={1,0};f.velocity={1100,0};world.moveTerrain(f,sample.dt);world.encounterStep(f,sample.dt,{});check(near(f.position.x,sample.x)&&near(f.position.y,sample.y),"Original actual Football swept rush position");check(near(100000-target.hp,sample.damage),"Original actual Football rush hit damage");check((f.encounter.phase==2)==sample.rushing&&near(f.encounter.remaining,sample.remaining),"Original actual Football rush completion");}
std::cout<<checks<<" encounter size checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<checks<<": "<<e.what()<<'\n';return 1;}}
