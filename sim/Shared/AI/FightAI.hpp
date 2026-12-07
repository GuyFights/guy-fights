#pragma once
#include "Core/Math.hpp"
#include "AI/Navigation.hpp"
#include <array>
#include <cstdint>
#include <vector>
// The state of one Fight Computer Guy's brain (Shared/AI/FightAI.cpp). It lives on the fighter and is part of the state hash.
namespace gf {
struct SmartBrain {
 double age{},replanAt{},lookAt{};int target{-1},side{1};
 std::vector<Vec2> path;nav::Map::Field field;Vec2 goal{};int goalCell{-1};Vec2 heading{};
 Vec2 dodge{};double dodgeUntil{};
 Vec2 anchor{};double anchorAge{},unstuckUntil{};Vec2 unstuck{};
 double seenSince{-1},holdUntil{},aimNoise{},lastLook{},quiet{},hpSum{},commitUntil{};bool pushing{},aligning{},retreat{};Vec2 wallPush{};int rule{-1};std::uint64_t shots{};bool fire{};int rolled{};
 std::array<double,6> mind{};   // fixed rolls that decide which pieces of knowledge this Guy has in this match
 std::uint64_t stuckEvents{},replans{},dodges{},selfHarmCells{};
};
}
