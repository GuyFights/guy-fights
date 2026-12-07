#include "Mods/Pak.hpp"
#include <algorithm>
#include <cctype>
#include <set>
#include <stdexcept>
// Mod Portal ZIPs (game.js ModRuntime): a root mod.json plus the files it names. Only data is read; scripts are never run.
// Mods are accepted on every game version: the compatibility range is stored and shown, never used to refuse a mod.
namespace gf::mods {
namespace {
using json::Value;
[[noreturn]] void fail(const std::string& m){throw std::runtime_error(m);}
bool validId(const std::string& id){if(id.empty()||id.size()>64||id=="prototype"||id=="constructor")return false;bool dash=true;for(unsigned char c:id){if(c=='-'){if(dash)return false;dash=true;}else if((c>='a'&&c<='z')||(c>='0'&&c<='9'))dash=false;else return false;}return !dash;}
bool validVersion(const std::string& v,bool wildcard=false){int parts=0;std::size_t i=0;while(i<=v.size()){const auto dot=v.find('.',i);const auto part=v.substr(i,dot==std::string::npos?std::string::npos:dot-i);if(part.empty())return false;if(!(wildcard&&parts==2&&part=="x")){if(!std::all_of(part.begin(),part.end(),[](unsigned char c){return std::isdigit(c);})||(part.size()>1&&part[0]=='0'))return false;}++parts;if(dot==std::string::npos)break;i=dot+1;}return parts==3;}
std::string text(const Value& m,const char* key,std::size_t low,std::size_t high,const char* label){const auto* v=m.find(key);if(!v||!v->isString()||v->string.size()<low||v->string.size()>high)fail(std::string("mod.json: ")+label+" is missing or has the wrong length.");return v->string;}
// Files of a nested package: a .pak/.zip entry, or a folder that holds `config` (for example manifest.json).
std::vector<zip::Entry> nested(const std::vector<zip::Entry>& files,const std::string& path,const char* config,std::size_t& expanded){
 if(!zip::safePath(path))fail("mod.json names an unsafe path: "+path);
 auto lowerExt=[&](){const auto dot=path.rfind('.');std::string e=dot==std::string::npos?"":path.substr(dot);for(auto& c:e)c=char(std::tolower((unsigned char)c));return e;};
 std::vector<zip::Entry> out;
 if(lowerExt()==".pak"||lowerExt()==".zip"){const zip::Entry* found=nullptr;for(const auto& f:files)if(f.path==path)found=&f;if(!found)fail("mod.json names a missing file: "+path);zip::Limits limits;limits.archive=90u*1024*1024;out=zip::read(found->bytes,limits);}
 else{const std::string cfg=config;if(path!=cfg&&(path.size()<cfg.size()+1||path.compare(path.size()-cfg.size()-1,std::string::npos,"/"+cfg)!=0))fail(std::string("Use ")+config+" or a packaged ZIP: "+path);const std::string prefix=path.substr(0,path.size()-cfg.size());for(const auto& f:files)if(f.path.rfind(prefix,0)==0)out.push_back({f.path.substr(prefix.size()),f.bytes});if(out.empty())fail("mod.json names a missing file: "+path);}
 for(const auto& f:out)expanded+=f.bytes.size();if(expanded>256u*1024*1024)fail("Nested content exceeds 256 MiB.");return out;}

// mod-settings.json: up to 32 controls (checkbox, number, range, select, text) shown under the mod and saved per player.
bool validControlId(const std::string& id){if(id.empty()||id.size()>40||!std::isalpha((unsigned char)id[0]))return false;for(unsigned char c:id)if(!std::isalnum(c)&&c!='_'&&c!='-')return false;return true;}
Value normalizeSettings(const Value& raw,const std::string& modId){
 const auto* fmt=raw.find("format");const auto* ver=raw.find("version");const auto* mid=raw.find("modId");
 if(!raw.isObject()||!fmt||!fmt->isString()||fmt->string!="guy-fights.mod-settings"||!ver||!ver->isNumber()||ver->number!=1||!mid||!mid->isString()||mid->string!=modId)fail("mod-settings.json: the identity does not match this mod.");
 const auto* list=raw.find("controls");if(!list||!list->isArray()||list->array.size()>32)fail("mod-settings.json: controls must list up to 32 settings.");
 Value out=Value::makeArray();std::set<std::string> seen;
 for(const auto& c:list->array){
  if(!c.isObject())fail("mod-settings.json: a setting is invalid.");
  for(const auto& [k,v]:c.object){(void)v;if(k!="id"&&k!="type"&&k!="label"&&k!="default"&&k!="help"&&k!="min"&&k!="max"&&k!="step"&&k!="options"&&k!="maxLength")fail("mod-settings.json: unknown field "+k+".");}
  const auto* id=c.find("id");const auto* type=c.find("type");const auto* label=c.find("label");const auto* def=c.find("default");
  if(!id||!id->isString()||!validControlId(id->string)||!seen.insert(id->string).second)fail("mod-settings.json: a setting id is missing, invalid or repeated.");
  if(!type||!type->isString()||!label||!label->isString()||label->string.empty()||label->string.size()>80||!def)fail("mod-settings.json: "+id->string+" needs a type, label and default.");
  Value item=Value::makeObject();item.set("id",*id);item.set("type",*type);item.set("label",*label);
  const auto* help=c.find("help");if(help){if(!help->isString()||help->string.size()>500)fail("mod-settings.json: help text is too long.");item.set("help",*help);}
  const std::string t=type->string;
  if(t=="checkbox"){if(def->type!=Value::Type::Bool)fail("mod-settings.json: "+id->string+" needs a true/false default.");item.set("default",*def);}
  else if(t=="number"||t=="range"){
   const auto* lo=c.find("min");const auto* hi=c.find("max");const auto* st=c.find("step");
   if(!def->isNumber()||!lo||!lo->isNumber()||!hi||!hi->isNumber()||lo->number>hi->number||(st&&(!st->isNumber()||!(st->number>0))))fail("mod-settings.json: "+id->string+" needs numeric default, min and max.");
   item.set("min",*lo);item.set("max",*hi);item.set("step",st?*st:Value::make(1));item.set("default",Value::make(std::clamp(def->number,lo->number,hi->number)));}
  else if(t=="select"){
   const auto* options=c.find("options");if(!options||!options->isArray()||options->array.empty()||options->array.size()>32||!def->isString())fail("mod-settings.json: "+id->string+" needs 1 to 32 options and a default.");
   Value opts=Value::makeArray();bool found=false;for(const auto& o:options->array){const auto* v=o.find("value");const auto* l=o.find("label");if(!v||!v->isString()||!l||!l->isString()||v->string.empty()||v->string.size()>80||l->string.size()>80)fail("mod-settings.json: an option of "+id->string+" is invalid.");Value one=Value::makeObject();one.set("value",*v);one.set("label",*l);opts.push(one);if(v->string==def->string)found=true;}
   if(!found)fail("mod-settings.json: the default of "+id->string+" is not one of its options.");item.set("options",opts);item.set("default",*def);}
  else if(t=="text"){
   const auto* ml=c.find("maxLength");const double limit=ml&&ml->isNumber()?std::clamp(ml->number,1.0,500.0):100;
   if(!def->isString()||double(def->string.size())>limit)fail("mod-settings.json: the default of "+id->string+" is too long.");item.set("maxLength",Value::make(limit));item.set("default",*def);}
  else fail("mod-settings.json: "+id->string+" has an unknown type.");
  out.push(item);}
 return out;}
// categories.json: Guys of this mod grouped into categories and ordered (game.js readZipModCategories).
Value normalizeCategories(const Value& raw,const std::string& modId){
 const auto* fmt=raw.find("format");const auto* ver=raw.find("version");const auto* mid=raw.find("modId");
 if(!raw.isObject()||!fmt||!fmt->isString()||fmt->string!="guy-fights.categories"||!ver||!ver->isNumber()||ver->number!=1||!mid||!mid->isString()||mid->string!=modId)fail("categories.json: the identity does not match this mod.");
 auto label=[](const Value& x){if(!x.isString()||x.string.empty()||x.string.size()>80)return false;for(unsigned char c:x.string)if(c<32||c==127)return false;return true;};
 const auto* cats=raw.find("categories");const auto* moves=raw.find("moves");const auto* order=raw.find("order");
 if(!cats||!cats->isArray()||cats->array.size()>64||!moves||!moves->isArray()||moves->array.size()>256)fail("categories.json: categories and moves are invalid.");
 std::set<std::string> names;for(const auto& c:cats->array){if(!label(c)||!names.insert(c.string).second)fail("categories.json: a category name is invalid or repeated.");}
 Value outMoves=Value::makeArray();std::set<std::string> guys;for(const auto& mv:moves->array){const auto* g=mv.find("guy");const auto* c=mv.find("category");if(!g||!c||!label(*g)||!label(*c)||!names.count(c->string)||!guys.insert(g->string).second)fail("categories.json: a move is invalid.");Value one=Value::makeObject();one.set("guy",*g);one.set("category",*c);outMoves.push(one);}
 Value outOrder=Value::makeArray();if(order){if(!order->isArray()||order->array.size()>256)fail("categories.json: order is invalid.");std::set<std::string> o;for(const auto& x:order->array){if(!label(x)||!o.insert(x.string).second)fail("categories.json: order has an invalid or repeated name.");outOrder.push(x);}}
 Value doc=Value::makeObject();doc.set("categories",*cats);doc.set("moves",outMoves);doc.set("order",outOrder);return doc;}
}
Converted convertModZip(const std::string& bytes){
 zip::Limits limits;limits.archive=90u*1024*1024;limits.entries=2048;limits.total=256u*1024*1024;
 const auto files=zip::read(bytes,limits);const zip::Entry* root=nullptr;for(const auto& f:files)if(f.path=="mod.json")root=&f;
 if(!root)fail("mod.json is missing at the root of the ZIP.");if(root->bytes.size()>262144)fail("mod.json exceeds 256 KiB.");
 Value m;try{m=json::parse(root->bytes);}catch(const json::ParseError&){fail("mod.json is not valid JSON.");}
 if(!m.isObject()||json::hasUnsafeKey(m))fail("mod.json uses a reserved key name.");
 const auto* fv=m.find("formatVersion");if(!fv||!fv->isNumber()||fv->number!=1)fail("mod.json: formatVersion must be 1.");
 const auto* av=m.find("apiVersion");if(av&&(!av->isNumber()||av->number!=1))fail("mod.json: apiVersion must be 1.");
 Converted out;out.id=text(m,"id",1,64,"id");if(!validId(out.id))fail("mod.json: the id must use lower-case letters, digits and single dashes.");
 out.name=text(m,"name",1,100,"name");const std::string author=text(m,"author",1,100,"author"),version=text(m,"version",1,32,"version"),description=text(m,"description",1,2000,"description");
 if(!validVersion(version))fail("mod.json: version must look like 1.2.3.");
 std::string minimum,maximum;if(const auto* c=m.find("compatibility");c&&c->isObject()){if(const auto* a=c->find("minimum");a&&a->isString())minimum=a->string;if(const auto* b=c->find("maximum");b&&b->isString())maximum=b->string;}
 if(!minimum.empty()&&!validVersion(minimum))fail("mod.json: compatibility.minimum is not a version.");if(!maximum.empty()&&!validVersion(maximum,true))fail("mod.json: compatibility.maximum is not a version.");
 Value tags=Value::makeArray();if(const auto* t=m.find("tags")){if(!t->isArray()||t->array.size()>20)fail("mod.json: tags must be a list of up to 20.");for(const auto& x:t->array){if(!x.isString()||x.string.empty()||x.string.size()>40)fail("mod.json: a tag is invalid.");tags.push(x);}}
 const Value* changes=m.find("changes");if(changes&&!changes->isObject())fail("mod.json: changes must be an object.");
 const Value* package=m.find("package");if(package&&(!package->isObject()||!package->find("formatVersion")||!package->find("formatVersion")->isNumber()||package->find("formatVersion")->number!=1))fail("mod.json: package.formatVersion must be 1.");
 Value guysOut=Value::makeArray();std::size_t expanded=0;bool secret=false;Value themes=Value::makeArray(),music=Value::makeObject();
 if(package){
  if(const auto* r=package->find("requiresSecret");r&&r->isBool())secret=r->boolean;
  if(const auto* g=package->find("guys")){if(!g->isArray()||g->array.size()>128)fail("mod.json: package.guys must list up to 128 Guys.");int index=0;for(const auto& p:g->array){if(!p.isString())fail("mod.json: package.guys needs paths.");
    auto inner=nested(files,p.string,"manifest.json",expanded);Converted one;try{one=convertEntries(std::move(inner),"guy"+std::to_string(++index)+"/");}catch(const std::exception& e){fail(p.string+": "+e.what());}
    if(const auto* gs=one.manifest.find("guys");gs&&gs->isArray())for(const auto& guy:gs->array)guysOut.push(guy);
    for(auto& f:one.files)out.files.push_back(std::move(f));for(const auto& w:one.warnings)out.warnings.push_back(one.name+": "+w);}}
  if(const auto* t=package->find("themes")){if(!t->isArray()||t->array.size()>24)fail("mod.json: package.themes must list up to 24 themes.");int index=0;for(const auto& p:t->array){if(!p.isString())fail("mod.json: package.themes needs paths.");auto inner=nested(files,p.string,"theme.json",expanded);const zip::Entry* theme=nullptr;for(const auto& f:inner)if(f.path=="theme.json")theme=&f;if(!theme)fail("Missing theme.json: "+p.string);
    try{json::parse(theme->bytes);}catch(const json::ParseError&){fail("theme.json is not valid JSON: "+p.string);}
    ++index;const std::string dir="themes/"+std::to_string(index)+"/";for(auto& f:inner)out.files.push_back({dir+f.path,f.bytes});Value e=Value::makeObject();e.set("path",Value::make(dir+"theme.json"));themes.push(e);}
   if(!themes.array.empty())out.warnings.push_back("This pack has "+std::to_string(themes.array.size())+" theme(s). Use theme on the Mods screen applies its colors; theme images are not drawn.");}
  if(const auto* mu=package->find("music")){if(!mu->isObject())fail("mod.json: package.music must be an object.");for(const char* slot:{"menu","fight"})if(const auto* p=mu->find(slot)){if(!p->isString()||!zip::safePath(p->string))fail("mod.json: package.music has an unsafe path.");const zip::Entry* f=nullptr;for(const auto& x:files)if(x.path==p->string)f=&x;if(!f)fail("mod.json names a missing file: "+p->string);const auto dot=p->string.rfind('.');std::string ext=dot==std::string::npos?"":p->string.substr(dot);for(auto& c:ext)c=char(std::tolower((unsigned char)c));if(ext!=".mp3"&&ext!=".ogg"&&ext!=".wav"&&ext!=".flac")fail(std::string("Use an audio file for ")+slot+" music.");const std::string target=std::string("music/")+slot+ext;out.files.push_back({target,f->bytes});music.set(slot,Value::make(target));}
   if(!music.object.empty())out.warnings.push_back("This pack's music is added to the Music Player library when the pack is imported.");}}
 Value settingsOut=Value::makeArray(),categoriesOut;
 for(const char* sidecar:{"skins.json","mod-settings.json","categories.json"})for(const auto& f:files)if(f.path==sidecar){
  if(f.bytes.size()>262144)fail(std::string(sidecar)+" exceeds 256 KiB.");Value raw;try{raw=json::parse(f.bytes);}catch(const json::ParseError&){fail(std::string(sidecar)+" is not valid JSON.");}
  out.files.push_back({sidecar,f.bytes});const std::string name=sidecar;
  if(name=="mod-settings.json"){settingsOut=normalizeSettings(raw,out.id);if(!settingsOut.array.empty())out.warnings.push_back("mod-settings.json: the settings are listed under the mod and saved. This build has no scripts to read them, so they change nothing in play.");}
  else if(name=="categories.json"){categoriesOut=normalizeCategories(raw,out.id);out.warnings.push_back("categories.json: its Guys are ordered inside their category in the Guy list.");}
  else out.warnings.push_back("skins.json is kept with the mod; this build does not use it yet.");}
 // Changes: only Guy stat changes are applied. The rest is validated as data and kept.
 if(changes){if(changes->find("zones"))out.warnings.push_back("changes.zones: only the strength and color of a zone type are used, as the defaults for new zones.");for(const char* key:{"matchSettings","projectiles"})if(changes->find(key))out.warnings.push_back(std::string("changes.")+key+" is kept with the mod; this build has nothing to apply it to.");}
 Value doc=Value::makeObject();doc.set("format",Value::make("guy-fights-mod/2"));doc.set("id",Value::make(out.id));doc.set("name",Value::make(out.name));doc.set("author",Value::make(author));doc.set("version",Value::make(version));doc.set("description",Value::make(description));
 Value compat=Value::makeObject();compat.set("minimum",Value::make(minimum));compat.set("maximum",Value::make(maximum));doc.set("compatibility",compat);doc.set("tags",tags);doc.set("builtIn",Value::make(false));doc.set("source",Value::make("zip"));doc.set("requiresSecret",Value::make(secret));
 doc.set("guys",guysOut);if(!settingsOut.array.empty())doc.set("settings",settingsOut);if(categoriesOut.isObject())doc.set("categories",categoriesOut);if(changes)doc.set("changes",*changes);if(!themes.array.empty())doc.set("themes",themes);if(!music.object.empty())doc.set("music",music);
 Value notes=Value::makeArray();for(const auto& w:out.warnings)notes.push(Value::make(w));doc.set("conversionNotes",notes);out.manifest=doc;return out;}
Converted convertArchive(const std::string& bytes){
 zip::Limits limits;limits.archive=90u*1024*1024;limits.entries=2048;limits.total=256u*1024*1024;const auto files=zip::read(bytes,limits);
 for(const auto& f:files)if(f.path=="mod.json")return convertModZip(bytes);
 if(bytes.size()>32u*1024*1024)fail("Choose a .pak smaller than 32 MB.");return convertEntries(files,"");}
}
