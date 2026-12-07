#pragma once
#include "Core/Math.hpp"
#include "Gameplay/Particles.hpp"
#include "Core/FixedStep.hpp"
#include <vector>
#include <cstdint>
#include <set>
#include <algorithm>
#include "Guys/Roster.hpp"
#include "Guys/Variants.hpp"
#include <array>
#include "Gameplay/TeamMatchSetup.hpp"
#include "Areas/Placement.hpp"
#include "Guys/PreparationState.hpp"
#include "Guys/ReferenceState.hpp"
#include "Guys/NextState.hpp"
#include "Guys/AddedState.hpp"
#include "Guys/EncounterState.hpp"
#include "Guys/SpecialState.hpp"
#include "Guys/PartyState.hpp"
#include "Challenges/Live.hpp"
#include "Henchmen/Henchmen.hpp"
#include "AI/ComputerAI.hpp"
#include "AI/FightAI.hpp"
#include <deque>
#include <map>
#include <memory>
#include "Input/PlayerInput.hpp"
namespace gf {
enum class Mode { Simulation, Game };
enum class Phase { Prep, Running, Paused, Finished };
enum class DamageContext {Attack,Terrain};
struct InputFrame {Vec2 movement{};bool attack{},secondary{},tertiary{};Vec2 aim{};bool aimed{};std::array<bool,5> lanes{};};   /* Session 111: lanes: Guitar Guy's five buttons */
struct FighterGrab {int holder{-1};double age{},damage{};bool throwing{};Vec2 velocity{},offset{},direction{};};
// Session 101/102: which of the eight Henchman looks (frames 0 to 7) a Henchman has; it comes from its id, so groups are mixed and no random number is used. Frame 8 is the punch arm.
inline int henchmanLook(int id){static const int looks[12]={0,2,5,0,3,6,1,0,4,7,0,5};return looks[std::size_t(std::abs(id)*5%12)];}
struct Fighter {int id{},team{},rosterSlot{-1};int smartLevel{};SmartBrain smart;bool wallHit{};Vec2 wallNormal{},wallPoint{};bool active{true},entering{};double bodyWidth{},bodyHeight{};Vec2 position{},previous{},velocity{};double percent{};bool percentMode{};double attackDamage{},speed{275};double hp{1000},maxHp{1000},cooldown{1},healElapsed{},sleepRemaining{},animationTime{},drunkPhase{},drunkTurnRemaining{.25},drunkSpeedFactor{1},drunkSteerBias{};Vec2 drunkControlVelocity{};Guy guy{Guy::Throw};int pose{},facing{1},layers{};bool flipped{};double spriteAngle{};double whiteFlash{},lastDamage{},yawnElapsed{},burstCooldown{};int burstRemaining{};bool tiredAsleep{},yawnPlayed{},sleeping{};Vec2 sleepingVelocity{},catchVelocity{};double catchRemaining{},parryCooldown{},parryReadyDelay{},swingTimer{},swingCooldown{};FighterGrab grab;double gravityCooldown{};int gravityTarget{-1};PartyState party;SpecialState special;EncounterState encounter;NextState next;AddedState added;int summoner{-1};double summonAge{},summonLife{};int walk{},walkDir{};double punchTimer{},punchAngle{},shockTimer{};   /* Session 101: walk 1 = walking out through a side of the area, 2 = walking in from outside; punchTimer: a Henchman's arm-out pose */ReferenceState reference;PreparationState preparation;double fxElapsed{};terrain::Status terrainStatus;double timeScale{1};bool cooldownDisabled{},outline{};PlayerConfig player;GuyType guyType{GuyType::Basic};int aiLevel{};bool stationary{},autoMove{};std::optional<bool> pushOthers;AiBrain ai;std::uint32_t outlineColor{};std::optional<Vec2> terrainMomentum;std::uint64_t shotsFired{};bool alive()const{return hp>0&&active;}bool targetable()const{return alive()&&!entering&&walk==0&&special.vanish<=0&&!special.visitor;}};
inline double fighterRage(const Fighter& f){return std::clamp(f.percentMode?f.percent/100:1-f.hp/f.maxHp,0.0,1.0);}
inline Vec2 collisionOffset(const Fighter& f){if(f.guy!=Guy::Angry)return {};const double rage=fighterRage(f);return {dm::sin(f.animationTime*97)*3*rage,dm::sin(f.animationTime*131+.7)*3*rage*.65};}
struct Projectile {int owner{},team{};Vec2 position{},previous{},velocity{};double damage{10},radius{15},age{},angle{},spin{};bool bottle{};int visualGuy{2};bool piercing{},paper{},knife{},boomerang{},returning{},stuck{},faceVelocity{};double facingOffset{};std::set<int> wallContacts;double sleepSeconds{};std::set<int> hitTargets;int preparationKind{};double preparationAge{},life{10},renderWidth{},renderHeight{};bool seriesPellet{},tracer{},traffic{};int visualVariant{};Vec2 falloffOrigin{};int falloffOwner{-1};double falloffWidth{},falloffDistance{406};bool arc{};int arcTarget{-1};Vec2 arcStart{},arcEnd{},arcControl{};double arcDamage{};int serial{},gravityHolder{-1},originalTeam{},gravityDirection{1};double gravityAge{},gravityAngle{},gravityRadius{},gravitySpeed{},pingGrace{.3},pingBoost{};bool gravityPinned{},pingPong{};std::set<int> captures;std::map<int,double> pingCooldowns;std::set<int> pingOverlaps;int cardRank{},cardSuit{};int chessPiece{-1};double hold{},straight{},spiralAge{},spiralRadius{},spiralAngle{};double projectileScale{1},wallDamage{-1},burstDamage{-1},speedScale{1};};
// Verified constants from 0.7.1 Test Throw Guy. Full character and collision parity is pending.
struct ThrowRules {static constexpr double interval=1,damage=10,projectileSpeed=840,projectileSize=24;};
struct RoundTimer {double remaining{60},slowAge{};bool expired{},sudden{},slowing{},stopped{},nextSudden{};int lastCountdown{-1},scoredWinner{-1};std::vector<Vec2> velocities;};
struct CombatIndicator {int fighter{};bool percent{},healing{};double amount{},age{};Vec2 point{};};
class Simulation {
 void advanceRoundTimer(double,double);void advanceTimeout(double);int timeoutWinner()const;
 Random rng_{701},visualRandom_{701};InputFrame lastInput{};std::array<Vec2,40> slotTopLeft_{};std::optional<TeamMatchSetup> teamMatch_;std::vector<std::pair<int,int>> setupMembership_;void positionTeams();void resolveReserves();bool victorySettled_{},roundBellPlayed_{};void settleVictory();void advanceVictory(double,const InputFrame&);void resolveContacts(bool,const InputFrame&);
 public: std::array<int,64> variantChoice{};   /* Session 104: the chosen variant of every Guy (0 = Original); set by the menus */
 double guyValue(const Fighter& f,const char* key,double fallback)const{const int v=std::size_t(f.guy)<variantChoice.size()?variantChoice[std::size_t(f.guy)]:0;if(v>0){const auto& list=variantsOf(f.guy);if(std::size_t(v)<=list.size()){const auto& o=list[std::size_t(v-1)].values;const auto at=o.find(key);if(at!=o.end())return at->second;}}return definition(f.guy).value(key,fallback);}
 std::string guyName(Guy g)const{const int v=std::size_t(g)<variantChoice.size()?variantChoice[std::size_t(g)]:0;if(v>0){const auto& list=variantsOf(g);if(std::size_t(v)<=list.size())return list[std::size_t(v-1)].name;}return definition(g).name;}   /* Session 104: the name a fight shows: the variant's when one is chosen */
 bool variantSparks(const Fighter& f)const{const int v=std::size_t(f.guy)<variantChoice.size()?variantChoice[std::size_t(f.guy)]:0;if(v<=0)return false;const auto& list=variantsOf(f.guy);return std::size_t(v)<=list.size()&&list[std::size_t(v-1)].sparks;}
 fx::State visualEffects;void enhancedHit(const Fighter&,double);void emitTerrainParticles(Fighter&,double);terrain::Setup terrainSetup;std::map<std::uint64_t,std::shared_ptr<const nav::Map>> navCache;Random smartRandom_{4242};struct Snap{double time{};std::vector<Vec2> pos,vel;};std::deque<Snap> smartHistory;bool smartAny{};bool smartActive(const Fighter&)const;void smartPrepare();const nav::Map* smartMap(const Fighter&);void smartObserve();Vec2 smartSeen(int,double,Vec2*)const;void smartMovement(Fighter&,double);bool smartFireReady(const Fighter&)const;Vec2 smartAim(const Fighter&,Vec2)const;std::array<int,40> layoutMarker{};double blockTime(Vec2,Vec2,double)const;double blockHit(Vec2,Vec2,double,bool&,bool&)const;bool wallClear(Vec2,Vec2)const;bool touchesLayoutWall(const HitRect&,double)const;double floorBelow(const HitRect&,double)const;double terrainTime{};void moveTerrain(Fighter&,double);void resolveTerrainWalls(Fighter&,Vec2);terrain::SolidStep solidFighterStep(const Fighter&,Vec2)const;Vec2 magicianLanding(const Fighter&)const;Vec2 spawnFighterPoint(const Fighter&,Vec2)const;Vec2 slotPosition(int source)const;void advanceTerrain(double);double terrainShieldTime(const Projectile&,Vec2)const;bool combatNumbers{true};std::vector<CombatIndicator> combatIndicators;void showCombatNumber(const Fighter&,double,bool healing=false);void advanceCombatNumbers(double);RoundTimer timer;std::set<std::pair<int,int>> contacts;std::vector<Guy> setup{Guy::Throw,Guy::Throw};std::vector<double> setupSpeeds;bool balanced{},hpMode{true};int selected{};
 std::vector<std::string> soundEvents;void cue(const Fighter&,const char*);bool balancedCounterplay{true};bool defensiveCounterplayEnabled()const{return balanced?balancedCounterplay:classicCounterplay;}bool classicCounterplay{},cactusUnlocked{},packUnlocked{};bool victoryPaused{};std::optional<Vec2> victoryPoint;double victoryAge{};std::array<PartyTeam,4> partyTeams;
 void partyStep(Fighter&,double,const InputFrame&);void partyWorld(double);void addTP(int,double,bool exact=false);bool beginPartyAct(Fighter&);void beginGuard(Fighter&);bool arcStep(Projectile&,double);
 bool parry(Projectile&,Fighter&,Vec2);bool tennisCounter(Fighter&,Fighter&,double,bool grab=false);bool captureFighter(Fighter&,Fighter&,bool manual=false);bool melee(Fighter&,Fighter&,double);bool advanceGrab(Fighter&,double);
 int projectileSerial{};void specialStep(Fighter&,double,const InputFrame&);bool gravityStep(Projectile&,double);bool pingStep(Projectile&,double,const InputFrame&);bool boxingEvades(const Projectile&,Fighter&);void spawnFuture(Fighter&);void spawnVisitor(Fighter&);
 void encounterStep(Fighter&,double,const InputFrame&);void encounterMovement(Fighter&,double);void finishFootball(Fighter&);
 std::vector<NextEffect> nextEffects;std::vector<RcCar> rcCars;std::vector<Syringe> syringes;std::vector<Rocket> rockets;bool skyAttack_{};std::vector<WeatherEvent> weatherEvents;void addedStep(Fighter&,double,const InputFrame&);void addedWorld(double);bool raiseHenchman(Fighter&,int);void addedFinished(double);void nextStep(Fighter&,double,const InputFrame&);bool raiseSkeleton(Fighter&,Vec2);
 std::set<int> pulseContext;std::vector<ReferenceEffect> referenceEffects;
 void referenceStep(Fighter&,double,const InputFrame&);void referenceWall(Fighter&,Vec2,Vec2);void referenceEffectsStep(double);double referencePelletDamage(Projectile&,const Fighter&);void referenceContact(Fighter&,Fighter&,Fighter*);void referenceDamage(Fighter&,double);void stopBowling(Fighter&,bool);
 void addPreparationEffect(PreparationEffect);std::map<int,GuitarPull> guitarPulls;void guitarForces(double);std::vector<PreparationEffect> effects;double guitarClock{};
 void preparationStep(Fighter&,double,const InputFrame&);void preparationEffects(double);void preparationWall(Fighter&,Vec2,Vec2);void preparationBurst(const Projectile&);bool preparationHit(const Projectile&,int,Vec2);
 Bounds area{};Mode mode{Mode::Simulation};Phase phase{Phase::Prep};std::vector<Fighter> fighters;std::vector<Projectile> projectiles;double elapsed{};std::uint64_t ticks{},hits{};int winner{-1};
 double victoryDuration()const{return teamMatch_?teamMatch_->victory.duration:4;}bool victoryReady()const{return phase==Phase::Finished&&((teamMatch_&&!teamMatch_->victory.enabled)||(winner<0&&!victoryPoint)||victoryAge+1e-9>=victoryDuration());}bool victoryActive()const{return phase==Phase::Finished&&!victoryReady();}
 bool playerControlled(const Fighter& f)const{if(f.guyType==GuyType::Player)return f.alive()&&!definition(f.guy).dummy;if(mode!=Mode::Game)return false;if(!teamMatch_)return f.id==0;if(teamMatch_->explicitControl)return false;if(f.team!=0||f.rosterSlot<0||!f.alive())return false;for(const auto& candidate:fighters)if(candidate.team==0&&candidate.rosterSlot>=0&&candidate.alive())return candidate.id==f.id;return false;}
 bool configureTeams(const TeamMatchSetup&,std::uint64_t seed=701);const auto& teamMatch()const{return teamMatch_;}Simulation(){reset();} void reset(std::uint64_t seed=701);void start();void togglePause();void tick(double dt,const InputFrame& input={});
 // Computer Guy Type (Shared/AI). Its own random stream keeps Basic matches identical.
 Random aiRandom_{913};struct AiProfile{bool melee{},ranged{};double cooldown{},reach{};bool area{},ready{};};
 bool aiActive(const Fighter&)const;const Fighter* aiTarget(Fighter&);AiProfile aiProfile(const Fighter&)const;double aiProjectileSpeed(const Fighter&)const;double aiCombatRisk(const Fighter&,const Fighter&,Vec2,double)const;
 AiGoal aiCombatGoal(Fighter&,const Fighter&);double aiRouteScore(const Fighter&,const Fighter&,const AiGoal&,Vec2,const AiLevel&,const void*,const std::vector<const Fighter*>&,const void*)const;Vec2 aiPlanMovement(Fighter&);void aiMovement(Fighter&,double);
 std::pair<bool,double> aiShotOpportunity(const Fighter&,const Fighter*,const AiLevel&)const;void aiFireDecision(Fighter&,double);bool aiFireReady(Fighter&);void aiConsumeFire(Fighter&);Vec2 aiAimPoint(const Fighter&,const Fighter&,Vec2)const;
 bool anyPlayerGuy()const{return std::any_of(fighters.begin(),fighters.end(),[&](const Fighter& g){return !definition(g.guy).dummy&&g.guyType==GuyType::Player;})||teamMatch_&&std::any_of(teamMatch_->stats.begin(),teamMatch_->stats.end(),[](const SlotStats& s){return (s.guyType==GuyType::Advanced?s.advancedBase:s.guyType)==GuyType::Player;});}
 // Independent players: the platform layer fills playerInputs (indexed by fighter id); an empty vector keeps the single shared input.
 const InputFrame& lastInputFrame()const{return lastInput;}   /* Session 106: read-only, for the aim arrow */
 std::vector<InputFrame> playerInputs;const InputFrame& inputOf(const Fighter& f,const InputFrame& fallback)const{return f.id>=0&&std::size_t(f.id)<playerInputs.size()&&f.guyType==GuyType::Player?playerInputs[std::size_t(f.id)]:fallback;}
 bool attackWanted(Fighter& f,const InputFrame& in){if(playerControlled(f))return inputOf(f,in).attack;if(smartActive(f))return smartFireReady(f);if(aiActive(f))return aiFireReady(f);return true;}
 void moveScaled(Fighter&,double);void clearCooldowns(Fighter&);double ownerScale(int id)const{return id>=0&&id<int(fighters.size())?fighters[static_cast<std::size_t>(id)].timeScale:1;}
 double scaledDamage(const Fighter&,double)const;bool configure(int slot,Guy guy);bool resizeSetup(int count);bool heal(int target,double amount);
 void sleep(int target,double duration);
 bool damage(int target,double amount,int sourceTeam,bool friendly=false,int sourceActor=-1,DamageContext context=DamageContext::Attack);void checkVictory();std::uint64_t stateHash()const;
 // Challenge session (Shared/Challenges). Empty outside Challenges, so ordinary matches are unchanged.
 std::optional<challenge::Live> challenge;bool beginChallenge(const challenge::Definition&,challenge::Tier=challenge::Tier::Normal,bool assist=false);void endChallenge();
 void challengeStart();void challengeTick(double);double challengeScale(int sourceTeam,int sourceActor)const;bool challengeRule(challenge::Rule rule,const Fighter& f,Guy guy)const{return challenge&&challenge->rule()==rule&&f.guy==guy;}
 void challengeWave();void completeChallenge(bool won);
 // The Henchmen mode (Shared/Henchmen, Gameplay/HenchmenRules.cpp). Empty outside it, so every other mode is unchanged. Its units are fighters with rosterSlot -2.
 std::optional<henchmen::Live> henchmen;void henchmenReset();void henchmenTick(double);void henchmenSteer(Fighter&,double);bool henchmenQueue();double henchmenRoll(Fighter&);void henchmenNote(const Fighter&,double,int);void henchmenCheck();
 bool contactStrikes(const Fighter&,const Fighter&,std::pair<int,int>);
};
}
