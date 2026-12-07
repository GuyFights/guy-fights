#include "Guys/PackSlots.hpp"
#include "Mods/Zip.hpp"
#include <cmath>
#include <deque>
namespace gf::pack {
namespace {
namespace fs=std::filesystem;
using json::Value;
const char* keep(const std::string& text){static std::deque<std::string> storage;storage.push_back(text);return storage.back().c_str();}
std::string utf8(const fs::path& p){const auto u=p.u8string();return std::string(reinterpret_cast<const char*>(u.data()),u.size());}
struct Saved {std::array<GuyDefinition,slotCount> guys;std::array<BalanceProfile,slotCount> balance;};
// The placeholders, as compiled in, kept before the first pack changes anything.
const Saved& placeholders(){static const Saved saved=[]{Saved s;for(int i=0;i<slotCount;++i){s.guys[std::size_t(i)]=roster.at(std::size_t(firstSlot+i));s.balance[std::size_t(i)]=balanceProfiles.at(std::size_t(firstSlot+i));}return s;}();return saved;}
std::array<bool,slotCount> taken{};
double number(const Value& o,const char* key,double fallback){const auto* v=o.find(key);return v&&v->isNumber()&&std::isfinite(v->number)?v->number:fallback;}
bool flag(const Value& o,const char* key,bool fallback){const auto* v=o.find(key);return v&&v->isBool()?v->boolean:fallback;}
std::string str(const Value& o,const char* key){const auto* v=o.find(key);return v&&v->isString()?v->string:std::string();}
// A file of the pack: a safe relative path that exists.
bool file(const fs::path& dir,const std::string& relative,std::string& out){if(relative.empty()||!zip::safePath(relative))return false;const auto full=dir/fs::u8path(relative);std::error_code ec;if(!fs::is_regular_file(full,ec))return false;out=utf8(full);return true;}
}
bool filled(int id){return isSlot(id)&&taken[std::size_t(id-firstSlot)];}
void clear(){
 const auto& saved=placeholders();
 for(int i=0;i<slotCount;++i){roster.at(std::size_t(firstSlot+i))=saved.guys[std::size_t(i)];balanceProfiles.at(std::size_t(firstSlot+i))=saved.balance[std::size_t(i)];art[std::size_t(i)]=Art{};taken[std::size_t(i)]=false;}}
std::string fill(const Value& g,const fs::path& dir){
 placeholders();
 if(!g.isObject())return "A pack Guy must be an object.";
 const auto* slot=g.find("slot");if(!slot||!slot->isNumber()||!isSlot(int(slot->number))||double(int(slot->number))!=slot->number)return "A pack Guy needs a slot from 41 to 43.";
 const int id=int(slot->number);const std::size_t at=std::size_t(id-firstSlot);
 const std::string name=str(g,"name");if(name.empty()||name.size()>80)return "The Guy in slot "+std::to_string(id)+" has no valid name.";
 GuyDefinition d=placeholders().guys[at];
 d.name=keep(name);d.hp=number(g,"hp",1000);d.damage=number(g,"damage",0);d.interval=number(g,"interval",0);d.size=number(g,"size",0);d.spin=number(g,"spin",0);
 if(const auto* o=g.find("origin");o&&o->isArray()&&o->array.size()==2&&o->array[0].isNumber()&&o->array[1].isNumber())d.origin={o->array[0].number,o->array[1].number};
 d.dummy=d.healing=d.drunk=false;d.summon=false;d.available=true;d.secret=flag(g,"secret",true);
 d.ability=keep(str(g,"ability").empty()?std::string("none"):str(g,"ability"));d.projectile="";d.speed=number(g,"speed",840);
 d.minSpeed=number(g,"minSpeed",217.5);d.maxSpeed=number(g,"maxSpeed",285);d.width=number(g,"width",126.4);d.height=number(g,"height",162.4);d.explicitSpeed=false;d.artFinal=true;
 d.values.clear();if(const auto* v=g.find("values");v&&v->isObject())for(const auto& [k,x]:v->object)if(x.isNumber()&&std::isfinite(x.number))d.values[k]=x.number;
 for(const char* needed:{"act","actCost","range","minDamage","maxDamage"})if(!d.values.contains(needed))return name+" needs values."+needed+".";
 const int act=int(d.values["act"]);if(act<1||act>3)return name+": values.act must be 1, 2 or 3.";
 d.frames.clear();
 if(const auto* frames=g.find("frames");frames&&frames->isArray())for(const auto& f:frames->array){std::string path;if(!file(dir,str(f,"file"),path))return name+" is missing a sprite: "+str(f,"file");d.frames.push_back({keep(path),number(f,"width",1),number(f,"height",1),number(f,"left",0),number(f,"top",0)});}
 if(d.frames.size()<3)return name+" needs three sprites (idle, attack, guard).";
 BalanceProfile b=placeholders().balance[at];
 if(const auto* p=g.find("balance");p&&p->isObject())b={number(*p,"classicHp",d.hp),number(*p,"hp",d.hp),number(*p,"classicDamage",d.damage),number(*p,"damage",d.damage),number(*p,"classicSpeed",0),number(*p,"speed",0)};
 Art a;
 if(const auto* v=g.find("victory");v&&v->isObject()){const auto* frames=v->find("frames");const auto* times=v->find("durations");
  if(frames&&frames->isArray())for(const auto& f:frames->array){std::string path;if(!f.isString()||!file(dir,f.string,path))return name+" is missing a victory frame.";a.victoryFrames.push_back(path);}
  if(times&&times->isArray())for(const auto& t:times->array)a.victoryDurations.push_back(t.isNumber()?t.number:.1);
  a.victoryDurations.resize(a.victoryFrames.size(),.1);}
 if(const auto* e=g.find("actEffects");e&&e->isObject())for(const auto& [k,v]:e->object){std::string path;if(!v.isString()||!file(dir,v.string,path))return name+" is missing an act picture.";a.actEffects[std::atoi(k.c_str())]=path;}
 if(const auto* frames=g.find("arcFrames");frames&&frames->isArray())for(const auto& f:frames->array){std::string path;if(!f.isString()||!file(dir,f.string,path))return name+" is missing a spell frame.";a.arcFrames.push_back(path);}
 a.arcFrameSeconds=number(g,"arcFrameSeconds",.03);a.description=str(g,"description");a.movement=str(g,"movement");
 if(const auto* l=g.find("labels");l&&l->isArray()&&l->array.size()==3)for(std::size_t i=0;i<3;++i)if(l->array[i].isString())a.labels[i]=l->array[i].string;
 roster.at(std::size_t(id))=std::move(d);balanceProfiles.at(std::size_t(id))=b;art[at]=std::move(a);taken[at]=true;return {};}
}
