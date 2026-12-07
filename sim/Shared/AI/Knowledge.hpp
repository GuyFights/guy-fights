#pragma once
#include "Guys/Roster.hpp"
#include <array>
#include <string>
#include <vector>
// What the Fight Computer knows: four difficulty levels and a profile of how each Guy fights, both read from Assets/GuyAI (levels.json and one file per Guy)
// (embedded at build time). A Guy without a profile (a modded Guy, or a new built-in one) gets a generic profile built from its definition.
namespace gf::ai {
struct Level {std::string name{"Normal"};double reaction{.36},aimError{.16},lead{.55},knowledge{.55},horizon{.5},dodge{.5},replan{.38},retreat{.25},nerve{.8},plan{.6},focus{.5};int zones{1};};
struct Profile {
 std::string role{"melee"},style{"brawl"},threat{"contact"};   // role: shooter melee charger counter summoner caster; style: kite brawl zone counter; threat: line contact charge area none
 double range{},reach{.4};                                       // preferred distance and melee reach, in body widths
 bool align{},parries{},returns{},pickup{},aboveProof{},hurtsAllies{},fromData{};
 // Extra knowledge about how a Guy plays (all optional; a Guy without them plays by role and style alone).
 //  dodges     false: the Guy parries or catches shots, so it stands in their way instead of dodging
 //  fireWhen   conditions that must all hold before it attacks (see the list in FightAI.cpp)
 //  moves      rules for where to stand: the first whose conditions hold decides (act: approach, flee, keepRange, hold, alignWall)
 //  leadFrom   stats (names in the Guy's data) that give how many seconds ahead its attack is aimed
 //  rangeFrom  stats multiplied together (with "speed" meaning the Guy's own speed) to give how far its attack reaches, times rangeFactor
 //  needs   every stat (JSON key "requires") these rules read; the test suite fails when one is missing from the game data
 struct Move {std::vector<std::string> when;std::string act;double range{};};
 bool dodges{true};double rangeFactor{1};std::vector<std::string> fireWhen,leadFrom,rangeFrom,commitFrom,needs;std::vector<Move> moves;
 bool shooter()const{return role=="shooter";}bool melee()const{return role=="melee"||role=="charger";}
};
inline constexpr int levelCount=4;
const std::array<Level,levelCount>& levels();
const Level& level(int oneToFour);
const Profile& profileFor(Guy);
// The value of a stat in the Guy's own game data: "speed" is the Guy's natural speed, "damage", "interval", "hp" and "size" are its core stats,
// anything else comes from its values. found is false when the Guy has no such stat.
double stat(Guy guy,const std::string& name,bool* found=nullptr);
// The stats that the Guy's rules depend on and that its game data no longer has (empty when all exist).
std::vector<std::string> missingStats(Guy guy);
// Replaces the loaded data (tests); an empty string restores the embedded file.
void useData(const std::string& json);
}
