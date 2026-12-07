#include "Extras.hpp"
#include "Challenges.hpp"
#include "Common.hpp"
#include "Mods/Json.hpp"
#include "Mods/Zip.hpp"
#include "Saves/ProgressSave.hpp"
#include "Settings/SettingsTable.hpp"
#include "UI/Theme.hpp"
#include "Audio/Decode.hpp"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
using gfbridge::text;
using gfbridge::path;
namespace {
namespace fs=std::filesystem;
namespace json=gf::json;
namespace saves=gf::saves;
namespace settings=gf::settings;
const char* saveVersion="1.0.0-native";
const char* themeExample=R"({
  "format": "guy-fights.theme",
  "version": 1,
  "name": "My Theme",
  "base": "classic-dark",
  "ui": { "surface": "#182238", "panel": "#253552", "text": "#ffffff", "accent": "#91caff" },
  "area": { "background": "#122033", "inside": "#243a50", "outline": "#91caff" }
}
)";
Dictionary result(bool ok,const std::string& message){Dictionary out;out["ok"]=ok;out["message"]=text(message);return out;}
std::string readSized(const fs::path& file,std::uintmax_t most,const char* tooBig){
 std::error_code ec;const auto size=fs::file_size(file,ec);if(ec)throw std::runtime_error("The file could not be read.");if(size>most)throw std::runtime_error(tooBig);
 std::ifstream in(file,std::ios::binary);return std::string((std::istreambuf_iterator<char>(in)),{});}
std::string num(double v){char b[40];std::snprintf(b,sizeof b,"%.15g",v);return b;}
// ---- Progress saves ----
std::string progressJson(GuyProfile& profile){
 auto& ui=profile.ui();auto& prefs=ui.preferences;saves::ProgressData data;data.gameVersion=saveVersion;
 for(const auto* tab:settings::tabs)for(const auto& item:*tab){
  if(item.id.empty()||item.kind<settings::Kind::Check||item.kind>settings::Kind::Select||item.kind==settings::Kind::Button)continue;
  const std::string id(item.id);if(item.id=="balanceModeInput"||item.id=="balancedCounterplayInput"||prefs.isDefault(id))continue;
  switch(item.kind){
   case settings::Kind::Check:data.fields[id]=prefs.flag(id)?"true":"false";break;
   case settings::Kind::Select:data.fields[id]=std::string(prefs.option(id));break;
   case settings::Kind::Color:{char hex[10];std::snprintf(hex,sizeof hex,"#%06x",unsigned(prefs.get(id)));data.fields[id]=hex;break;}
   case settings::Kind::Text:data.fields[id]=std::string(prefs.text(id));break;
   default:data.fields[id]=num(prefs.get(id));}}
 data.fields["balanceModeInput"]=ui.balanced?"balanced":"classic";
 data.matchSpeed=ui.teams.matchSpeed;data.challenges=gfchallenge::progressOf(profile);data.hasChallenges=true;data.packGuys=profile.files.secret.guys;
 data.achievements=profile.files.achievements?*profile.files.achievements:gf::achievements::Progress();data.stats=profile.files.stats?*profile.files.stats:gf::stats::Stats();
 return saves::write(data,double(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count()),saveVersion);}
