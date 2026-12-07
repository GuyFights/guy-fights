#include "Gameplay/Simulation.hpp"
#include "Physics/ActorMasks.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
// Port of the 0.7.1 Computer Guy Type (game.js: aiTarget … advanceAiFireDecision). Positions are fighter centres;
// "width/height" are the fighter box (s.width/s.height in the web game).
namespace gf {
namespace {
constexpr double inf=std::numeric_limits<double>::infinity();
struct Box {double left,right,top,bottom;};
double boxW(const Fighter& f){return f.bodyWidth>0?f.bodyWidth:126.4;}
double boxH(const Fighter& f){return f.bodyHeight>0?f.bodyHeight:162.4;}
double health(const Fighter& f){return f.maxHp>0?std::clamp(f.hp/f.maxHp,0.0,1.0):1;}
bool segmentClear(Vec2 a,Vec2 b,const std::vector<Box>& walls){const double dx=b.x-a.x,dy=b.y-a.y;
 for(const auto& w:walls){double first=0,last=1;
  if(std::abs(dx)<1e-9){if(a.x<=w.left||a.x>=w.right)continue;}else{const double p=(w.left-a.x)/dx,q=(w.right-a.x)/dx;first=std::max(first,std::min(p,q));last=std::min(last,std::max(p,q));}
  if(std::abs(dy)<1e-9){if(a.y<=w.top||a.y>=w.bottom)continue;}else{const double p=(w.top-a.y)/dy,q=(w.bottom-a.y)/dy;first=std::max(first,std::min(p,q));last=std::min(last,std::max(p,q));}
  if(first<last-1e-6&&last>1e-6&&first<1-1e-6)return false;}
 return true;}
}
struct AiZone {Bounds b;terrain::Type type;double strength;};
struct AiGeometry {std::vector<AiZone> zones;std::vector<Box> walls;std::uint64_t key{};};
static AiGeometry aiGeometry(const Simulation& w,const Fighter& s){AiGeometry g;std::uint64_t key=1469598103934665603ULL;auto mix=[&](double v){key=(key^std::uint64_t(std::llround(v*1000)))*1099511628211ULL;};
 mix(w.area.right-w.area.left);mix(w.area.bottom-w.area.top);mix(boxW(s));mix(boxH(s));
 for(const auto& z:w.terrainSetup.zones){const auto b=terrain::bounds(z,w.area);g.zones.push_back({b,z.type,z.strength});mix(b.left);mix(b.top);mix(b.right);mix(b.bottom);mix(double(int(z.type)));mix(z.strength);if(g.zones.size()>=64)break;}
 for(const auto& z:g.zones)if(z.type==terrain::Type::Wall)g.walls.push_back({z.b.left-boxW(s)/2-5,z.b.right+boxW(s)/2+5,z.b.top-boxH(s)/2-5,z.b.bottom+boxH(s)/2+5});
 g.key=key;return g;}
bool Simulation::aiActive(const Fighter& f)const{return f.aiLevel>0&&f.alive()&&!definition(f.guy).dummy;}
const Fighter* Simulation::aiTarget(Fighter& s){auto& brain=s.ai;const auto& cfg=aiLevels[s.aiLevel];
 if(brain.target>=0&&brain.target<int(fighters.size())){const auto& old=fighters[std::size_t(brain.target)];if(old.targetable()&&old.team!=s.team&&brain.age<brain.targetRefresh)return &old;}
 const double priority=s.aiLevel==3?.28:s.aiLevel==2?.13:0;const auto geometry=aiGeometry(*this,s);const Fighter* best=nullptr;double bestScore=inf;
 for(const auto& t:fighters){if(!t.targetable()||t.team==s.team)continue;double score=length(t.position-s.position)*(1+(hpMode?health(t):1)*priority);if(t.id==brain.target)score*=.76;
  if(!segmentClear(s.position,t.position,geometry.walls))score+=std::min(area.right-area.left,area.bottom-area.top)*.2;if(s.guy==Guy::GuywithNoName&&std::abs(t.position.y-s.position.y)<boxH(t)*.4)score*=.8;
  if(score<bestScore){best=&t;bestScore=score;}}
 const int index=best?best->id:-1;if(brain.target!=index){brain.path.clear();brain.tacticUntil=0;}brain.target=index;brain.targetRefresh=brain.age+cfg.targetHold;return best;}
// Profile of a Guy's attack, used for spacing and risk (aiCombatProfile).
Simulation::AiProfile Simulation::aiProfile(const Fighter& s)const{AiProfile p;const auto& c=definition(s.guy);
 switch(s.guy){
  case Guy::Boxing:p={true,false,s.special.cooldown,.28*boxW(s)};break;
  case Guy::Party1:case Guy::Party2:case Guy::Party3:p={true,false,s.party.cooldown,definition(s.guy).value("range")*boxW(s)};break;
  case Guy::Ghost:p={true,false,0,0};break;
  case Guy::Football:p={true,false,s.encounter.cooldown,0};break;
  case Guy::Blind:p={true,false,s.next.cooldown,0};break;
  case Guy::Necromancer:case Guy::Priest:case Guy::Chess:p={false,true,s.next.cooldown,0,true};break;
  case Guy::Blacksmith:case Guy::Bowling:case Guy::Detective:case Guy::Megaphone:p={true,false,s.reference.cooldown,(s.guy==Guy::Bowling?3:s.guy==Guy::Blacksmith?c.value("readyRange",.5):0)*boxW(s)};break;
  case Guy::Shotgun:p={false,true,s.reference.cooldown,0};break;
  case Guy::Knight:case Guy::SuspiciousCactus:p={true,false,s.guy==Guy::Knight?s.preparation.swordCooldown:s.preparation.cooldown,.5*162.4/126.4*boxW(s)};break;
  case Guy::Pirate:case Guy::Camera:case Guy::Fireworks:case Guy::Guitar:p={false,true,s.preparation.cooldown,0,s.guy!=Guy::Pirate};break;
  case Guy::Tennis:case Guy::Gravity:p={false,false,s.guy==Guy::Tennis?s.parryCooldown:balanced?s.gravityCooldown:0,0};break;
  case Guy::GuywithNoName:case Guy::Sentient:case Guy::TrafficConductor:p={false,true,s.encounter.cooldown,0};break;
  default:if(c.interval>0)p={false,true,s.guy==Guy::Magician||s.guy==Guy::Dealer||s.guy==Guy::TimeTraveler||s.guy==Guy::PingPong?s.special.cooldown:s.cooldown,0};else p={s.attackDamage>0,false,0,std::max(boxW(s),boxH(s))*.2};}
 if(p.melee&&p.reach==0&&s.guy!=Guy::Ghost&&s.guy!=Guy::Blind)p.reach=std::max(boxW(s),boxH(s))*.2;p.ready=p.cooldown<=.12&&!(s.guy==Guy::Football&&s.encounter.phase!=0)&&!(isParty(s.guy)&&(s.party.act||s.party.guard>0||s.party.recovery>0));return p;}
double Simulation::aiProjectileSpeed(const Fighter& s)const{const auto& c=definition(s.guy);const double scale=boxH(s)/162.4;
 if(isReference(s.guy)||isPreparation(s.guy))return std::max(1.0,c.value("speed",500)*scale*s.timeScale);if(isNext(s.guy))return 520*scale*s.timeScale;return std::max(1.0,(c.speed>0?c.speed:840)*scale*s.timeScale);}
double Simulation::aiCombatRisk(const Fighter& s,const Fighter& target,Vec2 at,double time)const{
 if(s.aiLevel==1)return 0;const auto other=aiProfile(target),own=aiProfile(s);const Vec2 t=target.position+target.velocity*(time*.5);const double distance=length(at-t),body=(boxW(s)+boxW(target))*.5;double cost=0;
 const bool ownParry=s.guy==Guy::Tennis,ownGravity=s.guy==Guy::Gravity;
 if(other.melee&&other.ready&&((!own.melee&&!ownParry&&!ownGravity)||!own.ready)&&distance<body+other.reach+30)cost+=(1-distance/(body+other.reach+30))*7;
 if(target.guy==Guy::GuywithNoName&&(target.encounter.firing||other.cooldown<.25)&&std::abs(at.y-t.y)<std::max(22.0,boxH(target)*.32))cost+=5;
 if(target.guy==Guy::Gravity&&defensiveCounterplayEnabled()&&target.gravityCooldown<.3&&!own.ready)cost+=std::max(0.0,1-distance/std::max(1.0,area.right-area.left))*.8;
 if(target.guy==Guy::Tennis&&defensiveCounterplayEnabled()&&target.parryCooldown<=0&&own.melee&&distance<body+35)cost+=1.2;
 return cost;}
AiGoal Simulation::aiCombatGoal(Fighter& s,const Fighter& target){auto& brain=s.ai;const auto& cfg=aiLevels[s.aiLevel];const double width=area.right-area.left,height=area.bottom-area.top;
 const double prediction=cfg.horizon*.25*cfg.lead/s.timeScale;const Vec2 t{std::clamp(target.position.x+target.velocity.x*target.timeScale*prediction,area.left+boxW(target)/2,area.right-boxW(target)/2),std::clamp(target.position.y+target.velocity.y*target.timeScale*prediction,area.top+boxH(target)/2,area.bottom-boxH(target)/2)};
 const Vec2 d=t-s.position;const double distance=std::max(1e-9,length(d))>1e-9?length(d):1;const Vec2 u=d*(1/distance);const auto own=aiProfile(s),opponent=aiProfile(target);
 const double range=std::clamp(std::max((boxW(s)+boxW(target))*.62,std::min(width,height)*.32),45.0,std::min(width,height)*.6);AiGoal goal{t,own.melee?"melee":"ranged",range,1};
 if(!own.melee){double space=range;if(s.guy==Guy::Tennis||s.guy==Guy::Gravity)space=(boxW(s)+boxW(target))*.55;if(opponent.melee&&opponent.ready&&s.guy!=Guy::Tennis&&s.guy!=Guy::Gravity)space=std::max(space,(boxW(s)+boxW(target))*.55+opponent.reach+35);if(own.cooldown>.4)space*=1.18;
  if(s.guy==Guy::GuywithNoName){space=range*(s.encounter.cooldown>1?1.15:1);goal.kind="revolver";goal.point={t.x-(std::abs(d.x)>10?(d.x>0?1:-1):brain.side)*space,t.y-boxH(s)*.2};}
  else{const double strafe=distance<space*1.35?std::min(65.0,space*.28)*brain.side:0;goal.point={t.x-u.x*space-u.y*strafe,t.y-u.y*space+u.x*strafe};goal.pace=distance<space*1.25?.7:1;}}
 else if(distance>(boxW(s)+boxW(target))*1.5){goal.point.x-=u.y*brain.side*std::min(30.0,distance*.08);goal.point.y+=u.x*brain.side*std::min(30.0,distance*.08);}
 if(own.melee&&!own.ready&&distance<(boxW(s)+boxW(target))*1.2&&own.cooldown>.2)goal={{s.position.x-u.x*75-u.y*brain.side*40,s.position.y-u.y*75+u.x*brain.side*40},"recover",0,.8};
 if(s.guy==Guy::Football&&s.encounter.phase==0){goal.point=t-u*((boxW(s)+boxW(target))*.8);goal.kind="charge";}
 if(s.guy==Guy::Ghost){goal.point=t;goal.kind="melee";goal.pace=1;}
 if(target.guy==Guy::Football&&target.encounter.phase!=0&&(s.aiLevel!=1||target.encounter.phase==2)){const Vec2 aim=target.encounter.direction;const Vec2 r=s.position-t;const double along=r.x*aim.x+r.y*aim.y,across=r.x*-aim.y+r.y*aim.x;
  if(along>-boxW(s)&&std::abs(across)<(boxW(s)+boxW(target))*.7){const double side=across==0?brain.side:(across>0?1:-1);goal={{s.position.x-aim.y*side*120,s.position.y+aim.x*side*120},"evade",0,1};}}
 if(target.guy==Guy::GuywithNoName&&s.aiLevel!=1&&(target.encounter.firing||opponent.ready)&&std::abs(s.position.y-t.y)<boxH(target)*.3&&s.guy!=Guy::GuywithNoName)goal.point.y=t.y+brain.side*(boxH(target)*.6+boxH(s)*.2);
 if(own.cooldown>.6&&opponent.ranged&&s.aiLevel!=1){std::optional<Vec2> cover;double near=inf;for(const auto& z:terrainSetup.zones)if(z.type==terrain::Type::Shield){const auto b=terrain::bounds(z,area);const Vec2 c{(b.left+b.right)/2-u.x*((b.right-b.left)/2+boxW(s)/2+8),(b.top+b.bottom)/2-u.y*((b.bottom-b.top)/2+boxH(s)/2+8)};const double dd=length(c-s.position);if(dd<near){near=dd;cover=c;}}if(cover&&near<160)goal={*cover,"cover",0,1};}
 if(s.guy==Guy::Chef){int owned=0;const Projectile* blade=nullptr;double best=inf;for(const auto& p:projectiles)if(p.owner==s.id&&p.knife){++owned;if(p.stuck&&length(p.position-s.position)<best){best=length(p.position-s.position);blade=&p;}}if(owned>=2&&blade)goal={blade->position,"pickup",0,1};}
 if(hpMode&&health(s)<.35){std::optional<Vec2> heal;double best=inf;for(const auto& z:terrainSetup.zones)if(z.type==terrain::Type::Healing){const auto b=terrain::bounds(z,area);const Vec2 c{(b.left+b.right)/2,(b.top+b.bottom)/2};if(length(c-s.position)<best){best=length(c-s.position);heal=c;}}if(heal&&best<std::min(width,height)*.65)goal={*heal,"heal",0,1};}
 goal.point.x=std::clamp(goal.point.x,area.left+boxW(s)/2+8,area.right-boxW(s)/2-8);goal.point.y=std::clamp(goal.point.y,area.top+boxH(s)/2+8,area.bottom-boxH(s)/2-8);return goal;}
}
