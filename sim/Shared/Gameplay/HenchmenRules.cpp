#include "Gameplay/Simulation.hpp"
#include "Gameplay/CombatReset.hpp"
#include "Physics/ActorMasks.hpp"
#include "AI/Movement.hpp"
#include "Guys/Balance.hpp"
#include <algorithm>
#include <cmath>
// The Henchmen mode's rules (Shared/Henchmen/Henchmen.hpp has the data and the schedule). Every roll comes from the session's own random stream,
// which the match seed starts, so a run is the same for the same seed and inputs. Nothing here runs unless `henchmen` holds a session.
namespace gf {
namespace henchmen {
namespace {
bool hurts(const layout::Layout& l,int x,int y){if(!l.inside(x,y))return false;const int z=l.zone(x,y);return z==1+int(terrain::Type::Lava)||z==1+int(terrain::Type::Poison);}
}
layout::Layout coopLayout(const layout::Layout& source,int players){
 layout::Layout out=source;if(source.classic||source.width<=0||source.height<=0)return out;players=std::max(2,std::clamp(players,1,Data::maxPlayers));   // a layout always keeps two markers, so it stays valid for one Guy
 auto spawns=source.spawns;std::stable_sort(spawns.begin(),spawns.end(),[](const layout::Spawn& a,const layout::Spawn& b){return a.team!=b.team?a.team<b.team:a.slot<b.slot;});
 out.spawns.clear();for(std::size_t i=0;i<spawns.size()&&int(out.spawns.size())<players;++i)out.spawns.push_back({spawns[i].x,spawns[i].y,0,int(out.spawns.size())});
 if(int(out.spawns.size())>=players)return out;
 // Not enough markers: open tiles near the first one, nearest first. Three passes, from strict to relaxed, so a tiny or cramped layout still seats everyone.
 int ax=-1,ay=-1;if(!out.spawns.empty()){ax=out.spawns.front().x;ay=out.spawns.front().y;}
 else for(int y=0;y<source.height&&ax<0;++y)for(int x=0;x<source.width;++x)if(!layout::solidTile(source.tile(x,y))){ax=x;ay=y;break;}
 if(ax<0)return out;
 std::vector<int> order;{std::vector<char> seen(source.tiles.size(),0);std::vector<int> queue{int(source.index(ax,ay))};seen[std::size_t(queue.front())]=1;
  for(std::size_t head=0;head<queue.size();++head){const int at=queue[head];order.push_back(at);const int x=at%source.width,y=at/source.width;const int nx[4]={x-1,x+1,x,x},ny[4]={y,y,y-1,y+1};
   for(int k=0;k<4;++k){if(!source.inside(nx[k],ny[k]))continue;const int to=int(source.index(nx[k],ny[k]));if(seen[std::size_t(to)]||layout::solidTile(source.tiles[std::size_t(to)]))continue;seen[std::size_t(to)]=1;queue.push_back(to);}}}
 for(int pass=0;pass<3&&int(out.spawns.size())<players;++pass)for(const int at:order){if(int(out.spawns.size())>=players)break;const int x=at%source.width,y=at/source.width;
  bool used=false,near=false,crowded=false,bad=hurts(source,x,y);for(const auto& s:out.spawns){if(s.x==x&&s.y==y)used=true;if(std::abs(s.x-x)<=1&&std::abs(s.y-y)<=1)near=true;}
  for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){if(source.inside(x+dx,y+dy)&&layout::solidTile(source.tile(x+dx,y+dy)))crowded=true;if(hurts(source,x+dx,y+dy))bad=true;}
  if(used||(pass<2&&bad)||(pass<1&&crowded)||(pass<2&&near))continue;out.spawns.push_back({x,y,0,int(out.spawns.size())});}
 return out;}
}
bool Simulation::contactStrikes(const Fighter& a,const Fighter& b,std::pair<int,int> key){
 const bool fresh=contacts.insert(key).second;if(!henchmen)return fresh;
 const bool first=a.rosterSlot==-2,second=b.rosterSlot==-2;if(first==second)return fresh;
 const auto& unit=first?a:b;return henchmen->hit[std::size_t(unit.id)]<=0;}