// Applies an already validated save. Like the web game it replaces the settings, Challenge progress and match setup.
std::string applyProgress(GuyProfile& profile,const std::string& bytes){
 const auto data=saves::read(saves::validate(bytes));
 auto& ui=profile.ui();auto& prefs=ui.preferences;prefs.resetAll();int applied=0,unused=0;
 for(const auto& [id,value]:data.fields){
  if(id=="themeInput"){if(prefs.setLegacyTheme(value))++applied;else ++unused;continue;}
  const auto* item=settings::find(id);if(!item){++unused;continue;}
  if(id=="balanceModeInput"){ui.balanced=value=="balanced";++applied;continue;}
  auto apply=[&](double v){if(item->id=="balancedCounterplayInput")(ui.balanced?ui.balancedCounterplay:ui.classicCounterplay)=v!=0;else prefs.set(item->id,v);};
  using K=settings::Kind;bool ok=false;
  if(item->kind==K::Check){if(value=="true"||value=="false"){apply(value=="true"?1:0);ok=true;}}
  else if(item->kind==K::Select){for(std::size_t i=0;i<item->options.size();++i)if(item->options[i].value==value){
     if(item->id=="guyListOrder")ui.guyList.order=i==1?gf::GuyList::Order::Release:i==2?gf::GuyList::Order::Alphabetical:i==3?gf::GuyList::Order::Custom:gf::GuyList::Order::Series;else apply(double(i));ok=true;break;}}
  else if(item->kind==K::Color){if(value.size()==7&&value[0]=='#'){char* end=nullptr;const auto v=std::strtoul(value.c_str()+1,&end,16);if(end&&*end==0&&settings::normalize(*item,double(v))){apply(double(v));ok=true;}}}
  else if(item->kind==K::Text){ok=prefs.setText(id,value);}
  else if(item->kind==K::Range||item->kind==K::Number){char* end=nullptr;const double v=std::strtod(value.c_str(),&end);if(end&&end!=value.c_str()&&*end==0&&std::isfinite(v)){apply(v);ok=true;}}
  ok?++applied:++unused;}
 if(data.matchSpeed)ui.teams.matchSpeed=*data.matchSpeed;
 ui.teams.victory.enabled=prefs.flag("winnerFocusEnabled");ui.teams.victory.duration=std::max(.1,prefs.get("winnerFocusDuration"));
 // A save from before the tiers carries Normal records only: the other tiers on this device stay.
 if(data.hasChallenges){auto progress=gfchallenge::progressOf(profile);if(data.hasTiers)progress=data.challenges;else progress.completed=data.challenges.completed;gfchallenge::keep(profile,progress);}
 if(data.packGuys&&*data.packGuys){profile.files.secret.guys=true;profile.files.note("delta-secret-v1.txt",gfplayer::Status::Loaded);}
 if(data.achievements)profile.files.achievements=*data.achievements;if(data.stats)profile.files.stats=*data.stats;
 return std::string(prefs.flag("autosaveEnabledInput")?"Progress save imported and stored on this device.":"Progress save imported for this session. Autosave is off.")+" "+std::to_string(applied)+" settings applied"+(unused?", "+std::to_string(unused)+" not used by this build":"")+".";}
