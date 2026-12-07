#pragma once
#include "Guys/Roster.hpp"
#include "Guys/GuitarCharts.hpp"
#include <map>
#include <set>
namespace gf {
struct Exposure {double wide{},focus{},next{};};
struct PreparationState {
 double age{},cooldown{},angle{},swordCooldown{},swingAge{},tilt{},cameraAge{},half{},recoil{};int swingFacing{1};
 bool autoTurnCutlass{},disableFlintlock{},swinging{},cameraAction{},flash{},fireArmed{},lastAttack{};std::array<bool,5> lastLanes{};Vec2 lens{},pullVelocity{};
 std::set<int> swingHits,flashHits,focusHits,inCone;   /* inCone: the Guys inside Camera Guy's cone now (they show pink) */std::map<int,Exposure> exposure;std::map<int,double> contacts;
 prep::NoteScheduler notes{&prep::charts[0]};std::array<double,5> receptors{};
};
struct GuitarPull {int owner{};Vec2 point{},from{};double bodyLength{},distance{};};
enum class PreparationEffectKind {Fuse,Burst,Embedded,Loose,Stars,Highlight,Trail,Smoke};
struct PreparationEffect {PreparationEffectKind kind{};int owner{},team{},target{-1};Vec2 point{},local{};double angle{},age{},duration{},radius{};int ticks{};std::set<int> hits;};
inline bool isPreparation(Guy guy){return guy>=Guy::Knight&&guy<=Guy::Pirate;}
}
