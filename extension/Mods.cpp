#include "Mods.hpp"
#include "Common.hpp"
#include "Mods/ModStore.hpp"
#include "Mods/Zip.hpp"
#include "Guys/PackSlots.hpp"
#include "Achievements/Achievements.hpp"
#include "UI/Theme.hpp"
#include <godot_cpp/classes/os.hpp>
#include <cstdlib>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
using gfbridge::text;
using gfbridge::path;
namespace {
namespace fs=std::filesystem;
namespace json=gf::json;
// One store per folder: a mod's Guys stay in the Guy list for as long as the program runs, so a folder that is opened
// again keeps its store.
struct Held {std::unique_ptr<gf::mods::ModStore> store;double round{60};};
std::map<std::string,Held> stores;Held* current{};
std::string utf8(const fs::path& p){const auto u=p.u8string();return std::string(reinterpret_cast<const char*>(u.data()),u.size());}
std::string readAll(const fs::path& file){std::ifstream in(file,std::ios::binary);return std::string((std::istreambuf_iterator<char>(in)),{});}
std::string numberText(double v){char b[32];std::snprintf(b,sizeof b,"%g",v);return b;}
// The profile rewrites the files it only carries along; these two belong to the store while it is open.
void release(const Ref<GuyProfile>& profile){if(profile.is_valid()){profile->files.kept.erase("mods-state-v1.txt");profile->files.kept.erase("mod-settings-v1.json");}}
const gf::mods::InstalledMod* shown(const std::string& id){
 if(!current)return nullptr;const auto* m=current->store->find(id);return m&&!m->pack&&(!m->requiresSecret||current->store->secretUnlocked())?m:nullptr;}
Dictionary result(bool ok,const std::string& id,const std::string& message){Dictionary out;out["ok"]=ok;out["id"]=text(id);out["message"]=text(message);return out;}
// Where Guy packs are looked for: GUY_FIGHTS_PACKS when set (tests), else the Mods folder beside the game.
fs::path packFolder(){
 if(const String env=OS::get_singleton()->get_environment("GUY_FIGHTS_PACKS");!env.is_empty())return path(env);
 const std::string exe=text(OS::get_singleton()->get_executable_path());if(exe.empty())return {};return fs::u8path(exe).parent_path()/"Mods";}
Variant variant(const json::Value& v,int depth=0){
 if(depth>16)return Variant();
 if(v.isBool())return v.boolean;if(v.isNumber())return v.number;if(v.isString())return text(v.string);
 if(v.isArray()){Array a;for(const auto& x:v.array)a.push_back(variant(x,depth+1));return a;}
 if(v.isObject()){Dictionary d;for(const auto& [k,x]:v.object)d[text(k)]=variant(x,depth+1);return d;}
 return Variant();}
bool hex(const json::Value* v,std::uint32_t& out){if(!v||!v->isString()||v->string.size()!=7||v->string[0]!='#')return false;std::uint32_t c=0;for(std::size_t i=1;i<7;++i){const char h=v->string[i];c<<=4;if(h>='0'&&h<='9')c|=unsigned(h-'0');else if(h>='a'&&h<='f')c|=unsigned(h-'a'+10);else if(h>='A'&&h<='F')c|=unsigned(h-'A'+10);else return false;}out=c;return true;}
// The pack's theme and achievement (its "pack" section); without a pack there are none.
void packExtras(const gf::mods::ModStore& store){
 gf::packPalette.reset();const auto* mod=store.activePack();const auto* info=mod?mod->manifest.find("pack"):nullptr;if(!info||!info->isObject())return;
 if(const auto* a=info->find("achievement");a&&a->isObject()){const auto* id=a->find("id");const auto* name=a->find("name");const auto* about=a->find("description");
  if(id&&id->isString()&&name&&name->isString())gf::achievements::addPackAchievement(id->string,name->string,about&&about->isString()?about->string:std::string());}
 const auto* theme=info->find("theme");if(!theme||!theme->isObject())return;const auto* id=theme->find("id");const auto* label=theme->find("label");const auto* colors=theme->find("colors");
 if(!id||!id->isString()||id->string.empty()||!label||!label->isString()||!colors||!colors->isObject())return;
 gf::packPaletteText={id->string,label->string};gf::Palette p=gf::palettes[gf::classicDark];p.id=gf::packPaletteText[0];p.label=gf::packPaletteText[1];
 if(const auto* dark=theme->find("dark");dark&&dark->isBool())p.dark=dark->boolean;
 using P=gf::Palette;struct Key {const char* id;std::uint32_t P::* field;};static const Key keys[]={{"background",&P::background},{"inside",&P::inside},{"outline",&P::outline},{"surface",&P::surface},{"panel",&P::panel},{"input",&P::input},{"button",&P::button},{"hover",&P::hover},{"text",&P::text},{"border",&P::border},{"divider",&P::divider},{"muted",&P::muted},{"accent",&P::accent},{"selected",&P::selected},{"selectedText",&P::selectedText}};
 for(const auto& key:keys){std::uint32_t c{};if(hex(colors->find(key.id),c))p.*key.field=c;}
 gf::packPalette=p;}
}
void GuyMods::_bind_methods(){
 ClassDB::bind_static_method("GuyMods",D_METHOD("open","folder","built_in","secret"),&GuyMods::open);ClassDB::bind_static_method("GuyMods",D_METHOD("apply","profile"),&GuyMods::apply);
 ClassDB::bind_static_method("GuyMods",D_METHOD("list"),&GuyMods::list);ClassDB::bind_static_method("GuyMods",D_METHOD("install","profile","file"),&GuyMods::install);
 ClassDB::bind_static_method("GuyMods",D_METHOD("set_enabled","profile","id","enabled"),&GuyMods::set_enabled);ClassDB::bind_static_method("GuyMods",D_METHOD("uninstall","profile","id"),&GuyMods::uninstall);
 ClassDB::bind_static_method("GuyMods",D_METHOD("save_to","id","file"),&GuyMods::save_to);ClassDB::bind_static_method("GuyMods",D_METHOD("data","id"),&GuyMods::data);ClassDB::bind_static_method("GuyMods",D_METHOD("theme_file","id"),&GuyMods::theme_file);ClassDB::bind_static_method("GuyMods",D_METHOD("music","id"),&GuyMods::music);
 ClassDB::bind_static_method("GuyMods",D_METHOD("set_setting","id","control","value"),&GuyMods::set_setting);ClassDB::bind_static_method("GuyMods",D_METHOD("create","profile","draft"),&GuyMods::create);ClassDB::bind_static_method("GuyMods",D_METHOD("pack"),&GuyMods::pack);}
