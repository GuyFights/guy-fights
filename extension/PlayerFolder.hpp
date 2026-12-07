// The preferences folder the C++/SDL3 game writes, loaded and saved with the game's own readers and writers (sim/Shared).
// A file that is missing, damaged or from a newer version leaves the defaults in place and is reported; it is never
// overwritten by save(), so nothing a player has is lost by opening it here.
#pragma once
#include "Achievements/Achievements.hpp"
#include "Achievements/PlayStats.hpp"
#include "Areas/Layout.hpp"
#include "Areas/LayoutEditor.hpp"
#include "Audio/MusicLibrary.hpp"
#include "Gameplay/FightSetup.hpp"
#include "Henchmen/Henchmen.hpp"
#include "Mods/Json.hpp"
#include "Saves/PlayerFiles.hpp"
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>
namespace gfplayer {
namespace fs=std::filesystem;
enum class Status {Loaded,Missing,Damaged,Newer};
inline const char* statusName(Status s){return s==Status::Loaded?"loaded":s==Status::Missing?"missing":s==Status::Damaged?"damaged":"newer";}
struct Report {std::string file;Status status;std::string detail;};
struct Folder {
 std::vector<Report> reports;
 // Every value starts at the game's default.
 gf::files::SecretState secret;std::optional<gf::files::UiState> ui;std::optional<gf::achievements::Progress> achievements;std::optional<gf::stats::Stats> stats;
 std::optional<gf::Bindings> bindings;std::optional<gf::files::ButtonPositions> buttons;std::optional<gf::files::Skins> skins;std::optional<std::map<int,int>> variants;
 std::optional<gf::files::SimArea> simArea;
 std::optional<gf::fight::Setup> fightSetup,henchmenSetup;std::optional<gf::henchmen::Records> henchmenRecords;
 std::optional<gf::challenge::Progress> tierProgress;gf::challenge::Tier selectedTier{gf::challenge::Tier::Normal};std::optional<gf::music::State> music;
 std::map<std::string,std::string> kept;   // files used as they are (custom theme, mod settings, saved Areas): their bytes

 static std::optional<std::string> contents(const fs::path& file,std::size_t limit){
  std::error_code ec;if(!fs::is_regular_file(file,ec))return std::nullopt;const auto size=fs::file_size(file,ec);if(ec||size>limit)return std::string("\x01too big");
  std::ifstream in(file,std::ios::binary);std::string out((std::istreambuf_iterator<char>(in)),{});return out;}
 // One report per file: a later word about it replaces the earlier one.
 void note(const std::string& file,Status s,std::string detail={}){for(auto& r:reports)if(r.file==file){r.status=s;r.detail=std::move(detail);return;}reports.push_back({file,s,std::move(detail)});}
 // Reads one file; parse(text) returns false if the text is not that file.
 template<class Parse> void read(const fs::path& folder,const std::string& name,Parse parse,std::size_t limit=4u<<20){
  try{const auto text=contents(folder/name,limit);if(!text){note(name,Status::Missing);return;}const bool ok=parse(*text);note(name,ok?Status::Loaded:Status::Damaged,ok?"":"the defaults are used");}
  catch(const std::exception& e){note(name,Status::Damaged,e.what());}}
 // Windows writes the text files with CR LF; reading them as text there removes the CR, so it is removed here on every system.
 static std::istringstream lines(std::string text){std::string out;out.reserve(text.size());for(std::size_t i=0;i<text.size();++i)if(!(text[i]=='\r'&&i+1<text.size()&&text[i+1]=='\n'))out+=text[i];return std::istringstream(out);}
 static bool isJson(const std::string& text,const char* format){const auto root=gf::json::parse(text);if(!root.isObject())return false;if(!format)return true;const auto* f=root.find("format");return f&&f->isString()&&f->string==format;}

