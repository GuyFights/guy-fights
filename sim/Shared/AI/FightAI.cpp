#include "Gameplay/Simulation.hpp"
#include "Physics/ActorMasks.hpp"
#include "AI/Knowledge.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
// The Fight Computer. Each Computer Guy of a Fight match thinks here: it learns the Area before the fight (navigation, zones), knows how
// each Guy fights (data in Assets/GuyAI (levels.json and one file per Guy)), picks a target and a place to stand, dodges, retreats and decides when to attack.
// It sees only what a player sees (positions and velocities a reaction time ago, shots in the air), reads no random numbers of the match and
// is as fast as any Guy: it only ever chooses a direction for its own natural speed.
namespace gf {
namespace {
constexpr double tau=6.283185307179586;
double bodyW(const Fighter& f){return f.bodyWidth>0?f.bodyWidth:126.4;}
double bodyH(const Fighter& f){return f.bodyHeight>0?f.bodyHeight:162.4;}
double healthOf(const Fighter& f,bool hpMode){return hpMode&&f.maxHp>0?std::clamp(f.hp/f.maxHp,0.0,1.0):1;}
Vec2 rotated(Vec2 v,double angle){const double c=dm::cos(angle),s=dm::sin(angle);return {v.x*c-v.y*s,v.x*s+v.y*c};}
}
bool Simulation::smartActive(const Fighter& f)const{return f.smartLevel>0&&f.alive()&&!definition(f.guy).dummy;}
const nav::Map* Simulation::smartMap(const Fighter& f){
 const auto shape=actorShape(f);const double hw=shape.width/2,hh=shape.height/2;
 const auto key=nav::Map::keyFor(terrainSetup.zones,area,hw,hh);
 auto it=navCache.find(key);if(it==navCache.end())it=navCache.emplace(key,std::make_shared<const nav::Map>(terrainSetup.zones,area,hw,hh)).first;
 return it->second.get();}
// Called when a match starts: the maps are learned before the first tick, and every brain starts from fresh fixed rolls.
void Simulation::smartPrepare(){
 smartHistory.clear();smartAny=false;
 for(auto& f:fighters){if(f.smartLevel<=0)continue;smartAny=true;f.smart=SmartBrain{};for(auto& m:f.smart.mind)m=smartRandom_.unit();f.smart.replanAt=double(f.id)*.037;f.smart.side=smartRandom_.unit()<.5?1:-1;f.smart.anchor=f.position;smartMap(f);}}
void Simulation::smartObserve(){
 if(!smartAny||ticks%4!=0)return;Snap snap;snap.time=elapsed;snap.pos.reserve(fighters.size());snap.vel.reserve(fighters.size());for(const auto& f:fighters){snap.pos.push_back(f.position);snap.vel.push_back(f.velocity);}
 smartHistory.push_back(std::move(snap));while(smartHistory.size()>48)smartHistory.pop_front();}
// Where a Guy was `delay` seconds ago (what a player reacting to it would be looking at).
Vec2 Simulation::smartSeen(int id,double delay,Vec2* velocity)const{
 if(id>=0&&std::size_t(id)<fighters.size()){
  for(auto it=smartHistory.rbegin();it!=smartHistory.rend();++it){if(it->time<=elapsed-delay&&std::size_t(id)<it->pos.size()){if(velocity)*velocity=it->vel[std::size_t(id)];return it->pos[std::size_t(id)];}}
  if(velocity)*velocity=fighters[std::size_t(id)].velocity;return fighters[std::size_t(id)].position;}
 return {};}
void Simulation::smartMovement(Fighter& f,double dt){
 auto& b=f.smart;const auto& lv=ai::level(f.smartLevel);const auto& mine=ai::profileFor(f.guy);const nav::Map& map=*smartMap(f);
 b.age+=dt;b.fire=false;
 {double sum=0;for(const auto& t:fighters)if(t.alive())sum+=t.hp+t.percent*1000;if(std::abs(sum-b.hpSum)>1e-6){b.hpSum=sum;b.quiet=0;b.pushing=false;}else{b.quiet+=dt;if(b.quiet>9)b.pushing=true;}}const double bw=bodyW(f),bh=bodyH(f),cell=nav::Map::cellSize,areaMin=std::min(area.right-area.left,area.bottom-area.top);
 std::vector<const Fighter*> enemies,allies;for(const auto& t:fighters){if(t.id==f.id||!t.targetable())continue;(t.team==f.team?allies:enemies).push_back(&t);}
 auto knows=[&](int i){return b.mind[std::size_t(i)]<lv.knowledge;};
 const Vec2 me=f.position;const int myCell=map.nearestWalkable(map.cellAt(me));
 // What the data rules can ask about: stats come from the Guy's own game data, so a later change to a Guy is followed by its rules.
 auto lead=[&]{double t=0;for(const auto& k:mine.leadFrom){bool ok=false;const double v=ai::stat(f.guy,k,&ok);if(ok)t+=v;}return t>0?t:.4;};
 auto strikeRange=[&]()->double{if(mine.rangeFrom.empty())return 0;double v=1;for(const auto& k:mine.rangeFrom){bool ok=false;double x=ai::stat(f.guy,k,&ok);if(!ok)return 0;if(k=="speed")x=f.speed;v*=x;}return v*mine.rangeFactor;};
 auto condition=[&](const std::string& name,const Fighter& target,Vec2 tp,Vec2 tv,double dist)->bool{
  const auto& theirs=ai::profileFor(target.guy);
  if(name=="always")return true;
  if(name=="ready")return aiProfile(f).ready;if(name=="waiting")return !aiProfile(f).ready;
  if(name=="armed")return f.encounter.bombArmed;if(name=="unarmed")return !f.encounter.bombArmed;
  if(name=="lowHealth")return hpMode&&healthOf(f,hpMode)<lv.retreat;
  if(name=="enemyShooter")return theirs.shooter();if(name=="enemyMelee")return theirs.melee();
  if(name=="clear")return map.shotClear(me,tp,16);
  if(name=="inStrikeRange"){const double r=strikeRange();return dist<=(r>0?r:std::max(mine.range*1.7,5.5)*bw);}
  if(name=="steady"){Vec2 old{};smartSeen(target.id,lv.reaction*.5+.35,&old);const double now=length(tv),before=length(old);bool same;
   if(now<12&&before<12)same=true;else if(now<12||before<12)same=false;else same=dot(tv,old)/(now*before)>dm::cos(.35)&&now/before>.75&&now/before<1.33;
   const Vec2 predicted=tp+tv*lead();const bool inside=predicted.x>area.left+bw*.3&&predicted.x<area.right-bw*.3&&predicted.y>area.top+bw*.3&&predicted.y<area.bottom-bw*.3;
   return same&&inside&&map.shotClear(tp,predicted,10);}
  return false;};
 auto all=[&](const std::vector<std::string>& when,const Fighter& target,Vec2 tp,Vec2 tv,double dist){for(const auto& c:when)if(!condition(c,target,tp,tv,dist))return false;return true;};
 if(enemies.empty()){b.heading={};f.velocity={};return;}
 if(lv.zones>=1&&map.harm[std::size_t(map.cellAt(me))]>0){++b.selfHarmCells;if(b.replanAt>b.age+.05)b.replanAt=b.age;}
 // ---- Planning: a route field from here, a target, and the best place to stand --------------------------------------------------------------
 if(b.age>=b.replanAt){
  b.replanAt=b.age+lv.replan;b.field=map.search(myCell,lv.zones);++b.replans;
  const Fighter* best=nullptr;double bestScore=1e30;
  for(const auto* e:enemies){const int c=map.nearestWalkable(map.cellAt(e->position));double travel=b.field.cost[std::size_t(c)];if(!std::isfinite(travel))travel=length(e->position-me)*3+2000;
   double score=travel/(bw*3)+healthOf(*e,hpMode)*1.5*lv.knowledge;if(e->id==b.target)score-=.8;
   for(const auto* a:allies)if(a->smart.target==e->id)score-=1.2*lv.focus;
   if(mine.shooter()&&ai::profileFor(e->guy).parries&&knows(0))score+=1.0*lv.knowledge;
   if(score<bestScore){bestScore=score;best=e;}}
  if(b.target!=best->id){b.target=best->id;b.seenSince=-1;}
  const Fighter& tgt=*best;const auto& theirs=ai::profileFor(tgt.guy);Vec2 tv{};const Vec2 tp=smartSeen(tgt.id,lv.reaction*.5,&tv);
  const double tw=bodyW(tgt),contact=(bw+tw)/2,health=healthOf(f,hpMode);bool retreating=hpMode&&health<lv.retreat;bool hold=false,align=false;
  double want;if(mine.melee())want=contact*.9;else if(mine.role=="counter")want=contact+mine.reach*bw*.8;else want=(mine.range>0?mine.range:4.5)*bw;
  if(!mine.melee())want=std::min(want,areaMin*.55);
  if(b.pushing){if(mine.melee()||mine.role=="counter")want=contact*.8;else want=std::min(want,contact+bw*1.2);}
  if(mine.style=="kite"&&!b.pushing&&theirs.melee()&&lv.knowledge>.3)want=std::max(want,contact+theirs.reach*tw+bw*.8+60);
 // The Guy's own rules (data): the first move whose conditions hold decides where to stand. Only the share of Guys that "know" them at this level use them.
  b.rule=-1;b.aligning=false;
  if(!mine.moves.empty()&&knows(1)){for(std::size_t i=0;i<mine.moves.size();++i){const auto& m=mine.moves[i];if(!all(m.when,tgt,tp,tv,length(tp-me)))continue;b.rule=int(i);
    if(m.act=="approach")want=contact*.9;else if(m.act=="flee"){retreating=true;want=std::max(want,areaMin*.5);}else if(m.act=="keepRange"){const double r=strikeRange();want=m.range>0?m.range*bw:(r>0?r*.75:want);}else if(m.act=="hold")hold=true;else if(m.act=="alignWall")align=true;
    break;}}
  if(retreating)want*=1.5;
  b.retreat=retreating;
  auto score=[&](Vec2 c)->std::pair<double,int>{
   int idx=map.cellAt(c);if(!map.walkable(idx))idx=map.nearestWalkable(idx);const double travel=b.field.cost[std::size_t(idx)];if(!std::isfinite(travel))return {-1e9,idx};c=map.center(idx);
   const double d=length(c-tp);double s=-std::abs(d-want)/bw*1.3-travel/(bw*5)*.6;const bool los=map.shotClear(c,tp,18);
   if(retreating)s+=los?-2.5:2.0;else if(mine.shooter()||mine.role=="caster"||mine.role=="summoner")s+=los?1.6:-3.5;else s+=map.bodyClear(c,tp)?.5:-1.0;
   if(lv.zones>=1){s-=double(map.harm[std::size_t(idx)])*.35;s-=double(map.slow[std::size_t(idx)]-1)*1.4;}
   if(lv.zones>=2){if(map.help[std::size_t(idx)]==1)s+=3.0*(1-health);if(map.help[std::size_t(idx)]==2&&theirs.shooter()&&!los)s+=1.2;if(map.help[std::size_t(idx)]==3&&!retreating)s+=.3;}
   if(lv.knowledge>.25){
    if(theirs.melee()&&!mine.melee()){const double danger=contact+theirs.reach*tw+40;if(d<danger)s-=2.8*lv.knowledge;}
    if(theirs.align&&std::abs(c.y-tp.y)<bh*.45)s-=1.6*lv.knowledge;if(mine.align&&std::abs(c.y-tp.y)<bh*.2)s+=1.4;
    if(theirs.threat=="charge"&&length(tv)>20){const Vec2 u=normalized(tv);const Vec2 r=c-tp;const double along=dot(r,u),across=std::abs(r.x*-u.y+r.y*u.x);if(along>0&&across<contact*.9)s-=1.5*lv.knowledge;}}
   for(const auto* a:allies)if(length(c-a->position)<bw*1.1)s-=1.0*lv.focus+.3;
   if(map.choke[std::size_t(idx)]&&d<bw*5)s-=1.0*lv.knowledge;if(map.clearance[std::size_t(idx)]<=1)s-=.5;if(b.goalCell>=0&&length(c-b.goal)<bw*.5)s+=.6;
   return {s,idx};};
  std::vector<Vec2> candidates;const int steps=6+int(lv.plan*10);
  for(int k=0;k<steps;++k){const double angle=tau*k/steps;const Vec2 dir{dm::cos(angle),dm::sin(angle)};for(double mult:{.85,1.0,1.2})candidates.push_back(tp+dir*(want*mult));}
  for(int k=0;k<8;++k){const double angle=tau*k/8;candidates.push_back(me+Vec2{dm::cos(angle),dm::sin(angle)}*(bw*1.2));}
  candidates.push_back(me);
  if(lv.zones>=2){std::vector<std::pair<float,int>> helpers;for(int i=0;i<map.cols*map.rows;i+=3)if((map.help[std::size_t(i)]==1||map.help[std::size_t(i)]==2)&&std::isfinite(b.field.cost[std::size_t(i)]))helpers.push_back({b.field.cost[std::size_t(i)],i});
   std::sort(helpers.begin(),helpers.end());for(std::size_t i=0;i<helpers.size()&&i<5;++i)candidates.push_back(map.center(helpers[i].second));}
  double bestValue=-1e30;int bestCell=myCell;Vec2 bestPoint=me;
  for(const auto& c:candidates){const auto [value,idx]=score(c);if(value>bestValue){bestValue=value;bestCell=idx;bestPoint=map.center(idx);}}
 if(align){const Vec2 predicted=tp+tv*lead();const double hw=bw/2+2,hh=bh/2+2;
   struct Edge{Vec2 point,push;};const Edge edges[4]={{{area.left+hw,predicted.y},{-1,0}},{{area.right-hw,predicted.y},{1,0}},{{predicted.x,area.top+hh},{0,-1}},{{predicted.x,area.bottom-hh},{0,1}}};
   double bestCost=1e30;for(const auto& e:edges){const int c=map.nearestWalkable(map.cellAt(e.point));const double travel=b.field.cost[std::size_t(c)];if(!std::isfinite(travel)||!map.shotClear(map.center(c),predicted,10))continue;if(travel<bestCost){bestCost=travel;bestPoint=map.center(c);bestCell=c;b.wallPush=e.push;b.aligning=true;}}}
  if(hold){bestPoint=me;bestCell=myCell;}
  // A Challenge treasure heals the hero, so a hurt Computer hero fetches it (only the bot harness ever puts a Computer in that place).
  if(challenge&&challenge->treasure&&f.team==0&&health<.8){const int c=map.nearestWalkable(map.cellAt(*challenge->treasure));if(std::isfinite(b.field.cost[std::size_t(c)])){bestPoint=map.center(c);bestCell=c;}}
  b.goal=bestPoint;b.goalCell=bestCell;b.path=map.path(b.field,bestCell);
 }
 // ---- Looking at the target as a player would (a reaction time ago) -------------------------------------------------------------------------
 const Fighter* tgt=nullptr;for(const auto* e:enemies)if(e->id==b.target)tgt=e;if(!tgt)tgt=enemies.front();
 Vec2 tv{};const Vec2 tp=smartSeen(tgt->id,lv.reaction*.5,&tv);const double distT=length(tp-me),tw=bodyW(*tgt),contact=(bw+tw)/2;
 // ---- Dodging what is in the air -----------------------------------------------------------------------------------------------------------------
 if(mine.dodges)for(const auto& p:projectiles){
  if(p.owner==f.id||(p.team==f.team&&p.team>=0)||p.stuck)continue;const double speed=length(p.velocity);if(speed<40)continue;if(p.age<lv.reaction*.7)continue;
  const Vec2 rel=me-p.position;const double along=dot(rel,p.velocity)/speed;if(along<0||along>speed*lv.horizon)continue;const double cross=(rel.x*p.velocity.y-rel.y*p.velocity.x)/speed;
  if(std::abs(cross)>p.radius+bw*.5+bw*.12)continue;
  const unsigned key=unsigned(p.serial?p.serial:int(&p-projectiles.data()))*2654435761u+unsigned(f.id)*40503u;if(double(key%1000)/1000.0>=lv.dodge)continue;
  Vec2 side=normalized(Vec2{-p.velocity.y,p.velocity.x});if(cross<0)side=side*-1;   // away from the line of the shot
  for(int attempt=0;attempt<2;++attempt){const Vec2 target=me+side*(bw*.9);const int c=map.cellAt(target);if(map.walkable(c)&&(lv.zones<1||map.harm[std::size_t(c)]<=0))break;side=side*-1;}
  if(b.dodgeUntil<=b.age){++b.dodges;}b.dodge=side;b.dodgeUntil=b.age+std::min(along/speed+.15,.5);}
 // ---- Stepping out of a marked Challenge firework ----------------------------------------------------------------------------------------------
 if(challenge&&challenge->tuning().blasts)for(std::size_t i=0;i<challenge->blasts.size();++i){const auto& blast=challenge->blasts[i];if(blast.hit||blast.age<lv.reaction*.7)continue;const Vec2 away=me-blast.point;if(length(away)>blast.radius+bw*.6)continue;
  const unsigned key=unsigned(int(blast.point.x)*73856093u^int(blast.point.y)*19349663u)+unsigned(f.id)*40503u;if(double(key%1000)/1000.0>=lv.dodge)continue;
  b.dodge=length(away)>1?normalized(away):Vec2{1,0};b.dodgeUntil=b.age+.25;}
 // ---- Where to go ----------------------------------------------------------------------------------------------------------------------------------------
 Vec2 dir{};double pace=1;bool direct=false;
 auto crossesHarm=[&](Vec2 from,Vec2 to){if(lv.zones<1)return false;const int samples=std::max(2,int(length(to-from)/cell));for(int i=0;i<=samples;++i){const Vec2 at=from+(to-from)*(double(i)/samples);if(map.harm[std::size_t(map.cellAt(at))]>0)return true;}return false;};
 if(mine.melee()&&!b.retreat&&distT<bw*4&&map.bodyClear(me,tp)&&!crossesHarm(me,tp)){dir=normalized(tp+tv*(lv.lead*.18)-me);direct=true;if(distT<contact*.9)pace=.35;}
 else if(!b.path.empty()){
  std::size_t at=0;for(std::size_t i=0;i<b.path.size();++i){if(length(b.path[i]-me)<cell*.8)at=i+1;}at=std::min(at,b.path.size()-1);
  std::size_t pick=at;for(std::size_t j=at;j<b.path.size()&&j<at+6;++j){if(map.bodyClear(me,b.path[j]))pick=j;else break;}
  const Vec2 to=b.path[pick]-me;if(length(to)>3)dir=normalized(to);}
 if(length(dir)<.01||length(b.goal-me)<cell*.9){
  if(mine.melee()&&!b.retreat){dir=normalized(tp-me);pace=distT<contact*.9?.35:1;}
  else{const Vec2 perp=normalized(Vec2{-(tp.y-me.y),tp.x-me.x});if(int(b.age/1.6)%2)b.side=-b.side;dir=perp*double(b.side);pace=lv.knowledge>.3?.55:.2;}}
 if(b.aligning&&length(b.goal-me)<cell*1.6){dir=b.wallPush;pace=1;}
 if(b.dodgeUntil>b.age){dir=normalized(dir*.2+b.dodge);pace=1;}
 if(b.unstuckUntil>b.age){dir=b.unstuck;pace=1;}
 // Never walk a step into a harmful zone from outside it (levels that know about zones).
 if(lv.zones>=1&&length(dir)>.01&&map.harm[std::size_t(map.cellAt(me))]<=0){
  auto bad=[&](Vec2 d){return map.harm[std::size_t(map.cellAt(me+d*(bw*.35+cell)))]>0;};
  if(bad(dir)){bool found=false;for(double turn:{.6,-.6,1.2,-1.2,1.9,-1.9}){const Vec2 d=rotated(dir,turn);if(!bad(d)){dir=d;found=true;break;}}if(!found){dir={};pace=0;}}}
 // ---- Not getting stuck --------------------------------------------------------------------------------------------------------------------------------
 b.anchorAge+=dt;if(b.anchorAge>=.6){const double moved=length(me-b.anchor),expected=f.speed*.6*pace*.5;
  if(moved<expected*.3&&pace>.4&&!(mine.melee()&&distT<contact*1.2)&&b.unstuckUntil<=b.age){++b.stuckEvents;b.unstuckUntil=b.age+.55;b.replanAt=b.age;
   int bestCell=-1;int bestClear=-1;const int x0=map.cellAt(me)%map.cols,y0=map.cellAt(me)/map.cols;for(int dy=-4;dy<=4;++dy)for(int dx=-4;dx<=4;++dx){const int x=x0+dx,y=y0+dy;if(x<0||y<0||x>=map.cols||y>=map.rows)continue;const int c=y*map.cols+x;if(!map.walkable(c))continue;if(int(map.clearance[std::size_t(c)])>bestClear){bestClear=map.clearance[std::size_t(c)];bestCell=c;}}
   b.unstuck=bestCell>=0&&length(map.center(bestCell)-me)>4?normalized(map.center(bestCell)-me):rotated(Vec2{1,0},smartRandom_.unit()*tau);}
  b.anchor=me;b.anchorAge=0;}
 if(length(dir)>.01){if(length(b.heading)<.01)b.heading=dir;else{const double rate=std::min(1.0,dt*(5+7*lv.plan));b.heading=normalized(b.heading*(1-rate)+dir*rate);}}
 f.velocity=b.heading*(f.speed*pace);
 // ---- Deciding to attack --------------------------------------------------------------------------------------------------------------------------
 const auto& theirs=ai::profileFor(tgt->guy);bool wants=false;const bool los=map.shotClear(me,tp,16);
 if(mine.role=="melee"||mine.role=="counter")wants=distT<=contact+mine.reach*bw+bw*.35;
 else if(mine.role=="charger")wants=los&&distT<=std::max(mine.range,2.0)*bw&&distT>contact;
 else wants=los&&distT<=std::max(mine.range*1.7,5.5)*bw;
 if(!wants)b.seenSince=-1;else if(b.seenSince<0)b.seenSince=b.age;
 if(wants&&b.age-b.seenSince<lv.reaction*.8)wants=false;
 if(wants&&b.age<b.holdUntil)wants=false;
 if(wants&&!b.pushing&&mine.shooter()&&theirs.parries&&knows(0)&&tgt->parryCooldown<=.05&&defensiveCounterplayEnabled())wants=false;
 if(b.pushing&&!wants&&distT<=std::max(mine.range,4.0)*bw&&map.shotClear(me,tp,16))wants=true;
 if(wants&&b.rolled!=int(b.age*2)){b.rolled=int(b.age*2);if(smartRandom_.unit()>lv.nerve){b.holdUntil=b.age+.25+.5*smartRandom_.unit();wants=false;}}
 // Rules for when this Guy attacks (data): every condition must hold, for the Guys that know them at this level.
 if(!mine.fireWhen.empty()&&knows(2)&&!all(mine.fireWhen,*tgt,tp,tv,distT))wants=false;
 // Attacks that hurt teammates (profile flag hurtsAllies): never fire along a line with a teammate on it.
 if(wants&&mine.hurtsAllies){for(const auto* a:allies){const Vec2 line=tp-me;const double len2=std::max(1.0,dot(line,line));const double along=std::clamp(dot(a->position-me,line)/len2,0.0,1.0);const Vec2 nearest=me+line*along;if(length(a->position-nearest)<bodyW(*a)*.6&&along<1){wants=false;break;}}}
 // A wind-up that is cancelled when the attack button is let go has to be held (data: commitFrom).
 if(!mine.commitFrom.empty()){double hold=0;for(const auto& k:mine.commitFrom){bool ok=false;const double v=ai::stat(f.guy,k,&ok);if(ok)hold+=v;}if(wants&&b.commitUntil<=b.age)b.commitUntil=b.age+hold+.05;if(b.commitUntil>b.age)wants=true;}
 b.fire=wants;
 if(f.shotsFired!=b.shots){b.shots=f.shotsFired;b.aimNoise=(smartRandom_.unit()*2-1)*lv.aimError;}}
bool Simulation::smartFireReady(const Fighter& f)const{return f.smart.fire;}
// Where to point an attack: the target a reaction time ago, led by its own velocity, with the aim error of this level.
Vec2 Simulation::smartAim(const Fighter& f,Vec2 origin)const{
 const auto& lv=ai::level(f.smartLevel);const Fighter* tgt=nullptr;for(const auto& t:fighters)if(t.id==f.smart.target&&t.targetable()&&t.team!=f.team)tgt=&t;
 if(!tgt){double best=1e30;for(const auto& t:fighters)if(t.targetable()&&t.team!=f.team&&length(t.position-origin)<best){best=length(t.position-origin);tgt=&t;}}
 if(!tgt)return origin+Vec2{1,0};Vec2 tv{};const Vec2 tp=smartSeen(tgt->id,lv.reaction*.5,&tv);const double distance=length(tp-origin),speed=std::max(1.0,aiProjectileSpeed(f));
 const Vec2 aim=tp+tv*((distance/speed)*lv.lead);const Vec2 dir=rotated(normalized(aim-origin),f.smart.aimNoise);return origin+dir*std::max(1.0,length(aim-origin));}
}
