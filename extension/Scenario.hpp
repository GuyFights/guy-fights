// A fight described by one line of text, "key=value" pairs. The reference recorder (built against the C++ game) and the Godot
// extension (built against sim/) set a fight up with this same code, so a replay holds only that line and the inputs.
//   kind=plain      guys=5,6,..  [mode=sim|game] [balanced=1] [seed=n]                     the box fight without teams
//   kind=teams      guys=..      [teams=2..4] [mode] [balanced] [seed] [area=<id>] [scale=x] [terrain=<preset>] [percent=1]
//                   [relay=1] [timer=seconds] [sudden=1] [speed=x] [size=percent] [hp=n] [damage=n] [nocd=1]
//                   [ai=1..3] [smart=1..4] [players=n] [push=0|1]
//   kind=challenge  id=<challenge> [tier=0..3] [level=1..4 | mode=game] [seed]
//   kind=henchmen   guys=..      [level=0..4] [waves=1] [area=<id>] [seed]
//   kind=default                                                                           the starting world, untouched
//   kind=heavy                                                                             the 40-Guy benchmark match
//   Any kind: [variant=n] gives every Guy that has it its n-th variant; [mod=<file in the mod folder>] registers that mod's Guys first,
//   and "guys" may then use m0, m1, .. for them.
#pragma once
#include "Gameplay/Simulation.hpp"
#include "Gameplay/FightSetup.hpp"
#include "Areas/Layout.hpp"
#include "Challenges/Challenges.hpp"
#include "Guys/Variants.hpp"
#include "Mods/ModStore.hpp"
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
namespace gfreplay {
struct Scenario {
 std::map<std::string,std::string> values;
 explicit Scenario(const std::string& text){std::istringstream in(text);for(std::string part;in>>part;){const auto at=part.find('=');if(at!=std::string::npos)values[part.substr(0,at)]=part.substr(at+1);}}
 std::string text(const char* key,const std::string& other={})const{const auto it=values.find(key);return it==values.end()?other:it->second;}
 double number(const char* key,double other=0)const{const auto it=values.find(key);return it==values.end()?other:std::stod(it->second);}
 bool has(const char* key)const{return values.count(key)!=0;}
};
// Where mod files are read from, and where a store may write. Registering a mod changes the Guy list of the whole program.
struct ModFolders {std::filesystem::path files,scratch;};
inline int registerMod(const ModFolders& folders,const std::string& file){
 static std::map<std::string,int> done;if(const auto it=done.find(file);it!=done.end())return it->second;
 std::ifstream in(folders.files/file,std::ios::binary);if(!in)throw std::runtime_error("mod file not found: "+file);std::stringstream bytes;bytes<<in.rdbuf();
 const auto user=folders.scratch/("mod-"+file);std::filesystem::remove_all(user);std::filesystem::create_directories(user);
 static std::vector<std::unique_ptr<gf::mods::ModStore>> stores;stores.push_back(std::make_unique<gf::mods::ModStore>(user,user/"none"));auto& store=*stores.back();
 store.scan();store.setSecretUnlocked(true);const int first=int(gf::roster.size());store.install(bytes.str());store.registerGuys();if(int(gf::roster.size())==first)throw std::runtime_error("mod added no Guy: "+file);return done[file]=first;}
inline std::vector<gf::Guy> guysOf(const Scenario& s,int modBase){std::vector<gf::Guy> out;std::istringstream in(s.text("guys"));for(std::string part;std::getline(in,part,',');){if(part.empty())continue;out.push_back(part[0]=='m'?gf::Guy(modBase+std::stoi(part.substr(1))):gf::Guy(std::stoi(part)));}return out;}
// Sets the fight up and starts it. Returns false if the game refuses the setup.
inline bool build(std::unique_ptr<gf::Simulation>& world,const std::string& line,const ModFolders& folders={}){
 using namespace gf;const Scenario s(line);const std::string kind=s.text("kind","plain");const auto seed=std::uint64_t(s.number("seed",701));
 const int modBase=s.has("mod")?registerMod(folders,s.text("mod")):0;
 world=std::make_unique<Simulation>();Simulation& w=*world;if(kind!="default")w.packUnlocked=w.cactusUnlocked=true;
 if(s.has("variant")){const int v=int(s.number("variant"));for(std::size_t i=0;i<w.variantChoice.size()&&i<roster.size();++i)if(int(variantsOf(Guy(i)).size())>=v)w.variantChoice[i]=v;}
 const Mode mode=s.text("mode")=="game"?Mode::Game:Mode::Simulation;const auto guys=guysOf(s,modBase);
 if(kind=="plain"){w.balanced=s.number("balanced")!=0;w.mode=mode;w.setup=guys;w.setupSpeeds.clear();w.reset(seed);}
 else if(kind=="challenge"){const auto* d=challenge::find(s.text("id"));if(!d)return false;const auto tier=challenge::Tier(int(s.number("tier",1)));auto made=challenge::setup(*d,tier);if(!made)return false;auto setup=*made;
  if(mode!=Mode::Game){auto& hero=setup.stats[std::size_t(TeamMatchSetup::sourceIndex(0,0))];hero.guyType=GuyType::Computer;hero.smartAi=true;hero.difficulty=int(s.number("level",3));hero.autoAim=true;setup.explicitControl=true;}   // the bot harness's player
  w.challenge.emplace(*d,733,tier);w.mode=Mode::Game;w.balanced=false;if(!w.configureTeams(setup,seed))return false;}
 else if(kind=="henchmen"){fight::Setup f;f.coop=true;f.waves=s.number("waves")!=0;for(std::size_t i=0;i<4;++i){auto& slot=f.slots[i];if(i<guys.size()){slot.kind=fight::Kind::Computer;slot.guy=guys[i];slot.difficulty=int(s.number("level",2));}else slot.kind=fight::Kind::Open;}
  f.layoutId=s.text("area","classic");TeamMatchSetup base;const auto* l=layout::builtIn(f.layoutId);if(!l||!f.build(base,l))return false;w.henchmen.emplace();w.henchmen->waves=f.waves;w.mode=Mode::Game;w.balanced=true;if(!w.configureTeams(base,seed))return false;}
 else if(kind=="teams"){TeamMatchSetup setup;const int teams=int(s.number("teams",2));setup.teamCount=teams;setup.participation=s.number("relay")!=0?Participation::Relay:Participation::All;std::array<int,4> filled{};
  for(std::size_t i=0;i<guys.size();++i){const int team=int(i)%teams;if(filled[std::size_t(team)]>=10)return false;setup.slots[std::size_t(team)][std::size_t(filled[std::size_t(team)]++)]=guys[i];}
  for(int t=0;t<teams;++t){if(!filled[std::size_t(t)])return false;setup.counts[std::size_t(t)]=filled[std::size_t(t)];}
  setup.outerWidth=int(s.number("width",900));setup.outerHeight=int(s.number("height",760));setup.autoScale=false;setup.hpMode=s.number("percent")==0;
  if(s.has("terrain"))setup.terrain=terrain::preset(s.text("terrain"));
  if(s.has("area")){const auto* l=layout::builtIn(s.text("area"));if(!l)return false;setup.areaScale=s.number("scale",1);setup.setLayout(*l);}
  if(s.has("timer")){setup.timer.enabled=true;setup.timer.duration=s.number("timer");if(s.number("sudden")!=0){setup.timer.action=TimeoutAction::SuddenDeath;setup.timer.percentTieSudden=true;}}
  setup.matchSpeed=s.number("speed",1);
  const int players=int(s.number("players",0));
  for(int t=0;t<teams;++t)for(int slot=0;slot<filled[std::size_t(t)];++slot){auto& st=setup.stats[std::size_t(TeamMatchSetup::sourceIndex(t,slot))];
   if(s.has("size"))st.sizePercent=s.number("size");if(s.has("hp"))st.hp=s.number("hp");if(s.has("damage"))st.damage=s.number("damage");st.cooldownDisabled=s.number("nocd")!=0;
   if(s.has("push"))st.pushOthers=s.number("push")!=0;
   if(s.has("ai")){st.guyType=GuyType::Computer;st.aiLevel=int(s.number("ai"));st.smartAi=false;}
   if(s.has("smart")){st.guyType=GuyType::Computer;st.smartAi=true;st.difficulty=int(s.number("smart"));}
   if(slot==0&&t<players){st.guyType=GuyType::Player;st.device=0;st.autoAim=t%2==0;}}
  if(players>0)setup.explicitControl=true;
  w.mode=players>0?Mode::Game:mode;w.balanced=s.number("balanced")!=0;if(!w.configureTeams(setup,seed))return false;}
 else if(kind=="default"){}   // the world as the game starts it (the C++ game's smoke run)
 else if(kind=="heavy"){TeamMatchSetup setup;setup.teamCount=4;setup.participation=Participation::All;setup.outerWidth=1800;setup.outerHeight=1100;setup.autoScale=false;
  const Guy heavy[]={Guy::Fireworks,Guy::RCCar,Guy::Weather,Guy::Chef,Guy::Bowling,Guy::Guitar,Guy::Pirate,Guy::Drunk,Guy::Camera,Guy::Knight,Guy::DrGuy,Guy::GuyInCharge,Guy::Mouse};
  int next=0;for(int team=0;team<4;++team){setup.counts[std::size_t(team)]=10;for(int slot=0;slot<10;++slot)setup.slots[std::size_t(team)][std::size_t(slot)]=heavy[std::size_t(next++)%std::size(heavy)];}
  if(!w.configureTeams(setup,s.has("seed")?seed:11))return false;}
 else return false;
 w.start();return w.phase==Phase::Running;}
}
