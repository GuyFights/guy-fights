#pragma once
#include "Gameplay/TeamMatchSetup.hpp"
#include "Challenges/Tuning.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>
// The twelve 0.7.1 Challenges (code/challenges.js and code/story-challenges.js) as declarative data (Assets/Challenges/<id>/challenge.json).
// `left` is always the Guy the player controls; `objectives` have their own section.
namespace gf::challenge {
enum class Difficulty {Easy,Medium,Hard};
enum class Rule {Abusive,Family,Honor,Lights,Overload,Treasure,Stress,Gloves,Volume,Countdown,Waves,OneTake};
struct Definition {std::string_view id,name;Difficulty difficulty;Guy left;std::optional<Guy> right;Rule rule;std::string_view modifier;double limit{};std::optional<Guy> unlocks;std::string_view description;std::vector<std::string_view> objectives,changes;
 std::array<Tuning,tierCount> tiers{};const Tuning& tuning(Tier t=Tier::Normal)const{return tiers[std::size_t(t)];}
 // From the data file, set with the bot harness (Tools/ChallengeSim.cpp): how hard it measured on Normal, 1 (gentlest) to 5, and the winning time under which the next tier is suggested.
 int rating{3};double quickWin{};std::string_view summary;};   // summary: one line on what is different here
// Every Henchman of a wave Challenge has the 0.7.1 size (69.8 x 89.7), whatever the layout and the tier.
struct Henchman {static constexpr double sizePercent=100.0*(538.0/6)/162.4;};
// Where treasures may appear. The other numbers of the rules are in each Challenge's data file (Tuning.hpp).
struct Treasure {static constexpr double margin=48,minDistance=200;};
// The twelve Challenges are the folders of Assets/Challenges (manifest.json + challenge.json), read when the game is built: see ChallengeCatalog.hpp.
inline const std::vector<Definition>& catalog();
inline const Definition* find(std::string_view id){for(const auto& d:catalog())if(d.id==id)return &d;return nullptr;}
// Every Challenge can be composed; Last Line of Defense uses six Challenge-only Henchmen (three groups of two).
inline bool composable(const Definition&){return true;}
// The match configuration a Challenge applies: Classic values, HP mode, two teams with every member fighting,
// no Area zones of the Simulation (the Challenge brings its own layout), and the normal match timer only for timed Challenges (timeout ends the match as a loss).
inline std::optional<TeamMatchSetup> setup(const Definition& d,Tier tier=Tier::Normal,bool assist=false){const Tuning& t=d.tuning(tier);TeamMatchSetup s;s.hpMode=true;s.teamCount=2;s.counts={1,1,1,1};s.participation=Participation::All;s.terrain={};s.slots[0][0]=d.left;if(t.waves){const int foes=std::clamp(t.waves->groups*t.waves->size,1,10);s.counts[1]=foes;s.names[0]=definition(d.left).name;s.names[1]="Henchmen";for(int i=0;i<foes;++i)s.slots[1][i]=Guy::Henchman;s.autoScale=false;for(int i=0;i<foes;++i)s.stats[TeamMatchSetup::sourceIndex(1,i)].sizePercent=Henchman::sizePercent;}else s.slots[1][0]=*d.right;
 auto& hero=s.stats[TeamMatchSetup::sourceIndex(0,0)];auto& foe=s.stats[TeamMatchSetup::sourceIndex(1,0)];
 hero.guyType=GuyType::Player;hero.device=0;hero.autoAim=true;hero.autoMove=false;
 hero.hp=t.heroHp;hero.damage=t.heroDamage;
 if(t.waves){const WaveRule plain;for(int i=0;i<s.counts[1];++i){auto& h=s.stats[TeamMatchSetup::sourceIndex(1,i)];if(t.waves->hp!=plain.hp)h.hp=t.waves->hp;if(t.waves->damage!=plain.damage)h.damage=t.waves->damage;}}
 else{foe.hp=t.foeHp;foe.sizePercent=t.foeSize;if(t.foeAi>0){foe.guyType=GuyType::Computer;foe.smartAi=true;foe.difficulty=std::clamp(t.foeAi,1,4);}}
 if(assist)hero.hp=std::round(t.heroHp.value_or(memberDefaults(d.left,false).hp)*assistHealth);
 // Challenges skip the winner-focus period and finish the match directly (completeMatch).
 s.victory.enabled=false;const double limit=assist?std::round(t.limit*assistTime):t.limit;s.timer.enabled=limit>0;if(limit>0){s.timer.duration=limit;s.timer.action=TimeoutAction::End;}
 // Each Challenge has its own original layout (Shared/Areas/LayoutPresets.cpp) instead of the plain box; the objectives and rules above are unchanged.
 if(const auto* area=layout::forChallenge(d.id))s.setLayout(*area);
 return s;}
// Live rule values from the source.
inline bool pulse(double time,double period,double duration){return time>=period&&dm::fmod(time,period)<duration;}
inline double stress(double time,const StressRule& rule={}){return std::min(rule.max,1+std::floor(time/rule.interval)*rule.step);}
struct Run {double elapsed{},damageTaken{},damageDealt{};};
struct TimedRun {double elapsed{},completedAt{};};
struct Record {double completedAt{};int wins{};bool hasLastRun{};Run lastRun;std::vector<TimedRun> times;double bestTime{std::numeric_limits<double>::infinity()},leastDamageTaken{std::numeric_limits<double>::infinity()},mostDamageDealt{};};
// Records are kept per tier. A clean Normal win is stored where every earlier build stored its wins (`completed`), so old saves are
// Normal records without any conversion. The other tiers, and wins with the assist, are kept apart.
struct Progress {
 using Records=std::map<std::string,Record,std::less<>>;
 Records completed;                                   // Normal, no assist
 std::array<Records,tierCount> other;                 // Easy, Hard, Expert (the Normal entry is unused)
 std::array<Records,tierCount> assisted;
 Records& records(Tier t=Tier::Normal,bool assist=false){return assist?assisted[std::size_t(t)]:t==Tier::Normal?completed:other[std::size_t(t)];}
 const Records& records(Tier t=Tier::Normal,bool assist=false)const{return const_cast<Progress&>(*this).records(t,assist);}
 const Record* find(std::string_view id,Tier t=Tier::Normal,bool assist=false)const{const auto& m=records(t,assist);const auto at=m.find(id);return at==m.end()?nullptr:&at->second;}
 // Cleared on that tier, with or without the assist.
 bool cleared(std::string_view id,Tier t)const{return find(id,t)||find(id,t,true);}
 // Completed on any tier.
 bool done(std::string_view id)const{for(int t=0;t<tierCount;++t)if(cleared(id,Tier(t)))return true;return false;}
 // What unlocks need: a clear on Normal or higher.
 bool earned(std::string_view id)const{return cleared(id,Tier::Normal)||cleared(id,Tier::Hard)||cleared(id,Tier::Expert);}
 int doneCount()const{std::set<std::string,std::less<>> ids;for(int t=0;t<tierCount;++t)for(const bool a:{false,true})for(const auto& entry:records(Tier(t),a))ids.insert(entry.first);return int(ids.size());}
 // normalizeProgress: drops invalid entries and values, keeps wins in 1..1000000 and rebuilds the twenty fastest times.
 static bool validNumber(double v){return std::isfinite(v)&&v>=0&&v<=1e12;}
 static bool validStamp(double v){return std::isfinite(v)&&v>=0&&v<=1e15;}
 static void normalize(Records& map){for(auto it=map.begin();it!=map.end();){auto& r=it->second;if(it->first.empty()||it->first.size()>64||!validStamp(r.completedAt)){it=map.erase(it);continue;}
  r.wins=std::clamp(r.wins,1,1000000);const double savedBest=r.bestTime;if(r.hasLastRun&&!(validNumber(r.lastRun.elapsed)&&validNumber(r.lastRun.damageTaken)&&validNumber(r.lastRun.damageDealt)))r.hasLastRun=false;
  if(r.hasLastRun){r.bestTime=validNumber(r.bestTime)?std::min(r.bestTime,r.lastRun.elapsed):r.lastRun.elapsed;r.leastDamageTaken=validNumber(r.leastDamageTaken)?std::min(r.leastDamageTaken,r.lastRun.damageTaken):r.lastRun.damageTaken;r.mostDamageDealt=validNumber(r.mostDamageDealt)?std::max(r.mostDamageDealt,r.lastRun.damageDealt):r.lastRun.damageDealt;}
  else{r.bestTime=std::numeric_limits<double>::infinity();r.leastDamageTaken=std::numeric_limits<double>::infinity();r.mostDamageDealt=0;}
  if(r.times.size()>200)r.times.resize(200);std::erase_if(r.times,[](const TimedRun& t){return !validNumber(t.elapsed)||!validStamp(t.completedAt);});
  if(r.hasLastRun&&std::none_of(r.times.begin(),r.times.end(),[&](const TimedRun& t){return t.elapsed==r.lastRun.elapsed&&t.completedAt==r.completedAt;}))r.times.push_back({r.lastRun.elapsed,r.completedAt});
  const double best=validNumber(savedBest)?savedBest:r.bestTime;if(validNumber(best)&&std::none_of(r.times.begin(),r.times.end(),[&](const TimedRun& t){return t.elapsed==best;}))r.times.push_back({best,0});
  std::sort(r.times.begin(),r.times.end(),[](const TimedRun& a,const TimedRun& b){return a.elapsed<b.elapsed||a.elapsed==b.elapsed&&a.completedAt<b.completedAt;});if(r.times.size()>20)r.times.resize(20);if(!r.times.empty())r.bestTime=r.times.front().elapsed;++it;}}
 void normalize(){normalize(completed);for(auto& m:other)normalize(m);for(auto& m:assisted)normalize(m);}
 // Suspicious Cactus is unlocked by completing A Thorny Situation on Normal or higher; completion records from earlier builds are Normal.
 bool cactusUnlocked()const{return earned("a-thorny-situation");}
 // True when an unlock message is due: the first win that unlocks the Challenge's Guy (for other Challenges, the first win in that record).
 bool finish(const Definition& d,bool won,const Run& run,double completedAt,Tier tier=Tier::Normal,bool assist=false){if(!won)return false;const bool before=earned(d.id);auto& r=records(tier,assist)[std::string(d.id)];const bool first=r.wins==0;r.completedAt=completedAt;r.wins=std::min(1000000,r.wins+1);r.hasLastRun=true;r.lastRun=run;r.times.push_back({run.elapsed,completedAt});std::sort(r.times.begin(),r.times.end(),[](const TimedRun& a,const TimedRun& b){return a.elapsed<b.elapsed||a.elapsed==b.elapsed&&a.completedAt<b.completedAt;});if(r.times.size()>20)r.times.resize(20);r.bestTime=std::min(r.bestTime,run.elapsed);r.leastDamageTaken=std::min(r.leastDamageTaken,run.damageTaken);r.mostDamageDealt=std::max(r.mostDamageDealt,run.damageDealt);return d.unlocks?!before&&earned(d.id):first;}
};
}
#include "Challenges/ChallengeCatalog.hpp"
