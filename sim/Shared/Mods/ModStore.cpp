#include "Guys/PackSlots.hpp"
#include "Mods/ModStore.hpp"
#include "Guys/Roster.hpp"
#include "Areas/Terrain.hpp"
#include <algorithm>
#include <deque>
#include <fstream>
#include <iterator>
#include <stdexcept>
namespace gf::mods {
namespace {
namespace fs=std::filesystem;
using json::Value;
std::string readFile(const fs::path& p){std::ifstream in(p,std::ios::binary);return std::string((std::istreambuf_iterator<char>(in)),{});}
void writeFile(const fs::path& p,const std::string& bytes){fs::create_directories(p.parent_path());std::ofstream out(p,std::ios::binary|std::ios::trunc);if(!out)throw std::runtime_error("Could not write "+p.filename().string());out.write(bytes.data(),std::streamsize(bytes.size()));if(!out)throw std::runtime_error("Could not write "+p.filename().string());}
const char* keep(const std::string& text){static std::deque<std::string> storage;storage.push_back(text);return storage.back().c_str();}
double number(const Value* v,double fallback,double lo,double hi){return v&&v->isNumber()?std::clamp(v->number,lo,hi):fallback;}
std::string text8(const fs::path& p){const auto u=p.u8string();return std::string(reinterpret_cast<const char*>(u.data()),u.size());}
bool png(const fs::path& p){std::ifstream in(p,std::ios::binary);char head[8]{};in.read(head,8);return in.gcount()==8&&std::string(head,8)=="\x89PNG\r\n\x1a\n";}
// Builds a roster entry from validated mod data. Everything is clamped again because mod.json can be edited by hand.
bool makeDefinition(const Value& g,const fs::path& dir,GuyDefinition& out,std::string& problem){
 const auto* name=g.find("name");if(!name||!name->isString()||name->string.empty()||name->string.size()>80){problem="A Guy has no valid name.";return false;}
 const auto* sprites=g.find("sprites");if(!sprites||!sprites->isArray()||sprites->array.empty()||sprites->array.size()>64){problem=name->string+" needs 1-64 sprites.";return false;}
 std::vector<SpriteFrame> frames;for(const auto& s:sprites->array){if(!s.isString()||!zip::safePath(s.string)){problem=name->string+" has an unsafe sprite path.";return false;}const auto file=dir/fs::u8path(s.string);if(!fs::is_regular_file(file)||!png(file)){problem=name->string+" is missing sprite "+s.string+".";return false;}frames.push_back({keep(text8(file)),1,1,0,0});}
 const auto* ability=g.find("ability");const std::string kind=ability&&ability->isString()?ability->string:"legacy";
 const double hp=number(g.find("hp"),1000,1,1000000),damage=number(g.find("damage"),0,0,1000000);
 const auto* size=g.find("size");const auto* speed=g.find("speed");const auto* movement=g.find("movement");
 out=GuyDefinition{};out.name=keep(name->string);out.hp=hp;out.damage=kind=="none"?0:damage;out.interval=0;out.size=0;out.spin=0;out.origin={.5,.5};out.dummy=false;out.healing=false;out.drunk=movement&&movement->isString()&&movement->string=="Drunk";
 out.frames=std::move(frames);out.available=true;out.secret=false;out.summon=false;out.ability=kind=="throw"?"throw":kind=="alignment"?"alignment":"legacy";out.projectile="";
 out.width=number(size?size->find("width"):nullptr,126.4,8,1000);out.height=number(size?size->find("height"):nullptr,162.4,8,1000);
 out.explicitSpeed=speed&&speed->isObject();out.minSpeed=number(speed?speed->find("min"):nullptr,217.5,0,5000);out.maxSpeed=std::max(out.minSpeed,number(speed?speed->find("max"):nullptr,285,0,5000));
 if(movement&&movement->isString()&&movement->string=="Stationary")out.minSpeed=out.maxSpeed=0;
 if(kind=="throw"){const auto* w=g.find("weapon");const auto* projectile=g.find("projectile");if(!w||!w->isObject()||!projectile||!projectile->isString()||!zip::safePath(projectile->string)){problem=name->string+" has no valid weapon.";return false;}
  const auto file=dir/fs::u8path(projectile->string);if(!fs::is_regular_file(file)||!png(file)){problem=name->string+" is missing its projectile image.";return false;}
  out.interval=number(w->find("interval"),1,.05,60);out.size=number(w->find("size"),24,2,400);out.speed=number(w->find("speed"),840,1,5000);out.projectile=keep(text8(file));
  const auto* o=w->find("origin");out.origin={number(o?o->find("x"):nullptr,.5,0,1),number(o?o->find("y"):nullptr,.5,0,1)};
  out.values={{"interval",out.interval},{"speed",out.speed},{"speedMultiplier",1.0},{"size",out.size},{"origin.x",out.origin.x},{"origin.y",out.origin.y}};}
 return true;}
}
ModStore::ModStore(fs::path userFolder,fs::path builtInFolder):user_(std::move(userFolder)),state_(user_/"mods-state-v1.txt"),builtIn_(std::move(builtInFolder)){
 std::ifstream in(state_);std::string line;while(std::getline(in,line)){if(line.rfind("disabled\t",0)==0&&line.size()<200)disabled_.insert(line.substr(9));}
 try{std::ifstream saved(user_/"mod-settings-v1.json",std::ios::binary);std::string text((std::istreambuf_iterator<char>(saved)),{});if(!text.empty()&&text.size()<4*1024*1024){auto parsed=json::parse(text);if(parsed.isObject()&&!json::hasUnsafeKey(parsed))values_=std::move(parsed);}}catch(const std::exception&){}}
void ModStore::saveValues()const{try{writeFile(user_/"mod-settings-v1.json",json::dump(values_,2)+"\n");}catch(const std::exception&){}}
std::vector<SettingControl> ModStore::controls(const std::string& modId)const{
 std::vector<SettingControl> out;const auto* mod=find(modId);if(!mod)return out;const auto* list=mod->manifest.find("settings");if(!list||!list->isArray())return out;
 for(const auto& v:list->array){SettingControl c;const auto* id=v.find("id");const auto* type=v.find("type");const auto* label=v.find("label");const auto* def=v.find("default");if(!id||!type||!label||!def)continue;
  c.id=id->string;c.type=type->string;c.label=label->string;if(const auto* h=v.find("help");h&&h->isString())c.help=h->string;
  if(c.type=="checkbox")c.boolDefault=def->boolean;
  else if(c.type=="number"||c.type=="range"){c.numberDefault=def->number;if(const auto* a=v.find("min"))c.min=a->number;if(const auto* b=v.find("max"))c.max=b->number;if(const auto* s=v.find("step"))c.step=s->number;}
  else if(c.type=="select"){c.textDefault=def->string;if(const auto* o=v.find("options");o&&o->isArray())for(const auto& x:o->array){const auto* ov=x.find("value");const auto* ol=x.find("label");if(ov&&ol)c.options.emplace_back(ov->string,ol->string);}}
  else{c.textDefault=def->string;if(const auto* m=v.find("maxLength");m&&m->isNumber())c.maxLength=std::size_t(m->number);}
  out.push_back(std::move(c));}
 return out;}
// Saved value if it still fits the control, else the default (game.js zipModSettingValue).
json::Value ModStore::settingValue(const std::string& modId,const SettingControl& c)const{
 const json::Value* mod=values_.find(modId);const json::Value* saved=mod?mod->find(c.id):nullptr;
 if(c.type=="checkbox")return json::Value::make(saved&&saved->type==json::Value::Type::Bool?saved->boolean:c.boolDefault);
 if(c.type=="number"||c.type=="range")return json::Value::make(saved&&saved->isNumber()?std::clamp(saved->number,c.min,c.max):c.numberDefault);
 if(c.type=="select"){if(saved&&saved->isString())for(const auto& o:c.options)if(o.first==saved->string)return *saved;return json::Value::make(c.textDefault);}
 if(saved&&saved->isString())return json::Value::make(saved->string.substr(0,c.maxLength));return json::Value::make(c.textDefault);}
void ModStore::setSetting(const std::string& modId,const std::string& controlId,json::Value value){
 if(!find(modId))return;json::Value* mod=nullptr;for(auto& [k,v]:values_.object)if(k==modId)mod=&v;
 if(!mod){values_.set(modId,json::Value::makeObject());for(auto& [k,v]:values_.object)if(k==modId)mod=&v;}
 mod->set(controlId,std::move(value));saveValues();}
std::vector<std::string> ModStore::categoryOrder()const{
 std::vector<std::string> out;for(const auto& mod:mods_){if(mod.builtIn||!mod.enabled||!mod.problem.empty()||(mod.requiresSecret&&!secret_))continue;const auto* cat=mod.manifest.find("categories");const auto* order=cat?cat->find("order"):nullptr;if(!order||!order->isArray())continue;for(const auto& x:order->array)if(x.isString()&&std::find(out.begin(),out.end(),x.string)==out.end())out.push_back(x.string);}
 return out;}
void ModStore::saveState()const{std::string out;for(const auto& id:disabled_)out+="disabled\t"+id+"\n";try{writeFile(state_,out);}catch(const std::exception&){}}
void ModStore::scan(){
 mods_.clear();
 struct Root{fs::path folder;bool builtIn,pack;};
 for(const auto& [folder,builtIn,pack]:{Root{builtIn_,true,false},Root{user_/"Mods",false,false},Root{packs_,false,true}}){
  if(folder.empty())continue;
  std::error_code ec;if(!fs::is_directory(folder,ec))continue;std::vector<fs::path> directories;for(const auto& e:fs::directory_iterator(folder,ec))if(e.is_directory())directories.push_back(e.path());std::sort(directories.begin(),directories.end());
  for(const auto& dir:directories){const auto manifest=dir/"mod.json";if(!fs::is_regular_file(manifest,ec))continue;InstalledMod mod;mod.directory=dir;mod.builtIn=builtIn;mod.pack=pack;mod.id=text8(dir.filename());mod.name=mod.id;
   try{const auto bytes=readFile(manifest);if(bytes.size()>1024*1024)throw std::runtime_error("mod.json is too large.");mod.manifest=json::parse(bytes);if(json::hasUnsafeKey(mod.manifest))throw std::runtime_error("mod.json uses a reserved key name.");
    const auto* id=mod.manifest.find("id");const auto* name=mod.manifest.find("name");if(id&&id->isString()&&!id->string.empty())mod.id=id->string;if(name&&name->isString()&&!name->string.empty())mod.name=name->string;
    const auto* format=mod.manifest.find("format");if(!format||!format->isString()||(format->string!="guy-fights-mod/1"&&format->string!="guy-fights-mod/2"))throw std::runtime_error("Unsupported mod format.");
    if(const auto* rs=mod.manifest.find("requiresSecret");rs&&rs->isBool())mod.requiresSecret=rs->boolean;
    if(const auto* guys=mod.manifest.find("guys");guys&&guys->isArray())for(const auto& g:guys->array)if(const auto* notes=g.find("conversionNotes");notes&&notes->isArray())for(const auto& n:notes->array)if(n.isString())mod.notes.push_back(n.string);
    if(const auto* notes=mod.manifest.find("conversionNotes");notes&&notes->isArray())for(const auto& n:notes->array){if(!n.isString())continue;const std::string& text=n.string;const bool known=std::any_of(mod.notes.begin(),mod.notes.end(),[&](const std::string& e){return e==text||(text.size()>e.size()+2&&text.compare(text.size()-e.size(),e.size(),e)==0&&text.compare(text.size()-e.size()-2,2,": ")==0);});if(!known)mod.notes.push_back(text);}
   }catch(const std::exception& e){mod.problem=e.what();}
   mod.enabled=builtIn||!disabled_.count(mod.id);if(const auto it=registered_.find(mod.id);it!=registered_.end())mod.guys=it->second;
   if(std::any_of(mods_.begin(),mods_.end(),[&](const InstalledMod& other){return other.id==mod.id;})){mod.problem="Another mod already uses this id.";}
   mods_.push_back(std::move(mod));}}}
const InstalledMod* ModStore::find(const std::string& id)const{for(const auto& m:mods_)if(m.id==id)return &m;return nullptr;}
const InstalledMod* ModStore::activePack()const{for(const auto& m:mods_)if(m.pack&&m.problem.empty()&&!m.guys.empty())return &m;return nullptr;}
int ModStore::registerGuys(){
 int added=0;
 for(auto& mod:mods_){
  if(mod.pack){if(!mod.problem.empty())continue;
   if(!mod.guys.empty()&&std::all_of(mod.guys.begin(),mod.guys.end(),[](int id){return pack::filled(id);}))continue;mod.guys.clear();
   // A pack's Guys go into the reserved slots, whether or not they are unlocked yet (each says whether it is secret).
   const auto* guys=mod.manifest.find("guys");if(!guys||!guys->isArray())continue;
   for(const auto& g:guys->array){const auto* slot=g.find("slot");const int id=slot&&slot->isNumber()?int(slot->number):-1;
    if(pack::filled(id)){mod.problem="Another pack already uses slot "+std::to_string(id)+".";break;}
    if(auto problem=pack::fill(g,mod.directory);!problem.empty()){mod.problem=problem;break;}mod.guys.push_back(id);}
   if(!mod.problem.empty()){for(const int id:mod.guys)if(pack::isSlot(id))roster[std::size_t(id)].available=false;mod.guys.clear();continue;}
   added+=int(mod.guys.size());registered_[mod.id]=mod.guys;continue;}
  if(mod.builtIn||!mod.problem.empty()||!mod.guys.empty()||(mod.requiresSecret&&!secret_))continue;
  const auto* format=mod.manifest.find("format");if(!format||format->string!="guy-fights-mod/2")continue;
  const auto* guys=mod.manifest.find("guys");if(!guys||!guys->isArray())continue;
  std::vector<GuyDefinition> made;bool ok=true;for(const auto& g:guys->array){GuyDefinition d;std::string problem;if(!makeDefinition(g,mod.directory,d,problem)){mod.problem=problem;ok=false;break;}made.push_back(std::move(d));}
  if(!ok)continue;
  for(auto& d:made){d.available=mod.enabled;mod.guys.push_back(int(roster.size()));roster.push_back(std::move(d));++added;}registered_[mod.id]=mod.guys;}
 return added;}
void ModStore::applyAvailability(){
 for(const auto& mod:mods_)for(const int index:mod.guys)if(index>=0&&index<int(roster.size()))roster[std::size_t(index)].available=mod.enabled&&mod.problem.empty()&&(!mod.requiresSecret||secret_);
 // Stat changes to the original Guys (changes.guys.modify): restore the originals, then apply every enabled pack in order.
 terrain::colorOverride={};terrain::strengthOverride={};roundDuration_=60;modGuyOrder=categoryOrder();
 static std::map<int,GuyDefinition> originals;
 for(const auto& [index,def]:originals){auto& now=roster[std::size_t(index)];now.hp=def.hp;now.damage=def.damage;now.width=def.width;now.height=def.height;now.minSpeed=def.minSpeed;now.maxSpeed=def.maxSpeed;now.explicitSpeed=def.explicitSpeed;now.interval=def.interval;now.speed=def.speed;now.size=def.size;now.values=def.values;}
 for(const auto& mod:mods_){
  if(mod.builtIn||!mod.enabled||!mod.problem.empty()||(mod.requiresSecret&&!secret_))continue;
  const auto* changes=mod.manifest.find("changes");
  if(const auto* ms=changes?changes->find("matchSettings"):nullptr;ms&&ms->isObject())if(const auto* rd=ms->find("roundDuration");rd&&rd->isNumber())roundDuration_=std::clamp(rd->number,10.0,3600.0);
  // The only projectile in the original Guys that packs may change is Drunk Guy's bottle (speed and size).
  if(const auto* pr=changes?changes->find("projectiles"):nullptr;pr&&pr->isObject())if(const auto* pm=pr->find("modify");pm&&pm->isArray())for(const auto& entry:pm->array){const auto* pid=entry.find("id");const auto* set=entry.find("set");if(!pid||!pid->isString()||pid->string!="drunk-bottle"||!set||!set->isObject())continue;
   for(std::size_t index=0;index<std::size_t(builtinGuyCount)&&index<roster.size();++index){if(mods::slug(roster[index].name)!="drunk-guy"||roster[index].interval<=0)continue;originals.emplace(int(index),roster[index]);auto& g=roster[index];if(const auto* s=set->find("speed");s&&s->isNumber())g.speed=std::clamp(s->number,0.0,5000.0);if(const auto* z=set->find("size");z&&z->isNumber())g.size=std::clamp(z->number,1.0,240.0);}}
  if(const auto* zones=changes?changes->find("zones"):nullptr;zones&&zones->isObject())if(const auto* zm=zones->find("modify");zm&&zm->isArray())for(const auto& entry:zm->array){const auto* zid=entry.find("id");const auto* set=entry.find("set");if(!zid||!zid->isString()||!set||!set->isObject())continue;for(std::size_t k=0;k<terrain::ids.size();++k){if(terrain::ids[k]!=zid->string)continue;if(const auto* s=set->find("strength");s&&s->isNumber())terrain::strengthOverride[k]=std::clamp(s->number,0.0,100.0);if(const auto* c=set->find("color");c&&c->isString()&&c->string.size()==7&&c->string[0]=='#'){unsigned v{};bool ok=true;for(std::size_t i=1;i<7;++i){const char h=c->string[i];v<<=4;if(h>='0'&&h<='9')v|=unsigned(h-'0');else if(h>='a'&&h<='f')v|=unsigned(h-'a'+10);else if(h>='A'&&h<='F')v|=unsigned(h-'A'+10);else ok=false;}if(ok)terrain::colorOverride[k]=v;}}}
  const auto* guys=changes?changes->find("guys"):nullptr;const auto* modify=guys?guys->find("modify"):nullptr;if(!modify||!modify->isArray())continue;
  for(const auto& entry:modify->array){const auto* id=entry.find("id");const auto* set=entry.find("set");if(!id||!id->isString()||!set||!set->isObject())continue;
   for(std::size_t index=0;index<std::size_t(builtinGuyCount)&&index<roster.size();++index){if(mods::slug(roster[index].name)!=id->string)continue;originals.emplace(int(index),roster[index]);auto& g=roster[index];
    auto value=[&](const char* key,double lo,double hi,double& target){const auto* v=set->find(key);if(v&&v->isNumber())target=std::clamp(v->number,lo,hi);};
    value("hp",1,1000000,g.hp);value("baseDamage",0,1000000,g.damage);value("width",8,1000,g.width);value("height",8,1000,g.height);value("movementSpeedMin",0,5000,g.minSpeed);value("movementSpeedMax",0,5000,g.maxSpeed);if(set->find("movementSpeedMin")||set->find("movementSpeedMax"))g.explicitSpeed=true;
    if(g.interval>0){value("projectileInterval",.05,3600,g.interval);value("projectileSpeed",0,5000,g.speed);value("projectileSize",1,240,g.size);}
    if(g.minSpeed>g.maxSpeed)g.maxSpeed=g.minSpeed;}}}
}
std::string ModStore::install(const std::string& pakBytes){
 if(user_.empty())throw std::runtime_error("There is no folder to keep mods in.");
 // Mods are .zip files. A 0.7.1 single-Guy .pak (a manifest.json at the root, no mod.json) is converted into one first.
 std::string zipBytes=pakBytes;
 {zip::Limits limits;limits.archive=90u*1024*1024;limits.entries=2048;limits.total=256u*1024*1024;bool portal=false;try{for(const auto& e:zip::read(pakBytes,limits))if(e.path=="mod.json")portal=true;}catch(const std::exception& e){throw std::runtime_error(std::string("Could not read the file: ")+e.what());}
  if(!portal){if(pakBytes.size()>32u*1024*1024)throw std::runtime_error("Choose a file smaller than 32 MB.");zipBytes=wrapPakAsModZip(pakBytes);}}
 auto converted=convertArchive(zipBytes);
 if(converted.manifest.find("requiresSecret")&&converted.manifest.find("requiresSecret")->isBool()&&converted.manifest.find("requiresSecret")->boolean&&!secret_)throw std::runtime_error("This pack is locked.");

 std::size_t userCount=0;for(const auto& m:mods_)if(!m.builtIn)++userCount;
 const auto* existing=find(converted.id);if(existing&&existing->builtIn)throw std::runtime_error("A built-in pack already uses that id.");
 if(!existing&&userCount>=100)throw std::runtime_error("Remove a mod before importing another (100 mods maximum).");
 if(existing&&!existing->guys.empty())throw std::runtime_error("This mod is already loaded. Restart the game to replace it with the new version.");
 const auto directory=user_/"Mods"/fs::u8path(converted.id);const auto staging=user_/"Mods"/fs::u8path(converted.id+".installing");
 std::error_code ec;fs::remove_all(staging,ec);
 try{for(const auto& f:converted.files)writeFile(staging/fs::u8path(f.path),f.bytes);writeFile(staging/"mod.json",json::dump(converted.manifest,2)+"\n");if(zipBytes.size()<=90u*1024*1024)writeFile(staging/"source.zip",zipBytes);}catch(...){fs::remove_all(staging,ec);throw;}
 fs::remove_all(directory,ec);fs::rename(staging,directory,ec);if(ec){fs::remove_all(staging,ec);throw std::runtime_error("Could not finish installing the mod.");}
 disabled_.erase(converted.id);saveState();scan();for(auto& m:mods_)if(m.id==converted.id)m.enabled=true;
 const int before=int(roster.size());registerGuys();(void)before;applyAvailability();
 return converted.id;}
void ModStore::setEnabled(const std::string& id,bool enabled){for(auto& m:mods_)if(m.id==id&&!m.builtIn){m.enabled=enabled;if(enabled)disabled_.erase(id);else disabled_.insert(id);}saveState();if(!enabled||true){registerGuys();}applyAvailability();}
void ModStore::uninstall(const std::string& id){
 for(auto it=mods_.begin();it!=mods_.end();++it){if(it->id!=id||it->builtIn||it->pack)continue;for(const int index:it->guys)if(index>=0&&index<int(roster.size()))roster[std::size_t(index)].available=false;std::error_code ec;fs::remove_all(it->directory,ec);disabled_.erase(id);registered_.erase(id);saveState();mods_.erase(it);applyAvailability();return;}}
std::string ModStore::exportZip(const std::string& id)const{
 const auto* mod=find(id);if(!mod||!mod->problem.empty())throw std::runtime_error("That mod cannot be exported.");
 {std::error_code ec;if(fs::exists(mod->directory/"source.zip",ec))return readFile(mod->directory/"source.zip");}
 std::vector<zip::Entry> files;std::error_code ec;for(const auto& e:fs::recursive_directory_iterator(mod->directory,ec)){if(!e.is_regular_file())continue;const auto relative=fs::relative(e.path(),mod->directory).generic_u8string();const std::string path(reinterpret_cast<const char*>(relative.data()),relative.size());if(path=="mod.json"||path=="source.zip")continue;files.push_back({path,readFile(e.path())});}
 return mods::exportZip(mod->manifest,files);}
std::string ModStore::exportPak(const std::string& id)const{
 const auto* mod=find(id);if(!mod||!mod->problem.empty())throw std::runtime_error("That mod cannot be exported.");
 std::vector<zip::Entry> files;std::error_code ec;for(const auto& e:fs::recursive_directory_iterator(mod->directory,ec)){if(!e.is_regular_file())continue;const auto relative=fs::relative(e.path(),mod->directory).generic_u8string();const std::string path(reinterpret_cast<const char*>(relative.data()),relative.size());if(path=="mod.json")continue;files.push_back({path,readFile(e.path())});}
 return mods::exportPak(mod->manifest,files);}
}
