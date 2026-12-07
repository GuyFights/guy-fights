#pragma once
#include "Guys/Roster.hpp"
#include <map>
#include <string>
#include <vector>
// Variants of a Guy (Session 104), chosen in Customize Guy (the row that used to be called Version). The Original is always variant 0 and is not listed here.
// A variant overrides some of the Guy's own values and may add an effect. The choice is made once per Guy and applies to every copy of that Guy, like a skin.
namespace gf {
struct GuyVariant {const char* name;const char* description;std::map<std::string,double> values;bool sparks{},starburst{};};
inline const std::vector<GuyVariant>& variantsOf(Guy guy){
 static const std::vector<GuyVariant> none;
 // Fly Swatter Guy: the same man and racket, an electric swatter: about 92 per swing (50 for Tennis Guy), a shock with sparks on the Guy it hits, and no shot returned: the machetes (200), clocks (88, salvos of 440) and Chess pieces followed in the footage hit him and none was sent back.
 static const std::vector<GuyVariant> tennis{{"Fly Swatter Guy","An electric fly swatter: each swing hits for about 92 and shocks the Guy it hits. It cannot return shots: in the footage the machetes, clocks and pieces hit him.",{{"swingDamage",92.0},{"parry",0.0}},true}};
 // Time Traveler Guy? (vol 40 and vol 69, 38.6 to 40.8 s): he keeps throwing a clock every 3 s, but his future self is a visitor: about every 10 s a second Time Traveler Guy? arrives at an edge of the area at full health in a blue starburst, throws five clocks in a line (88 each, 440 together) and leaves in another starburst about a second later.
 static const std::vector<GuyVariant> traveler{{"Time Traveler Guy?","His future self arrives about every 10 seconds at full health in a blue starburst, throws five clocks in a line (88 each) and is gone a second later.",{{"salvoClocks",5.0},{"salvoFirst",2.5},{"salvoEvery",10.0},{"salvoStay",1.15},{"salvoDelay",.35},{"salvoGap",.12}},false,true}};
 return guy==Guy::Tennis?tennis:guy==Guy::TimeTraveler?traveler:none;}
}