void GuyMods::open(const String& folder,const String& builtIn,bool secret){
 try{
  const std::string key=text(folder);if(current)for(std::size_t i=std::size_t(gf::builtinGuyCount);i<gf::roster.size();++i)gf::roster[i].available=false;current=nullptr;
  auto& held=stores[key];
  // A store that never added a Guy can be read afresh, so that files copied into the folder are seen.
  const bool added=held.store&&std::any_of(held.store->mods().begin(),held.store->mods().end(),[](const auto& m){return !m.guys.empty();});
  if(!added){held.store=std::make_unique<gf::mods::ModStore>(path(folder),path(builtIn));held.round=60;}
  held.store->setPackFolder(packFolder());gf::pack::clear();
  held.store->scan();held.store->setSecretUnlocked(secret);held.store->registerGuys();held.store->applyAvailability();packExtras(*held.store);current=&held;
 }catch(const std::exception&){current=nullptr;}}
void GuyMods::apply(const Ref<GuyProfile>& profile){
 if(!current||profile.is_null())return;auto& store=*current->store;
 try{if(store.secretUnlocked()!=profile->pack_unlocked()){store.setSecretUnlocked(profile->pack_unlocked());store.registerGuys();store.applyAvailability();}}catch(const std::exception&){}
 release(profile);auto& ui=profile->ui();
 for(auto& pick:ui.picks)if(pick>=gf::firstAddedGuy&&(pick>=int(gf::roster.size())||!gf::roster[std::size_t(pick)].available))pick=-1;
 // The round time follows enabled packs until the player picks their own.
 const double want=store.roundDuration();if(want!=current->round){if(ui.teams.timer.duration==current->round)ui.teams.timer.duration=want;current->round=want;}}
