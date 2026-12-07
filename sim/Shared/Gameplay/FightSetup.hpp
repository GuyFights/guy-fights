#pragma once
#include "Gameplay/TeamMatchSetup.hpp"
#include "AI/Knowledge.hpp"
#include <array>
#include <optional>
#include <string>
#include <vector>
// The Game > Fight setup: up to four local slots (Player, Computer or open), the teams, the Game mode and the Area layout.
// Pure data with no screens, so the flow is tested without a window. Fight::build() turns it into the match the simulation runs.
namespace gf::fight {
enum class Kind {Open,Player,Computer};
enum class Teams {FreeForAll,TwoVsTwo,Custom};
// A player's device as the SlotStats fields describe it: 1 Keyboard, 2 Mouse, 4 Controller, 5 Touch Controls.
struct Device {
 int device{};int controller{};bool arrowKeys{},zxcKeys{};
 bool operator==(const Device&)const=default;
 // The inputs a device uses, so two slots cannot share one: keyboard layout 1 (bit 0), layout 2 (bit 1), the mouse (bit 2), touch (bit 3), controller n (bit 8 + n).
 unsigned long long resources()const{switch(device){case 1:return arrowKeys?2ull:1ull;case 2:return 4ull;case 3:return (arrowKeys?2ull:1ull)|4ull;case 4:return 1ull<<(8+(controller&31));case 5:return 8ull;default:return 0;}}
 std::string label()const;
};
inline constexpr int slotCount=4;
struct Slot {
 Kind kind{Kind::Open};std::optional<Guy> guy;Device device;int team{};
 // The Fight Computer level of this slot, 1 to 4.
 // 1 Easy to 4 Expert, or 0 for Ricochet: the Guy bounces around the arena like a Simulation Guy instead of playing as a Computer.
 int difficulty{2};
 // Session 107: the numbers changed with Edit on the Guy select screen (HP, attack, speed, size, no cooldowns). Only those fields of the SlotStats are used.
 SlotStats edit;
 bool edited()const{return statsEdited(edit);}
};
inline std::string difficultyName(int difficulty){return difficulty==0?std::string("Ricochet"):ai::level(difficulty).name;}
// The one place that decides how a Computer Guy plays in a Game match: the Fight Computer (Shared/AI/FightAI.cpp) at the slot's difficulty,
// 1 Easy to 4 Expert (names in Assets/GuyAI (levels.json and one file per Guy)). Simulation and Challenges do not use it.
void applyComputerDriver(SlotStats& stats,const Slot& slot);
// How big the world is: Small is the layout as drawn, Medium 1.5 times, Large 2 times, Advanced is the player's own number.
// Session 090: Original is the Classic Box as the original series shows it (a plain box, a little taller than wide); only the Classic Box offers it.
enum class AreaSize {Small,Medium,Large,Advanced,Original};
inline constexpr int originalOuterWidth=738,originalOuterHeight=784;   // Session 109, measured from vol 6 of the series (Drunk Guy vs Gravity Guy): inside the border the arena is about 696 x 742 units, taller than wide by 6%; the Guys are about 22% smaller against it than in the old 580 x 616 box (538 x 574 inside). The border is 21 units on each side.
struct Setup {
 std::array<Slot,slotCount> slots;Teams teams{Teams::FreeForAll};bool hpMode{true};std::string layoutId{"classic"};
 // Session 090: unset means the default size: Original for the Classic Box, Medium for every other Area (Session 113: Small for the redrawn built-in presets). The choice sits behind the Advanced button.
 std::optional<AreaSize> areaSize;double areaAdvanced{1.5};
 AreaSize sizeFor(const layout::Layout* l)const{const bool classic=l&&l->classic;AreaSize s=areaSize?*areaSize:(classic?AreaSize::Original:l&&layout::redrawn(*l)?AreaSize::Small:AreaSize::Medium);if(s==AreaSize::Original&&!classic)s=l&&layout::redrawn(*l)?AreaSize::Small:AreaSize::Medium;return s;}
 double requestedScale(AreaSize s)const{return s==AreaSize::Small||s==AreaSize::Original?1.0:s==AreaSize::Medium?1.5:s==AreaSize::Large?2.0:areaAdvanced;}
 // The scale the match really gets for this layout (large layouts cannot grow as far as small ones).
 double scaleFor(const layout::Layout* l)const{const double asked=requestedScale(sizeFor(l));return l?layout::shownSize(*l,asked):asked;}
 // The outer size of the area this setup builds for that layout.
 std::pair<int,int> outerFor(const layout::Layout* l)const{if(l&&l->classic&&sizeFor(l)==AreaSize::Original)return {originalOuterWidth,originalOuterHeight};if(l){const auto drawn=layout::sized(*l,scaleFor(l));const auto o=layout::compile(drawn.layout,drawn.scale);return {o.outerWidth,o.outerHeight};}return {600,600};}
 // Session 089: the Henchmen mode uses the same setup with `coop` set: every Guy is on one team, one Guy is enough, and the layout need not have a marker for each.
 bool coop{false};
 // Session 090: who fights when a team has more than one Guy. Relay (the default, as in the web game) sends in the next teammate from the side of the area after a defeat; All starts everyone at once.
 Participation participation{Participation::Relay};
 // Session 093: % Mode has no knockouts, so nobody could ever hand over to the next teammate. It always plays as Everyone at once; the saved choice comes back with Normal.
 Participation effectiveParticipation()const{return coop||!hpMode?Participation::All:participation;}
 // Session 090: the Henchmen mode plays in waves only when this is set. The default keeps Henchmen walking in, two on screen at most.
 bool waves{false};
 // Session 092: Keep Appearing only. 0 is Endless (the default); otherwise the run has this many Henchmen (presets 10, 20 and 50; a custom amount up to 500).
 int limit{0};
 // Session 093: how the Henchmen move. Ricochet (the default) bounces them around the area; AI chases the Guys at the chosen level (1 Easy to 4 Expert, Medium by default).
 bool henchmenAi{false};int henchmenLevel{2};
 int henchmenMove()const{return henchmenAi?std::clamp(henchmenLevel,1,4):0;}
 Setup();
 int participants()const;
 // How many Guys are in the area at once: with One at a time only the first Guy of each team, so a small layout is fine for a team of several (Session 090).
 int simultaneous()const;
 bool participating(int slot)const{return slots[std::size_t(slot)].kind!=Kind::Open;}
 // Joining and leaving. join() takes the first open slot and returns its index, or -1 (already joined, or no open slot).
 int join(const Device&);
 // The same, for a slot the player chose: an Open slot becomes a Player with that device; a Player slot takes a new device. Returns false when another slot
 // already has the device (one input, one slot) or the slot is a Computer.
 bool joinAt(int slot,const Device&);
 bool swapDevices(int a,int b);       // two Player slots trade devices
 bool leave(int slot);                 // a Player leaves; the slot opens
 bool leaveDevice(const Device&);
 int slotOf(const Device&)const;       // -1 when that device has not joined
 bool setComputer(int slot,bool computer);
 void setGuy(int slot,Guy);
 // Teams: the team (0..3) each participant plays on under the current mode, and why the setup cannot start yet (empty when it can).
 std::vector<int> teamOf()const;       // per slot; -1 for open slots
 std::vector<std::string> problems()const;
 bool ready()const{return problems().empty();}
 std::string guySelectProblem()const;  // what is missing before the next step (needs two Guys)
 // Build the match: teams, Guys, devices, colors and the Game mode. `base` keeps everything else (timer, victory, speed ...).
 // `layout` is the chosen layout (nullptr: the plain box). Returns false with a reason when the setup cannot start.
 bool build(TeamMatchSetup& base,const layout::Layout* layout,std::string* why=nullptr)const;
 // Remembered between runs. Players are not remembered (their devices change); Computer slots, Guys, teams, mode and layout are.
 std::string toJson()const;
 static Setup fromJson(const std::string&);
};
}
