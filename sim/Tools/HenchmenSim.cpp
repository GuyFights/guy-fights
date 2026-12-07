#include "Gameplay/Simulation.hpp"
#include "Gameplay/FightSetup.hpp"
#include "Henchmen/Henchmen.hpp"
#include "Physics/ActorMasks.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <map>
#include <string>
#include <vector>
// Measures how long Computer Guys survive the Henchmen mode (Session 089), with the same fixed-step simulation the game runs.
//   guy_henchmen_sim [--mode grid|guys] [--waves] [--shard i n] [--seconds 240] [--seeds 3]   (Keep Appearing by default, --waves plays the Waves mode)
// grid: 1 to 4 Computer Guys, difficulty 1 to 4, five layouts, a rotating sample of Guys. guys: each available Guy alone at Normal difficulty.
// Prints one line per run, then the medians. Stalls are Henchmen that had no route to any Guy; stuck are Henchmen that stood still for 3 s far from every Guy.
using namespace gf;
namespace {
struct Result {int wave{},kills{},stalls{},stuck{};double time{};bool ended{};std::string guys;};
bool wavesMode=false;
Result run(const std::vector<Guy>& guys,int difficulty,const std::string& layoutId,std::uint64_t seed,double seconds){
 fight::Setup s;s.coop=true;s.waves=wavesMode;for(std::size_t i=0;i<4;++i){auto& slot=s.slots[i];if(i<guys.size()){slot.kind=fight::Kind::Computer;slot.guy=guys[i];slot.difficulty=difficulty;}else slot.kind=fight::Kind::Open;}
 s.layoutId=layoutId;TeamMatchSetup base;if(!s.build(base,layout::builtIn(layoutId)))return {};Simulation w;w.henchmen.emplace();w.henchmen->waves=wavesMode;w.mode=Mode::Game;w.balanced=true;if(!w.configureTeams(base,seed))return {};w.start();
 Result r;for(const auto g:guys){if(!r.guys.empty())r.guys+="+";r.guys+=definition(g).name;}
 std::vector<Vec2> last(w.fighters.size());std::vector<double> still(w.fighters.size(),0);std::vector<char> counted(w.fighters.size(),0);
 const int ticks=int(seconds*120);for(int i=0;i<ticks&&w.phase==Phase::Running;++i){w.tick(1.0/120);
  if(i%60==0){last.resize(w.fighters.size());still.resize(w.fighters.size(),0);counted.resize(w.fighters.size(),0);for(std::size_t k=std::size_t(w.henchmen->first);k<w.fighters.size();++k){const auto& f=w.fighters[k];if(f.rosterSlot!=-2||!f.alive()){still[k]=0;continue;}double nearest=1e18;for(int g=0;g<w.henchmen->first;++g)if(w.fighters[std::size_t(g)].alive())nearest=std::min(nearest,length(w.fighters[std::size_t(g)].position-f.position));
    if(length(f.position-last[k])<4&&nearest>200)still[k]+=.5;else{still[k]=0;counted[k]=0;}last[k]=f.position;if(still[k]>=3&&!counted[k]){counted[k]=1;++r.stuck;}}}}
 r.wave=w.henchmen->wavesReached();r.kills=w.henchmen->kills;r.stalls=w.henchmen->stalls;r.time=w.henchmen->time;r.ended=w.henchmen->over;return r;}
double median(std::vector<double> v){if(v.empty())return 0;std::sort(v.begin(),v.end());return v[v.size()/2];}
}
int main(int argc,char** argv){
 std::string mode="grid";int shard=0,shards=1,seeds=3;double seconds=240;
 for(int i=1;i<argc;++i){const std::string a=argv[i];if(a=="--mode"&&i+1<argc)mode=argv[++i];else if(a=="--waves")wavesMode=true;else if(a=="--shard"&&i+2<argc){shard=std::atoi(argv[++i]);shards=std::max(1,std::atoi(argv[++i]));}else if(a=="--seconds"&&i+1<argc)seconds=std::atof(argv[++i]);else if(a=="--seeds"&&i+1<argc)seeds=std::atoi(argv[++i]);}
 std::vector<Guy> pool;for(std::size_t i=0;i<roster.size();++i){const auto g=static_cast<Guy>(i);const auto& d=definition(g);if(!d.available||d.dummy||d.summon||d.secret||g==Guy::SuspiciousCactus||std::string(d.name).rfind("Test",0)==0)continue;   /* the internal Test Guys are not part of the roster being measured */pool.push_back(g);}
 int index=0;std::map<std::string,std::vector<double>> byPlayers,byDifficulty,byLayout;std::vector<double> all;int stalls=0,stuck=0,runs=0;
 if(mode=="guys"){
  for(const Guy g:pool){if(index++%shards!=shard)continue;const auto r=run({g},2,"classic",7,seconds);std::cout<<"guy\t"<<r.guys<<"\twave "<<r.wave<<"\tkills "<<r.kills<<"\ttime "<<int(r.time)<<"\tstalls "<<r.stalls<<"\tstuck "<<r.stuck<<'\n';std::cout.flush();}
  return 0;}
 const char* layouts[]={"classic","pillar-hall","moat-keep","twin-rooms","duel-strip"};
 for(int players=1;players<=4;++players)for(int difficulty=0;difficulty<=4;++difficulty)for(const char* layoutId:layouts)for(int seed=0;seed<seeds;++seed){if(index++%shards!=shard)continue;
  std::vector<Guy> team;for(int k=0;k<players;++k)team.push_back(pool[std::size_t((index*7+seed*13+k*11+players*5)%int(pool.size()))]);
  if(std::getenv("HENCHMEN_SIM_TRACE")){std::cerr<<"run "<<players<<" "<<difficulty<<" "<<layoutId<<" seed "<<seed<<" guys";for(const auto g:team)std::cerr<<" "<<int(g);std::cerr<<std::endl;}
  const auto r=run(team,difficulty,layoutId,std::uint64_t(100+seed),seconds);++runs;all.push_back(r.wave);byPlayers[std::to_string(players)].push_back(r.wave);byDifficulty[difficulty==0?std::string("Ricochet"):std::to_string(difficulty)].push_back(r.wave);byLayout[layoutId].push_back(r.wave);stalls+=r.stalls;stuck+=r.stuck;
  std::cout<<players<<"\t"<<difficulty<<"\t"<<layoutId<<"\twave "<<r.wave<<"\tkills "<<r.kills<<"\ttime "<<int(r.time)<<"\t"<<(r.ended?"ended":"alive")<<"\tstalls "<<r.stalls<<"\tstuck "<<r.stuck<<"\t"<<r.guys<<'\n';std::cout.flush();}
 std::cout<<"runs "<<runs<<" median wave "<<median(all)<<" stalls "<<stalls<<" stuck "<<stuck<<'\n';
 for(const auto& [k,v]:byPlayers)std::cout<<"players "<<k<<" median wave "<<median(v)<<'\n';for(const auto& [k,v]:byDifficulty)std::cout<<"difficulty "<<k<<" median wave "<<median(v)<<'\n';for(const auto& [k,v]:byLayout)std::cout<<"layout "<<k<<" median wave "<<median(v)<<'\n';
 return 0;}