Array GuyMods::list(){
 Array out;if(!current)return out;auto& store=*current->store;
 for(const auto& m:store.mods()){if(m.requiresSecret&&!store.secretUnlocked())continue;
  // a Guy pack is listed once its Guys are found; it is part of the game's folder, so it cannot be turned off or removed here
  if(m.pack&&(!store.secretUnlocked()||m.guys.empty()))continue;
  Dictionary item;item["id"]=text(m.id);item["name"]=text(m.name);item["built_in"]=m.builtIn||m.pack;item["pack"]=m.pack;item["enabled"]=m.enabled;item["problem"]=text(m.problem);
  const auto* version=m.manifest.find("version");item["version"]=version&&version->isString()?text(version->string):String();
  const auto* guys=m.manifest.find("guys");item["guys"]=int64_t(guys&&guys->isArray()?guys->array.size():0);
  const auto* themes=m.manifest.find("themes");item["themes"]=themes&&themes->isArray()&&!themes->array.empty();
  Array notes;for(const auto& n:m.notes)notes.push_back(text(n));item["notes"]=notes;
  Array controls;if(!m.builtIn&&!m.pack&&m.enabled)try{for(const auto& c:store.controls(m.id)){const auto v=store.settingValue(m.id,c);Dictionary d;d["id"]=text(c.id);d["label"]=text(c.label);d["help"]=text(c.help);d["type"]=text(c.type);d["low"]=c.min;d["high"]=c.max;
     Array options;int selected=0;std::string value;
     if(c.type=="checkbox"){d["value"]=v.boolean;value=v.boolean?"On":"Off";}
     else if(c.type=="number"||c.type=="range"){d["value"]=v.number;value=numberText(v.number);}
     else if(c.type=="select"){value=v.string;for(std::size_t i=0;i<c.options.size();++i){options.push_back(text(c.options[i].second));if(c.options[i].first==v.string){value=c.options[i].second;selected=int(i);}}d["value"]=text(v.string);}
     else{d["value"]=text(v.string);value=v.string.empty()?"(empty)":v.string;}
     d["shown"]=text(value);d["options"]=options;d["selected"]=selected;controls.push_back(d);}}catch(const std::exception&){}
  item["controls"]=controls;out.push_back(item);}
 return out;}
Dictionary GuyMods::install(const Ref<GuyProfile>& profile,const String& file){
 const fs::path from=path(file);const std::string name=utf8(from.filename());
 if(!current)return result(false,"","Mods are unavailable because the mods folder could not be opened.");
 try{std::error_code ec;const auto size=fs::file_size(from,ec);if(ec||size>32u*1024*1024)throw std::runtime_error("Choose a file smaller than 32 MB.");
  const auto id=current->store->install(readAll(from));apply(profile);const auto* mod=current->store->find(id);
  return result(true,id,(mod?mod->name:id)+" imported."+(mod&&!mod->notes.empty()?" Some parts could not be converted; see the notes below.":""));}
 catch(const std::exception& e){return result(false,"",name+": "+e.what());}}
void GuyMods::set_enabled(const Ref<GuyProfile>& profile,const String& id,bool enabled){
 if(!shown(text(id)))return;try{current->store->setEnabled(text(id),enabled);}catch(const std::exception&){}apply(profile);}
void GuyMods::uninstall(const Ref<GuyProfile>& profile,const String& id){
 if(!shown(text(id)))return;try{current->store->uninstall(text(id));current->store->applyAvailability();}catch(const std::exception&){}apply(profile);}
String GuyMods::save_to(const String& id,const String& file){
 if(!current)return "Mods are unavailable.";
 try{const std::string which=text(id);if(which.rfind("__",0)!=0&&!shown(which))throw std::runtime_error("That mod cannot be exported.");
  const auto bytes=which=="__template"?gf::mods::templateZip():which=="__manual"?std::string(gf::mods::manualText()):current->store->exportZip(which);
  std::ofstream out(path(file),std::ios::binary|std::ios::trunc);out.write(bytes.data(),std::streamsize(bytes.size()));if(!out)throw std::runtime_error("Could not write the file.");return String();}
 catch(const std::exception& e){return text(std::string(e.what()));}}
String GuyMods::data(const String& id){if(id=="__manual")return text(std::string(gf::mods::manualText()));const auto* m=shown(text(id));return m?text(readAll(m->directory/"mod.json")):String();}
Dictionary GuyMods::music(const String& id){
 Dictionary out;const auto* mod=shown(text(id));if(!mod)return out;out["name"]=text(mod->name);out["folder"]=text(utf8(mod->directory));
 if(const auto* m=mod->manifest.find("music");m&&m->isObject())for(const char* slot:{"menu","fight"})if(const auto* p=m->find(slot);p&&p->isString())out[slot]=text(utf8(mod->directory/fs::u8path(p->string)));
 return out;}
