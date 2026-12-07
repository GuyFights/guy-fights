#pragma once
#include <algorithm>
#include <cmath>
#include <istream>
#include <map>
#include <optional>
#include <ostream>
#include <string>
// Play statistics (Session 086): how many fights were started, won and lost, how long they lasted and which Guys were played. They are saved with the
// achievements and travel in the progress save, so they follow the account when it syncs.
// A fight "with a player" has at least one Guy controlled by a person: it counts as won, lost or drawn for the first player's team. A Simulation has
// no player, so it only counts as started and finished.
namespace gf::stats {
struct Stats {
 long started{},simulations{},fights{},finished{},won{},lost{},drawn{},suddenDeaths{},streak{},bestStreak{};
 double seconds{},longest{},since{};                // seconds in finished fights, the longest one, and when the first fight started (milliseconds since 1970)
 std::map<std::string,long> guys;                   // the first player's Guy -> fights
 bool operator==(const Stats&)const=default;
 long played()const{return won+lost+drawn;}
 double winRate()const{return played()>0?100.0*double(won)/double(played()):0.0;}
 double average()const{return finished>0?seconds/double(finished):0.0;}
};
inline void begin(Stats& s,bool withPlayer,const std::string& firstGuy,double nowMs){
 ++s.started;if(s.since<=0)s.since=nowMs;
 if(withPlayer){++s.fights;if(!firstGuy.empty())++s.guys[firstGuy];}else ++s.simulations;}
// winner: the winning team, or -1 for a draw; firstTeam: the team of the first player (-1 when nobody plays).
inline void finish(Stats& s,bool withPlayer,int firstTeam,int winner,double lengthSeconds){
 ++s.finished;if(lengthSeconds>0&&std::isfinite(lengthSeconds)){s.seconds+=lengthSeconds;s.longest=std::max(s.longest,lengthSeconds);}
 if(!withPlayer)return;
 if(winner<0)++s.drawn;else if(winner==firstTeam){++s.won;++s.streak;s.bestStreak=std::max(s.bestStreak,s.streak);}else{++s.lost;s.streak=0;}}
inline std::pair<std::string,long> favourite(const Stats& s){std::pair<std::string,long> best{{},0};for(const auto& [name,count]:s.guys)if(count>best.second)best={name,count};return best;}
// One strict record: "Stats1 <ten counters> <seconds> <longest> <since> <n>" then n times "<count> <length> <name>".
inline void write(std::ostream& out,const Stats& s){
 const auto precision=out.precision(17);out<<"Stats1 "<<s.started<<' '<<s.simulations<<' '<<s.fights<<' '<<s.finished<<' '<<s.won<<' '<<s.lost<<' '<<s.drawn<<' '<<s.suddenDeaths<<' '<<s.streak<<' '<<s.bestStreak<<' '<<s.seconds<<' '<<s.longest<<' '<<s.since<<' '<<s.guys.size();
 for(const auto& [name,count]:s.guys)out<<' '<<count<<' '<<name.size()<<' '<<name;out<<'\n';out.precision(precision);}
inline std::optional<Stats> read(std::istream& in){
 std::string marker;Stats s;std::size_t count{};
 if(!(in>>marker)||marker!="Stats1"||!(in>>s.started>>s.simulations>>s.fights>>s.finished>>s.won>>s.lost>>s.drawn>>s.suddenDeaths>>s.streak>>s.bestStreak>>s.seconds>>s.longest>>s.since>>count))return std::nullopt;
 for(long v:{s.started,s.simulations,s.fights,s.finished,s.won,s.lost,s.drawn,s.suddenDeaths,s.streak,s.bestStreak})if(v<0||v>1000000000L)return std::nullopt;
 for(double v:{s.seconds,s.longest,s.since})if(!std::isfinite(v)||v<0||v>1e18)return std::nullopt;
 if(count>200)return std::nullopt;
 for(std::size_t i=0;i<count;++i){long c{};std::size_t length{};if(!(in>>c>>length)||c<0||c>1000000000L||length==0||length>80||in.get()!=' ')return std::nullopt;std::string name(length,'\0');if(!in.read(name.data(),std::streamsize(length)))return std::nullopt;s.guys[name]=c;}
 return s;}
}
