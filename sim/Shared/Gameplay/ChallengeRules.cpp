#include "Gameplay/Simulation.hpp"
#include "Gameplay/CombatReset.hpp"
#include "Physics/ActorMasks.hpp"
#include <algorithm>
#include <cmath>
// Live Challenge rules from story-challenges.js and challenges.js, applied only while `challenge` holds a session.
namespace gf {
namespace {
double rectDistance(const HitRect& b,Vec2 p){return dm::hypot(std::max({b.left-p.x,0.0,p.x-b.right}),std::max({b.top-p.y,0.0,p.y-b.bottom}));}
Fighter* hero(std::vector<Fighter>& fighters,const challenge::Definition& d){for(auto& f:fighters)if(f.team==0&&f.rosterSlot>=0&&f.guy==d.left)return &f;return nullptr;}
// The treasure respawns at random spots away from the hero, a fixed number of times so healing cannot be farmed.
// Layout walls: a treasure is never placed in or right beside one (a plain box has none, so its sequence is unchanged).
bool nearWall(const std::vector<terrain::Zone>& zones,Bounds area,Vec2 p){for(const auto& z:zones)if(z.block){const auto b=terrain::bounds(z,area);if(p.x>b.left-34&&p.x<b.right+34&&p.y>b.top-34&&p.y<b.bottom+34)return true;}return false;}
Vec2 placeTreasure(challenge::Live& c,Bounds area,Vec2 hero,const std::vector<terrain::Zone>& zones){const double m=challenge::Treasure::margin,w=area.right-area.left,h=area.bottom-area.top;Vec2 best{};double far=-1;for(int n=0;n<24;++n){const Vec2 p{area.left+m+c.random.unit()*std::max(1.0,w-m*2),area.top+m+c.random.unit()*std::max(1.0,h-m*2)};if(nearWall(zones,area,p))continue;const double d=length(p-hero);if(d>far){far=d;best=p;}if(d>=challenge::Treasure::minDistance)return p;}return best;}
}
bool Simulation::beginChallenge(const challenge::Definition& d,challenge::Tier tier,bool assist){
 const auto s=challenge::setup(d,tier,assist);if(!s)return false;challenge.emplace(d,733,tier,assist);mode=Mode::Game;balanced=false;
 if(!configureTeams(*s)){challenge.reset();return false;}return true;}
void Simulation::endChallenge(){challenge.reset();}
// manager.begin plus the story `start` hook: stats reset, duel placement, first treasure and the first wave.
void Simulation::challengeStart(){
 if(!challenge)return;auto& c=*challenge;c.started=true;c.time=0;c.stats={};Fighter* h=hero(fighters,*c.definition);if(!h)return;
 const double w=area.right-area.left,ht=area.bottom-area.top;
 if(const double pace=c.tuning().foeSpeed;pace!=1)for(auto& f:fighters)if(f.team==1&&f.rosterSlot>=0){f.speed*=pace;f.velocity=f.velocity*pace;}
 if(c.rule()==challenge::Rule::Honor)for(auto& f:fighters)if(f.team==1&&f.rosterSlot>=0){auto box=[](const Fighter& x){return x.bodyWidth>0?x.bodyWidth:126.4;};const double hw=box(*h);h->position=h->previous={area.left+w*.4,area.top+ht*.46};f.position=f.previous={h->position.x-hw/2+hw*.85+box(f)/2,h->position.y};break;}
 if(c.claimsLeft()>0)c.treasure=placeTreasure(c,area,h->position,terrainSetup.zones);
 if(c.tuning().waves)challengeWave();}
// activateWave: only the current group is present, entering from the right at 72% width.
void Simulation::challengeWave(){
 if(!challenge||!challenge->tuning().waves)return;auto& c=*challenge;const auto& rule=*c.tuning().waves;const int size=rule.size;std::vector<Fighter*> foes;for(auto& f:fighters)if(f.team==1&&f.rosterSlot>=0&&f.guy==Guy::Henchman)foes.push_back(&f);if(foes.empty())return;
 if(c.started&&c.time>0){bool cleared=true;for(int i=c.wave*size;i<std::min(int(foes.size()),(c.wave+1)*size);++i)cleared=cleared&&foes[i]->hp<=0;if(!cleared)return;if(c.wave>=rule.groups-1){completeChallenge(true);return;}++c.wave;}
 const double w=area.right-area.left,h=area.bottom-area.top;constexpr double rows[3][3]={{.5,.5,.5},{.30,.66,.5},{.30,.48,.66}};
 for(int i=0;i<int(foes.size());++i){auto& f=*foes[i];f.active=i>=c.wave*size&&i<(c.wave+1)*size;if(!f.active)continue;const int k=i-c.wave*size;f.entering=false;f.position=f.previous={area.left+w*(size==3&&k==1?.80:.72),area.top+h*rows[size-1][k]};f.velocity={-190*c.tuning().foeSpeed,(k%2?-80.0:80.0)*c.tuning().foeSpeed};}}
void Simulation::completeChallenge(bool won){if(!challenge||phase==Phase::Finished)return;winner=won?0:1;phase=Phase::Finished;clearRoundCombat(*this);}
// The story `tick` hook, run once per simulation step before movement.
void Simulation::challengeTick(double dt){
 if(!challenge||!challenge->started)return;auto& c=*challenge;c.time+=dt;c.stats.elapsed+=dt;Fighter* h=hero(fighters,*c.definition);if(!h)return;
 const double w=area.right-area.left,ht=area.bottom-area.top;
 if(const auto& rule=c.tuning().treasure;rule&&h->alive()){
  if(!c.treasure&&c.claims<rule->claims&&c.time>=c.nextTreasure)c.treasure=placeTreasure(c,area,h->position,terrainSetup.zones);
  if(c.treasure&&rectDistance(actorBounds(*h),*c.treasure)<=18){h->hp=std::min(h->maxHp,h->hp+rule->heal);++c.claims;c.treasure.reset();c.nextTreasure=c.time+rule->respawn;}}
 if(const auto& rule=c.tuning().blasts){
  if(c.time>=c.nextBlast){c.nextBlast+=rule->interval;const double r=std::min(w,ht)*rule->radius;c.blasts.push_back({{area.left+r+c.random.unit()*(w-r*2),area.top+r+c.random.unit()*(ht-r*2)},r,0,false});}
  for(auto& b:c.blasts){b.age+=dt;if(b.age>=rule->warning&&!b.hit){b.hit=true;for(auto& f:fighters)if(f.alive()&&rectDistance(actorBounds(f),b.point)<=b.radius)damage(f.id,rule->damage,-1);}}
  std::erase_if(c.blasts,[&](const auto& b){return b.age>=rule->warning+.55;});}
 if(c.tuning().waves&&h->alive())challengeWave();}
// The story `beforeDamage` hook. A Challenge is one Guy against one Guy (or one wave), so the attacking
// Guy is the source actor or else the only rostered fighter of the source team.
double Simulation::challengeScale(int sourceTeam,int sourceActor)const{
 if(!challenge||!challenge->started||sourceTeam<0)return 1;(void)sourceActor;const auto& c=*challenge;const auto& t=c.tuning();
 double scale=sourceTeam==0?t.heroPower:t.foePower;
 if(t.stress&&sourceTeam==1)scale*=challenge::stress(c.time,*t.stress);
 if(c.volume())scale*=t.volume->multiplier;
 return scale;}
}
