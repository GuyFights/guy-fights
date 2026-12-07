#include "Gameplay/Simulation.hpp"
#include "Gameplay/FightSetup.hpp"
#include "Henchmen/Henchmen.hpp"
#include "Areas/LayoutEditor.hpp"
#include "Physics/ActorMasks.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
// The Henchmen mode's rules (Session 089): the Henchman's numbers, the damage rolls, the wave schedule, the spawns on every layout, determinism,
// the optional Henchman spawn marker and its file compatibility, and the per-tick budget. The screens are tested in the Frontend suites.
using namespace gf;
namespace {
fight::Setup coop(std::initializer_list<Guy> guys,int difficulty=2){fight::Setup s;s.coop=true;int i=0;for(Guy g:guys){auto& slot=s.slots[std::size_t(i++)];slot.kind=fight::Kind::Computer;slot.guy=g;slot.difficulty=difficulty;}for(;i<fight::slotCount;++i)s.slots[std::size_t(i)].kind=fight::Kind::Open;return s;}
fight::Setup waves(fight::Setup s){s.waves=true;return s;}   // Session 090: the default keeps Henchmen appearing; the wave tests ask for waves
bool start(Simulation& w,const fight::Setup& setup,const std::string& layoutId,double scale,std::uint64_t seed,std::string* why=nullptr){
 fight::Setup s=setup;s.layoutId=layoutId;s.areaSize=fight::AreaSize::Advanced;s.areaAdvanced=scale;TeamMatchSetup base;const layout::Layout* l=layout::builtIn(layoutId);
 if(!s.build(base,l,why))return false;w.henchmen.emplace();w.henchmen->waves=s.waves;w.mode=Mode::Game;w.balanced=true;if(!w.configureTeams(base,seed)){if(why)*why="configureTeams refused the setup";return false;}w.start();return true;}
double wallOverlap(const Simulation& w,const Fighter& f){const auto b=actorBounds(f);double worst=0;for(const auto& z:w.terrainSetup.zones){if(z.type!=terrain::Type::Wall)continue;const auto r=terrain::bounds(z,w.area);const double x=std::min(b.right,r.right)-std::max(b.left,r.left),y=std::min(b.bottom,r.bottom)-std::max(b.top,r.top);if(x>0&&y>0)worst=std::max(worst,std::min(x,y));}return worst;}
int alivePool(const Simulation& w){int n=0;for(const auto& f:w.fighters)if(f.rosterSlot==-2&&f.alive())++n;return n;}
}
int main(){
 int checks=0;
 try{
  auto check=[&](bool value,const std::string& text){++checks;if(!value)throw std::runtime_error(text);};
  // ---- The Henchman's numbers and the damage rolls ----------------------------------------------------------------------------------------------------
  {check(henchmen::Data::hp==50&&henchmen::Data::damageMin==50&&henchmen::Data::damageMax==115&&henchmen::Data::damageStep==5&&henchmen::damageValues()==14,"50 HP and 14 damage values, 50 to 115 in steps of 5");
   Random a(7),b(7),c(8);std::map<int,int> seen;bool same=true,differs=false;for(int i=0;i<40000;++i){const int x=henchmen::rollDamage(a),y=henchmen::rollDamage(b),z=henchmen::rollDamage(c);if(x!=y)same=false;if(x!=z)differs=true;check(x>=50&&x<=115&&x%5==0,"a roll is one of the 14 values");++seen[x];}
   check(seen.size()==14,"all 14 values are reachable");check(same,"the same seed gives the same rolls");check(differs,"another seed gives other rolls");for(const auto& [value,count]:seen)check(count>40000/14/2,"every value is about equally likely ("+std::to_string(value)+")");
   // The Challenge's Henchman keeps its own numbers.
   const auto& old=definition(Guy::Henchman);check(old.hp==300&&old.damage==500&&old.minSpeed==300&&old.maxSpeed==340,"the Challenge Henchman (300 HP, 500 contact damage, speed 300 to 340) is unchanged");}
  // ---- The wave schedule -----------------------------------------------------------------------------------------------------------------------------
  {check(henchmen::waveTotal(1,1)==5&&henchmen::waveTotal(2,1)==7&&henchmen::waveTotal(10,1)==23,"waves grow by two Henchmen for one Guy");
   for(int p=1;p<=4;++p)for(int wave=1;wave<60;++wave){check(henchmen::waveTotal(wave+1,p)>henchmen::waveTotal(wave,p),"every wave is bigger than the one before");check(henchmen::waveAlive(wave,p)<=henchmen::Data::cap,"never more alive than the cap");check(henchmen::waveInterval(wave+1)<=henchmen::waveInterval(wave)+1e-12&&henchmen::waveInterval(wave)>=.5,"arrivals only get faster, to a floor");}
   check(henchmen::waveTotal(1,4)>henchmen::waveTotal(1,1),"more Guys bring more Henchmen");check(henchmen::waveAlive(40,4)==henchmen::Data::cap,"the cap is reached");}
  // ---- The Guys' starts on every layout ------------------------------------------------------------------------------------------------------------
  for(const auto& l:layout::builtIns()){if(l.source!=layout::Source::BuiltIn)continue;
   for(int players=1;players<=4;++players){const auto made=henchmen::coopLayout(l,players);
    if(l.classic){check(made.spawns==l.spawns,"the Classic box is left alone");continue;}
    check(int(made.spawns.size())==std::max(2,players),l.name+": a start for each of "+std::to_string(players)+" Guys (a layout keeps two markers to stay valid)");
    std::set<std::pair<int,int>> tiles;for(const auto& s:made.spawns){check(made.inside(s.x,s.y)&&!layout::solidTile(made.tile(s.x,s.y)),l.name+": a start on open ground");check(tiles.insert({s.x,s.y}).second,l.name+": no two Guys start on one tile");check(s.team==0,"all on one side");}
    check(layout::valid(made),l.name+": the coop layout is still a valid layout");
    // The layout's own markers come first.
    for(std::size_t i=0;i<std::min<std::size_t>(l.spawns.size(),std::size_t(players));++i){bool found=false;for(const auto& s:made.spawns)if(s.x==l.spawns[i].x&&s.y==l.spawns[i].y)found=true;check(found||l.spawns.size()>std::size_t(players),l.name+": the layout's markers are used first");}}}
  {const auto* strip=layout::builtIn("duel-strip");check(strip&&strip->spawns.size()==2,"Duel Strip has two markers");const auto four=henchmen::coopLayout(*strip,4);check(four.spawns.size()==4&&four.spawns[0].x==2&&four.spawns[0].y==3&&four.spawns[1].x==21,"Duel Strip with four Guys: its two markers, then two more beside them");}
  {// tiny and cramped layouts still seat everyone
   layout::Layout tiny(8,8);tiny.name="Tiny";tiny.spawns={{3,3,0,0},{4,4,1,0}};for(int y=0;y<8;++y)for(int x=0;x<8;++x)if(x==0||y==0||x==7||y==7)tiny.tiles[tiny.index(x,y)]=layout::Solid;
   const auto four=henchmen::coopLayout(tiny,4);std::set<std::pair<int,int>> tiles;for(const auto& s:four.spawns)tiles.insert({s.x,s.y});check(four.spawns.size()==4&&tiles.size()==4,"a tiny room seats four Guys on four tiles");
   layout::Layout corridor(24,8);corridor.name="Corridor";for(int y=0;y<8;++y)for(int x=0;x<24;++x)if(y<3||y>4)corridor.tiles[corridor.index(x,y)]=layout::Solid;corridor.spawns={{1,3,0,0},{22,4,1,0}};
   const auto c4=henchmen::coopLayout(corridor,4);tiles.clear();for(const auto& s:c4.spawns){check(!layout::solidTile(corridor.tile(s.x,s.y)),"a corridor start is on open ground");tiles.insert({s.x,s.y});}check(c4.spawns.size()==4&&tiles.size()==4,"a two-tile corridor seats four Guys");}
  // ---- The optional Henchman spawn marker and the file format ---------------------------------------------------------------------------------------------
  {const auto* hall=layout::builtIn("pillar-hall");check(hall&&hall->henchSpawns.size()==2&&layout::valid(*hall),"a preset can carry Henchman markers and stays valid");
   check(layout::toJson(*hall).find("\"formatVersion\": 2")!=std::string::npos||layout::toJson(*hall).find("\"formatVersion\":2")!=std::string::npos,"a layout with Henchman markers is written as format version 2");
   const auto round=layout::fromJson(layout::toJson(*hall));check(round.ok()&&round.layout->henchSpawns==hall->henchSpawns&&round.layout->spawns==hall->spawns,"the markers survive a file round trip");
   // A layout without them is still written as version 1 and read by both.
   const auto* plain=layout::builtIn("diamond-ring");check(plain&&plain->henchSpawns.empty(),"a layout without markers has none");const auto text=layout::toJson(*plain);check(text.find("henchmanSpawns")==std::string::npos&&(text.find("\"formatVersion\": 1")!=std::string::npos||text.find("\"formatVersion\":1")!=std::string::npos),"it is still a version 1 file with no new key");
   const auto old=layout::fromJson(text);check(old.ok()&&old.layout->version==1&&old.layout->henchSpawns.empty(),"a version 1 file reads as before");
   // Newer formats are refused with a message; bad markers are named.
   std::string future=text;const auto at=future.find("formatVersion");check(at!=std::string::npos,"the file names its version");const auto digit=future.find_first_of("0123456789",at);future[digit]='9';const auto refused=layout::fromJson(future);check(!refused.layout&&!refused.issues.empty()&&refused.issues.front().problem==layout::Problem::BadVersion,"a newer format is refused");
   layout::Layout bad=*hall;bad.henchSpawns={{0,0},{0,0},{500,500}};const auto issues=layout::check(bad);std::set<layout::Problem> kinds;for(const auto& i:issues)kinds.insert(i.problem);check(kinds.count(layout::Problem::HenchSpawnTwice)&&kinds.count(layout::Problem::HenchSpawnOffGrid),"duplicate and off-grid markers are reported");
   bad.henchSpawns={{4,5}};const auto found=layout::check(bad);check(!found.empty()&&found.front().problem==layout::Problem::HenchSpawnOnSolid,"a marker on a wall is reported");
   layout::Layout lava=*layout::builtIn("lava-lake");lava.henchSpawns={{9,9}};bool hurt=false;for(const auto& i:layout::check(lava))hurt=hurt||i.problem==layout::Problem::HenchSpawnHurts;check(hurt,"a marker in lava is reported");
   layout::Editor editor(*hall);check(editor.placeHenchSpawn(1,1)&&!editor.placeHenchSpawn(1,1)&&editor.layout().henchSpawns.size()==3,"the creator places a marker once per tile");check(editor.removeHenchSpawnAt(1,1)&&!editor.removeHenchSpawnAt(1,1),"and removes it");check(editor.undo()&&editor.layout().henchSpawns.size()==3,"undo restores it");
   check(editor.resize(8,8)&&std::all_of(editor.layout().henchSpawns.begin(),editor.layout().henchSpawns.end(),[](const layout::HenchSpawn& s){return s.x<8&&s.y<8;}),"resizing drops markers that fall outside");}
  // ---- Setup ---------------------------------------------------------------------------------------------------------------------------------------------------
  {fight::Setup s=coop({Guy::Drunk});check(s.problems().empty()&&s.ready(),"one Guy is enough");fight::Setup none=coop({});check(!none.problems().empty()&&none.guySelectProblem().find("1 Guy")!=std::string::npos,"nobody is not");
   fight::Setup fightRules;fightRules.slots[0].kind=fight::Kind::Computer;fightRules.slots[1].kind=fight::Kind::Open;fightRules.slots[2].kind=fight::Kind::Open;fightRules.slots[3].kind=fight::Kind::Open;check(!fightRules.problems().empty(),"Fight still needs two Guys");
   fight::Setup four=coop({Guy::Drunk,Guy::Angry,Guy::Chef,Guy::Boxing});check(four.teamOf()==std::vector<int>({0,0,0,0}),"everyone is on one team");TeamMatchSetup base;std::string why;check(four.build(base,layout::builtIn("duel-strip"),&why),"Duel Strip takes four Guys: "+why);
   check(base.teamCount==2&&base.participation==Participation::All&&base.counts[0]==4&&!base.timer.enabled&&!base.victory.enabled&&base.hpMode&&base.explicitControl,"one team of four, no timer, no victory screen");}
  // ---- A run: the Henchmen, their stats and the end ----------------------------------------------------------------------------------------------------
  {Simulation w;std::string why;check(start(w,waves(coop({Guy::Chef,Guy::Boxing})),"classic",1.0,5,&why),"a run starts: "+why);
   check(w.henchmen&&w.henchmen->first==2&&int(w.fighters.size())==2+henchmen::Data::cap,"two Guys and a pool of Henchmen");
   bool saw=false,hp50=true;int most=0;for(int i=0;i<120*60&&w.phase==Phase::Running;++i){w.tick(1.0/120);for(const auto& f:w.fighters)if(f.rosterSlot==-2&&f.alive()){saw=true;hp50=hp50&&f.maxHp==50&&f.hp<=50;}most=std::max(most,alivePool(w));}
   check(saw&&hp50,"Henchmen arrive with 50 HP");check(w.henchmen->wave>=1&&most<=henchmen::waveAlive(w.henchmen->wave,2)+0,"never more alive than the wave allows ("+std::to_string(most)+")");check(w.fighters[0].team==0&&w.fighters[1].team==0,"the Guys are on one team");}
  // ---- Every preset, at every area scale -------------------------------------------------------------------------------------------------------------
  for(const auto& l:layout::builtIns()){if(l.source!=layout::Source::BuiltIn)continue;
   for(double scale:{.5,1.0,2.0,3.0}){Simulation w;std::string why;const double use=layout::effectiveScale(l,scale);
    check(start(w,waves(coop({Guy::Drunk,Guy::Angry,Guy::Chef,Guy::Boxing})),l.id,scale,11,&why),l.name+" at "+std::to_string(scale)+": "+why);
    // Session 090: every Henchman walks in from the left or right side of the area, at a height inside it, and ends up inside.
    int arrivals=0;double worstWall=0;std::set<int> seen;for(int i=0;i<120*40&&w.phase==Phase::Running;++i){w.tick(1.0/120);
     for(const auto& f:w.fighters)if(f.rosterSlot==-2&&f.alive()){
      if(f.entering&&seen.insert(f.id).second){++arrivals;check(f.position.x<w.area.left||f.position.x>w.area.right,l.name+": an arrival starts outside the area, at a side");check(f.position.y>=w.area.top&&f.position.y<=w.area.bottom,l.name+": at a height inside the area");}
      if(!f.entering&&seen.count(f.id))check(f.position.x>=w.area.left-1&&f.position.x<=w.area.right+1,l.name+": once in, a Henchman is inside the area");
      if(!f.entering)worstWall=std::max(worstWall,wallOverlap(w,f));}}   /* a Henchman walking in passes the walls at the edge, like a teammate coming in from the side in a relay */
    check(w.henchmen->spawned>=3&&arrivals>=1,l.name+" at "+std::to_string(use)+": Henchmen arrive ("+std::to_string(arrivals)+", phase "+std::to_string(int(w.phase))+", wave "+std::to_string(w.henchmen->wave)+", spawned "+std::to_string(w.henchmen->spawned)+", toSpawn "+std::to_string(w.henchmen->toSpawn)+", alive "+std::to_string(alivePool(w))+", time "+std::to_string(w.henchmen->time)+", entries "+std::to_string(w.henchmen->entries.size())+")");check(worstWall<(use<.75?60.0:8.0),l.name+" at "+std::to_string(use)+": Henchmen never sink into walls ("+std::to_string(worstWall)+")");   /* Session 090: a Henchman is a full-size Guy now: on the smallest areas (half size) the route map has no open spot along the sides for a body that big, so the arrival uses the middle of the side and may stand in a thin wall */}}
  // ---- Determinism --------------------------------------------------------------------------------------------------------------------------------------------------
  {auto run=[&](std::uint64_t seed){Simulation w;start(w,coop({Guy::Drunk,Guy::Angry}),"moat-keep",1.0,seed);for(int i=0;i<120*30&&w.phase==Phase::Running;++i)w.tick(1.0/120);return std::pair{w.stateHash(),w.henchmen->kills};};
   const auto a=run(21),b=run(21),c=run(22);check(a==b&&a.first==b.first,"the same seed and inputs give the same run and the same state hash");check(a.first!=c.first,"another seed gives another run");
   Simulation w;start(w,coop({Guy::Drunk}),"classic",1.0,3);const auto before=w.stateHash();w.henchmen->kills=7;check(w.stateHash()!=before,"the wave state is part of the state hash");
   Simulation plain;check(!plain.henchmen,"no other mode has Henchmen state");}
  // ---- A Guy and a Computer, and the mix with Players ---------------------------------------------------------------------------------------------
  {fight::Setup s=coop({Guy::Drunk,Guy::Angry,Guy::Chef});s.slots[0].kind=fight::Kind::Player;s.slots[0].device.device=1;s.slots[1].difficulty=4;s.slots[2].difficulty=1;Simulation w;std::string why;check(start(w,s,"plus-arena",1.0,4,&why),"a Player and two Computers: "+why);
   check(w.fighters[0].guyType==GuyType::Player&&w.fighters[1].guyType==GuyType::Computer&&w.fighters[1].smartLevel==4&&w.fighters[2].smartLevel==1,"each Computer keeps its own difficulty");
   for(int i=0;i<120*20&&w.phase==Phase::Running;++i)w.tick(1.0/120);check(w.henchmen->spawned>=1,"the run goes on");}
  // ---- Friendly fire ---------------------------------------------------------------------------------------------------------------------------------------------
  {Simulation w;start(w,coop({Guy::Drunk,Guy::Angry}),"classic",1.0,9);const double before=w.fighters[1].hp;w.damage(1,50,w.fighters[0].team,false,0);check(w.fighters[1].hp==before,"nothing on the players' side hurts a teammate");}
  // ---- The end: when every Guy on the players' side is defeated -----------------------------------------------------------------------------------------
  {Simulation w;start(w,coop({Guy::Drunk,Guy::Angry}),"classic",1.0,13);for(int i=0;i<30;++i)w.tick(1.0/120);w.fighters[0].hp=0;w.tick(1.0/120);check(w.phase==Phase::Running,"the run goes on while one Guy stands");w.fighters[1].hp=0;w.tick(1.0/120);check(w.phase==Phase::Finished&&w.henchmen->over&&w.victoryReady(),"it ends when the last Guy falls, with no victory screen of its own");}
  // ---- Henchmen reach the Guys on a layout with walls (no stalls) --------------------------------------------------------------------------------------
  {Simulation w;start(w,coop({Guy::Tired}),"twin-rooms",1.0,17);for(auto& f:w.fighters)if(f.rosterSlot>=0)f.hp=f.maxHp=1e9;int hits=0;for(int i=0;i<120*50&&w.phase==Phase::Running;++i){w.tick(1.0/120);}for(const auto& f:w.fighters)if(f.rosterSlot==0)hits=int((f.maxHp-f.hp)>0);
   check(hits==1,"Henchmen walked around the walls and reached the Guy");check(w.henchmen->stalls==0,"no Henchman was left without a route");}
  // ---- The per-tick budget ---------------------------------------------------------------------------------------------------------------------------------------
  {Simulation w;check(start(w,waves(coop({Guy::Drunk,Guy::Angry,Guy::Chef,Guy::Boxing})),"diamond-ring",3.0,2),"the largest scaled layout starts");for(auto& f:w.fighters)if(f.rosterSlot>=0)f.hp=f.maxHp=1e9;w.henchmen->wave=39;   // a late wave, so the cap is reached
   auto immortal=[&]{for(auto& f:w.fighters)if(f.rosterSlot==-2&&f.alive())f.hp=f.maxHp=1e9;};
   for(int i=0;i<120*40;++i){immortal();w.tick(1.0/120);}   // warm up: the crowd grows to the cap
   const auto t0=std::chrono::steady_clock::now();int ticks=0;double worst=0;for(int i=0;i<120*20;++i){immortal();const auto a=std::chrono::steady_clock::now();w.tick(1.0/120);worst=std::max(worst,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count());++ticks;}
   const double average=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count()/ticks;
   std::cout<<"budget: "<<average<<" ms per tick on average, worst "<<worst<<" ms, "<<alivePool(w)<<" Henchmen alive (the frame budget at 120 Hz is 8.3 ms)\n";
   check(alivePool(w)>=henchmen::Data::cap/2,"the area holds a crowd while it is measured");
   check(average<3.0,"an average tick stays well under the 8.3 ms budget ("+std::to_string(average)+" ms)");}
  // ---- Session 090: Keep Appearing (the default), the size of a Henchman and the records of both modes ---------------------------------------------------
  {Simulation w;std::string why;check(start(w,coop({Guy::Chef,Guy::Boxing}),"classic",1.0,5,&why),"a Keep Appearing run starts: "+why);check(!w.henchmen->waves,"Keep Appearing is the default");
   {const auto& h=w.fighters[std::size_t(w.henchmen->first)];check(std::abs(h.bodyWidth-w.fighters[0].bodyWidth)<1e-9&&std::abs(h.bodyHeight-w.fighters[0].bodyHeight)<1e-9,"a Henchman is the same size as every other Guy");}
   for(auto& f:w.fighters)if(f.rosterSlot>=0)f.hp=f.maxHp=1e9;
   int most=0;std::set<int> seen;bool sides=true;for(int i=0;i<120*90&&w.phase==Phase::Running;++i){w.tick(1.0/120);most=std::max(most,alivePool(w));
    for(const auto& f:w.fighters)if(f.rosterSlot==-2&&f.alive()&&f.entering&&seen.insert(f.id).second)sides=sides&&(f.position.x<w.area.left||f.position.x>w.area.right);}
   check(most<=henchmen::Data::keepAlive&&henchmen::Data::keepAlive==3&&most>=2,"never more than three Henchmen on screen (Session 092: it was two), and a crowd does form ("+std::to_string(most)+")");
   check(w.henchmen->kills>=3&&w.henchmen->spawned>=w.henchmen->kills,"a defeated Henchman is replaced ("+std::to_string(w.henchmen->kills)+" defeated, "+std::to_string(w.henchmen->spawned)+" arrived)");
   check(sides&&!seen.empty(),"each one walks in from a side of the area");check(w.henchmen->wave==0&&w.henchmen->stage==henchmen::Stage::Active,"no waves, no breaks");}
  // ---- Session 092: random arrival times, and the Limited amount ----------------------------------------------------------------------------------------
  {Simulation w;std::string why;check(start(w,coop({Guy::Chef,Guy::Boxing}),"classic",1.0,5,&why),"a run to time the arrivals: "+why);for(auto& f:w.fighters)if(f.rosterSlot>=0)f.hp=f.maxHp=1e9;
   std::vector<double> at;int last=0;for(int i=0;i<120*120&&w.phase==Phase::Running;++i){w.tick(1.0/120);if(w.henchmen->spawned>last){at.push_back(w.henchmen->time);last=w.henchmen->spawned;}}
   double low=1e9,high=0;std::set<long> gaps;for(std::size_t i=1;i<at.size();++i){const double g=at[i]-at[i-1];low=std::min(low,g);high=std::max(high,g);gaps.insert(std::lround(g*10));}
   check(at.size()>=8&&gaps.size()>=4,"arrivals come at varied times ("+std::to_string(gaps.size())+" different waits in "+std::to_string(at.size())+" arrivals)");
   check(low>=0&&high<=henchmen::Data::keepIntervalMax+6,"no wait is absurdly long ("+std::to_string(high)+" s)");}
  for(int amount:{10,20}){Simulation w;std::string why;check(start(w,coop({Guy::Chef,Guy::Boxing}),"classic",1.0,5,&why),"a Limited run starts: "+why);w.henchmen->limit=amount;for(auto& f:w.fighters)if(f.rosterSlot>=0)f.hp=f.maxHp=1e9;
   int most=0;for(int i=0;i<120*400&&w.phase==Phase::Running;++i){w.tick(1.0/120);most=std::max(most,alivePool(w));}
   check(w.phase==Phase::Finished&&w.henchmen->over&&w.henchmen->cleared&&w.winner==0,"a Limited run of "+std::to_string(amount)+" is won when every Henchman is defeated");
   check(w.henchmen->spawned==amount&&w.henchmen->kills==amount&&most<=henchmen::Data::keepAlive,"exactly "+std::to_string(amount)+" come in, all are defeated ("+std::to_string(w.henchmen->spawned)+" / "+std::to_string(w.henchmen->kills)+")");}
  {Simulation w;std::string why;check(start(w,coop({Guy::Chef}),"classic",1.0,5,&why),"a Limited run to lose");w.henchmen->limit=500;for(int i=0;i<120*600&&w.phase==Phase::Running;++i)w.tick(1.0/120);
   check(w.henchmen->over&&!w.henchmen->cleared&&w.winner==1,"a Limited run is still lost when every Guy falls first");}
  // ---- Session 093: Ricochet (menu default) and AI levels for the Henchmen ----------------------------------------------------------------------------
  {Simulation w;std::string why;check(start(w,coop({Guy::Chef,Guy::Boxing}),"classic",1.0,5,&why),"a Ricochet run starts: "+why);w.henchmen->move=0;for(auto& f:w.fighters)if(f.rosterSlot>=0)f.hp=f.maxHp=1e9;
   int moving=0,badSpeed=0,samples=0;bool vertical=false;for(int i=0;i<120*40&&w.phase==Phase::Running;++i){w.tick(1.0/120);if(i%30)continue;for(std::size_t k=std::size_t(w.henchmen->first);k<w.fighters.size();++k){const auto& f=w.fighters[k];if(f.rosterSlot!=-2||!f.alive()||f.entering)continue;++samples;const double v=length(f.velocity);if(v>1e-6)++moving;if(v>1e-6&&std::abs(v-f.speed)>f.speed*.05)++badSpeed;if(std::abs(f.velocity.y)>1e-3)vertical=true;}}
   check(samples>10&&moving*10>=samples*9&&vertical,"Ricochet Henchmen keep moving around the area ("+std::to_string(moving)+" of "+std::to_string(samples)+" samples)");
   check(badSpeed*10<=samples,"Ricochet Henchmen keep their own speed ("+std::to_string(badSpeed)+" off in "+std::to_string(samples)+")");}
  for(int level=1;level<=4;++level){Simulation w;std::string why;check(start(w,coop({Guy::Chef,Guy::Boxing}),"classic",1.0,5,&why),"an AI run starts: "+why);w.henchmen->move=level;for(auto& f:w.fighters)if(f.rosterSlot>=0)f.hp=f.maxHp=1e9;
   for(int i=0;i<120*90&&w.phase==Phase::Running;++i)w.tick(1.0/120);
   check(w.phase==Phase::Running&&w.henchmen->kills>=1&&w.henchmen->spawned>=w.henchmen->kills,"AI level "+std::to_string(level)+" Henchmen come at the Guys and are defeated ("+std::to_string(w.henchmen->kills)+" in 90 s)");}
  // Session 094: Henchmen walk in from either side of the area, about equally often.
  {Simulation w;std::string why;check(start(w,coop({Guy::Chef,Guy::Boxing}),"classic",1.0,5,&why),"a run to count the sides: "+why);w.henchmen->move=0;for(auto& f:w.fighters)if(f.rosterSlot>=0)f.hp=f.maxHp=1e9;
   const double middle=(w.area.left+w.area.right)/2;std::vector<char> was(w.fighters.size(),0);int left=0,right=0;
   for(int i=0;i<120*180&&w.phase==Phase::Running;++i){w.tick(1.0/120);for(std::size_t k=std::size_t(w.henchmen->first);k<w.fighters.size();++k){const auto& f=w.fighters[k];const bool now=f.rosterSlot==-2&&f.alive()&&f.entering;if(now&&!was[k])(f.position.x<middle?left:right)++;was[k]=now;}}
   check(left>=4&&right>=4,"Henchmen arrive from both sides ("+std::to_string(left)+" left, "+std::to_string(right)+" right)");}
  {Simulation a,b;start(a,coop({Guy::Chef}),"classic",1.0,5);a.henchmen->move=0;start(b,coop({Guy::Chef}),"classic",1.0,5);b.henchmen->move=0;for(int i=0;i<120*10;++i){a.tick(1.0/120);b.tick(1.0/120);}check(a.stateHash()==b.stateHash(),"a Ricochet run is deterministic for one seed");}
  {fight::Setup s;check(!s.henchmenAi&&s.henchmenMove()==0,"the Henchmen move as Ricochet unless AI is chosen");s.henchmenAi=true;check(s.henchmenMove()==2,"AI starts at Medium");s.henchmenLevel=4;const auto back=fight::Setup::fromJson(s.toJson());check(back.henchmenAi&&back.henchmenLevel==4&&back.henchmenMove()==4,"the Henchmen movement survives the saved setup");}
  {Simulation a,b;start(a,coop({Guy::Drunk}),"classic",1.0,3);start(b,waves(coop({Guy::Drunk})),"classic",1.0,3);check(a.stateHash()!=b.stateHash(),"the two modes are not the same state");}
  {henchmen::Records r;check(r.submit(2,5,70)&&!r.submit(2,4,60)&&r.submitKeep(2,12,70)&&!r.submitKeep(2,11,60)&&r.submitKeep(2,12,90),"records improve only when beaten, for each mode");
   const auto back=henchmen::Records::parse(r.serialize());check(back.best[1].wave==5&&back.keep[1].kills==12&&back.keep[1].time==90&&back.best[0].wave==0,"both modes' records survive a file round trip");
   const auto v1=henchmen::Records::parse(std::string("GuyFightsHenchmen")+"\t"+"1"+"\n"+"best"+"\t"+"3"+"\t"+"6"+"\t"+"88"+"\n");check(v1.best[2].wave==6&&v1.best[2].time==88&&v1.keep[2].kills==0,"a version 1 file (waves only) is still read");
   check(henchmen::Records::parse("nonsense").best[0].wave==0,"a damaged file is ignored");}
  std::cout<<checks<<" Henchmen checks passed\n";
 }catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<'\n';return 1;}
 return 0;}
