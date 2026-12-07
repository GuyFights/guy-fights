#include "Stats.hpp"
#include "Achievements/LineupFacts.hpp"
using gfbridge::text;
namespace {
double nowMs(){return double(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count());}
}
void trackMatch(const gf::Simulation& w,GuyProfile& profile,MatchTracker& tracker){
 namespace ach=gf::achievements;auto& files=profile.files;if(!files.achievements)files.achievements.emplace();if(!files.stats)files.stats.emplace();
 auto& progress=*files.achievements;auto& stats=*files.stats;
 if(!tracker.started){tracker.started=true;
  ach::MatchFacts facts;if(const auto& match=w.teamMatch())facts=ach::lineupFacts(*match,w.balanced);
  ach::event(progress,ach::Event::MatchStart,nowMs(),facts);
  // The first player is the first Guy a person controls.
  std::string guy;for(const auto& f:w.fighters)if(f.guyType==gf::GuyType::Player){tracker.human=true;tracker.firstTeam=f.team;guy=gf::definition(f.guy).name;break;}
  gf::stats::begin(stats,tracker.human,guy,nowMs());}
 if(!tracker.finished&&w.phase==gf::Phase::Finished){tracker.finished=true;ach::event(progress,ach::Event::MatchFinish,nowMs(),{},w.winner>=0);gf::stats::finish(stats,tracker.human,tracker.firstTeam,w.winner,double(w.ticks)/120.0);}
 if(!tracker.sudden&&w.timer.sudden){tracker.sudden=true;ach::event(progress,ach::Event::Sudden,nowMs());++stats.suddenDeaths;}
 if(profile.pack_unlocked()&&!progress.packGuys)ach::event(progress,ach::Event::PackGuys,nowMs());}

void GuyStats::_bind_methods(){ClassDB::bind_static_method("GuyStats",D_METHOD("info","profile"),&GuyStats::info);ClassDB::bind_static_method("GuyStats",D_METHOD("event","profile","name"),&GuyStats::event);}
void GuyStats::event(const Ref<GuyProfile>& profile,const String& name){
 if(profile.is_null())return;namespace ach=gf::achievements;auto& files=profile->files;if(!files.achievements)files.achievements.emplace();
 const std::string key=gfbridge::text(name);ach::Event what;if(key=="tree")what=ach::Event::TreeRoom;else if(key=="egg")what=ach::Event::Egg;else if(key=="pack")what=ach::Event::PackGuys;else if(key=="groovy")what=ach::Event::Groovy;else return;
 ach::event(*files.achievements,what,nowMs());}
Dictionary GuyStats::info(const Ref<GuyProfile>& profile){
 Dictionary out;if(profile.is_null())return out;namespace ach=gf::achievements;
 const ach::Progress progress=profile->files.achievements?*profile->files.achievements:ach::Progress();const gf::stats::Stats s=profile->files.stats?*profile->files.stats:gf::stats::Stats();
 out["started"]=int64_t(s.started);out["simulations"]=int64_t(s.simulations);out["fights"]=int64_t(s.fights);out["finished"]=int64_t(s.finished);out["won"]=int64_t(s.won);out["lost"]=int64_t(s.lost);out["drawn"]=int64_t(s.drawn);out["sudden_deaths"]=int64_t(s.suddenDeaths);out["streak"]=int64_t(s.streak);out["best_streak"]=int64_t(s.bestStreak);
 out["seconds"]=s.seconds;out["longest"]=s.longest;out["since"]=s.since;out["played"]=int64_t(s.played());out["win_rate"]=s.winRate();out["average"]=s.average();
 std::vector<std::pair<std::string,long>> ordered(s.guys.begin(),s.guys.end());std::stable_sort(ordered.begin(),ordered.end(),[](const auto& a,const auto& b){return a.second>b.second;});
 Array guys;for(const auto& [name,count]:ordered){Dictionary d;d["name"]=text(name);d["count"]=int64_t(count);guys.push_back(d);}out["guys"]=guys;
 const auto best=gf::stats::favourite(s);out["favourite"]=text(best.first);out["favourite_count"]=int64_t(best.second);
 Array list;for(std::size_t i=0;i<ach::definitions.size();++i){const auto& d=ach::definitions[i];const std::string id(d.id);const bool done=progress.unlocked.contains(id);if(d.secret&&!done)continue;const auto [value,most]=ach::progressOf(progress,d.id);
  Dictionary item;item["index"]=int(i);item["name"]=text(d.name);item["description"]=text(d.description);item["done"]=done;item["value"]=value;item["max"]=most;item["when"]=done?progress.unlocked.at(id):0.0;list.push_back(item);}
 out["achievements"]=list;out["unlocked"]=ach::unlockedCount(progress);out["visible"]=ach::visibleCount(progress);out["challenges_done"]=gfchallenge::progressOf(*profile.ptr()).doneCount();
 return out;}