// ---- Custom themes ----
bool color(const json::Value* v,std::uint32_t& out){if(!v||!v->isString()||v->string.size()!=7||v->string[0]!='#')return false;unsigned int c{};for(std::size_t i=1;i<7;++i){const char h=v->string[i];c<<=4;if(h>='0'&&h<='9')c|=unsigned(h-'0');else if(h>='a'&&h<='f')c|=unsigned(h-'a'+10);else if(h>='A'&&h<='F')c|=unsigned(h-'A'+10);else return false;}out=c;return true;}
struct Custom {std::string name,text;gf::Palette palette;bool pack{};std::map<std::string,std::string> images;std::map<std::string,int> fits;};
constexpr const char* imageKeys[]={"ui","background","inside","outline"};
// bytes: a theme.json / theme.txt, or a ZIP holding one (with its pictures). Throws with the message the C++ game shows.
Custom readTheme(const std::string& bytes){
 std::vector<gf::zip::Entry> zipped;std::string source=bytes;if(source.size()>32u*1024*1024)throw std::runtime_error("Choose a ZIP up to 32 MB, or a TXT / JSON configuration up to 256 KB.");
 if(source.size()>=4&&source.compare(0,2,"PK")==0){try{const auto files=gf::zip::read(source);const gf::zip::Entry* config=nullptr;int found=0;for(const auto& f:files)if(f.path=="theme.json"||f.path=="theme.txt"){config=&f;++found;}if(found!=1)throw std::runtime_error("Include exactly one theme.json or theme.txt at the root of the ZIP.");const std::string inner=config->bytes;source=inner;zipped=files;}catch(const std::runtime_error& e){throw std::runtime_error(std::string("Could not read the ZIP: ")+e.what());}}
 else if(source.size()>256*1024)throw std::runtime_error("Theme configuration must be smaller than 256 KB.");
 json::Value theme;try{theme=json::parse(source);}catch(const json::ParseError&){throw std::runtime_error("The theme is not valid JSON.");}
 if(!theme.isObject()||json::hasUnsafeKey(theme))throw std::runtime_error("The theme uses a reserved key name.");
 const auto* name=theme.find("name");if(!name||!name->isString()||name->string.empty()||name->string.size()>80)throw std::runtime_error("Give the theme a name of 1 to 80 characters.");
 gf::Palette base=gf::palettes[gf::classicDark];if(const auto* b=theme.find("base")){if(!b->isString())throw std::runtime_error("base must be a theme id.");const gf::Palette* known=gf::findPalette(b->string);if(!known)throw std::runtime_error("Unknown base theme: "+b->string);base=*known;}
 if(const auto* ui=theme.find("ui")){if(!ui->isObject())throw std::runtime_error("ui must be an object.");
  using P=gf::Palette;struct Key {const char* id;std::uint32_t P::* field;};static const Key keys[]={{"surface",&P::surface},{"panel",&P::panel},{"input",&P::input},{"button",&P::button},{"hover",&P::hover},{"text",&P::text},{"border",&P::border},{"divider",&P::divider},{"muted",&P::muted},{"accent",&P::accent},{"selected",&P::selected},{"selectedText",&P::selectedText}};
  for(const auto& [k,v]:ui->object){bool known=false;for(const auto& key:keys)if(k==key.id){known=true;std::uint32_t c{};if(!color(&v,c))throw std::runtime_error("ui."+k+" must be a color like #112233.");base.*key.field=c;}if(!known)throw std::runtime_error("Unknown UI color: "+k);}}
 if(const auto* area=theme.find("area")){if(!area->isObject())throw std::runtime_error("area must be an object.");for(const auto& [k,v]:area->object){std::uint32_t c{};if(!color(&v,c))throw std::runtime_error("area."+k+" must be a color like #112233.");if(k=="background")base.background=c;else if(k=="inside")base.inside=c;else if(k=="outline")base.outline=c;else throw std::runtime_error("Unknown area color: "+k);}}
 const bool pack=gf::packPalette&&base.id==gf::packPalette->id;Custom out{name->string,source,base,pack,{},{}};out.palette.id="custom";out.palette.label="Custom";
 if(const auto* images=theme.find("images");images&&images->isObject())for(const auto& [key,v]:images->object){
  if(std::none_of(std::begin(imageKeys),std::end(imageKeys),[&](const char* k){return key==k;}))continue;
  if(const auto* fit=v.find("fit");fit&&fit->isString()){const int f=fit->string=="cover"?0:fit->string=="contain"?1:fit->string=="original"?2:fit->string=="tile"?3:-1;if(f>=0)out.fits[key]=f;}
  const auto* src=v.find("src");if(!src||!src->isString()||src->string.rfind("https://",0)==0||!gf::zip::safePath(src->string))continue;
  for(const auto& f:zipped)if(f.path==src->string&&f.bytes.size()>8&&f.bytes.compare(1,3,"PNG")==0&&f.bytes.size()<8u*1024*1024)out.images[key]=f.bytes;}
 return out;}
const char* themeFile="custom-theme-v1.json";
constexpr const char* soundKinds[]={".mp3",".ogg",".wav",".flac"};
Color rgb(std::uint32_t c){return Color(float((c>>16)&255)/255.f,float((c>>8)&255)/255.f,float(c&255)/255.f);}
}
std::string gfProgressJson(GuyProfile& profile){return progressJson(profile);}
std::string gfApplyProgress(GuyProfile& profile,const std::string& bytes){return applyProgress(profile,bytes);}
void GuyExtras::_bind_methods(){
#define BIND(name,...) ClassDB::bind_static_method("GuyExtras",D_METHOD(#name,##__VA_ARGS__),&GuyExtras::name)
 BIND(guy_list,"profile","include_hidden");BIND(guy_hidden,"profile","id");BIND(toggle_hidden,"profile","id");BIND(move_guy,"profile","id","direction");BIND(reset_guy_list,"profile");
 BIND(export_progress,"profile","file");BIND(check_progress,"file");BIND(import_progress,"profile","file");
 BIND(theme,"profile");BIND(load_theme,"profile","file");BIND(remove_theme,"profile");BIND(save_theme_example,"file");
 BIND(sudden_sound,"profile");BIND(set_sudden_sound,"profile","file");BIND(clear_sudden_sound,"profile");
#undef BIND
}
PackedInt32Array GuyExtras::guy_list(const Ref<GuyProfile>& profile,bool includeHidden){
 PackedInt32Array out;if(profile.is_null())return out;for(int id:profile->ui().guyList.available(profile->cactus_unlocked(),profile->pack_unlocked(),includeHidden))out.push_back(id);return out;}
