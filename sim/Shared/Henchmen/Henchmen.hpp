#pragma once
#include "Core/FixedStep.hpp"
#include "Core/Math.hpp"
#include "AI/Navigation.hpp"
#include "Areas/Layout.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>
// The Henchmen mode (Session 089): up to four Guys on one team against endless waves of Henchmen.
//
// Everything a designer may want to change is in `Data` and the three schedule functions below, in one place. The values marked DEFAULT
// are the ones the plan did not specify (Docs/UserRequirements.md Part 6 only asks for waves, breaks and records); the Henchman's own
// numbers (50 HP, 50 to 115 damage per hit in steps of 5) come from the request.
// The Henchman of the Challenges (300 HP, 500 damage) is not touched: these are separate mode data, applied only while a Henchmen
// session is running.
namespace gf::henchmen {
struct Data {
 // The Henchman in this mode.
 static constexpr double hp=50;
 static constexpr int damageMin=50,damageMax=115,damageStep=5;                  // 14 equally likely values per hit
 // Session 090: a Henchman in this mode is the same size as every other Guy (the Challenge Henchman keeps its own smaller fit).
 // DEFAULT: the same Henchman can hit again this many seconds after a hit (the Challenge rule lets one touch hit once).
 static constexpr double hitInterval=2.0;
 // DEFAULT: the most Henchmen alive at once. 24 with four Guys on the largest area keeps a tick far below the frame budget (Docs/SESSION_089.md).
 static constexpr int cap=12;
 // DEFAULT: waves.
 static constexpr double breakSeconds=5.0;        // between waves
 static constexpr double callOutSeconds=2.0;      // the "Wave N" call-out
 static constexpr int keepAlive=3;               // Session 092: keep-appearing mode (the default): at most this many on screen (it was 2)
 static constexpr double keepIntervalMin=.5,keepIntervalMax=3.5;   // Session 092: each arrival comes after a random wait between these seconds
 static constexpr int limitMax=500;               // Session 092: the most Henchmen a Limited run can have (the presets are 10, 20 and 50)
 static constexpr double minSpawnDistance=300;    // px from every Guy on the players' side
 static constexpr double entrySpacing=1.1;        // two Henchmen walking in at once on one side are at least this many body heights apart
 static constexpr double farShare=.3;             // automatic spawns pick among this share of the farthest open spots
 static constexpr int maxPlayers=4;
 static constexpr double fieldSeconds=.25;        // how often the route to each Guy is recomputed
};
// The distance an arrival keeps from every Guy: 300 px, or 30% of the shorter side of a small area (the Classic box is 558 px).
inline double spawnDistance(double width,double height){return std::min(Data::minSpawnDistance,std::min(width,height)*.3);}
// The damage of one hit: one of 50, 55, ... 115, rolled from the match's own random stream.
constexpr int damageValues(){return (Data::damageMax-Data::damageMin)/Data::damageStep+1;}
inline int rollDamage(Random& random){const int index=std::min(damageValues()-1,int(random.unit()*damageValues()));return Data::damageMin+index*Data::damageStep;}
// The schedule. More Guys on the players' side bring proportionally more Henchmen.
inline double sideFactor(int players){return 1+.4*(std::clamp(players,1,Data::maxPlayers)-1);}
inline int waveTotal(int wave,int players){return int(std::lround((3+2*std::max(1,wave))*sideFactor(players)));}       // Henchmen in the wave
inline int waveAlive(int wave,int players){return std::min(Data::cap,int(std::lround((3+std::max(1,wave))*sideFactor(players))));}   // alive at once
inline double waveInterval(int wave){return std::max(.5,2.4*dm::pow(.94,std::max(1,wave)-1));}                          // seconds between arrivals
// Where a Henchman can walk in: `inside` is the first open spot just inside the area at the left (side -1) or right (side +1) edge.
struct Entry {Vec2 inside{};int side{};};
enum class Stage {Countdown,Active};
struct Live {
 Random random{911};
 int players{1},wave{0},toSpawn{},spawned{},kills{};Stage stage{Stage::Countdown};double stageTime{Data::breakSeconds/2},spawnTimer{},time{},callOut{};
 bool waves{false};          // Session 090: false (the default) keeps Henchmen appearing, three at a time at most; true plays them in waves
 int limit{0};               // Session 092: Keep Appearing only: 0 is Endless, otherwise this many Henchmen come in and the run is won when they are all defeated
 bool cleared{};             // the Guys defeated every Henchman of a Limited run
 // Session 093: how the Henchmen move. 0 is Ricochet (the menu default): they bounce around the area like a Simulation Guy. 1 to 4 is AI (Easy, Medium, Hard, Expert): they chase the Guys.
 // The engine default stays 2 (Medium, the chase every earlier test and balance run used); the menus pass their own choice when a run starts.
 int move{2};
 std::vector<double> aimWait;std::vector<Vec2> aimDir;   // Easy only: how long until a Henchman looks again, and the way it is heading meanwhile
 std::vector<double> hit;       // hit: the seconds until each fighter (by id) may hit again
 std::array<int,Data::maxPlayers> killsBy{};std::array<double,Data::maxPlayers> damageBy{},takenBy{};
 int first{},stalls{},stuck{};
 std::vector<Entry> entries;                                  // open spots at the sides for automatic arrivals (computed once per match)
 std::array<nav::Map::Field,Data::maxPlayers> fields;std::array<int,Data::maxPlayers> fieldCell{-1,-1,-1,-1};std::array<double,Data::maxPlayers> fieldAge{0,.06,.12,.18};
 bool over{};int wavesReached()const{return std::max(1,wave);}
 void restart(std::uint64_t seed){const int keep=players;const bool keepWaves=waves;const int keepLimit=limit,keepMove=move;*this=Live();players=keep;waves=keepWaves;limit=keepLimit;move=keepMove;random=Random(seed^0x1e5c0ffee5eedULL);}
};
// ---- Records -------------------------------------------------------------------------------------------------------------------------
// The best wave and the longest time for one to four Guys. One small versioned text file of its own: nothing else is stored in it and nothing
// in the saves, records or achievements changes.
struct Best {int wave{};double time{};};
struct BestKeep {int kills{};double time{};};   // Session 090: the keep-appearing mode counts Henchmen defeated
struct Records {
 std::array<Best,Data::maxPlayers> best{};std::array<BestKeep,Data::maxPlayers> keep{};
 bool submitKeep(int players,int kills,double time){if(players<1||players>Data::maxPlayers||kills<0||!std::isfinite(time)||time<0)return false;auto& b=keep[std::size_t(players-1)];bool better=false;if(kills>b.kills){b.kills=kills;better=true;}if(time>b.time+1e-9){b.time=time;better=true;}return better;}
 // Returns true when this run set a new best wave or a new longest time for that many Guys.
 bool submit(int players,int wave,double time){if(players<1||players>Data::maxPlayers||wave<1||!std::isfinite(time)||time<0)return false;auto& b=best[std::size_t(players-1)];bool better=false;if(wave>b.wave){b.wave=wave;better=true;}if(time>b.time+1e-9){b.time=time;better=true;}return better;}
 std::string serialize()const{std::ostringstream o;o.precision(10);o<<"GuyFightsHenchmen\t2\n";for(int i=0;i<Data::maxPlayers;++i)o<<"best\t"<<i+1<<'\t'<<best[std::size_t(i)].wave<<'\t'<<best[std::size_t(i)].time<<'\n';for(int i=0;i<Data::maxPlayers;++i)o<<"keep\t"<<i+1<<'\t'<<keep[std::size_t(i)].kills<<'\t'<<keep[std::size_t(i)].time<<'\n';return o.str();}
 static Records parse(const std::string& text){Records out;std::istringstream in(text);std::string line;if(!std::getline(in,line)||(line!="GuyFightsHenchmen\t1"&&line!="GuyFightsHenchmen\t2"))return out;   // version 1 files (waves only) are still read
  while(std::getline(in,line)){std::istringstream f(line);std::string key;int players{},wave{};double time{};if(!(f>>key>>players>>wave>>time)||(key!="best"&&key!="keep")||players<1||players>Data::maxPlayers||wave<0||wave>10000000||!std::isfinite(time)||time<0||time>1e7)continue;if(key=="best")out.best[std::size_t(players-1)]={std::min(wave,100000),time};else out.keep[std::size_t(players-1)]={wave,time};}
  return out;}
};
// ---- Where the Guys start ------------------------------------------------------------------------------------------------------------
// The layout the match really uses: every player marker of the layout (all sides), then, when there are fewer markers than Guys, extra markers
// on open tiles chosen near the first marker (nearest first, never next to a wall, never in lava or poison, never next to another start).
// Deterministic. The Classic box has no markers and keeps its usual start.
layout::Layout coopLayout(const layout::Layout& source,int players);
}
