// The only link between Godot and the simulation. Godot passes inputs in and reads the state out; the simulation never calls
// into the engine.
#include "Describe.hpp"
#include "Replay.hpp"
#include "Physics/ActorMasks.hpp"
#include "Rendering/HealthAnchors.hpp"
#include "Rendering/PercentHealth.hpp"
#include "Sprites.hpp"
#include "Areas/Terrain.hpp"
#include "UI/PreparationLayout.hpp"
#include "UI/IdleFights.hpp"
#include "Displays.hpp"
#include "Challenges.hpp"
#include "Hud.hpp"
#include "Stats.hpp"
#include "Mods.hpp"
#include "Extras.hpp"
#include "Layouts.hpp"
#include "Music.hpp"
#include "Skins.hpp"
#include "Video.hpp"
#include "Ffmpeg.hpp"
#include "SkinTable.hpp"
#include <map>
#include <ctime>
#include <chrono>
#include "PlayerFolder.hpp"
#include "Fight.hpp"
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <memory>
#include <set>
#ifdef GF_TOOLS
#include "Tools.hpp"
#endif
using namespace godot;
namespace {
std::string text(const String& s){const CharString c=s.utf8();return std::string(c.get_data(),std::size_t(c.length()));}
String text(const std::string& s){return String::utf8(s.data(),int(s.size()));}
std::filesystem::path path(const String& s){return std::filesystem::u8path(text(s));}
// Which pose the C++ game draws, and where it puts the health badge: just above the top of the drawn picture (Renderer.cpp).
std::size_t poseOf(const gf::Fighter& f){
 const auto& c=gf::definition(f.guy);if(c.frames.empty())return 0;
 const std::size_t frame=f.guy==gf::Guy::Tennis?std::size_t(f.swingTimer>1e-9?3:f.parryCooldown>1e-9?1:2):f.guy==gf::Guy::Tired?std::size_t(f.tiredAsleep):int(f.guy)>=13?std::size_t(std::max(0,f.pose)):c.drunk?std::size_t(std::floor((f.animationTime+1e-9)*2))%c.frames.size():0;
 return std::min(frame,c.frames.size()-1);}
godot::Vector2 headOf(const gf::Fighter& f){
 const auto& c=gf::definition(f.guy);const auto body=gf::actorShape(f);const auto pos=f.position+gf::collisionOffset(f);
 if(c.frames.empty())return godot::Vector2(float(pos.x),float(pos.y-body.height/2-8));
 const std::size_t frame=poseOf(f);const auto layout=c.frames[frame];gf::HealthAnchor a{0,.5,1,1};
 if(std::size_t(f.guy)<gf::healthAnchors.size()&&!gf::healthAnchors[std::size_t(f.guy)].empty()){const auto& list=gf::healthAnchors[std::size_t(f.guy)];a=list[std::min(frame,list.size()-1)];}
 const double boxWidth=layout.width*body.width,boxHeight=layout.height*body.height,fit=std::min(boxWidth/a.width,boxHeight/a.height);double drawnWidth=a.width*fit,drawnHeight=a.height*fit;
 double x=layout.left*body.width+(boxWidth-drawnWidth)/2+a.x*drawnWidth,y=layout.top*body.height+(boxHeight-drawnHeight)/2+a.top*drawnHeight;if(f.flipped)x=body.width-x;
 if(gf::isParty(f.guy)){const double factor=std::min(body.width/126.4,body.height/162.4)*1.5*(f.party.guard>0?2:1);drawnWidth=a.width*factor;drawnHeight=a.height*factor;x=(body.width-drawnWidth)/2+a.x*drawnWidth;if(f.flipped)x=body.width-x;y=body.height-drawnHeight*(1-a.top);}
 if(f.guy==gf::Guy::SuspiciousCactus){const auto b=gf::actorBounds(f);x=(b.left+b.right)/2-(f.position.x-body.width/2);y=b.top-(f.position.y-body.height/2);}
 return godot::Vector2(float(pos.x-body.width/2+x),float(pos.y-body.height/2+y-8));}
}
class GuyFight : public RefCounted {
 GDCLASS(GuyFight,RefCounted)
 std::unique_ptr<gf::IdleFights> idle;
 // What is shown: the idle fight while one is on screen, otherwise the match.
 gf::Simulation* current()const{return idle&&idle->world?idle->world.get():w.get();}
 std::unique_ptr<gf::Simulation> w;gfreplay::Inputs inputs;String problem;Dictionary recorded;gf::MatchCamera view;const gf::Simulation* cameraFor{};MatchTracker tracker;const gf::Simulation* trackedFor{};
 // The player's graphics settings that live in the match (Frontend::applyPreferences). They never change what happens.
 static void applyGraphics(gf::Simulation& sim,GuyProfile& profile){auto& p=profile.ui().preferences;auto& fx=sim.visualEffects.settings;fx.particles=p.flag("graphicsParticles");fx.hitParticles=p.flag("graphicsHitParticles");fx.shake=p.flag("graphicsShake");fx.density=p.get("particleDensity");fx.limit=int(p.get("particleLimit"));sim.combatNumbers=p.flag("graphicsCombatNumbers");sim.visualEffects.sync();}
protected:
 static void _bind_methods(){
  ClassDB::bind_method(D_METHOD("start","scenario","mod_folder","scratch_folder"),&GuyFight::start,DEFVAL(String()),DEFVAL(String()));
  ClassDB::bind_method(D_METHOD("get_problem"),&GuyFight::get_problem);
  ClassDB::bind_method(D_METHOD("start_simulation","profile","seed","running"),&GuyFight::start_simulation);
  ClassDB::bind_method(D_METHOD("start_fight","setup","seed"),&GuyFight::start_fight);
  ClassDB::bind_method(D_METHOD("start_test","creator","seed"),&GuyFight::start_test);
  ClassDB::bind_method(D_METHOD("start_challenge","profile","id","tier","assist","device","seed"),&GuyFight::start_challenge);
  ClassDB::bind_method(D_METHOD("finish_challenge","profile"),&GuyFight::finish_challenge);
  ClassDB::bind_method(D_METHOD("get_displays","profile"),&GuyFight::get_displays);
  ClassDB::bind_method(D_METHOD("get_hud","profile"),&GuyFight::get_hud);
  ClassDB::bind_method(D_METHOD("get_camera","profile","elapsed"),&GuyFight::get_camera);
  ClassDB::bind_method(D_METHOD("track","profile"),&GuyFight::track);
  ClassDB::bind_method(D_METHOD("get_abilities","profile"),&GuyFight::get_abilities);
  ClassDB::bind_method(D_METHOD("begin"),&GuyFight::begin);
  ClassDB::bind_method(D_METHOD("idle_update","profile","delta","eligible","force"),&GuyFight::idle_update);
  ClassDB::bind_method(D_METHOD("idle_wake"),&GuyFight::idle_wake);
  ClassDB::bind_method(D_METHOD("idle_input"),&GuyFight::idle_input);
  ClassDB::bind_method(D_METHOD("get_guitar"),&GuyFight::get_guitar);
  ClassDB::bind_method(D_METHOD("get_fighter_count"),&GuyFight::get_fighter_count);
  ClassDB::bind_method(D_METHOD("set_device","fighter","device"),&GuyFight::set_device);
  ClassDB::bind_method(D_METHOD("record_henchmen","profile"),&GuyFight::record_henchmen);
  ClassDB::bind_method(D_METHOD("get_players"),&GuyFight::get_players);
  ClassDB::bind_method(D_METHOD("set_player_count","count"),&GuyFight::set_player_count);
  ClassDB::bind_method(D_METHOD("set_input","fighter","move_x","move_y","aim_x","aim_y","buttons"),&GuyFight::set_input);
  ClassDB::bind_method(D_METHOD("step"),&GuyFight::step);
  ClassDB::bind_method(D_METHOD("state_hash"),&GuyFight::state_hash);
  ClassDB::bind_method(D_METHOD("get_tick"),&GuyFight::get_tick);
  ClassDB::bind_method(D_METHOD("is_finished"),&GuyFight::is_finished);
  ClassDB::bind_method(D_METHOD("snapshot"),&GuyFight::snapshot);
  ClassDB::bind_method(D_METHOD("get_pictures"),&GuyFight::get_pictures);
  ClassDB::bind_static_method("GuyFight",D_METHOD("describe_roster"),&GuyFight::describe_roster);
  ClassDB::bind_static_method("GuyFight",D_METHOD("describe_mods","mod_folder","scratch_folder"),&GuyFight::describe_mods);
  ClassDB::bind_static_method("GuyFight",D_METHOD("rewrite_save","kind","contents"),&GuyFight::rewrite_save);
  ClassDB::bind_static_method("GuyFight",D_METHOD("run_tool","name","arguments","output_file"),&GuyFight::run_tool);
 }
public:
 bool start(const String& scenario,const String& modFolder,const String& scratch){
  problem=String();inputs={};
  try{if(gfreplay::build(w,text(scenario),{path(modFolder),path(scratch)}))return true;problem="the game refused this setup";}catch(const std::exception& e){problem=text(std::string(e.what()));}
  w.reset();return false;}
 String get_problem()const{return problem;}
 // The Simulation's match as the profile describes it (Frontend::applyRoster of the C++ game). running false: set up, not started,
 // for the preview on the home screen. The Simulation is not played: a Player in the saved setup moves as Ricochet, as in the C++ game.
 bool start_simulation(const Ref<GuyProfile>& profile,int64_t seed,bool running){
  problem=String();inputs={};if(profile.is_null())return false;
  try{auto next=std::make_unique<gf::Simulation>();auto& u=profile->ui();next->packUnlocked=profile->pack_unlocked();next->cactusUnlocked=profile->cactus_unlocked();next->balanced=u.balanced;next->classicCounterplay=u.classicCounterplay;next->balancedCounterplay=u.balancedCounterplay;
   if(profile->files.variants)for(const auto& [guy,value]:*profile->files.variants)if(guy>=0&&guy<int(next->variantChoice.size()))next->variantChoice[std::size_t(guy)]=value;
   auto setup=profile->simulation_setup();for(auto& st:setup.stats)if(st.guyType==gf::GuyType::Player)st.guyType=gf::GuyType::Basic;next->mode=gf::Mode::Simulation;
   if(!next->configureTeams(setup,std::uint64_t(seed))){problem="the game refused this setup";return false;}
   applyGraphics(*next,*profile.ptr());if(running)next->start();w=std::move(next);return true;}
  catch(const std::exception& e){problem=text(std::string(e.what()));return false;}}
 // A Game Mode Fight or Henchmen run (Frontend::startFight of the C++ game), set up and not yet started: the countdown
 // comes first, then begin(). The Simulation's own setup in the profile is left as it is.
 bool start_fight(const Ref<GuyFightSetup>& setup,int64_t seed){
  problem=String();inputs={};if(setup.is_null()||setup->profile.is_null()){problem="no setup";return false;}
  try{auto& profile=setup->profile;auto& u=profile->ui();auto& chosen=setup->setup();const auto layout=setup->chosen(chosen.layoutId);gf::TeamMatchSetup match=u.teams;std::string why;
   if(!chosen.build(match,&layout,&why)){problem=text(why);return false;}
   auto next=std::make_unique<gf::Simulation>();next->packUnlocked=profile->pack_unlocked();next->cactusUnlocked=profile->cactus_unlocked();next->balanced=u.balanced;next->classicCounterplay=u.classicCounterplay;next->balancedCounterplay=u.balancedCounterplay;
   if(profile->files.variants)for(const auto& [guy,value]:*profile->files.variants)if(guy>=0&&guy<int(next->variantChoice.size()))next->variantChoice[std::size_t(guy)]=value;
   next->mode=gf::Mode::Game;if(chosen.coop){next->henchmen.emplace();next->henchmen->waves=chosen.waves;next->henchmen->move=chosen.henchmenMove();next->henchmen->limit=chosen.waves?0:chosen.limit;}
   if(!next->configureTeams(match,std::uint64_t(seed))){problem="the game refused this setup";return false;}
   applyGraphics(*next,*profile.ptr());w=std::move(next);return true;}
  catch(const std::exception& e){problem=text(std::string(e.what()));return false;}}
 // A quick match on the layout in the creator: two to four Computer Guys, one minute (Frontend::startLayoutTest of the C++
 // game). It starts at once. Returns {ok, team_of, slots: [{guy}], coop, message}.
 Dictionary start_test(const Ref<GuyCreator>& creator,int64_t seed){
  problem=String();inputs={};Dictionary out;out["ok"]=false;if(creator.is_null()||creator->profile.is_null()||!creator->editor){out["message"]="Could not test: no layout.";return out;}
  try{const auto layout=creator->editor->layout();if(!gf::layout::valid(layout)){out["message"]="Could not test: the layout has problems.";return out;}
   auto& profile=creator->profile;auto& u=profile->ui();gf::fight::Setup test;const int guys=std::clamp(gf::layout::capacity(layout),2,4);constexpr std::array<gf::Guy,4> picks{gf::Guy::Drunk,gf::Guy::Angry,gf::Guy::Chef,gf::Guy::Boxing};
   for(int i=0;i<gf::fight::slotCount;++i){test.slots[std::size_t(i)].guy=picks[std::size_t(i)];test.slots[std::size_t(i)].kind=i<guys?gf::fight::Kind::Computer:gf::fight::Kind::Open;}
   gf::TeamMatchSetup match;std::string why;if(!test.build(match,&layout,&why)){out["message"]=text("Could not test: "+why);return out;}
   match.timer.enabled=true;match.timer.duration=60;match.timer.action=gf::TimeoutAction::End;
   auto next=std::make_unique<gf::Simulation>();next->packUnlocked=profile->pack_unlocked();next->cactusUnlocked=profile->cactus_unlocked();next->balanced=u.balanced;next->classicCounterplay=u.classicCounterplay;next->balancedCounterplay=u.balancedCounterplay;
   if(profile->files.variants)for(const auto& [guy,value]:*profile->files.variants)if(guy>=0&&guy<int(next->variantChoice.size()))next->variantChoice[std::size_t(guy)]=value;
   next->mode=gf::Mode::Game;if(!next->configureTeams(match,std::uint64_t(seed))){out["message"]="Could not test: the game refused this setup.";return out;}
   applyGraphics(*next,*profile.ptr());next->start();w=std::move(next);
   PackedInt32Array teams;for(int t:test.teamOf())teams.push_back(t);Array slots;for(const auto& s:test.slots){Dictionary d;d["guy"]=s.guy?int(*s.guy):-1;slots.push_back(d);}
   out["ok"]=true;out["team_of"]=teams;out["slots"]=slots;out["coop"]=false;return out;}
  catch(const std::exception& e){out["message"]=text(std::string("Could not test: ")+e.what());return out;}}
 void begin(){if(w)w->start();}
 // The decorative fights of a quiet title screen or main menu (IdleFights.cpp). eligible: such a menu with nothing open;
 // force: start one at once (Test Mode). Returns {phase, fade, shows, active, left, right, blend, started}.
 Dictionary idle_update(const Ref<GuyProfile>& profile,double delta,bool eligible,bool force){
  Dictionary out;if(profile.is_null())return out;if(!idle)idle=std::make_unique<gf::IdleFights>(std::uint64_t(std::chrono::system_clock::now().time_since_epoch().count())|1u);
  gf::Simulation live;live.balanced=profile->ui().balanced;live.cactusUnlocked=profile->cactus_unlocked();live.packUnlocked=profile->pack_unlocked();
  idle->configure(gf::menuGuyPool(live.cactusUnlocked,live.packUnlocked));if(force)idle->startNow(live);
  idle->update(delta,eligible,profile->ui().preferences.flag("idleFightsInput"),live);
  out["phase"]=int(idle->phase);out["fade"]=idle->fade;out["shows"]=idle->showsFight();out["active"]=idle->active();out["started"]=idle->started;
  if(idle->world){out["left"]=text(std::string(gf::definition(idle->pair.first).name));out["right"]=text(std::string(gf::definition(idle->pair.second).name));}
  return out;}
 // An input arrived: true when it only woke the screen and must not reach the menu underneath.
 bool idle_wake(){return idle&&idle->wake();}
 void idle_input(){if(idle)idle->input();}
 // For Guitar Guy's song: whether he is in the fight, and the seconds on his note clock.
 Dictionary get_guitar()const{Dictionary d;const bool on=w&&std::any_of(w->fighters.begin(),w->fighters.end(),[](const auto& f){return f.alive()&&f.guy==gf::Guy::Guitar;});d["guitar"]=on;d["guitar_clock"]=w?w->guitarClock:0.0;return d;}
 // A Challenge (Frontend::startChallenge of the C++ game), set up and not yet started. device: the player's chosen input,
 // or an empty dictionary for any.
 bool start_challenge(const Ref<GuyProfile>& profile,const String& id,int tier,bool assist,const Dictionary& device,int64_t seed){
  problem=String();inputs={};if(profile.is_null()){problem="no profile";return false;}
  try{const std::string key=text(id);const auto* d=gf::challenge::find(key);if(!d){problem="there is no such Challenge";return false;}
   const auto level=gf::challenge::Tier(tier<0?0:tier>=gf::challenge::tierCount?gf::challenge::tierCount-1:tier);const auto made=gf::challenge::setup(*d,level,assist);if(!made){problem="this Challenge cannot be set up";return false;}
   gf::TeamMatchSetup match=*made;auto& hero=match.stats[std::size_t(gf::TeamMatchSetup::sourceIndex(0,0))];
   if(!device.is_empty()&&hero.guyType==gf::GuyType::Player){const auto chosen=deviceFrom(device);hero.device=chosen.device;hero.controllerIndex=chosen.controller;hero.arrowKeys=chosen.arrowKeys;hero.zxcKeys=chosen.zxcKeys;}
   auto& u=profile->ui();auto next=std::make_unique<gf::Simulation>();next->packUnlocked=profile->pack_unlocked();next->cactusUnlocked=profile->cactus_unlocked();next->classicCounterplay=u.classicCounterplay;next->balancedCounterplay=u.balancedCounterplay;
   if(profile->files.variants)for(const auto& [guy,value]:*profile->files.variants)if(guy>=0&&guy<int(next->variantChoice.size()))next->variantChoice[std::size_t(guy)]=value;
   next->challenge.emplace(*d,733,level,assist);next->mode=gf::Mode::Game;next->balanced=false;
   if(!next->configureTeams(match,std::uint64_t(seed))){problem="the game refused this setup";return false;}
   applyGraphics(*next,*profile.ptr());w=std::move(next);recorded=Dictionary();return true;}
  catch(const std::exception& e){problem=text(std::string(e.what()));return false;}}
 // Records a finished attempt once (Frontend::checkChallengeFinish) and says what the result screen shows; {} until then.
 Dictionary finish_challenge(const Ref<GuyProfile>& profile){
  if(!recorded.is_empty()||!w||profile.is_null()||!w->challenge||!w->challenge->started||w->phase!=gf::Phase::Finished||!w->victoryReady())return recorded;
  const auto& d=*w->challenge->definition;const bool won=w->winner==0;const auto tier=w->challenge->tier;const bool assist=w->challenge->assist;const auto run=w->challenge->stats;
  auto progress=gfchallenge::progressOf(*profile.ptr());const bool first=progress.finish(d,won,run,double(std::time(nullptr))*1000.0,tier,assist);gfchallenge::keep(*profile.ptr(),progress);
  // Losses in a row, kept until the program closes, as in the C++ game.
  static std::map<std::string,int> losses;auto& inARow=losses[std::string(d.id)+"/"+gf::challenge::tierKey(tier)];inARow=won?0:inARow+1;
  auto& preferences=profile->ui().preferences;
  Dictionary out;out["won"]=won;out["draw"]=w->winner<0;out["unlocked"]=first&&d.unlocks.has_value();out["tier"]=int(tier);out["assist"]=assist;out["id"]=text(std::string(d.id));
  out["offer_assist"]=!won&&!assist&&inARow>=gf::challenge::assistAfterLosses&&preferences.flag("challengeAssistOffer");
  out["suggest_next"]=won&&!assist&&tier!=gf::challenge::Tier::Expert&&d.quickWin>0&&run.elapsed<d.quickWin&&preferences.flag("challengeTierHint");
  out["assist_text"]=text(gf::challenge::assistText(d,tier));
  std::string message=std::string(d.name)+" ("+gf::challenge::tierName(tier)+(assist?", with help":"")+") \xe2\x80\x94 "+(won?"You won!":w->winner<0?"Draw. Try again.":"Try again.");if(first&&d.unlocks)message+=" Special Guy unlocked: "+std::string(gf::definition(*d.unlocks).name)+".";
  out["message"]=text(message);
  const long long hundredths=std::llround(run.elapsed*100);char clock[48];std::snprintf(clock,sizeof clock,"%lld:%02lld.%02lld",hundredths/6000,hundredths/100%60,hundredths%100);out["time"]=String(clock);
  // toLocaleString with at most one fractional digit (English grouping).
  const auto amount=[](double value){const long long tenths=std::llround(value*10);std::string whole=std::to_string(std::llabs(tenths)/10);for(int i=int(whole.size())-3;i>0;i-=3)whole.insert(std::size_t(i),",");return (tenths<0?"-":"")+whole+(tenths%10?"."+std::to_string(std::llabs(tenths)%10):"");};
  out["taken"]=text(amount(run.damageTaken));out["dealt"]=text(amount(run.damageDealt));
  recorded=out;return recorded;}
 // The weapons, cones and note highways around the Guys, in arena coordinates (Displays.hpp).
 Dictionary get_displays(const Ref<GuyProfile>& profile)const{
  auto* w=current();Dictionary out;if(!w)return out;gf::Bindings bindings;if(profile.is_valid()&&profile->files.bindings)bindings=*profile->files.bindings;gfdisplays::Options options;if(profile.is_valid()){auto& p=profile->ui().preferences;options.shadows=p.flag("graphicsShadows");options.lighting=p.flag("graphicsLighting");options.lightingStrength=p.get("lightingStrength");options.aim=p.option("aimArrowMode")!="off";options.aimOpacity=std::clamp(p.get("aimArrowOpacity"),0.0,100.0)/100;}
  const auto list=gfdisplays::collect(*w,bindings,options);out["behind"]=list.behind;out["front"]=list.front;return out;}
 Dictionary get_hud(const Ref<GuyProfile>& profile)const{return !w||profile.is_null()?Dictionary():gfhud::gather(*w,profile->ui().preferences);}
 // Where the arena is drawn after elapsed seconds more of following the match; empty when there is no team match.
 Rect2 get_camera(const Ref<GuyProfile>& profile,double elapsed){
  if(!w||profile.is_null()||!w->teamMatch())return Rect2();
  if(cameraFor!=w.get()){cameraFor=w.get();view.reset(w->teamMatch()->outerWidth-42,w->teamMatch()->outerHeight-42);}
  return gfhud::camera(*w,view,profile->ui().preferences,elapsed);}
 // Counts the match for the Stats and the achievements; call it while the match is on screen. True when something was added.
 bool track(const Ref<GuyProfile>& profile){
  if(!w||profile.is_null())return false;if(trackedFor!=w.get()){trackedFor=w.get();tracker=MatchTracker();}
  const MatchTracker before=tracker;trackMatch(*w,*profile.ptr(),tracker);return before.started!=tracker.started||before.finished!=tracker.finished||before.sudden!=tracker.sudden;}
 // For each Guy a person plays: what it can do, on which input, and whether it is ready (AbilityHud.cpp).
 Array get_abilities(const Ref<GuyProfile>& profile)const{
  Array out;if(!w||!w->teamMatch())return out;gf::Bindings bindings;if(profile.is_valid()&&profile->files.bindings)bindings=*profile->files.bindings;
  for(const auto& f:w->fighters){if(f.guyType!=gf::GuyType::Player||!f.alive())continue;Dictionary player;player["name"]=text(w->guyName(f.guy));player["controller"]=f.player.device==gf::Device::Controller;player["status"]=bool(f.player.attackIndicator);
   Array rows;for(const auto& r:gf::abilityRows(*w,f,bindings)){Dictionary row;row["name"]=text(std::string(r.name));row["binding"]=text(std::string(r.binding));row["status"]=text(std::string(r.status));row["ready"]=r.ready;rows.push_back(row);}player["rows"]=rows;out.push_back(player);}
  return out;}
 int get_fighter_count()const{return w?int(w->fighters.size()):0;}
 // Gives a player another input during a match (a controller was unplugged).
 void set_device(int fighter,const Dictionary& device){
  if(!w)return;const auto d=deviceFrom(device);for(auto& f:w->fighters)if(f.id==fighter){f.player.controllerIndex=d.controller;f.player.arrowKeys=d.arrowKeys;f.player.zxcKeys=d.zxcKeys;f.player.device=static_cast<gf::Device>(d.device);}}
 // A finished Henchmen run that beats a record is written into the profile (Frontend::henchmenFinished). Returns the line to show.
 String record_henchmen(const Ref<GuyProfile>& profile){
  if(!w||profile.is_null()||!w->henchmen||!w->henchmen->over)return String();const auto& h=*w->henchmen;if(!h.waves&&h.limit>0)return String();
  if(!profile->files.henchmenRecords)profile->files.henchmenRecords.emplace();auto& records=*profile->files.henchmenRecords;
  const bool better=h.waves?records.submit(h.players,h.wavesReached(),h.time):records.submitKeep(h.players,h.kills,h.time);
  return better?text("New best for "+std::to_string(h.players)+(h.players==1?" Guy":" Guys")+"!"):String();}
 // The fighters a person controls: [{fighter, device, controller, pad_layout, arrow_keys, zxc_keys, shared_keyboard, position}].
 Array get_players()const{
  Array out;if(!w)return out;int keyboards=0;for(const auto& f:w->fighters)if(f.guyType==gf::GuyType::Player&&f.player.device==gf::Device::Keyboard)++keyboards;
  for(const auto& f:w->fighters){if(!w->playerControlled(f))continue;Dictionary d;d["fighter"]=f.id;d["team"]=f.team;d["device"]=int(f.player.device);d["controller"]=f.player.controllerIndex;d["pad_layout"]=int(f.player.layout);d["arrow_keys"]=f.player.arrowKeys;d["zxc_keys"]=f.player.zxcKeys;d["shared_keyboard"]=keyboards>1;d["position"]=Vector2(float(f.position.x),float(f.position.y));out.push_back(d);}
  return out;}
 void set_player_count(int count){inputs.players.resize(std::size_t(count<0?0:count));}
 // fighter -1 is the shared input.
 void set_input(int fighter,double mx,double my,double ax,double ay,int buttons){
  const auto frame=gfreplay::frame(mx,my,ax,ay,buttons);if(fighter<0)inputs.shared=frame;else if(std::size_t(fighter)<inputs.players.size())inputs.players[std::size_t(fighter)]=frame;}
 // One fixed 1/120 s step. Returns the names of the sounds it asked for.
 PackedStringArray step(){PackedStringArray sounds;if(!w)return sounds;w->playerInputs=inputs.players;w->tick(1.0/120,inputs.shared);for(const auto& s:w->soundEvents)sounds.push_back(text(s));w->soundEvents.clear();return sounds;}
 // Godot integers are signed 64 bit; the hash is passed with the same bits.
 int64_t state_hash()const{return w?int64_t(w->stateHash()):0;}
 int64_t get_tick()const{return w?int64_t(w->ticks):0;}
 bool is_finished()const{return w&&w->phase==gf::Phase::Finished;}
 // The poses and projectiles of every Guy in the fight, for loading them before it is drawn.
 PackedStringArray get_pictures()const{
  auto* w=current();PackedStringArray out;if(!w)return out;std::set<std::string> seen;
  for(const auto& f:w->fighters){const auto& d=gf::definition(f.guy);for(std::size_t i=0;i<d.frames.size();++i)seen.insert(gfskins::file(f.guy,i,d.frames[i].file));if(d.projectile)seen.insert(d.projectile);}
  // the effect pictures the displays of these Guys use
  for(const auto& f:w->fighters){static const std::map<gf::Guy,std::vector<const char*>> extra={{gf::Guy::Pirate,{"pirate_cutlass","pirate_pistol"}},{gf::Guy::Knight,{"knight_axe_visible"}},{gf::Guy::Blacksmith,{"blacksmith-sword"}},{gf::Guy::Megaphone,{"megaphone-horn"}},{gf::Guy::Boxing,{"boxing-arm-main-blur","boxing-arm-trail-blur"}},{gf::Guy::Guitar,{"guitar_flame","guitar_receptor_green","guitar_receptor_red","guitar_receptor_yellow","guitar_receptor_blue","guitar_receptor_orange","guitar_note_green","guitar_note_red","guitar_note_yellow","guitar_note_blue","guitar_note_orange"}}};
   if(const auto found=extra.find(f.guy);found!=extra.end())for(const char* key:found->second)if(const char* file=gfsprites::effect(key))seen.insert(file);}
  for(const auto& name:seen)if(!name.empty())out.push_back(text(name));return out;}
 // What a viewer needs to draw the fight. Single precision is fine here: nothing flows back into the simulation.
 Dictionary snapshot()const{
  auto* w=current();Dictionary out;if(!w)return out;const auto& a=w->area;out["area"]=Rect2(float(a.left),float(a.top),float(a.right-a.left),float(a.bottom-a.top));out["time"]=w->elapsed;out["timer_enabled"]=w->teamMatch()&&w->teamMatch()->timer.enabled;out["timer"]=w->timer.remaining;out["sudden"]=w->timer.sudden;out["ready"]=w->victoryReady();out["winner"]=w->winner;out["empty"]=w->setup.empty();out["time_up"]=w->timer.stopped;out["finished"]=w->phase==gf::Phase::Finished;
  Array fighters;for(const auto& f:w->fighters){if(!f.active||(f.hp<=0&&!gf::definition(f.guy).dummy))continue;const auto& d=gf::definition(f.guy);const auto shape=gf::actorShape(f);Dictionary item;item["name"]=text(w->guyName(f.guy));item["team"]=f.team;item["position"]=Vector2(float(f.position.x),float(f.position.y));item["size"]=Vector2(float(shape.width),float(shape.height));item["hp"]=f.hp;item["max_hp"]=f.maxHp;item["percent"]=f.percent;item["percent_mode"]=f.percentMode;item["flipped"]=f.flipped;item["visible"]=f.special.vanish<=0;item["id"]=f.id;item["guy"]=int(f.guy);item["controlled"]=w->playerControlled(f);item["head"]=headOf(f);item["dummy"]=d.dummy;if(f.percentMode){const auto rgb=gf::percentHealthColor(f.percent);item["percent_text"]=d.dummy?String::utf8("\xe2\x88\x9e"):text(std::string(gf::percentHealthText(f.percent)));item["percent_color"]=Color(float(rgb[0])/255.f,float(rgb[1])/255.f,float(rgb[2])/255.f);}item["sprites"]=gfsprites::fighter(*w,f);item["small"]=f.guy==gf::Guy::NecromancerSkeleton;item["slot"]=f.rosterSlot;
   if(!d.frames.empty()){const auto& fr=d.frames[poseOf(f)];item["picture"]=text(std::string(gfskins::file(f.guy,poseOf(f),fr.file)));item["frame"]=Rect2(float(fr.left),float(fr.top),float(fr.width),float(fr.height));}fighters.push_back(item);}
  out["fighters"]=fighters;
  if(w->challenge){const auto& c=*w->challenge;const auto& d=*c.definition;Dictionary h;
   h["goal"]=text(std::string(gf::challenge::tierName(c.tier))+(c.assist?" (with help)":"")+": "+(d.objectives.empty()?std::string(d.name):std::string(d.objectives.front())));
   h["progress"]=text((c.overlay()?std::string(d.modifier)+"   |   ":std::string())+gf::challenge::progressLine(*w));h["summary"]=text(std::string(d.summary));h["overlay"]=c.started&&c.overlay();
   if(c.treasure)h["treasure"]=Vector2(float(c.treasure->x),float(c.treasure->y));
   const double fuse=c.tuning().blasts?c.tuning().blasts->warning:1;Array blasts;for(const auto& b:c.blasts){Dictionary item;item["at"]=Vector2(float(b.point.x),float(b.point.y));item["warning"]=b.age<fuse;item["radius"]=b.age<fuse?b.radius:b.radius*std::min(1.0,(b.age-fuse)/.25);blasts.push_back(item);}h["blasts"]=blasts;out["challenge"]=h;}
  if(w->henchmen){const auto& h=*w->henchmen;int alive=0;for(int i=h.first;i<int(w->fighters.size());++i){const auto& f=w->fighters[std::size_t(i)];if(f.rosterSlot==-2&&f.alive())++alive;}
   Dictionary d;d["waves"]=h.waves;d["wave"]=h.wave;d["reached"]=h.wavesReached();d["left"]=alive+h.toSpawn;d["kills"]=h.kills;d["limit"]=h.limit;d["time"]=h.time;d["cleared"]=h.cleared;d["over"]=h.over;d["counting"]=h.stage==gf::henchmen::Stage::Countdown;d["stage_time"]=h.stageTime;d["call_out"]=h.callOut;
   Array guys;for(int i=0;i<std::min(h.first,gf::henchmen::Data::maxPlayers)&&i<int(w->fighters.size());++i){Dictionary row;row["name"]=text(w->guyName(w->fighters[std::size_t(i)].guy));row["kills"]=h.killsBy[std::size_t(i)];row["dealt"]=h.damageBy[std::size_t(i)];row["taken"]=h.takenBy[std::size_t(i)];guys.push_back(row);}d["guys"]=guys;out["henchmen"]=d;}
  Array shots;for(const auto& p:w->projectiles)shots.push_back(gfsprites::projectile(*w,p));
  out["projectiles"]=shots;
  Array walls;for(const auto& z:w->terrainSetup.zones){const auto b=gf::terrain::bounds(z,a);Dictionary item;item["rect"]=Rect2(float(b.left),float(b.top),float(b.right-b.left),float(b.bottom-b.top));item["type"]=int(z.type);item["color"]=Color(float(z.color>>16&255)/255.f,float(z.color>>8&255)/255.f,float(z.color&255)/255.f);item["direction"]=z.direction;item["name"]=text(std::string(gf::terrain::names[int(z.type)]));walls.push_back(item);}out["zones"]=walls;{const auto shake=w->visualEffects.offset(w->terrainTime,w->phase==gf::Phase::Running&&!w->timer.slowing&&!w->timer.stopped);out["shake"]=Vector2(float(shake.x),float(shake.y));}out["labels"]=w->terrainSetup.labels;out["terrain_time"]=w->terrainTime;
  // Where the C++ game puts a match's arena in its 1280 x 800 screen, and the heading above it (Frontend::capturePreparationFrame).
  if(const auto& match=w->teamMatch()){std::array<int,40> picks;picks.fill(-1);for(int team=0;team<4;++team)for(int slot=0;slot<10;++slot)if(const auto pick=match->slots[std::size_t(team)][std::size_t(slot)])picks[std::size_t(gf::TeamMatchSetup::sourceIndex(team,slot))]=int(*pick);
   const auto layout=gf::menuPreparationLayout(*match,picks,false);const double scale=layout.scale;out["frame"]=Rect2(float(640-layout.arenaWidth*scale/2),float(66+(133.3+layout.extra-66)*scale),float(layout.arenaWidth*scale),float(layout.arenaHeight*scale));
   out["heading_scale"]=scale;out["heading_height"]=layout.titleHeight;out["heading_columns"]=layout.columns;out["heading_first_row"]=layout.titleRowHeights[0];out["team_view"]=layout.teamView;}
  return out;}
 static String describe_roster(){return text(gfreplay::describeRoster());}
 // Registers the sample mods (this adds their Guys for as long as the program runs) and describes the Guys they added.
 static String describe_mods(const String& modFolder,const String& scratch){
  try{for(const char* file:gfreplay::modFiles)gfreplay::registerMod({path(modFolder),path(scratch)},file);return text(gfreplay::describeRoster(std::size_t(gf::builtinGuyCount)));}catch(const std::exception& e){return text(std::string("problem: ")+e.what());}}
 static String rewrite_save(const String& kind,const String& contents){try{return text(gfreplay::rewriteSave(text(kind),text(contents)));}catch(const std::exception& e){return text(std::string("problem: ")+e.what());}}
 // Runs one of the game's balance tools; what it prints goes to output_file. Desktop only. Returns its exit code, or -1.
 static int run_tool(const String& name,const PackedStringArray& arguments,const String& outputFile){
#ifdef GF_TOOLS
  std::vector<std::string> args{text(name)};for(int i=0;i<arguments.size();++i)args.push_back(text(arguments[i]));return gftools::run(args,path(outputFile));
#else
  (void)name;(void)arguments;(void)outputFile;return -1;
#endif
 }
};
// The player's preferences folder, in the C++ game's formats (PlayerFolder.hpp). Folders are given as full paths.
class GuyFiles : public RefCounted {
 GDCLASS(GuyFiles,RefCounted)
 gfplayer::Folder files;
protected:
 static void _bind_methods(){ClassDB::bind_method(D_METHOD("load_folder","folder"),&GuyFiles::load_folder);ClassDB::bind_method(D_METHOD("save_folder","folder"),&GuyFiles::save_folder);}
public:
 // One entry per file the game knows: {"file", "status": "loaded" | "missing" | "damaged" | "newer", "detail"}.
 Array load_folder(const String& folder){Array out;try{files.load(path(folder));}catch(const std::exception& e){files={};files.note("(folder)",gfplayer::Status::Damaged,e.what());}
  for(const auto& r:files.reports){Dictionary item;item["file"]=text(r.file);item["status"]=gfplayer::statusName(r.status);item["detail"]=text(r.detail);out.push_back(item);}return out;}
 PackedStringArray save_folder(const String& folder){PackedStringArray out;try{for(const auto& name:files.save(path(folder)))out.push_back(text(name));}catch(const std::exception& e){UtilityFunctions::push_error(text(std::string("saving failed: ")+e.what()));}return out;}
};
static void initialize(ModuleInitializationLevel level){if(level==MODULE_INITIALIZATION_LEVEL_SCENE){GDREGISTER_CLASS(GuyFight);GDREGISTER_CLASS(GuyFiles);GDREGISTER_CLASS(GuyData);GDREGISTER_CLASS(GuyProfile);GDREGISTER_CLASS(GuyInput);GDREGISTER_CLASS(GuyFightSetup);GDREGISTER_CLASS(GuyJoin);GDREGISTER_CLASS(GuyChallenges);GDREGISTER_CLASS(GuyStats);GDREGISTER_CLASS(GuyMods);GDREGISTER_CLASS(GuyExtras);GDREGISTER_CLASS(GuyCreator);GDREGISTER_CLASS(GuyMusic);GDREGISTER_CLASS(GuySkins);GDREGISTER_CLASS(GuyVideo);GDREGISTER_CLASS(GuyFfmpeg);}}
static void uninitialize(ModuleInitializationLevel){}
extern "C" GDExtensionBool GDE_EXPORT guy_fights_init(GDExtensionInterfaceGetProcAddress get,GDExtensionClassLibraryPtr library,GDExtensionInitialization* init){
 GDExtensionBinding::InitObject object(get,library,init);object.register_initializer(initialize);object.register_terminator(uninitialize);object.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);return object.init();}
