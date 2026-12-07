// Development tool (not a test, not shipped): Balanced-mode round-robin. Every playable Guy fights every other Guy several times
// (HP match, simulation mode, both sides, different seeds); prints a Markdown table of win rates and flags the outliers.
//   guy_winrate_sim [seeds=6] [seconds=60]
//   guy_winrate_sim duel "<Guy A>" "<Guy B>" [seeds=20] [seconds=60]   (one matchup in detail: winner, time, contact episodes)
#include "Gameplay/Simulation.hpp"
#include "Physics/ActorMasks.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
using namespace gf;
int main(int argc,char** argv){
 // Challenges: each Challenge's duel (the hero moves like a Basic Guy, so the result needs no player) on the old plain box and on its new layout.
 //   guy_winrate_sim challenges [seeds=60]
 // Sizes: the Balanced round robin (every Guy against every other, normal movement) on the Classic Box at each area size.
 //   guy_winrate_sim sizes [seeds=2] [seconds=60]
 if(argc>=2&&std::string(argv[1])=="sizes"){
  const int seeds=argc>2?std::atoi(argv[2]):2;const double limit=argc>3?std::atof(argv[3]):60,step=1.0/120;
  std::vector<int> guys;for(int i=5;i<int(roster.size());++i){const auto& c=roster[std::size_t(i)];if(i==int(Guy::NecromancerSkeleton)||c.summon||c.dummy||!c.available||i>=builtinGuyCount)continue;guys.push_back(i);}
  const double scales[]={1.0,1.5,2.0};std::vector<std::vector<double>> rate(3,std::vector<double>(roster.size(),0)),games(3,std::vector<double>(roster.size(),0));double meanTime[3]={},draws[3]={},total[3]={};
  const auto& classic=*layout::builtIn("classic");
  for(int s=0;s<3;++s)for(std::size_t x=0;x<guys.size();++x)for(std::size_t y=x+1;y<guys.size();++y)for(int seed=0;seed<seeds;++seed){
   TeamMatchSetup t;t.participation=Participation::All;t.hpMode=true;t.teamCount=2;t.counts={1,1,1,1};const bool swap=seed%2;t.slots[0][0]=Guy(swap?guys[y]:guys[x]);t.slots[1][0]=Guy(swap?guys[x]:guys[y]);t.areaScale=scales[s];t.setLayout(classic);
   Simulation w;w.balanced=true;w.mode=Mode::Game;w.cactusUnlocked=w.packUnlocked=true;if(!w.configureTeams(t,1000+std::uint64_t(seed)*7919+x*31+y))continue;w.start();
   for(double now=0;now<limit&&w.phase!=Phase::Finished;now+=step)w.tick(step);
   const int a=swap?1:0,b=swap?0:1;const bool aAlive=w.fighters[std::size_t(a)].hp>0,bAlive=w.fighters[std::size_t(b)].hp>0;double pa=.5,pb=.5;if(aAlive&&!bAlive){pa=1;pb=0;}else if(bAlive&&!aAlive){pa=0;pb=1;}else draws[s]+=1;
   rate[s][std::size_t(guys[x])]+=pa;rate[s][std::size_t(guys[y])]+=pb;games[s][std::size_t(guys[x])]+=1;games[s][std::size_t(guys[y])]+=1;meanTime[s]+=w.elapsed;total[s]+=1;}
  std::printf("| Area size | Games | Mean fight (s) | Games with no winner in %.0f s | Guys over 75%% | Guys under 25%% | Highest | Lowest |\n|---|---:|---:|---:|---:|---:|---|---|\n",limit);
  for(int s=0;s<3;++s){int over=0,under=0,hi=guys[0],lo=guys[0];auto r=[&](int id){return games[s][std::size_t(id)]>0?100.0*rate[s][std::size_t(id)]/games[s][std::size_t(id)]:0.0;};for(int id:guys){const double v=r(id);if(v>=75)++over;if(v<=25)++under;if(v>r(hi))hi=id;if(v<r(lo))lo=id;}
   std::printf("| x%.1f | %.0f | %.1f | %.0f | %d | %d | %s %.0f%% | %s %.0f%% |\n",scales[s],total[s],total[s]?meanTime[s]/total[s]:0.0,draws[s],over,under,roster[std::size_t(hi)].name,r(hi),roster[std::size_t(lo)].name,r(lo));}
  std::printf("\n| Guy | x1.0 | x1.5 | x2.0 |\n|---|---:|---:|---:|\n");
  std::vector<int> order=guys;std::sort(order.begin(),order.end(),[&](int p,int q){return rate[0][std::size_t(p)]/std::max(1.0,games[0][std::size_t(p)])>rate[0][std::size_t(q)]/std::max(1.0,games[0][std::size_t(q)]);});
  for(int id:order){std::printf("| %s |",roster[std::size_t(id)].name);for(int s=0;s<3;++s)std::printf(" %.0f%% |",games[s][std::size_t(id)]>0?100.0*rate[s][std::size_t(id)]/games[s][std::size_t(id)]:0.0);std::printf("\n");}
  return 0;}
 if(argc>=2&&std::string(argv[1])=="challenges"){
  const int seeds=argc>2?std::atoi(argv[2]):60;std::printf("| Challenge | Layout | Hero wins, plain box | Hero wins, layout | Median time, box (s) | Median time, layout (s) |\n|---|---|---|---|---|---|\n");
  for(const auto& d:challenge::catalog()){
   int wins[2]{};std::vector<double> times[2];
   for(int variant=0;variant<2;++variant)for(int seed=0;seed<seeds;++seed){
    Simulation w;w.cactusUnlocked=w.packUnlocked=true;auto setup=*challenge::setup(d);
    if(variant==0){setup.layout.reset();setup.outerWidth=600;setup.outerHeight=600;}
    setup.stats[std::size_t(TeamMatchSetup::sourceIndex(0,0))].guyType=GuyType::Basic;
    w.challenge.emplace(d);w.mode=Mode::Simulation;w.balanced=false;if(!w.configureTeams(setup,2000+std::uint64_t(seed)*104729)){std::printf("could not set up %s\n",std::string(d.id).c_str());return 1;}
    w.start();const double limit=d.limit>0?d.limit+5:150;for(double t=0;t<limit&&w.phase!=Phase::Finished;t+=1.0/120)w.tick(1.0/120);
    if(std::getenv("GF_DEBUG")&&seed==0)std::printf("%s variant %d: phase %d winner %d elapsed %.1f hp %.0f/%.0f\n",std::string(d.id).c_str(),variant,int(w.phase),w.winner,w.elapsed,w.fighters[0].hp,w.fighters[1].hp);if(w.phase==Phase::Finished&&w.winner==0){++wins[variant];times[variant].push_back(w.elapsed);}}
   auto median=[](std::vector<double> v){if(v.empty())return 0.0;std::sort(v.begin(),v.end());return v[v.size()/2];};
   const auto* l=layout::forChallenge(d.id);std::printf("| %s | %s | %d%% | %d%% | %.1f | %.1f |\n",std::string(d.name).c_str(),l?l->name.c_str():"-",wins[0]*100/seeds,wins[1]*100/seeds,median(times[0]),median(times[1]));}
  return 0;}
 if(argc>=4&&std::string(argv[1])=="duel"){
  auto find=[&](const std::string& n){for(int i=0;i<int(roster.size());++i)if(n==roster[std::size_t(i)].name)return i;return -1;};
  const int ga=find(argv[2]),gb=find(argv[3]);if(ga<0||gb<0){std::printf("unknown Guy\n");return 1;}
  const int seeds=argc>4?std::atoi(argv[4]):20;const double limit=argc>5?std::atof(argv[5]):60,step=1.0/120;int winsA=0,winsB=0,draws=0;double sumContact=0,sumEpisodes=0,sumDamageA=0,sumDamageB=0,sumTime=0;
  for(int seed=0;seed<seeds;++seed){Simulation w;w.balanced=true;w.cactusUnlocked=w.packUnlocked=true;w.setup={Guy(ga),Guy(gb)};w.setupSpeeds.clear();w.reset(1000+std::uint64_t(seed)*7919);w.start();
   double contact=0;int episodes=0,diveTicks=0,embedTicks=0;bool was=false;for(double t=0;t<limit&&w.phase!=Phase::Finished;t+=step){w.tick(step);if(w.fighters[0].guy==Guy::Jackhammer){if(w.fighters[0].velocity.y>w.fighters[0].speed*1.25)++diveTicks;if(w.fighters[0].added.phase==1)++embedTicks;}if(std::getenv("GF_DEBUG")&&w.fighters[0].guy==Guy::Jackhammer&&w.fighters[0].velocity.y>w.fighters[0].speed*1.25&&int(t*120)%6==0){const auto A=actorBounds(w.fighters[0]),B=actorBounds(w.fighters[1]);std::printf("t%.2f J[x%.0f..%.0f y%.0f..%.0f] v(%.0f,%.0f) T[x%.0f..%.0f y%.0f..%.0f] hp %.0f\n",t,A.left,A.right,A.top,A.bottom,w.fighters[0].velocity.x,w.fighters[0].velocity.y,B.left,B.right,B.top,B.bottom,w.fighters[1].hp);}const bool now=w.fighters[0].targetable()&&w.fighters[1].targetable()&&actorsOverlap(w.fighters[0],w.fighters[1]);if(now){contact+=step;if(!was)++episodes;}was=now;}
   const double hpA=w.fighters[0].hp,hpB=w.fighters[1].hp;const bool a=hpA>0,b=hpB>0;if(a&&!b)++winsA;else if(b&&!a)++winsB;else ++draws;sumContact+=contact;sumEpisodes+=episodes;sumDamageA+=1000-hpB;sumDamageB+=1000-hpA;sumTime+=w.elapsed;
   std::printf("seed %2d: %s | %.1fs | HP %s %.0f, %s %.0f | contact %.2fs in %d episodes | dive %.2fs embed %.2fs\n",seed,a&&!b?argv[2]:b&&!a?argv[3]:"draw",w.elapsed,argv[2],hpA,argv[3],hpB,contact,episodes,diveTicks*step,embedTicks*step);}
  std::printf("%s wins %d, %s wins %d, draws %d | mean %.1fs, contact %.2fs in %.1f episodes (%.2fs each) | mean damage dealt by %s %.0f, by %s %.0f\n",argv[2],winsA,argv[3],winsB,draws,sumTime/seeds,sumContact/seeds,sumEpisodes/seeds,sumEpisodes>0?sumContact/sumEpisodes:0.0,argv[2],sumDamageA/seeds,argv[3],sumDamageB/seeds);return 0;}
 const int seeds=argc>1?std::atoi(argv[1]):6;const double limit=argc>2?std::atof(argv[2]):60;const double step=1.0/120;
 // The built-in playable Guys, the added ones included; hidden stubs and mod Guys are left out.
 std::vector<int> guys;for(int i=5;i<int(roster.size());++i){const auto& c=roster[std::size_t(i)];if(i==int(Guy::NecromancerSkeleton)||c.summon||c.dummy||!c.available||i>=builtinGuyCount)continue;guys.push_back(i);}
 struct Tally {double points{};int games{},wins{},losses{},draws{};};std::vector<Tally> tally(roster.size());
 for(std::size_t x=0;x<guys.size();++x)for(std::size_t y=x+1;y<guys.size();++y)for(int seed=0;seed<seeds;++seed){
  Simulation w;w.balanced=true;w.cactusUnlocked=w.packUnlocked=true;const bool swap=seed%2;w.setup={Guy(swap?guys[y]:guys[x]),Guy(swap?guys[x]:guys[y])};w.setupSpeeds.clear();w.reset(1000+std::uint64_t(seed)*7919+x*31+y);w.start();
  for(double t=0;t<limit&&w.phase!=Phase::Finished;t+=step)w.tick(step);
  const int a=swap?1:0,b=swap?0:1;auto& ta=tally[std::size_t(guys[x])];auto& tb=tally[std::size_t(guys[y])];++ta.games;++tb.games;
  const bool aAlive=w.fighters[std::size_t(a)].hp>0,bAlive=w.fighters[std::size_t(b)].hp>0;
  if(aAlive&&!bAlive){++ta.wins;++tb.losses;ta.points+=1;}else if(bAlive&&!aAlive){++tb.wins;++ta.losses;tb.points+=1;}else{++ta.draws;++tb.draws;ta.points+=.5;tb.points+=.5;}}
 std::vector<int> order=guys;std::sort(order.begin(),order.end(),[&](int p,int q){return tally[std::size_t(p)].points/std::max(1,tally[std::size_t(p)].games)>tally[std::size_t(q)].points/std::max(1,tally[std::size_t(q)].games);});
 std::printf("| Guy | Games | Wins | Losses | Draws | Win rate | Flag |\n|---|---:|---:|---:|---:|---:|---|\n");
 for(int id:order){const auto& t=tally[std::size_t(id)];const double rate=100.0*t.points/std::max(1,t.games);const bool added=id>=int(Guy::GuyInCharge);
  std::printf("| %s%s | %d | %d | %d | %d | %.1f%% | %s |\n",roster[std::size_t(id)].name,added?" (new)":"",t.games,t.wins,t.losses,t.draws,rate,rate>=75?"outlier: strong":rate<=25?"outlier: weak":"");}
 return 0;}
