#pragma once
#include "Guys/Poker.hpp"
#include "Core/Math.hpp"
#include <set>
namespace gf {
struct DealerDiscard {Card card;Vec2 point{};double radius{},age{},duration{.32};};
struct SpecialState {bool handRevealed{},noticeActive{};double noticeAge{},noticeDuration{};int noticeMultiplier{1};const char* noticeName{"High Card"};std::vector<DealerDiscard> discards;double manualCooldown{},cooldown{},pose{},wait{},vanish{},handAge{},dodge{},dodgeCooldown{},spawnTimer{},exitTimer{-1},travelPose{},pingRespawn{};int target{-1},rabbitAt{},magicShots{},dodgeDirection{},spawned{};bool lastManualSpecial{},flurry{},handActive{},futureSelf{},cloneSpawned{},partnerSpawned{},wasLast{},pendingExit{},started{};Vec2 aim{-1,0},savedVelocity{};std::array<Card,5> cards{};PokerScore score{};std::set<int> dodgeProjectiles;
 // Session 110: Time Traveler Guy?'s visitors: the timer to the next one (on him), and on a visitor: how long it stays, when its next clock leaves, how many are left, its starburst
 double salvoTimer{-1},salvoLife{},salvoNext{},burst{};int salvoLeft{};bool visitor{};};
inline bool isSpecial(Guy g){return g==Guy::Boxing||g==Guy::Magician||g==Guy::Gravity||g==Guy::Dealer||g==Guy::PingPong||g==Guy::TimeTraveler;}
}
