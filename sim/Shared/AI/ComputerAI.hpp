#pragma once
#include "Core/Math.hpp"
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
// Computer Guy Type (0.7.1 AI_LEVELS, aiBrain, aiPlanMovement, advanceAiFireDecision). The brain lives on the fighter;
// the planner and fire decision are Simulation members in ComputerAI.cpp.
namespace gf {
enum class GuyType {Basic,Computer,Player,Advanced};
struct AiLevel {double reaction,lead,error,horizon,turn,accel;int threats;double targetHold,dodgeWeight,fireReaction,fireCheck,fireDelayMin,fireDelayMax,fireConfidence,probeAfter;};
// Easy, Medium, Hard (index 1..3; 0 is not a Computer).
inline constexpr std::array<AiLevel,4> aiLevels{{
 {.27,.58,.075,.72,5.2,7,8,1.1,17,.36,.13,.09,.22,.46,1.5},
 {.62,.12,.24,.40,3.3,4.3,3,1.6,7,.75,.24,.24,.58,.2,1.1},
 {.27,.58,.075,.72,5.2,7,8,1.1,17,.36,.13,.09,.22,.46,1.5},
 {.14,.92,.012,1,6.6,9,12,.8,25,.18,.075,.035,.085,.6,1.8}}};
struct AiGoal {Vec2 point{};std::string kind;double range{},pace{1};};
struct AiFire {double age{},seen{},assess{},perceive{},waiting{},aimBias{},score{};std::optional<double> trigger;int target{-1};bool ready{},visible{};Vec2 perceived{},perceivedVelocity{};};
struct AiBrain {
 double age{},next{},targetRefresh{},tacticUntil{},travel{},progressTime{},pathRetryAt{};Vec2 direction{},last{};int target{-1},side{1};
 std::vector<Vec2> path;std::optional<Vec2> pathGoal,pathFallback;std::uint64_t pathKey{};bool started{},evading{};std::optional<AiGoal> goal;AiFire fire;
};
}
