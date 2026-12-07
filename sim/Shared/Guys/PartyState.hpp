#pragma once
#include "Guys/Roster.hpp"
namespace gf {
struct PartyState {double cooldown{},pose{},guard{},think{1},recovery{},actTime{};int act{},target{-1};bool first{},second{},lastAct{},lastGuard{};Vec2 savedVelocity{};};
struct PartyTeam {double value{},timer{1};int cursor{};};
inline bool isParty(Guy guy){return guy==Guy::Party1||guy==Guy::Party2||guy==Guy::Party3;}
}
