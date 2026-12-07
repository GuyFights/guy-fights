#pragma once
#include "Guys/Roster.hpp"
#include "Areas/Terrain.hpp"
#include "Areas/Spawns.hpp"
#include "Areas/Layout.hpp"
#include "Gameplay/SlotStats.hpp"
#include <array>
#include <optional>
#include <cmath>
#include <string>
#include <cstdint>
namespace gf {
enum class Participation {Relay,All};
struct VictorySettings {bool enabled{true};double duration{4};bool valid()const{return std::isfinite(duration)&&duration>=.1&&duration<=3600;}};
enum class TimeoutAction {End,SuddenDeath};
struct TimerSettings {bool enabled{},percentTieSudden{};double duration{60},damage{1000};TimeoutAction action{TimeoutAction::End};bool valid()const{return std::isfinite(duration)&&duration>=1&&duration<=86400&&std::isfinite(damage)&&damage>=1&&damage<=1000000&&(action==TimeoutAction::End||action==TimeoutAction::SuddenDeath);}};
struct TeamMatchSetup {
 terrain::Setup terrain;std::array<spawn::Settings,40> spawns{};std::array<SlotStats,40> stats{};bool hpMode{true};TimerSettings timer;
 VictorySettings victory;
 // Custom team names (empty: the default name). Last Line of Defense names its teams Knight Guy and Henchmen.
 std::array<std::string,4> names{};
 // Team colors (#RRGGBB; empty: 0.7.1 defaults blue, red, green, purple). Used by arrows, outlines and optional name color.
 std::array<std::optional<std::uint32_t>,4> colors{};
 // "Share this team's setup" (Control Settings → Players).
 std::array<bool,4> sharedControls{};
 // Menu access (local-multiplayer.js preferences): auto-join, menu mode (0 split, 1 first player only, 2 shared), per-player permission.
 struct Access{bool autoJoin{};int menus{};std::array<bool,4> allowed{true,true,true,true};}access;
 static constexpr std::array<std::uint32_t,4> defaultColors{0x2459a6,0xa63131,0x278348,0x8b41ad};
 std::uint32_t teamColor(int team)const{return colors[team].value_or(defaultColors[team]);}
 // The Area layout of this match (absent: the plain box with the zones above). Setting it also sets the outer size to fit.
 std::optional<layout::Layout> layout;
 // How many times bigger than drawn the Area is (chosen at match setup, 1 by default). Part of the match and of its state hash when it is not 1.
 double areaScale{1};
 // Fight matches: only Player slots are controlled. (Elsewhere the first Guy of team 0 follows the shared input when nobody else is a Player.)
 bool explicitControl{};
 void setLayout(const layout::Layout& value){layout=value;const auto outer=layout::compile(value,areaScale);outerWidth=outer.outerWidth;outerHeight=outer.outerHeight;}
 int teamCount{2},outerWidth{600},outerHeight{600};
 // Match Speed (0.7.1 matchSpeedInput, at least 0.1): scales each following Guy's movement, projectiles and built-in timers.
 double matchSpeed{1};bool autoScale{true};Participation participation{Participation::Relay};std::array<int,4> counts{1,1,1,1};std::array<std::array<std::optional<Guy>,10>,4> slots{};
 bool valid()const{if(!std::isfinite(areaScale)||areaScale<layout::scaleLow||areaScale>layout::scaleHigh)return false;if(!std::isfinite(matchSpeed)||matchSpeed<.1||!terrain.valid()||!timer.valid()||!victory.valid()||teamCount<2||teamCount>4||outerWidth<360||outerWidth>2400||outerHeight<260||outerHeight>2400)return false;for(int count:counts)if(count<1||count>10)return false;for(const auto& name:names)if(name.size()>160)return false;for(const auto& color:colors)if(color&&*color>0xffffff)return false;for(const auto& spawn:spawns)if(!spawn.valid())return false;if(layout&&!layout::valid(*layout))return false;for(const auto& override:stats)if(!override.valid())return false;return participation==Participation::Relay||participation==Participation::All;}
 static constexpr int sourceIndex(int team,int slot){return (team<2?0:20)+slot*2+team%2;}
 double defaultX(int team)const{return teamCount==3&&team==2?.5:team%2==0?.2:.8;}
 double defaultY(int team)const{return teamCount>=3?(team<2?.25:.75):.5;}
};
}
