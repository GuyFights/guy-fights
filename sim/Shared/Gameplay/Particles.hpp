#pragma once
#include "Core/Math.hpp"
#include <vector>
#include <algorithm>
#include <cmath>
namespace gf::fx {
enum class Kind {Smoke,Fire,Poison,Heal,Impact};
struct Settings {bool particles{true},hitParticles{true},shake{true};double density{100};int limit{300};};
struct Particle {Kind kind{};Vec2 position{},velocity{};bool rear{};int fighter{-1};double age{},life{},size{},gravity{};unsigned color{};};
struct State {
 Settings settings;std::vector<Particle> particles;double shakeRemaining{},shakePower{};
 template<class R> void emit(Kind kind,Vec2 point,bool rear,int fighter,R&& random){
  if(!settings.particles||(kind==Kind::Impact&&!settings.hitParticles)||int(particles.size())>=settings.limit)return;
  const bool smoke=kind==Kind::Smoke,fire=kind==Kind::Fire,impact=kind==Kind::Impact;
  // The source evaluates the fire color roll for every emitted kind.
  const unsigned fireColor=random()<.5?0xff8b25:0xffdf4b;
  const unsigned colors[]={0x6c6c75,fireColor,0xbb7beb,0x78ee9b,0xffe8a3};
  Particle p;p.kind=kind;p.position=point;p.rear=rear;p.fighter=fighter;p.life=smoke?1.5:fire?.65:impact?.32:.8;p.size=smoke?8+random()*8:impact?3:4+random()*3;p.velocity.x=(random()-.5)*(smoke?28:impact?240:45);p.velocity.y=smoke?-35-random()*20:impact?(random()-.5)*240:-35-random()*35;p.gravity=smoke?-12:impact?180:-10;p.color=colors[int(kind)];particles.push_back(p);
 }
 template<class R> void hit(Vec2 point,int fighter,double amount,bool running,R&& random){if(settings.shake&&running){shakeRemaining=std::max(shakeRemaining,.16);shakePower=std::min(7.0,2+amount/80);}const int count=int(std::floor(6*settings.density/100+.5));for(int i=0;i<count;++i)emit(Kind::Impact,point,false,fighter,random);}
 void advance(double dt){if(!std::isfinite(dt)||dt<=0)return;for(auto& p:particles){p.age+=dt;p.position=p.position+p.velocity*dt;p.velocity.y+=p.gravity*dt;}std::erase_if(particles,[](const auto& p){return p.age>=p.life;});}
 void sync(){if(!settings.particles)particles.clear();else if(!settings.hitParticles)std::erase_if(particles,[](const auto& p){return p.kind==Kind::Impact;});if(int(particles.size())>settings.limit)particles.resize(std::max(0,settings.limit));if(!settings.shake)shakeRemaining=0;}
 Vec2 offset(double time,bool running)const{if(!settings.shake||!running||shakeRemaining<=0)return {};const double k=shakePower*std::min(1.0,shakeRemaining/.16);return {std::sin(time*130)*k,std::cos(time*151)*k*.65};}
};
inline double opacity(const Particle& p){return std::max(0.0,1-p.age/p.life)*(p.kind==Kind::Smoke?.48:1);}
inline double radius(const Particle& p){const double t=p.age/p.life;return p.size*(p.kind==Kind::Smoke?1+t*2:1-t*.5);}
}
