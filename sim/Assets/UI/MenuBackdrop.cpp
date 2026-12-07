#include "UI/MenuBackdrop.hpp"
#include <algorithm>
#include <cmath>
namespace gf {
std::vector<Guy> menuGuyPool(bool cactusUnlocked,bool packUnlocked){
 (void)packUnlocked;   // a Guy pack's Guys are secret: never part of the pool
 std::vector<Guy> pool;
 for(int id=5;id<builtinGuyCount&&id<int(roster.size());++id){
  const auto& d=roster[std::size_t(id)];
  if(!d.available||d.dummy||d.summon||d.secret||!d.artFinal)continue;
  if(id==int(Guy::SuspiciousCactus)&&!cactusUnlocked)continue;
  pool.push_back(static_cast<Guy>(id));}
 return pool;}
int MenuBackdrop::target(BackdropLevel level){switch(level){case BackdropLevel::Off:return 0;case BackdropLevel::Few:return 4;case BackdropLevel::Normal:return 9;case BackdropLevel::Many:return 16;}return 9;}
std::size_t MenuBackdrop::drifting()const{return std::size_t(std::count_if(guys_.begin(),guys_.end(),[](const BackdropGuy& g){return !g.launched;}));}
std::size_t MenuBackdrop::launched()const{return std::size_t(std::count_if(guys_.begin(),guys_.end(),[](const BackdropGuy& g){return g.launched;}));}
// One Guy enters: a drifter from outside an edge (or already inside when the screen first fills), or a fast launch straight across.
void MenuBackdrop::spawn(bool launch,bool inside){
 if(pool_.empty())return;
 BackdropGuy g;g.guy=pool_[std::size_t(random_.below(int(pool_.size())))];g.launched=launch;g.bob=random_.range(0,6.28);
 const double base=std::min(width_,height_);
 g.size=launch?random_.range(.14,.22)*base:random_.range(.09,.30)*base;
 if(inside){g.position={random_.range(0,width_),random_.range(0,height_)};
  const double angle=random_.range(0,6.283185307179586),speed=random_.range(18,70)*(g.size/(base*.2));g.velocity={std::cos(angle)*speed,std::sin(angle)*speed};g.age=random_.range(0,20);}
 else{
  const int edge=random_.below(4);const double margin=g.size;
  const double speed=launch?random_.range(1000,1500):random_.range(18,70)*(.6+g.size/(base*.2)*.4);
  Vec2 from{},to{};
  if(edge==0){from={-margin,random_.range(0,height_)};to={width_+margin,random_.range(0,height_)};}
  else if(edge==1){from={width_+margin,random_.range(0,height_)};to={-margin,random_.range(0,height_)};}
  else if(edge==2){from={random_.range(0,width_),-margin};to={random_.range(0,width_),height_+margin};}
  else{from={random_.range(0,width_),height_+margin};to={random_.range(0,width_),-margin};}
  if(!launch){to=from+(to-from)*.5+Vec2{random_.range(-200,200),random_.range(-200,200)};}   // drifters wander in, not straight through
  Vec2 d=to-from;const double n=std::max(1.0,length(d));g.position=from;g.velocity=d*(speed/n);}
 if(launch)g.flash=.2;
 guys_.push_back(g);}
void MenuBackdrop::update(double dt,double canvasWidth,double canvasHeight,bool paused){
 width_=std::max(320.0,canvasWidth);height_=std::max(200.0,canvasHeight);
 if(paused||!(dt>0)||dt>1)return;
 const int want=target(level_);
 if(want==0||pool_.empty()){guys_.clear();primed_=false;return;}
 if(!primed_){primed_=true;for(int i=0;i<want;++i)spawn(false,true);launchClock_=random_.range(2,5);}
 for(auto& g:guys_){g.position=g.position+g.velocity*dt;g.age+=dt;g.flash=std::max(0.0,g.flash-dt);}
 // Gone once fully outside the canvas on the side they are heading away from.
 const double reach=1.6;
 std::erase_if(guys_,[&](const BackdropGuy& g){const double m=g.size*reach;return g.position.x<-m*2||g.position.x>width_+m*2||g.position.y<-m*2||g.position.y>height_+m*2;});
 if(int(drifting())>want)for(std::size_t i=0;i<guys_.size()&&int(drifting())>want+1;++i)if(!guys_[i].launched&&(guys_[i].position.x<-guys_[i].size||guys_[i].position.x>width_+guys_[i].size)){guys_.erase(guys_.begin()+std::ptrdiff_t(i));--i;}
 spawnClock_-=dt;if(int(drifting())<want&&spawnClock_<=0){spawn(false,false);spawnClock_=random_.range(.4,1.6);}
 // Occasional fast launches: about every 6 to 12 seconds on Normal, rarer on Few and more often on Many.
 const double rate=level_==BackdropLevel::Few?2.0:level_==BackdropLevel::Many?.6:1.0;
 launchClock_-=dt;if(launchClock_<=0&&launched()<2){spawn(true,false);launchClock_=random_.range(6,12)*rate;}
}
}
