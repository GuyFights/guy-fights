#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <istream>
#include <map>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>
// Achievements (game.js ACHIEVEMENT_DEFS, achievementEvent, evaluateAchievements, renderAchievements), 0.7.1.
namespace gf::achievements {
struct Definition {std::string id,name,description;bool secret;};
// The built-in achievements; an optional Guy pack adds its own (addPackAchievement).
inline std::vector<Definition> definitions={{
 {"first-fight","Ready to Rumble","Start your first match.",false},
 {"first-win","Winner Winner","Finish a match with a winning team.",false},
 {"veteran","Regular Fighter","Finish 10 matches.",false},
 {"team-captain","Team Captain","Start a match with more than one Guy on either team.",false},
 {"arena-architect","Arena Architect","Add a terrain zone to the arena.",false},
 {"boxing-match","Boxing Match","Start a 1v1 Match with just Boxing Guys.",false},
 {"clear-loser","Clear Loser","Start a 1v1 Match with Boxing Guy and Gravity Guy in Classic Mode.",false},
 {"sudden","No More Time","Reach Sudden Death.",false},
 {"groovy","Groovy","Access the secret in the Stats menu by typing in GROOVY, holding down LB and RB and pressing Y or holding down on the screen for 10 seconds.",false}}};
// The achievement of an installed Guy pack: unlocked once the pack's Guys are (Progress::packGuys).
inline std::string packAchievement;
inline void addPackAchievement(const std::string& id,const std::string& name,const std::string& description){
 if(id.empty()||!packAchievement.empty())return;packAchievement=id;definitions.push_back({id,name,description,true});}
enum class Event {MatchStart,MatchFinish,Zone,Guy,Mod,Sudden,TreeRoom,Egg,PackGuys,Groovy};
struct Progress {
 int matchesStarted{},matchesFinished{},wins{};bool teamMatch{},zoneCreated{},guyCreated{},modEnabled{},suddenDeath{},boxingMatch{},clearLoser{},treeRoom{},eggReceived{},packGuys{},groovy{};
 std::map<std::string,double> unlocked;   // id -> unlock time (milliseconds since 1970)
 bool operator==(const Progress&)const=default;
};
struct MatchFacts {bool teams{},duel{},boxingBoxing{},boxingGravityClassic{};};
// value and max shown on the card; value >= max unlocks it.
inline std::pair<int,int> progressOf(const Progress& p,std::string_view id){
 if(id=="first-fight")return {std::min(p.matchesStarted,1),1};if(id=="first-win")return {std::min(p.wins,1),1};if(id=="veteran")return {std::min(p.matchesFinished,10),10};
 if(id=="team-captain")return {p.teamMatch?1:0,1};if(id=="arena-architect")return {p.zoneCreated?1:0,1};if(id=="boxing-match")return {p.boxingMatch?1:0,1};
 if(id=="clear-loser")return {p.clearLoser?1:0,1};if(id=="sudden")return {p.suddenDeath?1:0,1};if(!packAchievement.empty()&&id==packAchievement)return {p.packGuys?1:0,1};if(id=="groovy")return {p.groovy?1:0,1};return {0,1};}
// Unlocks everything that is complete. Returns true if anything changed. Ids it does not know (an achievement of a Guy pack
// that is not installed) are kept as they are and not shown, so nothing earned is lost.
inline bool evaluate(Progress& p,double now){
 bool changed=false;
 for(const auto& d:definitions){const auto [value,max]=progressOf(p,d.id);if(value>=max&&!p.unlocked.contains(std::string(d.id))){p.unlocked[std::string(d.id)]=now;changed=true;}}
 return changed;}
// `won` is false when the match ended without a winning team.
inline bool event(Progress& p,Event e,double now,const MatchFacts& facts={},bool won=true){
 switch(e){
  case Event::MatchStart:++p.matchesStarted;if(facts.teams)p.teamMatch=true;if(facts.boxingBoxing)p.boxingMatch=true;if(facts.boxingGravityClassic)p.clearLoser=true;break;
  case Event::MatchFinish:++p.matchesFinished;if(won)++p.wins;break;
  case Event::Zone:p.zoneCreated=true;break;case Event::Guy:p.guyCreated=true;break;case Event::Mod:p.modEnabled=true;break;case Event::Sudden:p.suddenDeath=true;break;
  case Event::TreeRoom:p.treeRoom=true;break;case Event::Egg:p.eggReceived=true;break;case Event::PackGuys:p.packGuys=true;break;case Event::Groovy:p.groovy=true;break;}
 return evaluate(p,now);}
inline int visibleCount(const Progress& p){int n=0;for(const auto& d:definitions)if(!d.secret||p.unlocked.contains(std::string(d.id)))++n;return n;}
inline int unlockedCount(const Progress& p){int n=0;for(const auto& d:definitions)if((!d.secret||p.unlocked.contains(std::string(d.id)))&&p.unlocked.contains(std::string(d.id)))++n;return n;}
// Strict one-record text: "Achievements1 <counters> <flags> <n> (id time)...". Anything else is rejected whole.
inline void write(std::ostream& out,const Progress& p){const auto precision=out.precision(17);out<<"Achievements1 "<<p.matchesStarted<<' '<<p.matchesFinished<<' '<<p.wins<<' '<<p.teamMatch<<p.zoneCreated<<p.guyCreated<<p.modEnabled<<p.suddenDeath<<p.boxingMatch<<p.clearLoser<<p.treeRoom<<p.eggReceived<<p.packGuys<<p.groovy<<' '<<p.unlocked.size();for(const auto& [id,t]:p.unlocked)out<<' '<<id<<' '<<t;out<<'\n';out.precision(precision);}
inline std::optional<Progress> read(std::istream& in){
 std::string marker;Progress p;std::string flags;std::size_t count{};
 if(!(in>>marker)||marker!="Achievements1"||!(in>>p.matchesStarted>>p.matchesFinished>>p.wins>>flags>>count))return std::nullopt;
 if(p.matchesStarted<0||p.matchesStarted>1000000||p.matchesFinished<0||p.matchesFinished>1000000||p.wins<0||p.wins>1000000||(flags.size()!=10&&flags.size()!=11)||count>64)return std::nullopt;   /* 10 flags before Groovy was added, 11 now */
 for(char c:flags)if(c!='0'&&c!='1')return std::nullopt;
 p.teamMatch=flags[0]=='1';p.zoneCreated=flags[1]=='1';p.guyCreated=flags[2]=='1';p.modEnabled=flags[3]=='1';p.suddenDeath=flags[4]=='1';p.boxingMatch=flags[5]=='1';p.clearLoser=flags[6]=='1';p.treeRoom=flags[7]=='1';p.eggReceived=flags[8]=='1';p.packGuys=flags[9]=='1';p.groovy=flags.size()==11&&flags[10]=='1';
 for(std::size_t i=0;i<count;++i){std::string id;double t{};if(!(in>>id>>t)||id.size()>64||!std::isfinite(t)||t<0||t>1e15)return std::nullopt;p.unlocked[id]=t;}
 evaluate(p,0);return p;}
}