String GuyMods::theme_file(const String& id){const auto* m=shown(text(id));return m?text(utf8(m->directory/"themes"/"1"/"theme.json")):String();}
void GuyMods::set_setting(const String& id,const String& control,const Variant& value){
 const auto* mod=shown(text(id));if(!mod)return;auto& store=*current->store;
 try{for(const auto& c:store.controls(mod->id)){if(c.id!=text(control))continue;
   if(c.type=="checkbox")store.setSetting(mod->id,c.id,json::Value::make(bool(value)));
   else if(c.type=="select"){const int option=int(value);if(option>=0&&option<int(c.options.size()))store.setSetting(mod->id,c.id,json::Value::make(c.options[std::size_t(option)].first));}
   else if(c.type=="number"||c.type=="range"){double v=double(value);if(c.type=="range"&&c.step>0)v=c.min+std::round((v-c.min)/c.step)*c.step;store.setSetting(mod->id,c.id,json::Value::make(std::clamp(v,c.min,std::max(c.min,c.max))));}
   else store.setSetting(mod->id,c.id,json::Value::make(text(String(value)).substr(0,c.maxLength)));
   return;}}catch(const std::exception&){}}
Dictionary GuyMods::create(const Ref<GuyProfile>& profile,const Dictionary& draft){
 if(!current)return result(false,"","Mods are unavailable.");
 try{
  auto words=[&](const char* key,std::size_t most){return text(String(draft.get(key,""))).substr(0,most);};
  auto number=[&](const char* key,double otherwise){return double(draft.get(key,otherwise));};
  auto bytes=[&](const char* key){const PackedByteArray a=draft.get(key,PackedByteArray());return std::string(reinterpret_cast<const char*>(a.ptr()),std::size_t(a.size()));};
  const std::string name=words("name",80),description=words("description",6000),sprite=bytes("sprite"),projectile=bytes("projectile");
  const int movement=std::clamp(int(number("movement",0)),0,2),attackKind=std::clamp(int(number("attack",0)),0,2);
  if(name.empty())throw std::runtime_error("Choose a name first.");if(sprite.empty())throw std::runtime_error("Choose a sprite first.");
  if(attackKind==1&&projectile.empty())throw std::runtime_error("Choose a projectile image, or pick another attack.");
  if(number("speed_min",0)>number("speed_max",0))throw std::runtime_error("The slowest speed cannot be above the fastest.");
  auto object=[]{return json::Value::makeObject();};
  auto m=object();m.set("format",json::Value::make("guy-fights.guy"));m.set("version",json::Value::make(4));m.set("name",json::Value::make(name));m.set("description",json::Value::make(description));m.set("hp",json::Value::make(number("hp",1)));
  auto damage=object();damage.set("damage",json::Value::make(number("damage",0)));m.set("defaultAttack",damage);
  auto size=object();size.set("width",json::Value::make(number("width",8)));size.set("height",json::Value::make(number("height",8)));m.set("size",size);
  auto speed=object();speed.set("min",json::Value::make(number("speed_min",0)));speed.set("max",json::Value::make(number("speed_max",0)));m.set("speed",speed);
  const char* moves[]={"Normal","Drunk","Stationary"};m.set("movement",json::Value::make(moves[movement]));const char* rules[]={"alignment","throw","none"};m.set("attackRule",json::Value::make(rules[attackKind]));
  m.set("sprite",json::Value::make("sprites/idle.png"));auto sprites=json::Value::makeArray();auto entry=object();entry.set("path",json::Value::make("sprites/idle.png"));sprites.push(entry);m.set("sprites",sprites);
  std::vector<gf::zip::Entry> files={{"sprites/idle.png",sprite}};
  if(attackKind==1){auto assets=object();assets.set("bullet",json::Value::make("assets/shot.png"));m.set("assets",assets);auto config=object();config.set("interval",json::Value::make(number("interval",1)));config.set("speed",json::Value::make(number("speed",1)));config.set("size",json::Value::make(number("size",2)));
   auto attack=object();attack.set("kind",json::Value::make("builtin"));attack.set("id",json::Value::make("throw"));attack.set("config",config);auto behaviors=object();behaviors.set("attack",attack);m.set("behaviors",behaviors);files.push_back({"assets/shot.png",projectile});}
  files.insert(files.begin(),gf::zip::Entry{"manifest.json",json::dump(m,1)});
  const auto id=current->store->install(gf::zip::write(files));apply(profile);const auto* mod=current->store->find(id);
  return result(true,id,name+" created."+(mod&&!mod->notes.empty()?" Some parts could not be converted.":""));}
 catch(const std::exception& e){return result(false,"",e.what());}}
Dictionary GuyMods::pack(){
 Dictionary out;if(!current)return out;const auto* mod=current->store->activePack();if(!mod)return out;
 out["id"]=text(mod->id);out["name"]=text(mod->name);out["folder"]=text(utf8(mod->directory));
 const auto* info=mod->manifest.find("pack");out["info"]=info&&info->isObject()?variant(*info):Variant(Dictionary());return out;}
