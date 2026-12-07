#pragma once
#include "Guys/Roster.hpp"
#include "Guys/Balance.hpp"
#include "Mods/Json.hpp"
#include <array>
#include <filesystem>
#include <map>
#include <string>
#include <vector>
// Guys 41-43 are kept for an optional Guy pack: a folder of data (Mods/<pack>/mod.json beside the game), never code.
// Without a pack these three slots are unavailable placeholders and nothing about them is shown.
// A pack Guy names its slot and gives its whole definition. Every slot fights by the "party" rules (Guys/Party.cpp):
// a shared TP meter per team, Attack, ACT and Guard, driven by the numbers in "values":
//   act        1 = two quick strikes, 2 = an arcing spell, 3 = heals the ally who needs it most
//   actCost    TP the act costs;  range  melee reach (share of the body width);  minDamage, maxDamage  the melee roll
namespace gf::pack {
inline constexpr int firstSlot=41,slotCount=3;
inline constexpr bool isSlot(int id){return id>=firstSlot&&id<firstSlot+slotCount;}
// What the game draws and shows for a slot; file paths are absolute, as read from the pack folder.
struct Art {
 std::vector<std::string> victoryFrames;std::vector<double> victoryDurations;   // the winner's animation, frame by frame
 std::map<int,std::string> actEffects;                                         // act kind -> the picture shown while acting
 std::vector<std::string> arcFrames;double arcFrameSeconds{.03};                // the arcing spell's frames
 std::string description,movement;                                             // Guypedia text
 std::array<std::string,3> labels{"Attack","Act","Guard"};                     // the ability names on the player HUD
};
inline std::array<Art,slotCount> art;
// Fills one slot from a pack's guy entry ({"slot": 41, ...}); files are resolved against dir. "" when it worked, else the problem.
std::string fill(const json::Value& guy,const std::filesystem::path& dir);
// Puts every slot back to its placeholder (a pack was turned off or removed).
void clear();
// True when a pack has filled the slot.
bool filled(int id);
}
