#pragma once
#include "Guys/Roster.hpp"
namespace gf {
enum class ReferencePhase {Idle,Ready,Aftershot,Reload,Forge,Armed,Swing,Prepare,Roll,Recover};
struct ReferenceState {double age{},cooldown{},forgeClock{1},forgeInterval{1},bonus{},pose{},angle{},spinSpeed{1.1},kick{},kickAge{},phaseAge{},recoverAngle{},drop{};int direction{-1},facing{1},streak{};bool disarmed{},tapeActive{},tapeSetup{};double tapeWidth{22.736};Vec2 tapeA{},tapeB{},previousTapeB{},rollDirection{},rollVelocity{};ReferencePhase phase{ReferencePhase::Idle};};
enum class ReferenceEffectKind {Wave,Announcement,ForgeNumber,CoolCatch,Muzzle};
struct ReferenceEffect {ReferenceEffectKind kind{};int owner{};Vec2 point{};double age{},duration{},amount{};int streak{};double scale{1},angle{};};
inline bool isReference(Guy g){return g>=Guy::Shotgun&&g<=Guy::Bowling;}
}