bool GuyExtras::guy_hidden(const Ref<GuyProfile>& profile,int id){
 if(profile.is_null())return false;const auto& hidden=profile->ui().guyList.hidden;return id>=0&&id<int(hidden.size())&&hidden[std::size_t(id)];}
// The Show switch is kept for the built-in Guys; a mod's Guy has no place in the saved list.
void GuyExtras::toggle_hidden(const Ref<GuyProfile>& profile,int id){
 if(profile.is_null()||id<0||id>=int(profile->ui().guyList.hidden.size()))return;auto& hidden=profile->ui().guyList.hidden;hidden[std::size_t(id)]=!hidden[std::size_t(id)];}
void GuyExtras::move_guy(const Ref<GuyProfile>& profile,int id,int direction){
 if(profile.is_null()||(direction!=1&&direction!=-1))return;profile->ui().guyList.move(id,direction,profile->cactus_unlocked(),profile->pack_unlocked());}
void GuyExtras::reset_guy_list(const Ref<GuyProfile>& profile){if(profile.is_valid())profile->ui().guyList.reset();}
String GuyExtras::export_progress(const Ref<GuyProfile>& profile,const String& file){
 if(profile.is_null())return "No player files are open.";
 try{const auto bytes=progressJson(*profile.ptr());std::ofstream out(path(file),std::ios::binary|std::ios::trunc);out.write(bytes.data(),std::streamsize(bytes.size()));if(!out)throw std::runtime_error("Could not write the file.");return String();}
 catch(const std::exception& e){return text(std::string(e.what()));}}
Dictionary GuyExtras::check_progress(const String& file){
 try{saves::validate(readSized(path(file),saves::maxBytes,"Progress save exceeds 2 MiB."));return result(true,"");}catch(const std::exception& e){return result(false,e.what());}}
Dictionary GuyExtras::import_progress(const Ref<GuyProfile>& profile,const String& file){
 if(profile.is_null())return result(false,"No player files are open.");
 try{const auto bytes=readSized(path(file),saves::maxBytes,"Progress save exceeds 2 MiB.");return result(true,applyProgress(*profile.ptr(),bytes));}catch(const std::exception& e){return result(false,e.what());}}
// Frontend::pollSound and restoreSuddenSound (SavesIO.cpp).
String GuyExtras::sudden_sound(const Ref<GuyProfile>& profile){
 if(profile.is_null()||profile->folder.is_empty())return String();std::error_code ec;
 for(const char* ext:soundKinds){const auto file=path(profile->folder)/(std::string("sudden-death-sound")+ext);if(std::filesystem::exists(file,ec)){const auto u=file.u8string();return String::utf8(reinterpret_cast<const char*>(u.data()),int(u.size()));}}
 return String();}
Dictionary GuyExtras::set_sudden_sound(const Ref<GuyProfile>& profile,const String& chosen){
 if(profile.is_null()||profile->folder.is_empty())return result(false,"No player files are open.");
 try{const auto file=path(chosen),folder=path(profile->folder);std::error_code ec;const auto size=std::filesystem::file_size(file,ec);if(ec||size>20u*1024*1024)throw std::runtime_error("Choose a sound smaller than 20 MB.");
  std::string ext=file.extension().string();for(auto& c:ext)c=char(std::tolower(static_cast<unsigned char>(c)));if(std::none_of(std::begin(soundKinds),std::end(soundKinds),[&](const char* k){return ext==k;}))throw std::runtime_error("Choose an MP3, OGG, FLAC or WAV file.");
  // Checked before the sound that is there is replaced.
  {std::string error;auto source=gf::audio::open(file,&error);if(!source||source->info().frames==0||source->info().frames>source->info().sampleRate*60ull)throw std::runtime_error("This file could not be decoded, or it is longer than 60 seconds.");}
  std::string bytes;{std::ifstream in(file,std::ios::binary);bytes.assign(std::istreambuf_iterator<char>(in),{});}
  for(const char* other:soundKinds)std::filesystem::remove(folder/(std::string("sudden-death-sound")+other),ec);
  std::ofstream out(folder/("sudden-death-sound"+ext),std::ios::binary|std::ios::trunc);out.write(bytes.data(),std::streamsize(bytes.size()));if(!out)throw std::runtime_error("Could not copy the sound.");
  return result(true,"Custom Sudden Death sound saved.");}
 catch(const std::exception& e){return result(false,e.what());}}
