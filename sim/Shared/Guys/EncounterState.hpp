#pragma once
#include "Guys/Roster.hpp"
namespace gf {
struct EncounterState {double blastAge{},beep{},cooldown{},pose{},pending{},remaining{},distance{},opacity{1},aim{},flash{};int phase{},cleanShots{3},shots{},car{};bool firing{},left{},bombArmed{},bombSpent{};Vec2 velocity{},direction{},blastPoint{};bool blast{};std::map<int,double> contacts;};
inline bool isEncounter(Guy g){return g==Guy::GuywithNoName||g==Guy::Sentient||g==Guy::TrafficConductor||g==Guy::Ghost||g==Guy::Football||g==Guy::Exploding;}
}