double Simulation::henchmenRoll(Fighter& unit){henchmen->hit[std::size_t(unit.id)]=henchmen::Data::hitInterval;return henchmen::rollDamage(henchmen->random);}
void Simulation::henchmenReset(){
 auto& h=*henchmen;const auto& c=definition(Guy::Henchman);
 h.first=int(fighters.size());h.players=std::max(1,std::min(henchmen::Data::maxPlayers,h.first));
 for(int i=0;i<henchmen::Data::cap;++i){Fighter f;f.id=int(fighters.size());f.team=1;f.rosterSlot=-2;f.guy=Guy::Henchman;f.active=false;f.hp=0;f.maxHp=henchmen::Data::hp;f.attackDamage=0;f.speed=movementSpeed(c,naturalSpeed(c.minSpeed,c.maxSpeed,.5));
  {const auto body=baseActorShape(f);f.bodyWidth=body.width;f.bodyHeight=body.height;}   // Session 090: the same size as every other Guy
  f.facing=-1;f.timeScale=teamMatch_?teamMatch_->matchSpeed:1;f.percentMode=false;fighters.push_back(f);}
 h.hit.assign(fighters.size(),0.0);h.aimWait.assign(fighters.size(),0.0);h.aimDir.assign(fighters.size(),Vec2{});
 // Where a Henchman can walk in: the open rows along the left and right edge of the area (every second row the route map says is open, with no harm and no slowing).
 h.entries.clear();const nav::Map* map=smartMap(fighters[std::size_t(h.first)]);
 for(int pass=0;pass<2&&h.entries.empty();++pass)for(int row=0;row<map->rows;++row){if(pass==0&&(row&1))continue;
  for(int side=-1;side<=1;side+=2){const int outer=side<0?0:map->cols-1,inner=side<0?1:map->cols-2;if(inner<0||inner>=map->cols)continue;bool open=true;
   for(const int col:{outer,inner}){const int cell=row*map->cols+col;if(!map->walkable(cell)||(pass==0&&(map->harm[std::size_t(cell)]>0.f||map->slow[std::size_t(cell)]>1.01f)))open=false;}
   if(open)h.entries.push_back({map->center(row*map->cols+inner),side});}}
 if(h.entries.empty()){const double mid=(area.top+area.bottom)/2;h.entries.push_back({{area.left+10,mid},-1});h.entries.push_back({{area.right-10,mid},1});}
 // Keep appearing (the default) starts after a moment; waves start with their own countdown.
 if(!h.waves)h.spawnTimer=1.5;
 h.fields={};h.fieldCell={-1,-1,-1,-1};h.fieldAge={0,.06,.12,.18};}
// A Henchman walks in from the left or right side of the area. Returns false when none is free.
bool Simulation::henchmenQueue(){
 auto& h=*henchmen;int unit=-1;
 for(int i=h.first;i<int(fighters.size());++i){const auto& f=fighters[std::size_t(i)];if(f.rosterSlot!=-2||f.alive())continue;unit=i;break;}
 if(unit<0)return false;
 std::vector<Vec2> guys;for(int i=0;i<h.first;++i)if(fighters[std::size_t(i)].alive())guys.push_back(fighters[std::size_t(i)].position);
 const auto shape=actorShape(fighters[std::size_t(unit)]);
 struct Walking {int side;double y;};std::vector<Walking> walking;
 for(int i=h.first;i<int(fighters.size());++i){const auto& f=fighters[std::size_t(i)];if(f.rosterSlot==-2&&f.alive()&&f.entering)walking.push_back({f.position.x<(area.left+area.right)/2?-1:1,f.position.y});}
 auto spaced=[&](const henchmen::Entry& e){for(const auto& q:walking)if(q.side==e.side&&std::abs(q.y-e.inside.y)<shape.height*henchmen::Data::entrySpacing)return false;return true;};
 auto nearestGuy=[&](Vec2 p){double d=1e18;for(const auto& g:guys)d=std::min(d,length(g-p));return d;};
 const double need=henchmen::spawnDistance(area.right-area.left,area.bottom-area.top);const henchmen::Entry* chosen=nullptr;
 // The layout's own Henchman markers first: the Henchman walks in from the side nearer the marker, at the marker's height.
 if(teamMatch_&&teamMatch_->layout&&!teamMatch_->layout->classic&&!teamMatch_->layout->henchSpawns.empty()){const auto& l=*teamMatch_->layout;std::vector<const henchmen::Entry*> ok;
  for(const auto& s:l.henchSpawns){const Vec2 p{area.left+(s.x+.5)/l.width*(area.right-area.left),area.top+(s.y+.5)/l.height*(area.bottom-area.top)};const int side=p.x<(area.left+area.right)/2?-1:1;
   const henchmen::Entry* best=nullptr;for(const auto& e:h.entries)if(e.side==side&&(!best||std::abs(e.inside.y-p.y)<std::abs(best->inside.y-p.y)))best=&e;
   if(best&&spaced(*best)&&nearestGuy(best->inside)>=need)ok.push_back(best);}
  if(!ok.empty())chosen=ok[std::min(ok.size()-1,std::size_t(h.random.unit()*double(ok.size())))];}
 // Otherwise an open spot on a side far from every Guy: one of the farthest third.
 if(!chosen){struct Spot {const henchmen::Entry* e;double d;};std::vector<Spot> list;for(const auto& e:h.entries)if(spaced(e)&&nearestGuy(e.inside)>=need)list.push_back({&e,nearestGuy(e.inside)});
  // Session 094: either side is as likely as the other (when both have a free spot), then the farthest third of that side.
  if(!list.empty()){bool left=false,right=false;for(const auto& s:list)(s.e->side<0?left:right)=true;if(left&&right){const int side=h.random.unit()<.5?-1:1;std::erase_if(list,[&](const Spot& s){return s.e->side!=side;});}}
  if(!list.empty()){std::stable_sort(list.begin(),list.end(),[](const Spot& a,const Spot& b){return a.d>b.d;});const std::size_t n=std::max<std::size_t>(1,std::size_t(double(list.size())*henchmen::Data::farShare));chosen=list[std::min(n-1,std::size_t(h.random.unit()*double(n)))].e;}}
 // A cramped area: the farthest free spot there is, or any spot at all.
 if(!chosen){double best=-1;for(const auto& e:h.entries)if(spaced(e)){const double d=nearestGuy(e.inside);if(d>best){best=d;chosen=&e;}}}
 if(!chosen&&!h.entries.empty())chosen=&h.entries[std::min(h.entries.size()-1,std::size_t(h.random.unit()*double(h.entries.size())))];
 if(!chosen)return false;
 auto& f=fighters[std::size_t(unit)];const auto& c=definition(Guy::Henchman);const int side=chosen->side;
 f.active=true;f.entering=true;f.hp=f.maxHp=henchmen::Data::hp;f.attackDamage=0;f.speed=movementSpeed(c,naturalSpeed(c.minSpeed,c.maxSpeed,h.random.unit()));
 f.position=f.previous={side<0?area.left-shape.width/2:area.right+shape.width/2,chosen->inside.y};f.velocity={side<0?f.speed:-f.speed,0};f.facing=side<0?1:-1;
 if(h.move<=0){const Vec2 d=basicDirection(f.speed,h.random.unit());f.velocity={side<0?std::abs(d.x):-std::abs(d.x),d.y};}   // Ricochet: walks in at a random angle, then bounces
 f.sleeping=false;f.sleepRemaining=0;f.animationTime=0;f.lastDamage=0;h.hit[std::size_t(f.id)]=.3;return true;}
