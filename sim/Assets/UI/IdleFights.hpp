#pragma once
#include "Gameplay/Simulation.hpp"
#include "UI/MenuBackdrop.hpp"
#include <memory>
#include <set>
#include <vector>
// Idle fights: after five quiet minutes on the title screen or the main menu the screen fades to black and two random Guys fight for the viewer.
// This class holds the timing and the decorative fight; Frontend draws it. It never touches records, achievements, unlocks or saves.
namespace gf {
class IdleFights {
 public:
 enum class Phase {Off,FadeToDark,Fight,FadeToNext,Waking,MenuIn};
 double waitSeconds{300},fadeSeconds{.8},wakeSeconds{.35},limitSeconds{120},dwellSeconds{2.5};
 Phase phase{Phase::Off};
 double fade{0};            // 0 clear ... 1 black
 double idleTime{0};        // seconds without input while the menu is eligible
 std::unique_ptr<Simulation> world;double fightTime{0},dwell{0},accumulator{0};
 std::pair<Guy,Guy> pair{};int started{0};
 explicit IdleFights(std::uint64_t seed=0x51ED270B):random_(seed){}
 void configure(const std::vector<Guy>& pool){pool_=pool;}
 const std::vector<Guy>& pool()const{return pool_;}
 // Real input on a menu: the quiet time starts again.
 void input(){if(phase==Phase::Off)idleTime=0;}
 // dt: seconds since the last call; eligible: title screen or main menu with no popup and no setting being edited; enabled: the Settings switch.
 void update(double dt,bool eligible,bool enabled,const Simulation& live);
 // Test Mode: start a fight at once (Z + X, A + B or a 5 second hold), without the five quiet minutes and the fade.
 void startNow(const Simulation& live){if(phase!=Phase::Off||pool_.size()<2)return;begin(live);phase=Phase::Fight;fade=0;idleTime=0;}
 // An input arrived. True when it only woke the screen and must not reach the menu underneath.
 bool wake();
 bool active()const{return phase!=Phase::Off;}
 bool showsFight()const{return world&&(phase==Phase::Fight||phase==Phase::FadeToNext||phase==Phase::Waking);}
 // The next pair: nobody who fought recently, everybody once before anybody repeats.
 std::pair<Guy,Guy> pick();
 void cancel(){world.reset();phase=Phase::Off;fade=0;idleTime=0;}
 private:
 MenuRandom random_;std::vector<Guy> pool_;std::set<int> used_;
 void begin(const Simulation& live);
};
}
