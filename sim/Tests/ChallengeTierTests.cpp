#include "Challenges/Describe.hpp"
#include "Saves/ProgressSave.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
// The difficulty tiers: their data, what they may change, the matches they build, the records per tier and the migration of old records.
using namespace gf;using namespace gf::challenge;
int main(){int checks=0;auto check=[&](bool ok,const std::string& message){++checks;if(!ok)throw std::runtime_error(message);};
 try{
 // ---- Data ---------------------------------------------------------------------------------------------------------------------------------------
 for(const auto& d:catalog()){const std::string id(d.id);
  check(!d.summary.empty()&&d.summary.size()<=90,"a one-line summary: "+id);check(d.rating>=1&&d.rating<=5&&d.quickWin>0,"a measured rating and quick-win time: "+id);
  check(d.limit==d.tuning().limit,"the listed time limit is Normal's: "+id);
  const auto& n=d.tuning();
  for(int i=0;i<tierCount;++i){const auto tier=Tier(i);const auto& t=d.tuning(tier);
   // Tiers change numbers, never rules: the same modifiers, and a time limit only where Normal has one.
   check(t.blasts.has_value()==n.blasts.has_value()&&t.treasure.has_value()==n.treasure.has_value()&&t.stress.has_value()==n.stress.has_value()&&t.volume.has_value()==n.volume.has_value()&&t.lights.has_value()==n.lights.has_value()&&t.waves.has_value()==n.waves.has_value(),"the same rules on "+std::string(tierName(tier))+": "+id);
   check((t.limit>0)==(n.limit>0),"a time limit only where there is one: "+id);
   if(tier!=Tier::Normal)check(!(t==n)&&!tierLines(d,tier).empty(),"the tier differs from Normal and says how: "+id+" "+tierName(tier));else check(tierLines(d,tier).empty(),"Normal has no difference lines: "+id);
   const auto s=setup(d,tier);check(s.has_value(),"a setup: "+id);
   auto w=std::make_unique<Simulation>();w->cactusUnlocked=true;check(w->beginChallenge(d,tier),"the tier begins: "+id+" "+tierName(tier));
   check(w->challenge->tier==tier&&s->slots[0][0]==d.left&&w->teamMatch()&&w->teamMatch()->layout&&w->teamMatch()->layout->id=="challenge-"+id,"same Guy and layout on every tier: "+id);
   if(t.heroHp)check(w->fighters[0].maxHp==*t.heroHp,"the player's HP: "+id);
   if(t.foeHp)check(w->fighters[1].maxHp==*t.foeHp,"the opponent's HP: "+id);
   if(t.waves){check(int(w->fighters.size())==1+t.waves->groups*t.waves->size,"the Henchmen of the tier: "+id);check(w->fighters[1].maxHp==t.waves->hp&&w->fighters[1].attackDamage==t.waves->damage,"their numbers: "+id);}
   else check((w->fighters[1].smartLevel>0)==(t.foeAi>0)&&(t.foeAi==0||w->fighters[1].smartLevel==t.foeAi),"the opponent's Computer level: "+id);
   w->start();check(w->phase==Phase::Running&&!progressLine(*w).empty(),"it starts, with a progress line: "+id);
   w->reset(5);check(w->challenge->tier==tier,"a reset keeps the tier: "+id);}
  // The assist: more health, and more time where there is a limit. Nothing else.
  {const auto plain=*setup(d,Tier::Hard),helped=*setup(d,Tier::Hard,true);const auto at=TeamMatchSetup::sourceIndex(0,0);const double base=d.tuning(Tier::Hard).heroHp.value_or(memberDefaults(d.left,false).hp);
   check(helped.stats[at].hp==std::round(base*assistHealth),"assisted HP: "+id);check(plain.timer.enabled==helped.timer.enabled&&(!plain.timer.enabled||helped.timer.duration==std::round(plain.timer.duration*assistTime)),"assisted time: "+id);}}
 {auto w=std::make_unique<Simulation>();const auto& d=*find("last-line-of-defense");w->beginChallenge(d,Tier::Hard,true);w->start();check(w->challenge->assist&&progressLine(*w).find("Wave 1/"+std::to_string(d.tuning(Tier::Hard).waves->groups))==0,"the progress line counts the waves");}
 {Tuning t;check(detail::readTuning(json::parse(R"({"foeHp":2500,"stress":{"max":3}})"),t)&&t.foeHp==2500&&t.stress&&t.stress->max==3&&t.stress->interval==12,"a change is read over the numbers it names");
  for(const char* bad:{R"({"foeHp":-1})",R"({"foeAi":9})",R"({"foeAi":1.5})",R"({"foeHp":"many"})",R"({"waves":{"groups":9,"size":3}})",R"({"volume":3})"}){Tuning x;check(!detail::readTuning(json::parse(bad),x),std::string("bad numbers are refused: ")+bad);}}
 // ---- Records per tier ----------------------------------------------------------------------------------------------------------------------------
 const auto& thorny=*find("a-thorny-situation");const auto& kitchen=*find("abusive-relationship");
 {Progress p;check(!p.finish(thorny,true,{30,10,100},1,Tier::Easy),"an Easy win unlocks nothing");check(p.done(thorny.id)&&p.cleared(thorny.id,Tier::Easy)&&!p.cleared(thorny.id,Tier::Normal)&&!p.earned(thorny.id)&&!p.cactusUnlocked(),"it is recorded on Easy only");
  check(p.completed.empty(),"it is not a Normal record");check(p.finish(thorny,true,{25,10,100},2,Tier::Hard),"the first Hard win unlocks");check(p.cactusUnlocked()&&!p.finish(thorny,true,{20,10,100},3,Tier::Normal),"unlocked once");
  check(p.find(thorny.id,Tier::Easy)->bestTime==30&&p.find(thorny.id,Tier::Hard)->bestTime==25&&p.find(thorny.id)->bestTime==20,"best times per tier");check(p.doneCount()==1,"one Challenge completed");}
 {Progress p;check(p.finish(thorny,true,{40,0,0},1,Tier::Normal,true)&&p.cactusUnlocked(),"a Normal clear with the assist unlocks");check(!p.find(thorny.id)&&p.find(thorny.id,Tier::Normal,true)&&p.completed.empty(),"and is recorded apart");}
 {Progress p;check(!p.finish(thorny,true,{40,0,0},1,Tier::Easy,true)&&!p.cactusUnlocked(),"an assisted Easy clear unlocks nothing");check(p.finish(kitchen,true,{9,0,0},2,Tier::Expert),"first win of a record");check(p.doneCount()==2,"two Challenges");}
 // ---- Migration: records from before the tiers are Normal records -------------------------------------------------------------------------------------
 const std::string old=R"({"format":"guy-fights.progress-save","formatVersion":1,"settings":{"schema":1,"challenges":{"completed":{"a-thorny-situation":{"completedAt":1700000000000,"wins":4,"lastRun":{"elapsed":22,"damageTaken":10,"damageDealt":1000},"bestTime":19,"times":[{"elapsed":19,"completedAt":1699000000000}]}}}}})";
 {const auto data=saves::read(saves::validate(old));check(data.hasChallenges&&!data.hasTiers,"an old save has no tiers");const auto* r=data.challenges.find("a-thorny-situation");
  check(r&&r->wins==4&&r->bestTime==19&&r->times.size()==2,"the old record is the Normal record, unchanged");check(data.challenges.cactusUnlocked(),"the old unlock stays");
  for(const auto t:{Tier::Easy,Tier::Hard,Tier::Expert})check(!data.challenges.cleared("a-thorny-situation",t),"and nothing else is claimed");}
 {saves::ProgressData data=saves::read(saves::validate(old));data.challenges.finish(kitchen,true,{11,5,1000},4,Tier::Easy);data.challenges.finish(kitchen,true,{15,5,1000},5,Tier::Expert,true);data.challenges.finish(kitchen,true,{12,5,1000},6,Tier::Normal,true);
  const auto again=saves::read(saves::validate(saves::write(data,7,"1.0.0")));check(again.hasTiers&&again.challenges.find("a-thorny-situation")&&again.challenges.find("abusive-relationship",Tier::Easy)->bestTime==11&&again.challenges.find("abusive-relationship",Tier::Expert,true)->bestTime==15&&again.challenges.find("abusive-relationship",Tier::Normal,true)->bestTime==12&&!again.challenges.find("abusive-relationship"),"every tier survives an export and import");
  const auto tiers=saves::writeTiers(data.challenges);Progress back;back.completed=data.challenges.completed;saves::readTiers(tiers,back);check(back.doneCount()==2&&back.completed.size()==1,"the tier file keeps the tiers and leaves Normal alone");
  saves::readTiers(json::parse(R"({"easy":{"x":{"completedAt":-5}},"normal":{"a-thorny-situation":{"completedAt":1,"wins":1}},"nonsense":3})"),back);check(back.records(Tier::Easy).empty()&&back.completed.at("a-thorny-situation").wins==4,"bad entries are left out and Normal cannot be overwritten");}
 std::cout<<checks<<" challenge tier checks passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<"FAILED (check "<<checks<<"): "<<e.what()<<'\n';return 1;}}
