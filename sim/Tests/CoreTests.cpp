#include "Gameplay/Simulation.hpp"
#include "ReferenceConstants.hpp"
#include "Physics/Collision.hpp"
#include <iostream>
#include <stdexcept>
#include <cmath>
#include <limits>
using namespace gf;
int checks=0;void require(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
int main(){try{
 require(ThrowRules::interval==reference::throwInterval&&ThrowRules::damage==reference::throwDamage&&ThrowRules::projectileSpeed==reference::projectileSpeed&&ThrowRules::projectileSize==reference::projectileSize,"0.7.1 captured throw constants");
 FixedStep a,b;Simulation x,y;x.start();y.start();for(int i=0;i<600;++i)a.advance(1.0/60,[&](double dt){x.tick(dt);});for(int i=0;i<1440;++i)b.advance(1.0/144,[&](double dt){y.tick(dt);});require(x.ticks==1200,"120Hz count");require(x.stateHash()==y.stateHash(),"render-rate-independent replay");
 FixedStep c;int n=0;c.advance(-1,[&](double){++n;});c.advance(std::numeric_limits<double>::quiet_NaN(),[&](double){++n;});require(n==0,"reject invalid frame time");c.advance(8,[&](double){++n;});require(n==30,"bounded catch-up");
 require(sweptCircle({0,0},{1000,0},{500,0},1).has_value(),"fast projectile collision");require(!sweptCircle({0,0},{1000,0},{500,10},1),"projectile miss");require(sweptCircle({0,0},{0,0},{0,0},1).value()==0,"overlap detection");
 Vec2 p{0,0},v{-5,-6};bounce(p,v,Bounds{},42);require(p.x==102&&p.y==252&&v.x>0&&v.y>0,"wall clamp and bounce");
 Simulation w;require(!w.damage(0,10,0),"no friendly damage");require(!w.damage(0,-10,1),"reject negative damage");require(!w.damage(99,10,1),"reject invalid target");require(w.damage(0,2000,1)&&w.fighters[0].hp==0,"health clamps at zero");w.checkVictory();require(w.phase==Phase::Finished&&w.winner==1,"victory");w.reset();w.start();w.togglePause();const auto before=w.stateHash();w.tick(1.0/120);require(w.stateHash()==before,"pause freezes simulation");w.reset();require(w.phase==Phase::Prep&&w.hits==0&&w.projectiles.empty(),"reset clears match");
 Simulation z;z.start();z.tick(1.0/120);require(z.fighters[0].shotsFired==1&&z.fighters[1].shotsFired==1,"original ready-at-start throws");require(z.projectiles.size()==2,"two opening throws");require(std::abs(length(z.projectiles[0].velocity)-840)<1e-8,"baseline projectile speed");require(z.projectiles[0].damage==10&&z.projectiles[0].radius==15,"baseline damage and size");for(int i=0;i<119;++i)z.tick(1.0/120);require(z.fighters[0].shotsFired==1,"no early repeat throw");z.tick(1.0/120);require(z.fighters[0].shotsFired==2,"one-second repeated throw");

 z.reset();z.mode=Mode::Game;z.start();z.tick(1.0/120,{{1,1},false});require(std::abs(length(z.fighters[0].velocity)-z.fighters[0].speed)<1e-8,"normalized player input");
 std::cout<<"PASS "<<checks<<" foundation checks\n";return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
