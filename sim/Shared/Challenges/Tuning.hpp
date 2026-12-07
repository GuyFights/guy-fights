#pragma once
#include <cmath>
#include <optional>
// Every number of a Challenge, read from its data file (Assets/Challenges/<id>/challenge.json: "tuning" for Normal, "tiers" for what each
// tier changes). Tiers change numbers only: the rules, the objective and the layout are the same on all four.
// The optional parts are rule modifiers: the Simulation applies one when the data has it, whatever the Challenge.
namespace gf::challenge {
enum class Tier {Easy,Normal,Hard,Expert};
inline constexpr int tierCount=4;
inline constexpr const char* tierName(Tier t){return t==Tier::Easy?"Easy":t==Tier::Normal?"Normal":t==Tier::Hard?"Hard":"Expert";}
inline constexpr const char* tierKey(Tier t){return t==Tier::Easy?"easy":t==Tier::Normal?"normal":t==Tier::Hard?"hard":"expert";}
// A marked blast: `warning` seconds after the mark it explodes, hurting every fighter within `radius` (a fraction of the Area's shorter side).
struct BlastRule {double interval{6},warning{1},damage{100},radius{.18};bool operator==(const BlastRule&)const=default;};
// Pick-ups for the hero: `claims` in total, each restoring `heal` HP, the next one `respawn` seconds later.
struct TreasureRule {int claims{5};double heal{100},respawn{3};bool operator==(const TreasureRule&)const=default;};
// Attacks of the opponents grow by `step` every `interval` seconds, up to `max` times.
struct StressRule {double interval{12},step{.25},max{2.5};bool operator==(const StressRule&)const=default;};
// Every `interval` seconds, for `duration` seconds, all attacks deal `multiplier` times the damage.
struct VolumeRule {double interval{10},duration{3},multiplier{1.4};bool operator==(const VolumeRule&)const=default;};
// Every `interval` seconds, for `duration` seconds: camera vision `cone` times wider and approaching notes `noteSpeed` times faster.
struct LightsRule {double interval{8},duration{3},cone{1.35},noteSpeed{1.5};bool operator==(const LightsRule&)const=default;};
// Henchmen in `groups` groups of `size`, one group at a time. Their health and contact damage here; their pace is foeSpeed.
struct WaveRule {int groups{3},size{2};double hp{300},damage{500};bool operator==(const WaveRule&)const=default;};
struct Tuning {
 // The Guys. An absent value is the Guy's own Classic number.
 std::optional<double> heroHp,heroDamage,foeHp;
 double foeSize{100};                  // percent
 double heroPower{1},foePower{1};      // all damage dealt by that side
 double foeSpeed{1};                   // movement
 int foeAi{0};                         // 0: moves like a Basic Guy (bounces); 1 Easy to 4 Expert Computer
 double limit{0};                      // seconds; 0 is no time limit
 double gloveInterval{1};              // time between Boxing Guy's punches
 std::optional<BlastRule> blasts;std::optional<TreasureRule> treasure;std::optional<StressRule> stress;std::optional<VolumeRule> volume;std::optional<LightsRule> lights;std::optional<WaveRule> waves;
 bool operator==(const Tuning&)const=default;
};
// The optional assist after several failures: more health, and more time where there is a limit. Assisted wins are recorded apart.
inline constexpr double assistHealth=1.5,assistTime=1.3;
inline constexpr int assistAfterLosses=3;
}
