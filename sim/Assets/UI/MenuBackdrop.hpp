#pragma once
#include "Core/Math.hpp"
#include "Guys/Roster.hpp"
#include <cstdint>
#include <vector>
// The Guys that drift across the title screen and the main menu, and the pool they and the idle fights draw from.
// Nothing here touches the match simulation: it has its own random generator, so match determinism is unaffected.
namespace gf {
// A small xorshift generator with its own state.
struct MenuRandom {
 std::uint64_t state{0x9E3779B97F4A7C15ULL};
 explicit MenuRandom(std::uint64_t seed=0x9E3779B97F4A7C15ULL):state(seed?seed:0x9E3779B97F4A7C15ULL){}
 std::uint64_t next(){state^=state>>12;state^=state<<25;state^=state>>27;return state*0x2545F4914F6CDD1DULL;}
 double unit(){return double(next()>>11)*(1.0/9007199254740992.0);}
 double range(double low,double high){return low+(high-low)*unit();}
 int below(int count){return count<=0?0:std::min(count-1,int(unit()*count));}
};
// Original Guys that may appear in the background and in idle fights: playable, not the Dummy, not a modded Guy, not secret, not summon-only,
// not a locked Special Guy (Suspicious Cactus until it is unlocked) and not one whose art is still a placeholder (the roster's artFinal flag).
std::vector<Guy> menuGuyPool(bool cactusUnlocked,bool packUnlocked);
// Background Guys setting: Off, Few, Normal, Many.
enum class BackdropLevel {Off,Few,Normal,Many};
struct BackdropGuy {Guy guy{};Vec2 position{},velocity{};double size{100},age{},flash{};bool launched{};double bob{};};
class MenuBackdrop {
 std::vector<BackdropGuy> guys_;MenuRandom random_;double spawnClock_{},launchClock_{};bool primed_{};std::vector<Guy> pool_;BackdropLevel level_{BackdropLevel::Normal};double width_{1280},height_{800};
 void spawn(bool launch,bool inside);
 public:
 explicit MenuBackdrop(std::uint64_t seed=0x1234ABCDULL):random_(seed){}
 void configure(const std::vector<Guy>& pool,BackdropLevel level){pool_=pool;level_=level;}
 void reseed(std::uint64_t seed){random_=MenuRandom(seed);}
 // Moves everything by dt seconds on a canvas of the given size. A paused backdrop (popup open, window unfocused) stays exactly where it is.
 void update(double dt,double canvasWidth,double canvasHeight,bool paused);
 const std::vector<BackdropGuy>& guys()const{return guys_;}
 std::size_t drifting()const;std::size_t launched()const;
 BackdropLevel level()const{return level_;}
 static int target(BackdropLevel level);
};
}
