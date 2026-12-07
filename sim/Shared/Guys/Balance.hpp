#pragma once
#include <array>
#include "Guys/Roster.hpp"
namespace gf {struct BalanceProfile{double classicHp,hp,classicDamage,damage,classicSpeed,speed;};// Slots 41-43 are filled by an optional Guy pack (Guys/PackSlots.hpp).
inline std::array<BalanceProfile,45> balanceProfiles={{{1000,1000,0,0,0,250},{1200,1200,100,100,0,250},{1000,1000,65,65,0,250},{1000,1000,0,0,0,250},{0,0,0,0,0,250},{1000,950,130,137.8,0,255},{1000,1000,48.8,46.8,0,250},{950,1050,43.5,50,0,250},{1000,1000,79.4,79.4,0,250},{1000,1100,47.7,71.5,0,260},{1000,1200,132,165,0,270},{1000,1000,143,143,0,255},{1200,1150,0,0,0,265},{1250,1300,38,45.6,0,300},{900,975,114.4,128.1,0,255},{1050,1050,0,0,0,245},{1050,1075,0,0,0,250},{1000,1200,40,96,0,270},{950,1050,126,157.5,0,255},{1000,1050,65.5,59,0,250},{950,1000,21.6,22.2,0,250},{1100,1000,212.5,170,0,245},{1150,1400,7.5,15,0,290},{1150,1200,140,126,0,265},{1250,1350,600,630,0,260},{1150,1350,75,95.3,0,280},{950,1000,110,90.2,0,250},{1000,1350,195,224.2,0,250},{1000,1000,38,38,0,250},{50,50,150,150,0,250},{1150,1150,600,600,0,265},{1300,1300,0,0,0,285},{1200,1200,65,65,0,275},{1700,1700,10,10,0,265},{1350,1350,160,160,0,280},{1000,900,100,100,0,275},{1000,850,50,50,0,275},{1000,850,75,75,0,275},{1000,1350,35,35,0,275},{1000,1000,65,65,0,250},{1000,1000,60,60,0,250},{1000,1000,0,0,0,0},{1000,1000,0,0,0,0},{1000,1000,0,0,0,0},{300,300,500,500,0,320}}};
// Mod Guys have no balance table: Balanced and Classic use the same numbers from their data.
// Every Guy moves this much faster than the 0.7.1 numbers. The one place the factor is applied: speeds a mod author or player chose explicitly (explicitSpeed) are used exactly as given.
inline constexpr double movementScale=1.2;
inline double movementSpeed(const GuyDefinition& definition,double base){return definition.explicitSpeed?base:base*movementScale;}
inline BalanceProfile balanceProfile(Guy guy){const auto index=static_cast<std::size_t>(guy);if(index<balanceProfiles.size())return balanceProfiles[index];const auto& c=definition(guy);return {c.hp,c.hp,c.damage,c.damage,0,(c.minSpeed+c.maxSpeed)/2};}
}