void Simulation::henchmenTick(double dt){
 if(!henchmen||phase!=Phase::Running)return;auto& h=*henchmen;h.time+=dt;
 for(auto& c:h.hit)c=std::max(0.0,c-dt);h.callOut=std::max(0.0,h.callOut-dt);
 int alive=0;for(int i=h.first;i<int(fighters.size());++i)if(fighters[std::size_t(i)].rosterSlot==-2&&fighters[std::size_t(i)].alive())++alive;
 if(!h.waves){
  // Keep appearing: whenever fewer than three are on screen, the next one walks in after a random wait (Session 092). A Limited run stops sending them after `limit`.
  h.stage=henchmen::Stage::Active;h.spawnTimer-=dt;const bool more=h.limit<=0||h.spawned<h.limit;
  if(more&&alive<henchmen::Data::keepAlive&&h.spawnTimer<=0&&henchmenQueue()){++h.spawned;h.spawnTimer=henchmen::Data::keepIntervalMin+h.random.unit()*(henchmen::Data::keepIntervalMax-henchmen::Data::keepIntervalMin);}}
 else if(h.stage==henchmen::Stage::Countdown){h.stageTime-=dt;if(h.stageTime<=0){++h.wave;h.toSpawn=henchmen::waveTotal(h.wave,h.players);h.spawned=0;h.spawnTimer=0;h.stage=henchmen::Stage::Active;h.callOut=henchmen::Data::callOutSeconds;}}
 else{h.spawnTimer-=dt;
  if(h.toSpawn>0&&h.spawnTimer<=0&&alive<henchmen::waveAlive(h.wave,h.players)&&henchmenQueue()){--h.toSpawn;++h.spawned;h.spawnTimer=henchmen::waveInterval(h.wave);}
  if(h.toSpawn==0&&alive==0){h.stage=henchmen::Stage::Countdown;h.stageTime=henchmen::Data::breakSeconds;}}
 // The route to each Guy, refreshed when the Guy changes cell (and at most every quarter of a second).
 if(h.first>0&&h.first<int(fighters.size())){const nav::Map* map=smartMap(fighters[std::size_t(h.first)]);
  for(int g=0;g<h.first&&g<henchmen::Data::maxPlayers;++g){h.fieldAge[std::size_t(g)]+=dt;const auto& guy=fighters[std::size_t(g)];if(!guy.alive())continue;int cell=map->cellAt(guy.position);if(!map->walkable(cell))cell=map->nearestWalkable(cell);if(cell<0)continue;
   if(h.fieldCell[std::size_t(g)]<0||(cell!=h.fieldCell[std::size_t(g)]&&h.fieldAge[std::size_t(g)]>=henchmen::Data::fieldSeconds)){h.fields[std::size_t(g)]=map->search(cell,1);h.fieldCell[std::size_t(g)]=cell;h.fieldAge[std::size_t(g)]=0;}}}}
