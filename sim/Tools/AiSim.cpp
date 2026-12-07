// Development tool (not a test, not shipped): measures the Fight Computer with the Balanced rules.
//   guy_ai_sim levels [seeds=8] [seconds=60]        mirror matches between levels on several Guys and layouts
//   guy_ai_sim guys [level=4] [seeds=2] [seconds=45] every Guy against every other Guy, both played by the Computer: a win rate per Guy
//   guy_ai_sim budget                                time per tick for four Computer Guys on the largest layout
//   guy_ai_sim scaled [seeds=3]                      navigation set-up and time per tick on scaled layouts (area size Small, Medium, Large, the largest allowed), and how long a fight lasts
#include "Gameplay/Simulation.hpp"
#include "Gameplay/FightSetup.hpp"
#include "AI/Knowledge.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>
using namespace gf;
namespace {
struct Result {int winner{-1};double time{};std::uint64_t stuck{},harm{},dodges{};};
TeamMatchSetup build(const std::vector<std::pair<Guy,int>>& guys,const layout::Layout* l,bool teams2v2=false){
 TeamMatchSetup s;s.participation=Participation::All;s.explicitControl=true;s.hpMode=true;int team=0;std::array<int,4> filled{};
 s.teamCount=teams2v2?2:std::max<int>(2,int(guys.size()));s.counts={1,1,1,1};
 for(std::size_t i=0;i<guys.size();++i){const int t=teams2v2?int(i)/2:int(i);const int at=filled[std::size_t(t)]++;s.slots[std::size_t(t)][std::size_t(at)]=guys[i].first;auto& st=s.stats[std::size_t(TeamMatchSetup::sourceIndex(t,at))];st.guyType=GuyType::Computer;st.smartAi=true;st.difficulty=guys[i].second;(void)team;}
 for(int t=0;t<s.teamCount;++t)s.counts[std::size_t(t)]=std::max(1,filled[std::size_t(t)]);
 if(l)s.setLayout(*l);return s;}
Result play(const std::vector<std::pair<Guy,int>>& guys,const layout::Layout* l,std::uint64_t seed,double limit,bool teams2v2=false){
 Simulation* w=new Simulation();w->balanced=true;w->mode=Mode::Game;w->cactusUnlocked=w->packUnlocked=true;Result r;
 if(!w->configureTeams(build(guys,l,teams2v2),seed)){delete w;return r;}w->start();
 for(double t=0;t<limit&&w->phase!=Phase::Finished;t+=1.0/120)w->tick(1.0/120);
 r.winner=w->phase==Phase::Finished?w->winner:-1;r.time=w->elapsed;for(const auto& f:w->fighters){r.stuck+=f.smart.stuckEvents;r.harm+=f.smart.selfHarmCells;r.dodges+=f.smart.dodges;}
 delete w;return r;}
}
int main(int argc,char** argv){
 const std::string mode=argc>1?argv[1]:"";
 if(mode=="levels"){
  const int seeds=argc>2?std::atoi(argv[2]):8;const double limit=argc>3?std::atof(argv[3]):60;
  const Guy guys[]={Guy::Drunk,Guy::Boxing,Guy::Knight,Guy::Chef,Guy::Football,Guy::Magician};const char* layouts[]={"classic","pillar-hall","moat-keep","twin-rooms"};
  const std::pair<int,int> pairs[]={{4,3},{3,2},{2,1},{4,1},{2,2},{3,3}};
  std::printf("| Layout | Guy | Pair | Higher level wins | Lower level wins | No winner | Games |\n|---|---|---|---|---|---|---|\n");
  std::map<std::pair<int,int>,std::array<int,3>> total;
  for(const char* id:layouts){const auto* l=layout::builtIn(id);for(Guy g:guys)for(auto [hi,lo]:pairs){int high=0,low=0,none=0;for(int seed=0;seed<seeds;++seed){const bool swap=seed%2;const auto r=play({{g,swap?lo:hi},{g,swap?hi:lo}},l,100+std::uint64_t(seed)*7919,limit);
     if(r.winner<0)++none;else{const bool highWon=(r.winner==0)!=swap;if(hi==lo){(r.winner==0?high:low)++;}else if(highWon)++high;else ++low;}}
    auto& t=total[{hi,lo}];t[0]+=high;t[1]+=low;t[2]+=none;
    std::printf("| %s | %s | %s v %s | %d | %d | %d | %d |\n",id,roster[std::size_t(g)].name,ai::level(hi).name.c_str(),ai::level(lo).name.c_str(),high,low,none,seeds);std::fflush(stdout);}}
  std::printf("\n| Pair | Higher level (or first side) wins | Lower level (or second side) wins | No winner | Share |\n|---|---|---|---|---|\n");
  for(const auto& [pair,t]:total)std::printf("| %s v %s | %d | %d | %d | %.0f%% |\n",ai::level(pair.first).name.c_str(),ai::level(pair.second).name.c_str(),t[0],t[1],t[2],100.0*t[0]/std::max(1,t[0]+t[1]));
  return 0;}
 if(mode=="guys"){
  const int level=argc>2?std::atoi(argv[2]):4,seeds=argc>3?std::atoi(argv[3]):2;const double limit=argc>4?std::atof(argv[4]):45;
  std::vector<Guy> pool;for(int id=5;id<int(roster.size());++id){const auto& d=roster[std::size_t(id)];if(d.available&&!d.dummy&&!d.summon&&!d.secret)pool.push_back(static_cast<Guy>(id));}
  std::map<int,std::array<int,4>> score;std::uint64_t stuck=0,harm=0;int games=0,unfinished=0;
  for(std::size_t a=0;a<pool.size();++a)for(std::size_t b=a+1;b<pool.size();++b)for(int seed=0;seed<seeds;++seed){const bool swap=seed%2;const auto r=play({{pool[swap?b:a],level},{pool[swap?a:b],level}},&layout::classic(),500+std::uint64_t(seed)*104729,limit);++games;stuck+=r.stuck;harm+=r.harm;
    if(r.winner<0){++unfinished;score[int(pool[a])][2]++;score[int(pool[b])][2]++;}else{const Guy winner=(r.winner==0)!=swap?pool[a]:pool[b],loser=winner==pool[a]?pool[b]:pool[a];score[int(winner)][0]++;score[int(loser)][1]++;}}
  std::printf("Level %s, %d games, %d without a winner after %.0f s, %llu stuck events, %llu ticks in harmful zones\n\n| Guy | Wins | Losses | No winner | Win rate |\n|---|---|---|---|---|\n",ai::level(level).name.c_str(),games,unfinished,limit,(unsigned long long)stuck,(unsigned long long)harm);
  std::vector<std::pair<double,int>> order;for(Guy g:pool){const auto& s=score[int(g)];const double rate=100.0*s[0]/std::max(1,s[0]+s[1]+s[2]);order.push_back({rate,int(g)});}std::sort(order.begin(),order.end());
  for(auto [rate,id]:order){const auto& s=score[id];std::printf("| %s | %d | %d | %d | %.0f%% |\n",roster[std::size_t(id)].name,s[0],s[1],s[2],rate);}
  return 0;}
 if(mode=="scaled"){
  const int seeds=argc>2?std::atoi(argv[2]):3;
  layout::Layout big(32,32);big.id="largest";big.name="Largest";for(int y=4;y<32;y+=8)for(int x=4;x<32;x+=8)for(int dy=0;dy<2;++dy)for(int dx=0;dx<2;++dx)big.tiles[big.index(x+dx,y+dy)]=layout::Solid;big.spawns={{1,2,0,0},{30,2,1,0},{1,29,2,0},{31,30,3,0}};
  struct Item {const char* name;const layout::Layout* l;};const auto& pillar=*layout::builtIn("pillar-hall");const auto& moat=*layout::builtIn("moat-keep");const auto& classic=*layout::builtIn("classic");
  std::printf("| Layout | Scale | Area (px) | Set-up (ms) | Mean tick (us) | 99th (us) | Worst (us) | Mean fight (s) | Fights not finished in 90 s |\n|---|---:|---|---:|---:|---:|---:|---:|---:|\n");
  for(const auto& item:{Item{"Classic Box",&classic},Item{"Pillar Hall",&pillar},Item{"Moat Keep",&moat},Item{"Largest (32 x 32)",&big}}){
   for(const double requested:{1.0,1.5,2.0,3.0}){const double scale=layout::effectiveScale(*item.l,requested);if(requested==3.0&&scale<2.0+1e-9&&item.l!=&big)continue;
    const auto outer=layout::compile(*item.l,scale);
    double setupMs=0,sum=0,worst=0,fightSum=0;std::vector<double> micros;int unfinished=0,fights=0;
    for(int seed=0;seed<seeds;++seed){
     auto setup=build({{Guy::Drunk,4},{Guy::Angry,4},{Guy::Chef,4},{Guy::Boxing,4}},nullptr);setup.areaScale=scale;setup.setLayout(*item.l);
     Simulation* w=new Simulation();w->balanced=true;w->mode=Mode::Game;w->cactusUnlocked=w->packUnlocked=true;
     const auto begin=std::chrono::steady_clock::now();if(!w->configureTeams(setup,9+std::uint64_t(seed))){delete w;continue;}w->start();setupMs+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
     for(int t=0;t<90*120&&w->phase!=Phase::Finished;++t){const auto b0=std::chrono::steady_clock::now();w->tick(1.0/120);const double us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-b0).count();micros.push_back(us);sum+=us;worst=std::max(worst,us);}
     ++fights;fightSum+=w->elapsed;if(w->phase!=Phase::Finished)++unfinished;delete w;}
    std::sort(micros.begin(),micros.end());
    std::printf("| %s | x%.2f | %d x %d | %.1f | %.1f | %.1f | %.0f | %.1f | %d of %d |\n",item.name,scale,outer.outerWidth-42,outer.outerHeight-42,setupMs/std::max(1,seeds),micros.empty()?0.0:sum/double(micros.size()),micros.empty()?0.0:micros[micros.size()*99/100],worst,fights?fightSum/fights:0.0,unfinished,fights);}}
  return 0;}
 if(mode=="budget"){
  layout::Layout big(32,32);big.id="largest";big.name="Largest";for(int y=4;y<32;y+=8)for(int x=4;x<32;x+=8)for(int dy=0;dy<2;++dy)for(int dx=0;dx<2;++dx)big.tiles[big.index(x+dx,y+dy)]=layout::Solid;
  big.spawns={{1,2,0,0},{30,2,1,0},{1,29,2,0},{31,30,3,0}};std::printf("largest layout valid: %s\n",layout::valid(big)?"yes":layout::describe(layout::check(big)).c_str());
  for(int level=1;level<=4;++level){Simulation* w=new Simulation();w->balanced=true;w->mode=Mode::Game;w->configureTeams(build({{Guy::Drunk,level},{Guy::Angry,level},{Guy::Chef,level},{Guy::Boxing,level}},&big),9);w->start();
   std::vector<double> micros;micros.reserve(3600);for(int t=0;t<3600&&w->phase==Phase::Running;++t){const auto begin=std::chrono::steady_clock::now();w->tick(1.0/120);micros.push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count());}
   std::sort(micros.begin(),micros.end());double sum=0;for(double m:micros)sum+=m;std::printf("%s: %zu ticks, mean %.1f us, median %.1f us, 99th %.1f us, worst %.1f us (a 120 Hz tick may take 8333 us)\n",ai::level(level).name.c_str(),micros.size(),sum/std::max<std::size_t>(1,micros.size()),micros[micros.size()/2],micros[micros.size()*99/100],micros.back());delete w;}
  return 0;}
 if(mode=="guylevels"){
  // Difficulty order for one Guy: each level pair in mirror matches (both sides played by the same Guy) on three layouts.
  const int seeds=argc>3?std::atoi(argv[3]):8;const double limit=argc>4?std::atof(argv[4]):90;int id=-1;for(int i=0;i<int(roster.size());++i)if(argc>2&&std::string(argv[2])==roster[std::size_t(i)].name)id=i;if(id<0){std::printf("unknown Guy\n");return 1;}
  const std::pair<int,int> pairs[]={{4,3},{3,2},{2,1},{4,1}};std::printf("| Guy | Pair | Higher level wins | Lower wins | No winner |\n|---|---|---|---|---|\n");
  for(auto [hi,lo]:pairs){int high=0,low=0,none=0;for(const char* layoutId:{"classic","pillar-hall","moat-keep"})for(int seed=0;seed<seeds;++seed){const bool swap=seed%2;const auto r=play({{static_cast<Guy>(id),swap?lo:hi},{static_cast<Guy>(id),swap?hi:lo}},layout::builtIn(layoutId),700+std::uint64_t(seed)*7919,limit);if(r.winner<0)++none;else if((r.winner==0)!=swap)++high;else ++low;}
   std::printf("| %s | %s v %s | %d | %d | %d |\n",roster[std::size_t(id)].name,ai::level(hi).name.c_str(),ai::level(lo).name.c_str(),high,low,none);std::fflush(stdout);}
  return 0;}
 if(mode=="basic"){
  // Each Guy played by the Computer (at `level`) against every other Guy with the Simulation's normal movement, in both places: tells a weak Guy from weak play.
  const int level=argc>2?std::atoi(argv[2]):4,seeds=argc>3?std::atoi(argv[3]):2;const double limit=argc>4?std::atof(argv[4]):60;
  std::vector<Guy> pool;for(int id=5;id<int(roster.size());++id){const auto& d=roster[std::size_t(id)];if(d.available&&!d.dummy&&!d.summon&&!d.secret)pool.push_back(static_cast<Guy>(id));}
  std::printf("| Guy | Computer wins | Losses | No winner | Win rate | Stuck events | Ticks in harmful zones |\n|---|---|---|---|---|---|---|\n");
  const std::string only=argc>5?argv[5]:"";
  for(Guy g:pool){if(!only.empty()&&only!=roster[std::size_t(g)].name)continue;int wins=0,losses=0,none=0;std::uint64_t stuck=0,harm=0;
   for(Guy other:pool){if(other==g)continue;for(int seed=0;seed<seeds;++seed){const bool swap=seed%2;
     Simulation* w=new Simulation();w->balanced=true;w->mode=Mode::Game;w->cactusUnlocked=w->packUnlocked=true;TeamMatchSetup s;s.participation=Participation::All;s.explicitControl=true;s.hpMode=true;s.teamCount=2;s.counts={1,1,1,1};
     const int me=swap?1:0;s.slots[std::size_t(me)][0]=g;s.slots[std::size_t(1-me)][0]=other;auto& st=s.stats[std::size_t(TeamMatchSetup::sourceIndex(me,0))];st.guyType=GuyType::Computer;st.smartAi=true;st.difficulty=level;
     if(!w->configureTeams(s,300+std::uint64_t(seed)*7717)){delete w;continue;}w->start();for(double t=0;t<limit&&w->phase!=Phase::Finished;t+=1.0/120)w->tick(1.0/120);
     if(w->phase!=Phase::Finished||w->winner<0)++none;else if(w->winner==me)++wins;else ++losses;for(const auto& f:w->fighters){stuck+=f.smart.stuckEvents;harm+=f.smart.selfHarmCells;}delete w;}}
   std::printf("| %s | %d | %d | %d | %.0f%% | %llu | %llu |\n",roster[std::size_t(g)].name,wins,losses,none,100.0*wins/std::max(1,wins+losses+none),(unsigned long long)stuck,(unsigned long long)harm);std::fflush(stdout);}
  return 0;}
 if(mode=="panel"){
  // One Guy at a level against a fixed panel of opponents at Normal: a quick check of a profile after a change.
  const int level=argc>3?std::atoi(argv[3]):4,seeds=argc>4?std::atoi(argv[4]):6;const double limit=argc>5?std::atof(argv[5]):90;int id=-1;for(int i=0;i<int(roster.size());++i)if(argc>2&&std::string(argv[2])==roster[std::size_t(i)].name)id=i;if(id<0){std::printf("unknown Guy\n");return 1;}
  const Guy panel[]={Guy::Drunk,Guy::Angry,Guy::Chef,Guy::Boxing,Guy::Knight,Guy::Magician,Guy::Dealer,Guy::Ghost};int wins=0,losses=0,none=0;
  for(Guy opponent:panel)for(int seed=0;seed<seeds;++seed){const bool swap=seed%2;const auto r=play({{static_cast<Guy>(id),swap?2:level},{opponent,swap?level:2}},&layout::classic(),900+std::uint64_t(seed)*977,limit);if(r.winner<0)++none;else if((r.winner==0)!=swap)++wins;else ++losses;}
  std::printf("%s at %s against the panel: %d wins, %d losses, %d without a winner (%.0f%%)\n",roster[std::size_t(id)].name,ai::level(level).name.c_str(),wins,losses,none,100.0*wins/std::max(1,wins+losses+none));return 0;}
 std::printf("usage: guy_ai_sim levels|guys|budget|panel\n");return 1;}
