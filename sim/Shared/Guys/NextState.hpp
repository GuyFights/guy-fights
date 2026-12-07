#pragma once
#include "Core/Math.hpp"
#include "Guys/Roster.hpp"
#include <set>
namespace gf {
struct NextState {double cooldown{},age{},pose{},angle{};bool pending{};int target{-1},piece{};Vec2 point{};std::set<int> hits;};
struct NextEffect {int owner{};Vec2 point{};double age{},duration{.25};};
inline bool isNext(Guy g){return g>=Guy::Blind&&g<=Guy::NecromancerSkeleton;}
}
