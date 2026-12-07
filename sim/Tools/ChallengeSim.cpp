// The Challenge bot harness (development tool and the challenge_bot_smoke test; not shipped).
// Plays Challenges headlessly with the Fight Computer in the player's place and reports how often it wins. Deterministic: the same
// build, data, seed and options give the same table.
//   guy_challenge_sim [--seeds 40] [--seed 1000] [--cap 180] [--threads N] [--challenge id,...] [--tier easy,...] [--level 1,2,3,4]
//                     [--override file.json] [--report table.md] [--runs runs.csv] [--json summary.json]
//   guy_challenge_sim --list             (each Challenge with the Classic HP of its two Guys)
//   guy_challenge_sim --smoke            (every Challenge and tier once, twice over; fails unless both passes agree)
// --override tries other numbers without a rebuild: {"<challenge id>":{"hard":{"foePower":1.2}, "expert":{...}}}, each applied on top
// of that tier's numbers from the data file. See Docs/CHALLENGE_BALANCE.md.
#include "Gameplay/Simulation.hpp"
#include "AI/Knowledge.hpp"
#include "Challenges/Challenges.hpp"
#include "Mods/Json.hpp"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
using namespace gf;
namespace {
struct Job {const challenge::Definition* d{};challenge::Tier tier{};int level{};std::uint64_t seed{};};
enum class End {Won,Died,TimeUp,Stalemate,Failed};
const char* endName(End e){return e==End::Won?"won":e==End::Died?"died":e==End::TimeUp?"time ran out":e==End::Stalemate?"no result":"could not start";}
struct Result {End end{End::Failed};double time{},foeLeft{},heroLeft{};int wave{};std::uint64_t hash{};};
Result play(const Job& job,double cap){
 Result r;const auto& d=*job.d;auto made=challenge::setup(d,job.tier);if(!made)return r;auto setup=*made;
 auto& hero=setup.stats[std::size_t(TeamMatchSetup::sourceIndex(0,0))];hero.guyType=GuyType::Computer;hero.smartAi=true;hero.difficulty=job.level;hero.autoAim=true;setup.explicitControl=true;
 auto w=std::make_unique<Simulation>();w->cactusUnlocked=w->packUnlocked=true;w->challenge.emplace(d,733,job.tier);w->mode=Mode::Game;w->balanced=false;
 if(!w->configureTeams(setup,job.seed))return r;w->start();
 constexpr double step=1.0/120;const double limit=d.tuning(job.tier).limit>0?d.tuning(job.tier).limit+10:cap;
 for(double t=0;t<limit&&w->phase!=Phase::Finished;t+=step)w->tick(step);
 double heroHp=0,heroMax=1,foeHp=0,foeMax=0;for(const auto& f:w->fighters){if(f.rosterSlot<0)continue;if(f.team==0){heroHp=std::max(0.0,f.hp);heroMax=f.maxHp;}else{foeHp+=std::max(0.0,f.hp);foeMax+=f.maxHp;}}
 r.time=w->challenge->stats.elapsed;r.heroLeft=heroHp/heroMax;r.foeLeft=foeMax>0?foeHp/foeMax:0;r.wave=w->challenge->wave+1;r.hash=w->stateHash();
 if(w->phase!=Phase::Finished)r.end=End::Stalemate;else if(w->winner==0)r.end=End::Won;else if(heroHp<=0)r.end=End::Died;else r.end=End::TimeUp;
 return r;}
std::vector<std::string> split(const std::string& s){std::vector<std::string> out;std::stringstream in(s);for(std::string part;std::getline(in,part,',');)if(!part.empty())out.push_back(part);return out;}
void runAll(const std::vector<Job>& jobs,std::vector<Result>& results,double cap,unsigned threads){
 results.assign(jobs.size(),{});std::atomic<std::size_t> next{0};
 auto work=[&]{for(std::size_t i;(i=next.fetch_add(1))<jobs.size();)results[i]=play(jobs[i],cap);};
 std::vector<std::thread> pool;for(unsigned i=1;i<threads;++i)pool.emplace_back(work);work();for(auto& t:pool)t.join();}
}
int main(int argc,char** argv){
 int seeds=40;std::uint64_t base=1000;double cap=180;unsigned threads=std::max(1u,std::thread::hardware_concurrency());bool smoke=false;
 std::vector<std::string> only,tiers,levels;std::string overridePath,reportPath,runsPath,jsonPath;
 for(int i=1;i<argc;++i){const std::string a=argv[i];auto value=[&]{if(++i>=argc){std::cerr<<"missing value after "<<a<<'\n';std::exit(2);}return std::string(argv[i]);};
  if(a=="--seeds")seeds=std::max(1,std::atoi(value().c_str()));else if(a=="--seed")base=std::strtoull(value().c_str(),nullptr,10);else if(a=="--cap")cap=std::max(10.0,std::atof(value().c_str()));else if(a=="--threads")threads=unsigned(std::max(1,std::atoi(value().c_str())));
  else if(a=="--challenge")only=split(value());else if(a=="--tier")tiers=split(value());else if(a=="--level")levels=split(value());else if(a=="--override")overridePath=value();else if(a=="--report")reportPath=value();else if(a=="--runs")runsPath=value();else if(a=="--json")jsonPath=value();else if(a=="--smoke")smoke=true;
  else if(a=="--list"){for(const auto& d:challenge::catalog())std::printf("%s %.0f %.0f\n",std::string(d.id).c_str(),memberDefaults(d.left,false).hp,d.right?memberDefaults(*d.right,false).hp:0.0);return 0;}
  else{std::cerr<<"unknown option "<<a<<'\n';return 2;}}
 // A copy of the catalog, so that --override can change its numbers.
 std::vector<challenge::Definition> all=challenge::catalog();
 if(!overridePath.empty()){std::ifstream in(overridePath,std::ios::binary);std::stringstream text;text<<in.rdbuf();
  try{const auto root=json::parse(text.str());for(const auto& [id,perTier]:root.object){bool found=false;for(auto& d:all)if(d.id==id){found=true;for(int t=0;t<challenge::tierCount;++t)if(const auto* change=perTier.find(challenge::tierKey(challenge::Tier(t))))if(!challenge::detail::readTuning(*change,d.tiers[std::size_t(t)])){std::cerr<<"invalid numbers for "<<id<<'\n';return 2;}}if(!found){std::cerr<<"unknown Challenge "<<id<<'\n';return 2;}}}
  catch(const std::exception& e){std::cerr<<"could not read the override: "<<e.what()<<'\n';return 2;}}
 if(smoke){seeds=1;cap=std::min(cap,60.0);if(levels.empty())levels={"1","4"};}
 if(levels.empty())levels={"1","2","3","4"};
 std::vector<Job> jobs;
 for(const auto& d:all){if(!only.empty()&&std::find(only.begin(),only.end(),std::string(d.id))==only.end())continue;
  for(int t=0;t<challenge::tierCount;++t){if(!tiers.empty()&&std::find(tiers.begin(),tiers.end(),std::string(challenge::tierKey(challenge::Tier(t))))==tiers.end())continue;
   for(const auto& level:levels){const int l=std::clamp(std::atoi(level.c_str()),1,4);for(int s=0;s<seeds;++s)jobs.push_back({&d,challenge::Tier(t),l,base+std::uint64_t(s)*104729});}}}
 if(jobs.empty()){std::cerr<<"nothing to play\n";return 2;}
 std::vector<Result> results;runAll(jobs,results,cap,threads);
 if(smoke){std::vector<Result> again;runAll(jobs,again,cap,1);int bad=0,wins=0;
  for(std::size_t i=0;i<jobs.size();++i){if(results[i].end==End::Failed){++bad;std::cerr<<"could not start "<<jobs[i].d->id<<'\n';}if(results[i].hash!=again[i].hash||results[i].end!=again[i].end){++bad;std::cerr<<"not the same twice: "<<jobs[i].d->id<<' '<<challenge::tierName(jobs[i].tier)<<" level "<<jobs[i].level<<'\n';}if(results[i].end==End::Won)++wins;}
  if(wins==0){++bad;std::cerr<<"the bot never won\n";}
  if(bad){std::cerr<<bad<<" bot harness problems\n";return 1;}std::cout<<jobs.size()<<" bot runs agreed twice ("<<wins<<" wins)\n";return 0;}
 if(!runsPath.empty()){std::ofstream out(runsPath);out<<"challenge,tier,ai_level,seed,end,seconds,hero_hp_left,opponent_hp_left,wave\n";for(std::size_t i=0;i<jobs.size();++i){const auto& j=jobs[i];const auto& r=results[i];out<<j.d->id<<','<<challenge::tierKey(j.tier)<<','<<j.level<<','<<j.seed<<','<<endName(r.end)<<','<<r.time<<','<<r.heroLeft<<','<<r.foeLeft<<','<<r.wave<<'\n';}}
 struct Cell {int games{},won{},died{},time{},none{};std::vector<double> winTimes;double foeLeft{};int losses{};};
 std::vector<std::pair<std::string,Cell>> cells;auto root=json::Value::makeObject();
 for(std::size_t i=0;i<jobs.size();++i){const auto& j=jobs[i];const auto& r=results[i];const std::string key=std::string(j.d->name)+" | "+challenge::tierName(j.tier)+" | "+ai::level(j.level).name;
  if(cells.empty()||cells.back().first!=key)cells.push_back({key,{}});auto& c=cells.back().second;++c.games;if(r.end==End::Won){++c.won;c.winTimes.push_back(r.time);}else{++c.losses;c.foeLeft+=r.foeLeft;if(r.end==End::Died)++c.died;else if(r.end==End::TimeUp)++c.time;else ++c.none;}}
 std::ostringstream table;table<<"Seeds "<<base<<" + 104729 x n (n = 0.."<<seeds-1<<"), no-result cap "<<cap<<" s.\n\n| Challenge | Tier | Bot (AI level) | Wins | Median win (s) | Lost: died / time / no result | Opponent HP left in losses |\n|---|---|---|---:|---:|---|---:|\n";
 for(auto& [key,c]:cells){std::sort(c.winTimes.begin(),c.winTimes.end());char line[220];std::snprintf(line,sizeof line," | %d%% | %s | %d / %d / %d | %s |",int(c.won*100.0/c.games+.5),c.winTimes.empty()?"-":std::to_string(int(c.winTimes[c.winTimes.size()/2]+.5)).c_str(),c.died,c.time,c.none,c.losses?(std::to_string(int(c.foeLeft*100/c.losses+.5))+"%").c_str():"-");table<<"| "<<key<<line<<'\n';}
 std::cout<<table.str();if(!reportPath.empty())std::ofstream(reportPath)<<table.str();
 if(!jsonPath.empty()){std::ofstream out(jsonPath);out<<"[";bool first=true;std::size_t i=0;for(const auto& [key,c]:cells){while(i<jobs.size()){const auto& j=jobs[i];if(std::string(j.d->name)+" | "+challenge::tierName(j.tier)+" | "+ai::level(j.level).name==key)break;++i;}const auto& j=jobs[std::min(i,jobs.size()-1)];out<<(first?"":",")<<"\n{\"id\":\""<<j.d->id<<"\",\"tier\":\""<<challenge::tierKey(j.tier)<<"\",\"level\":"<<j.level<<",\"games\":"<<c.games<<",\"wins\":"<<c.won<<",\"died\":"<<c.died<<",\"time\":"<<c.time<<",\"none\":"<<c.none<<",\"median\":"<<(c.winTimes.empty()?0:c.winTimes[c.winTimes.size()/2])<<",\"foeLeft\":"<<(c.losses?c.foeLeft/c.losses:0)<<"}";first=false;}out<<"\n]\n";}
 return 0;}
