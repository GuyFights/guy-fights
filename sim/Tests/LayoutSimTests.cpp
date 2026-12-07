#include "Gameplay/Simulation.hpp"
#include "Physics/ActorMasks.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>
#include <set>
#include <stdexcept>
// Layouts inside the simulation: the Classic box is the original Area, the state hash includes the layout, spawns follow the markers
// and walls stop Guys, projectiles and summons.
using namespace gf;
namespace {
TeamMatchSetup match(const std::vector<std::vector<Guy>>& teams,const layout::Layout* l=nullptr){
 TeamMatchSetup s;s.participation=Participation::All;s.teamCount=std::max(2,int(teams.size()));for(int t=0;t<4;++t)s.counts[std::size_t(t)]=1;
 for(std::size_t t=0;t<teams.size();++t){s.counts[t]=std::max(1,int(teams[t].size()));for(std::size_t i=0;i<teams[t].size();++i)s.slots[t][i]=teams[t][i];}
 if(l)s.setLayout(*l);return s;}
std::vector<terrain::Zone> walls(const Simulation& w){std::vector<terrain::Zone> out;for(const auto& z:w.terrainSetup.zones)if(z.type==terrain::Type::Wall)out.push_back(z);return out;}
double overlap(const Simulation& w,const Fighter& f){const auto shape=actorShape(f);double worst=0;for(const auto& z:walls(w)){const auto b=terrain::bounds(z,w.area);const double x0=f.position.x-shape.width/2,x1=f.position.x+shape.width/2,y0=f.position.y-shape.height/2,y1=f.position.y+shape.height/2;
  const double dx=std::min(x1,b.right)-std::max(x0,b.left),dy=std::min(y1,b.bottom)-std::max(y0,b.top);if(dx>0&&dy>0)worst=std::max(worst,std::min(dx,dy));}return worst;}
}
int main(){
 int checks=0;
 try{
  auto check=[&](bool value,const std::string& text){++checks;if(!value)throw std::runtime_error(text);};
  const std::vector<std::vector<Guy>> duel{{Guy::Drunk},{Guy::Angry}},quad{{Guy::Drunk},{Guy::Angry},{Guy::Chef},{Guy::Boxing}},twoTwo{{Guy::Drunk,Guy::Chef},{Guy::Angry,Guy::Boxing}};
  // ---- Classic equals the original Area -------------------------------------------------------------------------------------------
  for(const auto& teams:{duel,quad,twoTwo}){Simulation plain,classic;check(plain.configureTeams(match(teams),901)&&classic.configureTeams(match(teams,&layout::classic()),901),"both set up");
   check(plain.area.right==classic.area.right&&plain.area.bottom==classic.area.bottom&&plain.area.right==558,"Classic is the 558 px box");check(plain.terrainSetup.zones.empty()&&classic.terrainSetup.zones.empty(),"Classic adds no zones");
   check(plain.stateHash()==classic.stateHash(),"same state hash before the start");plain.start();classic.start();
   for(int t=0;t<1800;++t){plain.tick(1.0/120);classic.tick(1.0/120);if(t%300==0)check(plain.stateHash()==classic.stateHash(),"same state hash at tick "+std::to_string(t));}
   check(plain.stateHash()==classic.stateHash()&&plain.fighters.size()==classic.fighters.size(),"Classic equals the original Area after 15 seconds");
   for(std::size_t i=0;i<plain.fighters.size();++i)check(plain.fighters[i].position.x==classic.fighters[i].position.x&&plain.fighters[i].position.y==classic.fighters[i].position.y&&plain.fighters[i].hp==classic.fighters[i].hp,"every Guy is in the same place with the same health");}
  // ---- Hash and determinism --------------------------------------------------------------------------------------------------------
  {const auto* hall=layout::builtIn("pillar-hall");auto pa=std::make_unique<Simulation>(),pb=std::make_unique<Simulation>(),pc=std::make_unique<Simulation>(),pp=std::make_unique<Simulation>();Simulation &a=*pa,&b=*pb,&c=*pc,&plain=*pp;check(a.configureTeams(match(quad,hall),77)&&b.configureTeams(match(quad,hall),77)&&c.configureTeams(match(quad,layout::builtIn("plus-arena")),77)&&plain.configureTeams(match(quad),77),"set up");
   check(a.stateHash()==b.stateHash(),"the same layout and seed hash alike");check(a.stateHash()!=c.stateHash(),"another layout hashes differently");check(a.stateHash()!=plain.stateHash(),"a layout changes the hash");
   a.start();b.start();for(int t=0;t<2400;++t){a.tick(1.0/120);b.tick(1.0/120);}check(a.stateHash()==b.stateHash(),"a match on a layout is deterministic");
   {auto edited=*hall;edited.tiles[edited.index(7,0)]=layout::Solid;auto d=std::make_unique<Simulation>();check(d->configureTeams(match(quad,&edited),77),"an edited layout is accepted");check(d->stateHash()!=a.stateHash(),"one tile changes the state hash");}
   {auto invalid=*hall;invalid.spawns.clear();Simulation d;check(!d.configureTeams(match(quad,&invalid),77),"an invalid layout cannot be started");}
   {auto unknown=*hall;unknown.tiles[3]=9;Simulation d;check(!d.configureTeams(match(quad,&unknown),77),"unknown tile ids cannot be started");}}
  // ---- Spawn assignment for one to four players ----------------------------------------------------------------------------------------
  for(const auto& l:layout::builtIns()){if(l.classic)continue;const int capacity=layout::capacity(l);
   for(const auto& teams:{duel,quad,twoTwo}){int members=0;for(const auto& t:teams)members+=int(t.size());if(members>capacity)continue;
    Simulation w;check(w.configureTeams(match(teams,&l),5),"set up "+l.id);std::set<std::pair<int,int>> seen;
    for(const auto& f:w.fighters){const auto shape=actorShape(f);check(f.position.x-shape.width/2>=-1&&f.position.x+shape.width/2<=w.area.right+1&&f.position.y-shape.height/2>=-1&&f.position.y+shape.height/2<=w.area.bottom+1,"inside the area at the start in "+l.id);check(overlap(w,f)<1,"nobody starts inside a wall in "+l.id);
     seen.insert({int(std::lround(f.position.x/10)),int(std::lround(f.position.y/10))});}
    check(seen.size()==w.fighters.size(),"every Guy starts in its own place in "+l.id);
    // Each Guy starts at its marker (give or take the nudge that keeps a big Guy off the wall).
    std::vector<std::pair<int,int>> memberOrder=w.fighters.empty()?std::vector<std::pair<int,int>>{}:std::vector<std::pair<int,int>>{};for(const auto& f:w.fighters)memberOrder.push_back({f.team,f.rosterSlot});const auto picks=layout::assignSpawns(l,memberOrder);
    for(std::size_t i=0;i<w.fighters.size();++i){const auto& s=l.spawns[std::size_t(picks[i])];const double cx=(s.x+.5)*layout::tilePixels,cy=(s.y+.5)*layout::tilePixels;const double d=std::hypot(w.fighters[i].position.x-cx,w.fighters[i].position.y-cy);check(d<layout::tilePixels*3.2,"a Guy starts near its marker in "+l.id+" (distance "+std::to_string(d)+")");}}}
  // ---- Walls stop Guys (and everything that moves like a Guy) ---------------------------------------------------------------------------------
  for(const auto& l:layout::builtIns()){if(l.classic)continue;const int capacity=layout::capacity(l);
   for(const auto& teams:{duel,quad,twoTwo}){int members=0;for(const auto& t:teams)members+=int(t.size());if(members>capacity)continue;
    Simulation w;w.configureTeams(match(teams,&l),31);w.start();double worst=0;std::vector<Vec2> first;for(const auto& f:w.fighters)first.push_back(f.position);std::vector<double> travelled(w.fighters.size(),0);
    for(int t=0;t<3600&&w.phase==Phase::Running;++t){w.tick(1.0/120);for(std::size_t i=0;i<w.fighters.size()&&i<travelled.size();++i){const auto& f=w.fighters[i];if(!f.alive())continue;worst=std::max(worst,overlap(w,f));travelled[i]=std::max(travelled[i],length(f.position-first[i]));}}
    check(worst<6,"Guys never sink into walls on "+l.id+" (deepest "+std::to_string(worst)+" px)");
    for(std::size_t i=0;i<travelled.size();++i)check(travelled[i]>layout::tilePixels*3||w.fighters[i].hp<=0,"nobody is stuck on "+l.id);}}
  // ---- Walls stop projectiles -----------------------------------------------------------------------------------------------------------------
  {layout::Layout l(16,12);l.id="wall-test";l.name="Wall test";l.spawns={{1,2,0,0},{14,2,1,0},{1,9,0,1},{14,9,1,1}};for(int y=0;y<8;++y){l.tiles[l.index(8,y)]=layout::Solid;l.tiles[l.index(9,y)]=layout::Solid;}check(layout::valid(l),"the projectile test layout is valid: "+layout::describe(layout::check(l)));
   auto fire=[&](const layout::Layout* with,Vec2 start,Vec2 velocity){Simulation w;w.configureTeams(match({{Guy::Dummy},{Guy::Dummy}},with),3);w.start();Projectile p{0,0,start,start,velocity};p.damage=10;p.radius=12;w.projectiles.clear();w.projectiles.push_back(p);double reach=start.x;bool gone=false;for(int t=0;t<360;++t){w.tick(1.0/120);if(w.phase!=Phase::Running)break;if(w.projectiles.empty()){gone=true;break;}reach=velocity.x>0?std::max(reach,w.projectiles.front().position.x):std::min(reach,w.projectiles.front().position.x);}return std::pair{gone,reach};};
   const double wallLeft=8*layout::tilePixels,wallRight=10*layout::tilePixels;
   {const auto [gone,reach]=fire(&l,{3*layout::tilePixels,3*layout::tilePixels},{600,0});check(gone&&reach<wallLeft,"a projectile stops at a wall (reached "+std::to_string(reach)+", wall at "+std::to_string(wallLeft)+")");}
   {const auto [gone,reach]=fire(&l,{14*layout::tilePixels,3*layout::tilePixels},{-600,0});check(gone&&reach>wallRight,"a projectile stops at the wall from the other side (reached "+std::to_string(reach)+")");}
   {const auto [gone,reach]=fire(&l,{3*layout::tilePixels,10*layout::tilePixels},{600,0});check(reach>wallRight,"a projectile passes through the gap below the wall");(void)gone;}
   {const auto [gone,reach]=fire(&l,{3*layout::tilePixels,4*layout::tilePixels},{600,300});check(gone&&reach<wallLeft+layout::tilePixels*2,"a diagonal projectile stops at the wall too");}
   {layout::Layout open=l;for(auto& t:open.tiles)t=layout::Empty;const auto [gone,reach]=fire(&open,{3*layout::tilePixels,3*layout::tilePixels},{600,0});check(reach>wallRight,"without the wall the same shot goes on");(void)gone;}
   {const auto [gone,reach]=fire(nullptr,{3*layout::tilePixels,3*layout::tilePixels},{600,0});check(reach>wallRight,"in the plain box the same shot goes on");(void)gone;}}
  // ---- Walls stop syringes, rockets and the RC car
  {layout::Layout l(16,12);l.id="wall-test-2";l.name="Wall test two";l.spawns={{1,2,0,0},{14,2,1,0},{1,9,0,1},{14,9,1,1}};for(int y=0;y<8;++y){l.tiles[l.index(8,y)]=layout::Solid;l.tiles[l.index(9,y)]=layout::Solid;}
   const double wallLeft=8*layout::tilePixels;
   {Simulation w;w.configureTeams(match({{Guy::DrGuy},{Guy::Dummy}},&l),3);w.start();Syringe s;s.owner=0;s.team=0;s.position=s.previous={3*layout::tilePixels,3*layout::tilePixels};s.velocity={600,0};s.dir={1,0};w.syringes.push_back(s);
    for(int t=0;t<120;++t)w.tick(1.0/120);check(!w.syringes.empty()&&w.syringes.front().wall&&w.syringes.front().position.x<=wallLeft+1,"a syringe sticks into a layout wall instead of passing through it");}
   {Simulation w;w.configureTeams(match({{Guy::GuyInCharge},{Guy::Dummy}},&l),3);w.start();Rocket r;r.owner=0;r.team=0;r.position=r.origin=r.previous={3*layout::tilePixels,3*layout::tilePixels};r.velocity={600,0};w.rockets.push_back(r);
    for(int t=0;t<120;++t)w.tick(1.0/120);check(!w.rockets.empty()&&w.rockets.front().exploded&&w.rockets.front().position.x<=wallLeft+1,"a rocket explodes at a layout wall");}
   {bool carSeen=false;double worst=1e9;const auto* hall=layout::builtIn("pillar-hall");for(int seed=0;seed<4;++seed){Simulation w;w.configureTeams(match({{Guy::RCCar},{Guy::Angry}},hall),600+std::uint64_t(seed));w.start();
     for(int t=0;t<2400&&w.phase==Phase::Running;++t){w.tick(1.0/120);for(const auto& car:w.rcCars){carSeen=true;for(const auto& z:walls(w)){const auto b=terrain::bounds(z,w.area);if(car.position.x>b.left&&car.position.x<b.right&&car.position.y>b.top&&car.position.y<b.bottom)worst=-1;}}}}
    check(carSeen&&worst>0,"the RC car never drives into a layout wall");}}
  // ---- Walls stop summons ---------------------------------------------------------------------------------------------------------------------
  {const auto* hall=layout::builtIn("pillar-hall");Simulation w;w.configureTeams(match({{Guy::Necromancer},{Guy::Dummy}},hall),11);w.start();double worst=0;
   Fighter& necro=w.fighters[0];const bool raised=w.raiseSkeleton(necro,{8*layout::tilePixels,5.2*layout::tilePixels});check(raised,"a skeleton can be raised on a layout");const std::size_t before=w.fighters.size();
   for(int t=0;t<2400&&w.phase==Phase::Running;++t){w.tick(1.0/120);for(const auto& f:w.fighters)if(f.alive())worst=std::max(worst,overlap(w,f));}
   check(before>=3&&worst<6,"summons stay out of the walls too (deepest "+std::to_string(worst)+" px)");}
  // ---- Zones from a layout work like zones from the Area screen ---------------------------------------------------------------------------------------
  {const auto* lake=layout::builtIn("lava-lake");Simulation w;w.configureTeams(match(quad,lake),19);const bool lava=std::any_of(w.terrainSetup.zones.begin(),w.terrainSetup.zones.end(),[](const auto& z){return z.type==terrain::Type::Lava;});check(lava,"the layout's lava becomes a Lava zone");
   const auto surface=terrain::surface(w.terrainSetup.zones,{7.5*layout::tilePixels,7.5*layout::tilePixels},w.area);check(surface.ice>0,"the layout's ice slows the surface like an Ice zone");
   w.start();bool burned=false;for(auto& f:w.fighters)if(f.team==0){f.position={w.area.right/2,w.area.bottom/2};f.previous=f.position;}for(int t=0;t<240;++t){w.tick(1.0/120);for(const auto& f:w.fighters)if(f.terrainStatus.burnRemaining>0)burned=true;}check(burned,"standing on a layout's lava burns a Guy");}
  std::cout<<checks<<" layout simulation checks passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<"Layout simulation check "<<checks<<": "<<e.what()<<'\n';return 1;}
}
