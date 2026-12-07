// Guy data, player files and mods as text, made by the same code in the reference recorder and in the extension: if the two
// texts are equal, this project reads the files the C++ game writes, unchanged.
#pragma once
#include "Scenario.hpp"
#include "Achievements/Achievements.hpp"
#include "Achievements/PlayStats.hpp"
#include "Saves/ProgressSave.hpp"
#include "Guys/PackSlots.hpp"
#include "Settings/Settings.hpp"
#include <iomanip>
namespace gfreplay {
inline std::string describeGuy(std::size_t i){
 using namespace gf;const auto& g=roster[i];std::ostringstream o;o<<std::setprecision(17)<<i<<' '<<g.name<<" hp="<<g.hp<<" damage="<<g.damage<<" interval="<<g.interval<<" size="<<g.size<<" speed="<<g.speed<<' '<<g.minSpeed<<'-'<<g.maxSpeed<<" body="<<g.width<<'x'<<g.height<<" flags="<<g.dummy<<g.healing<<g.drunk<<g.available<<g.secret<<g.summon<<g.artFinal;
 for(const auto& [key,value]:g.values)o<<' '<<key<<'='<<value;
 for(const auto& f:g.frames){std::string file=f.file;for(auto& c:file)if(c=='\\')c='/';const auto at=file.find("/Mods/");if(at!=std::string::npos)file=file.substr(at+1);else if(pack::isSlot(int(i))){std::size_t cut=file.size();for(int n=0;n<3&&cut!=std::string::npos&&cut>0;++n)cut=file.rfind('/',cut-1);if(cut!=std::string::npos)file=file.substr(cut+1);}o<<" ["<<file<<' '<<f.width<<' '<<f.height<<' '<<f.left<<' '<<f.top<<']';}   // a mod's or a pack's folder differs between runs
 for(const auto& v:variantsOf(Guy(i))){o<<" {"<<v.name;for(const auto& [key,value]:v.values)o<<' '<<key<<'='<<value;o<<'}';}
 return o.str();}
inline std::string describeRoster(std::size_t from=0){std::string out;for(std::size_t i=from;i<gf::roster.size();++i)out+=describeGuy(i)+"\n";return out;}
// A player file read and written again by the game's own code. kind: "progress", "settings", "achievements" or "stats".
inline std::string rewriteSave(const std::string& kind,const std::string& text){
 std::istringstream in(text);std::ostringstream out;
 if(kind=="progress"){const auto data=gf::saves::read(gf::saves::validate(text));return gf::saves::write(data,1700000000000.0,"1.0.0");}
 if(kind=="settings"){gf::settings::Store store;if(!store.read(in))return "refused";store.write(out);return out.str();}
 if(kind=="achievements"){const auto p=gf::achievements::read(in);if(!p)return "refused";gf::achievements::write(out,*p);return out.str();}
 if(kind=="stats"){const auto s=gf::stats::read(in);if(!s)return "refused";gf::stats::write(out,*s);return out.str();}
 return "unknown kind";}
// Sample player files, as the C++ game writes them.
inline std::string sampleSave(const std::string& kind){
 std::ostringstream out;
 gf::stats::Stats st;st.started=7;st.fights=5;st.simulations=2;st.finished=6;st.won=3;st.lost=2;st.bestStreak=2;st.seconds=321.5;st.longest=99;st.since=1700000000000;st.guys["Boxing Guy"]=4;
 if(kind=="settings"){gf::settings::Store s;s.set("fpsInput",90);s.setOption("themeStyleInput","sunrise");s.setOption("themeModeInput","dark");s.write(out);}
 else if(kind=="achievements"){gf::achievements::Progress p;p.matchesStarted=12;p.matchesFinished=9;p.wins=4;gf::achievements::write(out,p);}
 else if(kind=="stats")gf::stats::write(out,st);
 else{gf::saves::ProgressData d;d.fields["themeInput"]="simple-dark";d.fields["fpsInput"]="144";d.matchSpeed=2.5;d.packGuys=true;d.stats=st;gf::achievements::Progress p;p.wins=4;d.achievements=p;auto& c=d.challenges.completed["the-last-firework"];c.completedAt=1700000000001;c.wins=3;c.bestTime=40;d.hasChallenges=true;return gf::saves::write(d,1700000000000.0,"1.0.0");}
 return out.str();}
inline const char* const saveKinds[]={"progress","settings","achievements","stats"};
inline const char* const modFiles[]={"plain.pak","shooter.pak","dasher.pak","portal-pack.zip"};
}