 void load(const fs::path& folder){
  *this=Folder{};
  read(folder,"delta-secret-v1.txt",[&](const std::string& t){auto in=lines(t);const auto d=gf::files::readSecretState(in);if(d)secret=*d;return d.has_value();});
  try{const auto text=contents(folder/"native-ui-state-v1.txt",4u<<20);
   if(!text)note("native-ui-state-v1.txt",Status::Missing);else{auto probe=lines(*text);std::string marker;int version=0;probe>>marker>>version;
    if(marker=="GuyFightsNativeUI"&&version>gf::files::uiStateVersion)note("native-ui-state-v1.txt",Status::Newer,"version "+std::to_string(version)+" is from a newer game; the defaults are used");
    else{auto in=lines(*text);ui=gf::files::readUiState(in,secret.guys,true);note("native-ui-state-v1.txt",ui?Status::Loaded:Status::Damaged,ui?"version "+std::to_string(version):"the defaults are used");}}}
  catch(const std::exception& e){note("native-ui-state-v1.txt",Status::Damaged,e.what());}
  read(folder,"achievements-v1.txt",[&](const std::string& t){auto in=lines(t);achievements=gf::achievements::read(in);return achievements.has_value();});
  read(folder,"stats-v1.txt",[&](const std::string& t){auto in=lines(t);stats=gf::stats::read(in);return stats.has_value();});
  read(folder,"bindings-v1.txt",[&](const std::string& t){auto in=lines(t);gf::Bindings b;if(!gf::files::readBindings(in,b))return false;bindings=b;return true;});
  read(folder,"buttons-v1.txt",[&](const std::string& t){auto in=lines(t);buttons=gf::files::readButtons(in);return buttons.has_value();});
  read(folder,"skins-v1.txt",[&](const std::string& t){auto in=lines(t);gf::files::Skins s;if(!gf::files::readSkins(in,s,[](const std::string& f){std::error_code ec;return fs::is_regular_file(fs::u8path(f),ec);}))return false;skins=std::move(s);return true;});
  read(folder,"variants-v1.txt",[&](const std::string& t){auto in=lines(t);std::map<int,int> v;if(!gf::files::readVariants(in,v))return false;variants=std::move(v);return true;});
  read(folder,"sim-area-v1.txt",[&](const std::string& t){auto in=lines(t);simArea=gf::files::readSimArea(in);return simArea.has_value();});
  for(const bool coop:{false,true})read(folder,coop?"henchmen-setup-v1.json":"fight-setup-v1.json",[&](const std::string& t){if(t.size()>16384||!isJson(t,"guy-fights.fight-setup"))return false;auto s=gf::fight::Setup::fromJson(t);s.coop=coop;(coop?henchmenSetup:fightSetup)=std::move(s);return true;});
  read(folder,"henchmen-records-v1.txt",[&](const std::string& t){if(t.rfind("GuyFightsHenchmen\t",0)!=0)return false;henchmenRecords=gf::henchmen::Records::parse(t);return true;});
  try{const auto text=contents(folder/"challenge-tiers-v1.json",4u<<20);
   if(!text)note("challenge-tiers-v1.json",Status::Missing);else{gf::challenge::Progress p;const auto result=gf::files::readChallengeTiers(*text,p,selectedTier);if(result==gf::files::TierFile::Loaded)tierProgress=std::move(p);
    note("challenge-tiers-v1.json",result==gf::files::TierFile::Loaded?Status::Loaded:result==gf::files::TierFile::Newer?Status::Newer:Status::Damaged);}}
  catch(const std::exception& e){note("challenge-tiers-v1.json",Status::Damaged,e.what());}
  read(folder,"music-library-v1.txt",[&](const std::string& t){music=gf::music::parse(t);return music.has_value();},32u<<20);
  for(const char* name:{"custom-theme-v1.json","mod-settings-v1.json"})read(folder,name,[&](const std::string& t){if(!isJson(t,nullptr))return false;kept[name]=t;return true;});
  read(folder,"mods-state-v1.txt",[&](const std::string& t){kept["mods-state-v1.txt"]=t;return true;});
  std::error_code ec;if(fs::is_directory(folder/"layouts",ec))for(const auto& item:fs::directory_iterator(folder/"layouts",ec))if(item.path().extension()==".json"){
   const std::string name="layouts/"+item.path().filename().string();read(folder,name,[&](const std::string& t){if(!isJson(t,nullptr))return false;kept[name]=t;return true;});}
 }

 // Writes everything that was loaded (or set since) in the game's formats. Returns the names written.
 std::vector<std::string> save(const fs::path& folder)const{
  std::vector<std::string> written;fs::create_directories(folder);
  // Written beside the file and then moved over it, so an interruption never leaves half a file. text: as the game opens it.
  auto put=[&](const std::string& name,const std::string& bytes,bool text){const auto target=folder/fs::u8path(name);fs::create_directories(target.parent_path());auto temporary=target;temporary+=".tmp";
   {std::ofstream out(temporary,text?std::ios::trunc:std::ios::binary|std::ios::trunc);out<<bytes;if(!out)return;}std::error_code ec;fs::rename(temporary,target,ec);if(ec){fs::remove(target,ec);ec.clear();fs::rename(temporary,target,ec);}if(!ec)written.push_back(name);};
  auto stream=[&](const std::string& name,auto write){std::ostringstream o;write(o);put(name,o.str(),true);};
  if(reportOf("delta-secret-v1.txt")==Status::Loaded)stream("delta-secret-v1.txt",[&](std::ostream& o){gf::files::writeSecretState(o,secret);});
  if(ui)stream("native-ui-state-v1.txt",[&](std::ostream& o){gf::files::writeUiState(o,ui->balanced,ui->picks,ui->guyList,ui->teams,ui->classicCounterplay,ui->balancedCounterplay,ui->challenges,ui->preferences);});
  if(achievements)stream("achievements-v1.txt",[&](std::ostream& o){gf::achievements::write(o,*achievements);});
  if(stats)stream("stats-v1.txt",[&](std::ostream& o){gf::stats::write(o,*stats);});
  if(bindings)stream("bindings-v1.txt",[&](std::ostream& o){gf::files::writeBindings(o,*bindings);});
  if(buttons)stream("buttons-v1.txt",[&](std::ostream& o){gf::files::writeButtons(o,buttons->pause,buttons->reset);});
  if(skins)stream("skins-v1.txt",[&](std::ostream& o){gf::files::writeSkins(o,*skins);});
  if(variants)stream("variants-v1.txt",[&](std::ostream& o){gf::files::writeVariants(o,*variants);});
  if(simArea)stream("sim-area-v1.txt",[&](std::ostream& o){gf::files::writeSimArea(o,*simArea);});
  if(fightSetup)put("fight-setup-v1.json",fightSetup->toJson(),false);
  if(henchmenSetup)put("henchmen-setup-v1.json",henchmenSetup->toJson(),false);
  if(henchmenRecords)put("henchmen-records-v1.txt",henchmenRecords->serialize(),false);
  if(tierProgress){const auto text=gf::files::writeChallengeTiers(*tierProgress,selectedTier,true);put("challenge-tiers-v1.json",text,false);}
  if(music)put("music-library-v1.txt",gf::music::serialize(*music),false);
  for(const auto& [name,bytes]:kept)put(name,bytes,false);
  return written;}
 Status reportOf(const std::string& name)const{for(const auto& r:reports)if(r.file==name)return r.status;return Status::Missing;}
};
}
