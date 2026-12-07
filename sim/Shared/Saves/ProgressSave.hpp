#pragma once
#include "Achievements/Achievements.hpp"
#include "Achievements/PlayStats.hpp"
#include "Challenges/Challenges.hpp"
#include "Mods/Json.hpp"
#include <map>
#include <optional>
#include <string>
// Portable progress saves: format "guy-fights.progress-save" version 1 (progress-save.js), the same file the web game
// exports and imports. Web saves are read field by field (migration); this build writes the fields it owns in the web's shape.
namespace gf::saves {
inline constexpr std::size_t maxBytes=2097152;
struct ProgressData {
 std::map<std::string,std::string> fields;      // settings by control id; checkboxes "true"/"false", ranges as numbers, selects by option value
 challenge::Progress challenges;bool hasChallenges{},hasTiers{};   // hasTiers: the file carries the per-tier records
 std::optional<achievements::Progress> achievements;
 std::optional<stats::Stats> stats;                 // play statistics (Session 086)
 std::optional<bool> packGuys;                  // the Guys of the optional pack are unlocked (saved under "delta", the key 0.7.1 used)
 std::optional<double> matchSpeed;
 double gameBuild{};std::string gameVersion;double savedAt{};
};
// Throws std::runtime_error with the web messages ("Unsupported Guy Fights progress save.", "Progress save is too complex.", ...).
json::Value validate(const std::string& text);
// The records of the tiers other than a clean Normal win (also the "challenge-tiers" file of the game).
json::Value writeTiers(const challenge::Progress&);
void readTiers(const json::Value& tiers,challenge::Progress&);   // replaces them; invalid entries are left out
ProgressData read(const json::Value& save);
std::string write(const ProgressData& data,double exportedAt,const std::string& gameVersion);
}
