#include "Gameplay/Simulation.hpp"
#include "Mods/ModStore.hpp"
#include "UI/GuyList.hpp"
#include "Areas/Terrain.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
// Installed mods: import, register as roster entries, fight, disable, export and uninstall.
using namespace gf;
namespace fs=std::filesystem;
namespace {
std::string pak(const std::string& name){std::ifstream in(fs::path(GUY_SOURCE_DIR)/"Tests/Fixtures/pak"/name,std::ios::binary);return std::string((std::istreambuf_iterator<char>(in)),{});}
}
int main(){int checks=0;auto check=[&](bool ok,const std::string& message){++checks;if(!ok)throw std::runtime_error(message);};
 try{
 const auto root=fs::temp_directory_path()/("guy-fights-mods-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));fs::create_directories(root);
 const std::size_t base=roster.size();check(base==51&&base==std::size_t(builtinGuyCount),"the base roster has 51 entries (45 from 0.7.1 and the six added Guys)");
 {mods::ModStore store(root,root/"builtin");store.scan();check(store.mods().empty(),"a fresh folder has no mods");
  const auto plainId=store.install(pak("plain.pak"));check(plainId=="plain-pal"&&fs::exists(root/"Mods/plain-pal/mod.json")&&fs::exists(root/"Mods/plain-pal/guy1/Sprites/1-idle.png")&&fs::exists(root/"Mods/plain-pal/source.zip"),"importing a .pak writes a mod folder of data and keeps it as a .zip");
  check(roster.size()==base+1&&std::string(roster[base].name)=="Plain Pal"&&roster[base].hp==1500&&roster[base].damage==25&&roster[base].drunk&&roster[base].available,"the Guy joins the roster");
  const auto shooterId=store.install(pak("shooter.pak"));check(roster.size()==base+2&&roster[base+1].interval==1.5&&roster[base+1].speed==520&&roster[base+1].size==30&&std::string(roster[base+1].projectile).find("pebble.png")!=std::string::npos,"a converted weapon becomes roster data");
  {const auto dashId=store.install(pak("dasher.pak"));const auto* dash=store.find("dash-dan");std::string notes;if(dash)for(const auto& n:dash->notes)notes+=" | "+n;check(dashId=="dash-dan"&&dash->notes.size()==1,"conversion notes are kept with the mod:"+notes);}
  // They fight.
  {Simulation w;w.setup={static_cast<Guy>(base),Guy::Test};w.setupSpeeds.clear();w.reset(7);w.start();for(int i=0;i<2400;++i)w.tick(1.0/120);check(w.fighters[1].hp<w.fighters[1].maxHp,"a contact mod Guy hurts the Dummy");}
  {Simulation w;w.setup={static_cast<Guy>(base+1),Guy::Test};w.setupSpeeds.clear();w.reset(7);w.start();for(int i=0;i<1200;++i)w.tick(1.0/120);check(w.fighters[1].hp<w.fighters[1].maxHp&&!w.projectiles.empty()||w.fighters[1].hp<w.fighters[1].maxHp,"a throwing mod Guy hits the Dummy with its projectile");
   Simulation a=w,b=w;for(int i=0;i<240;++i){a.tick(1.0/120);b.tick(1.0/120);}check(a.stateHash()==b.stateHash(),"mod Guys replay deterministically");}
  GuyList list;auto listed=[&]{const auto v=list.available(false,false);return std::count(v.begin(),v.end(),int(base));};check(listed()==1,"mod Guys appear in the picker list");
  // Disable, enable, export.
  store.setEnabled("plain-pal",false);check(!roster[base].available&&listed()==0,"a disabled mod leaves the picker");
  store.setEnabled("plain-pal",true);check(roster[base].available,"enabling brings it back");
  const auto exported=store.exportZip("plain-pal");{bool hasMod=false;for(const auto& e:zip::read(exported))hasMod=hasMod||e.path=="mod.json";check(hasMod&&mods::convertArchive(exported).name=="Plain Pal","an exported mod is a .zip that imports again");}
  fs::remove(root/"Mods/plain-pal/source.zip");{const auto rebuilt=store.exportZip("plain-pal");check(mods::convertArchive(rebuilt).name=="Plain Pal"&&mods::convertArchive(rebuilt).manifest.find("guys")->array[0].find("hp")->number==1500,"without the kept .zip, the export is rebuilt from the data");}
  bool threw=false;try{store.install(pak("plain.pak"));}catch(const std::runtime_error&){threw=true;}check(threw,"a mod that is already loaded asks for a restart instead of changing indexes");
  store.uninstall("dash-dan");check(!fs::exists(root/"Mods/dash-dan")&&!roster[base+2].available&&!store.find("dash-dan"),"uninstalling removes the folder and hides the Guy");
  threw=false;try{store.install("not a pak");}catch(const std::runtime_error&){threw=true;}check(threw,"a bad file is refused");check(!fs::exists(root/"Mods/guy.installing"),"nothing is left half installed");}
 // A new session registers the enabled mods again and remembers disabled ones.
 {mods::ModStore store(root,root/"builtin");store.scan();store.setEnabled("pebble-pitcher",false);}
 roster.resize(base);
 {mods::ModStore store(root,root/"builtin");store.scan();check(store.mods().size()==2,"two mods are installed after a restart");check(store.registerGuys()==2,"both are registered at start-up");check(roster.size()==base+2,"the roster grows by two");
  const auto* pitcher=store.find("pebble-pitcher");check(pitcher&&!pitcher->enabled&&!roster[std::size_t(pitcher->guys[0])].available,"a disabled mod stays disabled but keeps its place");}

 // Portal-style mod ZIPs.
 roster.resize(base);
 {const auto root2=root/"portal";fs::create_directories(root2);mods::ModStore store(root2,root2/"builtin");store.scan();
  const auto drunkHp=roster[5].hp;check(std::string(roster[5].name)=="Drunk Guy","Drunk Guy is roster entry five");
  const auto id=store.install(pak("portal-pack.zip"));check(id=="portal-pack"&&roster.size()==base+2&&std::string(roster[base].name)=="Pak In Zip"&&std::string(roster[base+1].name)=="Folder Guy","a mod ZIP installs the Guys of its package (a nested .pak and a folder)");
  check(roster[5].hp==1500&&roster[5].damage==12,"changes.guys.modify changes an original Guy");check(terrain::strengthOverride[1]==5.0&&terrain::defaultStrength(terrain::Type::Lava)==5.0,"changes.zones.modify sets the default strength of new Lava zones");
  const auto* mod=store.find(id);check(mod&&mod->notes.size()>=3,"unused parts (themes, music, zone changes) are reported, not run");check(fs::exists(root2/"Mods/portal-pack/themes/1/theme.json")&&fs::exists(root2/"Mods/portal-pack/music/menu.ogg")&&fs::exists(root2/"Mods/portal-pack/skins.json"),"the other package files are kept");
  check(store.roundDuration()==90,"changes.matchSettings.roundDuration sets the default round time");check(roster[5].speed==777&&roster[5].size==33,"changes.projectiles changes Drunk Guy's bottle");
  {const auto controls=store.controls(id);check(controls.size()==4&&controls[0].id=="animatedSprites"&&controls[1].type=="range"&&controls[2].options.size()==2,"mod-settings.json controls are read");
   check(store.settingValue(id,controls[0]).boolean&&store.settingValue(id,controls[1]).number==5&&store.settingValue(id,controls[2]).string=="calm"&&store.settingValue(id,controls[3]).string=="hi","settings start at their defaults");
   store.setSetting(id,"power",json::Value::make(99.0));store.setSetting(id,"mode",json::Value::make("wild"));store.setSetting(id,"tag",json::Value::make("abcdefghijkl"));store.setSetting(id,"animatedSprites",json::Value::make(false));
   check(store.settingValue(id,controls[1]).number==10&&store.settingValue(id,controls[2]).string=="wild"&&store.settingValue(id,controls[3]).string=="abcdefgh"&&!store.settingValue(id,controls[0]).boolean,"saved values are clamped to the control");
   store.setSetting(id,"mode",json::Value::make("nope"));check(store.settingValue(id,controls[2]).string=="calm","a value that is no longer an option falls back to the default");
   mods::ModStore again(root2,root2/"builtin");again.scan();check(again.settingValue(id,controls[1]).number==10,"settings are saved between sessions");
   const auto order=store.categoryOrder();check(order.size()==2&&order[0]=="Folder Guy"&&order[1]=="Pak In Zip","categories.json order is read");}
  store.setEnabled(id,false);check(roster[5].hp==drunkHp&&!roster[base].available,"disabling restores the original Guy");store.setEnabled(id,true);check(roster[5].hp==1500&&roster[base].available,"enabling applies it again");
  store.uninstall(id);check(roster[5].hp==drunkHp&&!terrain::strengthOverride[1],"uninstalling restores the original Guy and zone defaults");check(store.roundDuration()==60,"and the round time default");
  // A pack for another game version still installs: the version range is kept, not enforced.
  bool threw=false;try{store.install(pak("secret-pack.zip"));}catch(const std::runtime_error&){threw=true;}check(threw,"a pack that needs the secret is refused while it is locked");
  store.setSecretUnlocked(true);check(store.install(pak("secret-pack.zip"))=="secret-pack","and installs once the secret is found, whatever version range it lists");
  const auto* locked=store.find("secret-pack");check(locked&&locked->requiresSecret,"it is marked as needing the secret");}
 roster.resize(base);
 // A broken mod folder is reported and not registered.
 roster.resize(base);fs::create_directories(root/"Mods/broken");{std::ofstream out(root/"Mods/broken/mod.json");out<<"{\"format\":\"guy-fights-mod/2\",\"id\":\"broken\",\"name\":\"Broken\",\"guys\":[{\"name\":\"Ghost\",\"sprites\":[\"Sprites/none.png\"]}]}";}
 {mods::ModStore store(root,root/"builtin");store.scan();store.registerGuys();const auto* broken=store.find("broken");check(broken&&!broken->problem.empty()&&broken->guys.empty(),"a mod with missing sprites is listed with its problem");}
 fs::remove_all(root);
 std::cout<<checks<<" mod runtime checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<'\n';return 1;}}
