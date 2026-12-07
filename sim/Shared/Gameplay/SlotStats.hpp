#pragma once
#include "Guys/Roster.hpp"
#include "Guys/Balance.hpp"
#include "Guys/PartyState.hpp"
#include <optional>
#include <cmath>
#include <cstdint>
#include "AI/ComputerAI.hpp"
namespace gf {
struct SlotStats {std::optional<double> hp,damage,speed;double sizePercent{100};bool cooldownDisabled{};
 // Guy outline (single-Guy matchups; team matchups use team colors). Absent color: the team default.
 bool outline{};std::optional<std::uint32_t> outlineColor;
 // Control Settings → Players: Guy Type, Computer difficulty (1 Easy, 2 Medium, 3 Hard), Basic "Don't move", Advanced behavior.
 GuyType guyType{GuyType::Basic},advancedBase{GuyType::Basic};int aiLevel{2};bool stationary{};std::optional<bool> pushOthers;bool autoAim{true},autoMove{};
 // Player input (normalizePlayerConfig): device 0 Automatic, 1 Keyboard, 2 Mouse, 3 Keyboard + Mouse, 4 Controller, 5 Touch Controls;
 // layout 0 Xbox, 1 Nintendo, 2 PlayStation.
 int device{0},controllerIndex{0},controllerLayout{0};bool arrowKeys{},zxcKeys{},virtualControls{},attackIndicator{true};
 // Reserved for the Computer AI task: the difficulty chosen for a Computer Guy in the Fight setup. Nothing reads it yet.
 int difficulty{0};bool smartAi{};
 bool valid()const{if(int(guyType)<0||int(guyType)>3||int(advancedBase)<0||int(advancedBase)>2||aiLevel<1||aiLevel>3||device<0||device>5||controllerIndex<0||controllerIndex>63||controllerLayout<0||controllerLayout>2||difficulty<0||difficulty>10)return false;return std::isfinite(sizePercent)&&sizePercent>=10&&sizePercent<=200&&(!speed||std::isfinite(*speed)&&*speed>=.1)&&(!outlineColor||*outlineColor<=0xffffff)&& (!hp||std::isfinite(*hp)&&*hp>=1&&*hp<=1000000)&&(!damage||std::isfinite(*damage)&&*damage>=0&&*damage<=1000000);}};
// Session 107: a Guy whose numbers were changed in Edit (HP, attack, speed, size or no cooldowns) is labeled "(Edited)" in the menus. Outline and control settings are not edits.
inline bool statsEdited(const SlotStats& s){return s.hp.has_value()||s.damage.has_value()||s.speed.has_value()||std::abs(s.sizePercent-100)>1e-9||s.cooldownDisabled;}
inline bool hasDefaultAttack(Guy guy){return guy!=Guy::Dummy&&guy!=Guy::Tennis&&guy!=Guy::Gravity&&guy!=Guy::Dealer;}
struct MemberDefaults {double hp,damage;};
inline MemberDefaults memberDefaults(Guy guy,bool balanced){const auto& c=definition(guy);const auto& profile=balanceProfile(guy);MemberDefaults result{c.hp,c.damage};if(balanced||isParty(guy)){if(!c.dummy)result.hp=balanced?profile.hp:profile.classicHp;result.damage=balanced?profile.damage:profile.classicDamage;}return result;}
}