void Simulation::henchmenSteer(Fighter& f,double){
 auto& h=*henchmen;const Fighter* target=nullptr;double best=1e18;int index=-1;
 // Session 093: Ricochet (the default) bounces the Henchman around the area like a Simulation Guy. A Henchman still walking in keeps its heading.
 if(h.move<=0){if(f.entering)return;f.velocity=length(f.velocity)<1e-9?basicDirection(f.speed,h.random.unit()):normalized(f.velocity)*f.speed;return;}
 // AI: Expert goes for the Guy with the least HP; the other levels for the nearest.
 for(int i=0;i<h.first;++i){const auto& p=fighters[std::size_t(i)];if(!p.targetable())continue;const double d=h.move>=4?p.hp*1e6+length(p.position-f.position):length(p.position-f.position);if(d<best){best=d;target=&p;index=i;}}
 if(!target){f.velocity={};return;}
 const nav::Map* map=smartMap(f);Vec2 aim=target->position;
 if(h.move>=3)aim=aim+target->velocity*(h.move>=4?.7:.35);   // Hard and Expert head where the Guy is going
 Vec2 direction=normalized(aim-f.position);
 if(h.move==1){   // Easy looks again only every so often and does not find its way around walls
  const std::size_t at=std::size_t(f.id);if(at<h.aimWait.size()){if(h.time>=h.aimWait[at]||length(h.aimDir[at])<1e-9){h.aimDir[at]=direction;h.aimWait[at]=h.time+.8;}direction=h.aimDir[at];}}
 else if(!map->bodyClear(f.position,target->position)&&index<henchmen::Data::maxPlayers){const auto& field=h.fields[std::size_t(index)];int cell=map->cellAt(f.position);if(!map->walkable(cell))cell=map->nearestWalkable(cell);
  if(cell>=0&&std::size_t(cell)<field.parent.size()&&std::size_t(cell)<field.cost.size()&&std::isfinite(field.cost[std::size_t(cell)])&&field.cost[std::size_t(cell)]<1e30f){int next=cell;for(int k=0;k<2;++k){const int p=field.parent[std::size_t(next)];if(p<0)break;next=p;}if(next!=cell)direction=normalized(map->center(next)-f.position);}
  else ++h.stalls;}
 // Henchmen do not stack on one spot.
 Vec2 push{};const double limit=actorShape(f).width*.9;for(int i=h.first;i<int(fighters.size());++i){const auto& o=fighters[std::size_t(i)];if(o.id==f.id||o.rosterSlot!=-2||!o.alive())continue;const Vec2 d=f.position-o.position;const double dist=length(d);if(dist<limit&&dist>1e-6)push=push+d*((limit-dist)/limit/dist);}
 direction=normalized(direction+push*1.5);f.velocity=direction*f.speed;}
void Simulation::henchmenNote(const Fighter& f,double applied,int sourceActor){
 auto& h=*henchmen;const bool byGuy=sourceActor>=0&&sourceActor<h.first&&sourceActor<henchmen::Data::maxPlayers;
 if(f.rosterSlot==-2){if(byGuy)h.damageBy[std::size_t(sourceActor)]+=applied;if(f.hp<=0){++h.kills;if(byGuy)++h.killsBy[std::size_t(sourceActor)];}}
 else if(f.team==0&&f.id>=0&&f.id<h.first&&f.id<henchmen::Data::maxPlayers)h.takenBy[std::size_t(f.id)]+=applied;}
// The mode ends when no Guy on the players' side is left. There is no timer win.
void Simulation::henchmenCheck(){
 auto& h=*henchmen;
 // A Limited run is won when every Henchman has come in and none is left.
 if(!h.waves&&h.limit>0&&h.spawned>=h.limit){bool any=false;for(int i=h.first;i<int(fighters.size());++i)if(fighters[std::size_t(i)].rosterSlot==-2&&fighters[std::size_t(i)].alive())any=true;
  if(!any){h.over=true;h.cleared=true;winner=0;phase=Phase::Finished;clearRoundCombat(*this);return;}}
 for(int i=0;i<h.first;++i)if(fighters[std::size_t(i)].alive())return;
 h.over=true;winner=1;phase=Phase::Finished;clearRoundCombat(*this);}
}