String GuyExtras::clear_sudden_sound(const Ref<GuyProfile>& profile){
 if(profile.is_null()||profile->folder.is_empty())return String();std::error_code ec;for(const char* ext:soundKinds)std::filesystem::remove(path(profile->folder)/(std::string("sudden-death-sound")+ext),ec);return "Default Sudden Death sound restored.";}
Dictionary GuyExtras::theme(const Ref<GuyProfile>& profile){
 Dictionary out;if(profile.is_null())return out;const auto it=profile->files.kept.find(themeFile);if(it==profile->files.kept.end())return out;
 try{const auto custom=readTheme(it->second);const auto& p=custom.palette;out["id"]="custom";out["label"]="Custom";out["name"]=text(custom.name);out["dark"]=p.dark;out["pack"]=custom.pack;
  const std::pair<const char*,std::uint32_t> colors[]={{"background",p.background},{"inside",p.inside},{"outline",p.outline},{"surface",p.surface},{"panel",p.panel},{"input",p.input},{"button",p.button},{"hover",p.hover},{"text",p.text},{"border",p.border},{"divider",p.divider},{"muted",p.muted},{"accent",p.accent},{"selected",p.selected},{"selectedText",p.selectedText}};
  for(const auto& [key,c]:colors)out[text(key)]=rgb(c);
  Dictionary images,fits;for(const char* key:imageKeys){if(profile->folder.is_empty())break;const auto file=path(profile->folder)/"theme-images"/(std::string(key)+".png");std::error_code ec;if(std::filesystem::exists(file,ec)){const auto u=file.u8string();images[key]=String::utf8(reinterpret_cast<const char*>(u.data()),int(u.size()));}}
  for(const auto& [key,f]:custom.fits)fits[text(key)]=f;out["images"]=images;out["fits"]=fits;}
 catch(const std::exception&){out.clear();}
 return out;}
Dictionary GuyExtras::load_theme(const Ref<GuyProfile>& profile,const String& file){
 if(profile.is_null())return result(false,"No player files are open.");
 try{const auto custom=readTheme(readSized(path(file),32u*1024*1024,"Choose a ZIP up to 32 MB, or a TXT / JSON configuration up to 256 KB."));profile->files.kept[themeFile]=custom.text;
  // The pictures are kept as files beside the preferences, as in the C++ game.
  if(!profile->folder.is_empty()){const auto folder=path(profile->folder)/"theme-images";std::error_code ec;std::filesystem::remove_all(folder,ec);if(!custom.images.empty())std::filesystem::create_directories(folder,ec);
   for(const auto& [key,bytes]:custom.images){std::ofstream out(folder/(key+".png"),std::ios::binary|std::ios::trunc);out.write(bytes.data(),std::streamsize(bytes.size()));}}
  return result(true,custom.name+" loaded.");}
 catch(const std::exception& e){return result(false,std::string("Could not load theme: ")+e.what());}}
String GuyExtras::remove_theme(const Ref<GuyProfile>& profile){
 if(profile.is_null())return String();const Dictionary now=theme(profile);const bool had=profile->files.kept.erase(themeFile)>0;
 if(!profile->folder.is_empty()){std::error_code ec;if(had)fs::remove(path(profile->folder)/themeFile,ec);fs::remove_all(path(profile->folder)/"theme-images",ec);}
 return now.has("name")?String(now["name"])+" removed.":String("No custom theme is loaded.");}
String GuyExtras::save_theme_example(const String& file){
 std::ofstream out(path(file),std::ios::binary|std::ios::trunc);out<<themeExample;return out?String():String("Could not write the file.");}
