#pragma once
#include "Core/Math.hpp"
#include "Guys/Roster.hpp"
#include <map>
#include <vector>
// The six Guys added after the 0.7.1 roster: The Guy in Charge and Dr. Guy (hidden, no behaviour until their footage is found),
// RC Car Guy, Weather Guy, Mouse Guy and Jackhammer Guy. Every number comes from Docs/Specs; unmeasured ones are marked inferred there.
namespace gf {
inline bool isAdded(Guy guy){return guy>=Guy::GuyInCharge&&guy<=Guy::Jackhammer;}
// Per-fighter state. phase/progress/point drive Mouse Guy's cursor; repeat holds the per-target repeat timers of Jackhammer Guy.
struct AddedState {int guy{-1};double cooldown{},age{},timer{},progress{};int phase{},target{-1};Vec2 point{};std::map<int,double> repeat;bool started{};Vec2 saved{};bool planted{};double release{};double floor{};Vec2 menu{};double menuTimer{};int clicks{};};   /* menu: Mouse Guy's right-click menu (where, and seconds left) */
// RC Car Guy's car. It belongs to its owner, drives on its own and stays a little while after the owner is eliminated.
// RC Car Guy's car drives like a real one: it only goes forwards or backwards (speed, signed) and turns while it moves. It rams for 30 (slow) to 120 (top speed) or honks for 35.
struct RcCar {int owner{},team{};Vec2 position{},previous{};double heading{},speed{},age{},linger{},arm{},honkFlash{},honkCool{1.5},escape{};int escapeDir{-1};bool orphan{};std::map<int,double> repeat;};
// Dr. Guy's syringe: flies at an enemy, sticks in it and injects a second time after stuckDelay.
// Dr. Guy's syringe: flies through every enemy in its path (one hit each) and stabs into the wall where it ends.
struct Syringe {int owner{},team{};Vec2 position{},previous{},velocity{},dir{1,0};double age{},timer{};bool wall{},done{},filled{};std::vector<int> hit;};   /* filled: it has taken health from a Guy (the liquid is green) */
// The Guy in Charge's rocket: flies at an enemy, explodes (112 to every enemy near the blast) and leaves a smoke trail for a moment.
struct Rocket {int owner{},team{};Vec2 origin{},position{},previous{},velocity{};double age{},fade{};bool exploded{},done{};};
enum class WeatherKind {Hail,Wind,Lightning,Heat};
// The Breaking News caption for an event (shown on the screen, not in the arena).
inline const char* weatherCaption(int kind,int style){
 static const char* hail[]={"Experts say Hailstorm","Hailstorm expected","Oh F***! Hailstorm!"};static const char* wind[]={"Extreme Winds in the area","Extreme Winds I think","Extreme Winds in the area"};
 static const char* light[]={"Lightning I think","Oh F***! Lightning!","Lightning I think"};static const char* heat[]={"Heatwave expected","I honestly don't know","Heatwave expected"};
 const int i=style<0?0:style>2?2:style;switch(kind){case 0:return hail[i];case 1:return wind[i];case 2:return light[i];default:return heat[i];}}
// One Weather Guy event: announced by the Breaking News caption for `announce` seconds, then it lasts `duration` seconds.
struct WeatherEvent {int owner{},kind{},style{};double age{},announce{},duration{},tick{};int pulses{};int strikeTarget{-1};};
}
