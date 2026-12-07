#include "Mods/Pak.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <set>
#include <stdexcept>
namespace gf::mods {
namespace {
using json::Value;
[[noreturn]] void fail(const std::string& m){throw std::runtime_error(m);}
std::string numberText(double v){char b[32];std::snprintf(b,sizeof b,"%g",v);return b;}
double checked(const Value* v,double fallback,double lo,double hi,const std::string& label){
 if(!v)return fallback;if(!v->isNumber()||v->number<lo||v->number>hi)fail(label+" must be a number from "+numberText(lo)+" to "+numberText(hi)+".");return v->number;}
std::string lower(std::string s){std::transform(s.begin(),s.end(),s.begin(),[](unsigned char c){return char(std::tolower(c));});return s;}
std::string extension(const std::string& path){const auto dot=path.rfind('.');return dot==std::string::npos?"":lower(path.substr(dot));}
std::string base(const std::string& path){const auto slash=path.rfind('/');return slash==std::string::npos?path:path.substr(slash+1);}
std::string cleanName(const std::string& file){std::string out;for(unsigned char c:file){if(std::isalnum(c)||c=='.'||c=='-'||c=='_')out+=char(std::tolower(c));else out+='-';}return out.empty()?"file":out;}
bool png(const std::string& b){return b.size()>8&&b.compare(0,8,"\x89PNG\r\n\x1a\n",8)==0;}
const zip::Entry* find(const std::vector<zip::Entry>& files,const std::string& path){for(const auto& f:files)if(f.path==path)return &f;return nullptr;}
const std::set<std::string> builtins={"legacy","alignment","none","normal","drunk","stationary","player","throw","angry-throw","sleep-volley","briefcase-burst","boomerang-throw","machete-throw","dealer-poker","projectile-parry","boxing-punch","magician-throw","projectile-gravity","self-heal","yawn-then-sleep","series-shooter","series-encounter","series-pack-next","series-reference"};
// Script commands the native weapon data can express (Script API 2 to 4).
const std::set<std::string> translatable={"projectile","consumeAttack","attackState"};
std::set<std::string> commandsIn(const std::string& source){
 std::set<std::string> out;std::size_t at=0;
 while((at=source.find("type",at))!=std::string::npos){std::size_t i=at+4;while(i<source.size()&&(source[i]==' '||source[i]=='\t'))++i;if(i<source.size()&&source[i]==':'){++i;while(i<source.size()&&(source[i]==' '||source[i]=='\t'))++i;if(i<source.size()&&(source[i]=='\''||source[i]=='"')){const char q=source[i++];const auto end=source.find(q,i);if(end!=std::string::npos&&end-i<32){const auto name=source.substr(i,end-i);if(std::all_of(name.begin(),name.end(),[](unsigned char c){return std::isalpha(c);}))out.insert(name);}}}at+=4;}
 return out;}
}
namespace {
std::string pngSquare(int size,unsigned char r,unsigned char g,unsigned char b){
 std::string raw;for(int y=0;y<size;++y){raw+='\0';for(int x=0;x<size;++x){const bool edge=x==0||y==0||x==size-1||y==size-1;raw+=char(edge?0:r);raw+=char(edge?0:g);raw+=char(edge?0:b);raw+=char(255);}}
 std::string z="\x78\x01";std::size_t at=0;while(at<raw.size()||at==0){const std::size_t n=std::min<std::size_t>(65535,raw.size()-at);const bool last=at+n>=raw.size();z+=char(last?1:0);z+=char(n&255);z+=char(n>>8);z+=char(~n&255);z+=char((~n>>8)&255);z+=raw.substr(at,n);at+=n;if(last)break;}
 unsigned a=1,s2=0;for(unsigned char c:raw){a=(a+c)%65521;s2=(s2+a)%65521;}const unsigned adler=(s2<<16)|a;for(int i=3;i>=0;--i)z+=char((adler>>(8*i))&255);
 auto be=[](std::string& o,std::uint32_t v){for(int i=3;i>=0;--i)o+=char((v>>(8*i))&255);};
 auto chunk=[&](std::string& o,const char* kind,const std::string& data){be(o,std::uint32_t(data.size()));const std::string body=std::string(kind,4)+data;o+=body;be(o,zip::crc32(body));};
 std::string out("\x89PNG\r\n\x1a\n",8);std::string header;be(header,std::uint32_t(size));be(header,std::uint32_t(size));header+=char(8);header+=char(6);header+=char(0);header+=char(0);header+=char(0);chunk(out,"IHDR",header);chunk(out,"IDAT",z);chunk(out,"IEND","");return out;}
}
std::string slug(const std::string& name){std::string out;bool dash=false;for(unsigned char c:name){if(std::isalnum(c)&&c<128){out+=char(std::tolower(c));dash=false;}else if(!dash&&!out.empty()){out+='-';dash=true;}}while(!out.empty()&&out.back()=='-')out.pop_back();return out.empty()?"guy":out.substr(0,48);}
Converted convertEntries(std::vector<zip::Entry> files,const std::string& prefix){
 const auto* manifestFile=find(files,"manifest.json");if(!manifestFile)fail("manifest.json is missing at the root of the .pak.");if(manifestFile->bytes.size()>1024*1024)fail("manifest.json is too large.");
 Value m;try{m=json::parse(manifestFile->bytes);}catch(const json::ParseError&){fail("manifest.json is not valid JSON.");}
 if(!m.isObject())fail("manifest.json must be an object.");if(json::hasUnsafeKey(m))fail("manifest.json uses a reserved key name.");
 const auto* format=m.find("format");const auto* version=m.find("version");
 if(!format||!format->isString()||format->string!="guy-fights.guy"||!version||!version->isNumber()||version->number<1||version->number>4||version->number!=std::floor(version->number))fail("Use format guy-fights.guy, version 4.");
 const auto* nameValue=m.find("name");if(!nameValue||!nameValue->isString())fail("Choose a Guy name of 1-80 characters.");
 std::string name=nameValue->string;while(!name.empty()&&std::isspace((unsigned char)name.back()))name.pop_back();while(!name.empty()&&std::isspace((unsigned char)name.front()))name.erase(name.begin());
 if(name.empty()||name=="None"||name.size()>80)fail("Choose a Guy name of 1-80 characters.");
 std::string description;if(const auto* d=m.find("description")){if(!d->isString()||d->string.size()>6000)fail("Description must be text, up to 6000 characters.");description=d->string;}
 if(const auto* da=m.find("defaultAttack"))if(!da->isNull()&&!da->isObject())fail("defaultAttack must be an object or null.");
 Value empty=Value::makeObject();
 auto section=[&](const char* key)->const Value&{const auto* v=m.find(key);if(!v)return empty;if(!v->isObject())fail(std::string(key)+" must be an object.");return *v;};
 const Value &behaviors=section("behaviors"),&hooks=section("hooks"),&assets=section("assets"),&extensions=section("extensions");section("stats");
 // Sprites.
 std::vector<std::string> spritePaths;
 if(const auto* list=m.find("sprites")){if(!list->isArray()||list->array.empty()||list->array.size()>64)fail("Use 1-64 sprites.");for(const auto& e:list->array){const auto* p=e.isString()?&e:e.find("path");if(!p||!p->isString())fail("Each sprite needs a path.");spritePaths.push_back(p->string);}}
 else{const auto* s=m.find("sprite");spritePaths.push_back(s&&s->isString()?s->string:"sprite.png");}
 {std::set<std::string> seen;for(const auto& p:spritePaths){if(!zip::safePath(p))fail("Unsafe sprite path: "+p);if(!seen.insert(p).second)fail("Sprite paths must be unique.");}}
 Converted out;out.name=name;out.id=slug(name);
 std::vector<std::string> sprites;
 for(const auto& p:spritePaths){const auto* f=find(files,p);if(!f)fail("Missing sprite: "+p);const auto ext=extension(p);if(ext!=".png"&&ext!=".gif"&&ext!=".apng")fail("Guy sprites must be PNG, GIF or APNG.");
  if(ext==".gif"){out.warnings.push_back("Sprite "+p+" is a GIF; this build draws PNG and APNG sprites only, so it was left out.");continue;}
  if(!png(f->bytes))fail("Sprite "+p+" is not a valid PNG.");const std::string target=prefix+"Sprites/"+std::to_string(sprites.size()+1)+"-"+cleanName(base(p));out.files.push_back({target,f->bytes});sprites.push_back(target);}
 if(sprites.empty())fail("None of the sprites can be drawn by this build. Use PNG sprites.");
 // Numbers.
 const double hp=checked(m.find("hp"),1000,1,1000000,"HP");
 const auto* attack=m.find("defaultAttack");const bool noAttack=attack&&attack->isNull();const double damage=noAttack?0:checked(attack?attack->find("damage"):nullptr,1,0,1000000,"Attack");
 const Value* size=m.find("size");const Value* speed=m.find("speed");
 const double width=checked(size?size->find("width"):nullptr,126.4,8,1000,"Width"),height=checked(size?size->find("height"):nullptr,162.4,8,1000,"Height");
 const double minSpeed=checked(speed?speed->find("min"):nullptr,217.5,0,5000,"Minimum speed"),maxSpeed=checked(speed?speed->find("max"):nullptr,285,0,5000,"Maximum speed");if(minSpeed>maxSpeed)fail("Minimum speed cannot exceed maximum speed.");
 std::string movement="Normal";if(const auto* v=m.find("movement")){static const std::set<std::string> kinds={"Normal","Drunk","Stationary","Custom","Player"};if(!v->isString()||!kinds.count(v->string))fail("Movement must be Normal, Drunk, Stationary, Custom or Player.");movement=v->string;}
 std::string rule="legacy";if(const auto* v=m.find("attackRule")){static const std::set<std::string> rules={"legacy","alignment","throw","none","module"};if(!v->isString()||!rules.count(v->string))fail("Unsupported attackRule.");rule=v->string;}
 // Behaviors: built-in ids are checked, modules are analysed as text and never run.
 struct ModuleUse {std::string where,path;};std::vector<ModuleUse> modules;
 auto scan=[&](const Value& group,const char* label){for(const auto& [key,ref]:group.object){if(!ref.isObject())fail(std::string(label)+" entries must be objects.");const auto* kind=ref.find("kind");if(kind&&kind->isString()&&kind->string=="builtin"){const auto* id=ref.find("id");if(!id||!id->isString()||!builtins.count(id->string))fail("Unknown built-in behavior: "+(id&&id->isString()?id->string:std::string{}));}
   if(const auto* cfg=ref.find("config"))if(!cfg->isObject())fail("Behavior config must be an object.");
   if(kind&&kind->isString()&&kind->string=="module"){const auto* path=ref.find("module");if(!path||!path->isString()||!zip::safePath(path->string)||!find(files,path->string))fail("A behavior points at a missing module.");modules.push_back({std::string(label)+"."+key,path->string});}}};
 scan(behaviors,"behaviors");scan(hooks,"hooks");
 // Weapon data from built-in behaviors, the Script API weapon declaration and module configuration.
 const Value* weapon=nullptr;if(const auto* api=extensions.find("scriptApi")){if(!api->isObject())fail("extensions.scriptApi must be an object.");weapon=api->find("weapon");}
 const Value* attackBehavior=behaviors.find("attack");const Value* attackConfig=attackBehavior?attackBehavior->find("config"):nullptr;
 auto weaponNumber=[&](const char* key,double fallback){if(weapon&&weapon->find(key)&&weapon->find(key)->isNumber())return weapon->find(key)->number;if(attackConfig&&attackConfig->find(key)&&attackConfig->find(key)->isNumber())return attackConfig->find(key)->number;return fallback;};
 std::string ability="legacy",projectile;
 if(rule=="throw")ability="throw";else if(rule=="alignment")ability="alignment";else if(rule=="none")ability="none";
 else if(rule=="module"){
  bool convertible=true;std::vector<std::string> reasons;
  for(const auto& use:modules){const auto* f=find(files,use.path);if(f->bytes.size()>256*1024)fail("A script is larger than 256 KiB: "+use.path);
   if(use.where!="behaviors.attack"){convertible=convertible&&false;reasons.push_back(use.where+" ("+use.path+")");continue;}
   const auto used=commandsIn(f->bytes);std::vector<std::string> blocked;for(const auto& c:used)if(!translatable.count(c))blocked.push_back(c);
   if(!blocked.empty()){convertible=false;std::string list;for(const auto& c:blocked)list+=(list.empty()?"":", ")+c;reasons.push_back(use.where+" ("+use.path+") uses "+list);}}
  if(modules.empty())convertible=false;
  const bool projectileWeapon=weapon&&weapon->find("kind")&&weapon->find("kind")->isString()&&weapon->find("kind")->string=="projectile";
  if(convertible&&projectileWeapon)ability="throw";
  else{ability=damage>0?"alignment":"none";std::string why;for(const auto& r:reasons)why+=(why.empty()?"":"; ")+r;if(why.empty())why="the attack script has no declared projectile weapon";out.warnings.push_back("The attack script could not be converted to data ("+why+"). The Guy uses its plain attack instead.");}}
 for(const auto& use:modules)if(use.where!="behaviors.attack")out.warnings.push_back("Script not converted: "+use.where+" ("+use.path+"). Scripts are never run.");
 if(ability=="throw"){
  std::string asset;auto pick=[&](const Value* v,const char* key){if(asset.empty()&&v&&v->isObject()){const auto* x=v->find(key);if(x&&x->isString())asset=x->string;}};
  if(attackConfig){pick(attackConfig,"bullet");pick(attackConfig,"projectile");pick(attackConfig,"asset");}pick(&assets,"bullet");pick(&assets,"projectile");
  if(asset.empty())for(const auto& [k,v]:assets.object)if(v.isString()&&extension(v.string)==".png"){asset=v.string;break;}
  const auto* f=asset.empty()?nullptr:find(files,asset);
  if(f&&png(f->bytes)){projectile=prefix+"Projectiles/"+cleanName(base(asset));out.files.push_back({projectile,f->bytes});}
  else{out.warnings.push_back("No projectile image was found, so the Guy uses its first sprite as the projectile.");projectile=sprites.front();}}
 // Other assets.
 for(const auto& [k,v]:assets.object){if(!v.isString())continue;if(!zip::safePath(v.string)||!find(files,v.string))continue;const auto ext=extension(v.string);if(ext==".wav"||ext==".ogg"||ext==".mp3"||ext==".flac"){out.files.push_back({prefix+"Sounds/"+cleanName(base(v.string)),find(files,v.string)->bytes});}}
 // Manifest.
 Value guy=Value::makeObject();guy.set("name",Value::make(name));guy.set("description",Value::make(description));guy.set("hp",Value::make(hp));guy.set("damage",Value::make(damage));
 Value sz=Value::makeObject();sz.set("width",Value::make(width));sz.set("height",Value::make(height));guy.set("size",sz);
 Value sp=Value::makeObject();sp.set("min",Value::make(minSpeed));sp.set("max",Value::make(maxSpeed));guy.set("speed",sp);
 guy.set("movement",Value::make(movement));guy.set("ability",Value::make(ability));
 if(movement=="Custom"||movement=="Player"){out.warnings.push_back("Movement "+movement+" is not available as data yet, so the Guy walks normally.");}
 if(ability=="throw"){Value w=Value::makeObject();w.set("kind",Value::make("projectile"));w.set("interval",Value::make(std::clamp(weaponNumber("interval",1),.05,60.0)));w.set("speed",Value::make(std::clamp(weaponNumber("speed",840),1.0,5000.0)));w.set("size",Value::make(std::clamp(weaponNumber("size",24),2.0,400.0)));
  Value origin=Value::makeObject();double ox=.5,oy=.5;if(weapon)if(const auto* o=weapon->find("origin"))if(o->isObject()){if(const auto* x=o->find("x");x&&x->isNumber())ox=std::clamp(x->number,0.0,1.0);if(const auto* y=o->find("y");y&&y->isNumber())oy=std::clamp(y->number,0.0,1.0);}
  origin.set("x",Value::make(ox));origin.set("y",Value::make(oy));w.set("origin",origin);guy.set("weapon",w);guy.set("projectile",Value::make(projectile));}
 Value list=Value::makeArray();for(const auto& s:sprites)list.push(Value::make(s));guy.set("sprites",list);
 Value notes=Value::makeArray();for(const auto& w:out.warnings)notes.push(Value::make(w));guy.set("conversionNotes",notes);
 Value doc=Value::makeObject();doc.set("format",Value::make("guy-fights-mod/2"));doc.set("id",Value::make(out.id));doc.set("name",Value::make(name));doc.set("builtIn",Value::make(false));doc.set("source",Value::make("pak"));
 Value guys=Value::makeArray();guys.push(guy);doc.set("guys",guys);out.manifest=doc;return out;}
Converted convertPak(const std::string& bytes){zip::Limits limits;return convertEntries(zip::read(bytes,limits),"");}
std::string exportPak(const json::Value& manifest,const std::vector<zip::Entry>& files){
 const auto* guys=manifest.find("guys");if(!guys||!guys->isArray()||guys->array.empty())throw std::runtime_error("This mod has no Guy to export.");const Value& g=guys->array.front();
 Value m=Value::makeObject();m.set("format",Value::make("guy-fights.guy"));m.set("version",Value::make(4));
 auto copy=[&](const char* key){if(const auto* v=g.find(key))m.set(key,*v);};copy("name");copy("description");copy("hp");
 Value da=Value::makeObject();if(const auto* d=g.find("damage"))da.set("damage",*d);m.set("defaultAttack",da);copy("size");copy("speed");copy("movement");
 const auto* ability=g.find("ability");const std::string a=ability&&ability->isString()?ability->string:"legacy";m.set("attackRule",Value::make(a=="throw"||a=="alignment"||a=="none"?a:"legacy"));
 std::vector<zip::Entry> out;const auto* sprites=g.find("sprites");Value spriteList=Value::makeArray();
 if(sprites&&sprites->isArray())for(const auto& s:sprites->array){if(!s.isString())continue;for(const auto& f:files)if(f.path==s.string){out.push_back({s.string,f.bytes});Value e=Value::makeObject();e.set("path",Value::make(s.string));spriteList.push(e);}}
 if(spriteList.array.empty())throw std::runtime_error("This mod has no sprites to export.");m.set("sprites",spriteList);m.set("sprite",*spriteList.array.front().find("path"));
 if(a=="throw"){const auto* w=g.find("weapon");const auto* projectile=g.find("projectile");Value assets=Value::makeObject();if(projectile&&projectile->isString()){for(const auto& f:files)if(f.path==projectile->string){bool already=false;for(const auto& e:out)already=already||e.path==f.path;if(!already)out.push_back({f.path,f.bytes});assets.set("bullet",*projectile);}}m.set("assets",assets);
  Value behaviors=Value::makeObject();Value attack=Value::makeObject();attack.set("kind",Value::make("builtin"));attack.set("id",Value::make("throw"));if(w)attack.set("config",*w);behaviors.set("attack",attack);m.set("behaviors",behaviors);}
 out.insert(out.begin(),zip::Entry{"manifest.json",json::dump(m,2)+"\n"});return zip::write(out);}
std::string templatePak(){
 const char* manifest=R"({
  "format": "guy-fights.guy",
  "version": 4,
  "name": "Template Guy",
  "description": "Replace this text, the sprite and the numbers, then import the file again.",
  "hp": 1000,
  "defaultAttack": { "damage": 100 },
  "movement": "Normal",
  "attackRule": "throw",
  "size": { "width": 126.4, "height": 162.4 },
  "speed": { "min": 217.5, "max": 285 },
  "sprite": "sprites/idle.png",
  "sprites": [ { "path": "sprites/idle.png" } ],
  "assets": { "bullet": "assets/shot.png" },
  "behaviors": { "attack": { "kind": "builtin", "id": "throw", "config": { "interval": 1.5, "speed": 600, "size": 24 } } }
}
)";
 return zip::write({{"manifest.json",manifest},{"sprites/idle.png",pngSquare(64,80,140,220)},{"assets/shot.png",pngSquare(24,230,180,40)}});}
const char* manualText(){return R"(# Guy Fights - Making and Importing Guys

This is the native game's guide. Mods are `.zip` files. A mod ZIP has a `mod.json` at its root (`formatVersion` 1, `id`, `name`, `author`, `version`, `description`) and a `package.guys` list that names a folder with a Guy's `manifest.json` (or a nested archive of one Guy). A Guy is a `manifest.json`, PNG sprites and optional sounds. Themes, music, `mod-settings.json`, `categories.json` and `changes` (Guy stats, zone defaults, round duration, Drunk Guy's bottle) are optional parts of the same ZIP.

The template you can download here is already a mod ZIP: change the files inside it and import it again.

## What happens when you import a mod
A single-Guy `.pak` from 0.7.1 still imports: the game wraps it into a mod `.zip` for you, and from then on the mod is a `.zip` (Export .zip saves it).
The game checks the file (size, paths, format `guy-fights.guy` versions 1 to 4, reserved key names) and converts it to plain data in your mods folder.
**No JavaScript is ever run.** Script modules are read as text only:

- A Script API attack that only fires projectiles (`projectile`, `consumeAttack`, `attackState` commands) and declares a projectile weapon in `extensions.scriptApi.weapon` becomes weapon data (interval, speed, size, origin).
- Any other command (`dash`, `teleport`, `damage`, `heal`, `sleep`, `overlay`, `sound`, `sprite`, `velocity`), any movement or hook script, and any module that cannot be matched is listed by name in the Mods screen, and the Guy uses its plain attack instead.

## The manifest
- `name` (1 to 80 characters), `description`, `hp` (1 to 1,000,000), `defaultAttack.damage` (0 to 1,000,000).
- `size.width` / `size.height` (8 to 1000), `speed.min` / `speed.max` (0 to 5000).
- `movement`: Normal, Drunk or Stationary. Custom and Player movement are not available as data yet.
- `attackRule`: `alignment` (hurts on contact), `throw` (fires projectiles), `legacy` or `none`.
- `sprites`: 1 to 64 PNG or APNG files, each a different path. GIF files are left out.
- For `throw`, `behaviors.attack.config` (or `extensions.scriptApi.weapon`) sets `interval`, `speed`, `size` and `origin`, and `assets.bullet` names the projectile image.

## Using it
1. Open Mods from the title screen and choose Import .zip.
2. Enable or disable the mod, export it again as a .zip, or uninstall it.
3. A new Guy appears under Mod Guys in the Guy picker.
)";}

// ---- Mods are .zip files. A single-Guy .pak (the 0.7.1 format) is wrapped into a mod ZIP when it is imported or exported.
namespace {
bool versionLike(const std::string& v){int parts=0;std::size_t i=0;while(i<=v.size()){const auto dot=v.find('.',i);const auto part=v.substr(i,dot==std::string::npos?std::string::npos:dot-i);if(part.empty()||part.size()>6)return false;for(unsigned char c:part)if(c<'0'||c>'9')return false;++parts;if(dot==std::string::npos)break;i=dot+1;}return parts==3;}
std::string textField(const json::Value* v,std::size_t high){return v&&v->isString()&&!v->string.empty()&&v->string.size()<=high?v->string:std::string();}
}
// `meta` (an installed mod's manifest) names the mod; without it the .pak's own manifest does.
std::string wrapPakAsModZip(const std::string& pakBytes,const json::Value* meta){
 zip::Limits limits;limits.archive=90u*1024*1024;limits.entries=2048;limits.total=256u*1024*1024;
 auto files=zip::read(pakBytes,limits);const zip::Entry* manifest=nullptr;for(const auto& f:files)if(f.path=="manifest.json")manifest=&f;
 if(!manifest)throw std::runtime_error("manifest.json is missing at the root of the .pak.");
 json::Value m;try{m=json::parse(manifest->bytes);}catch(const json::ParseError&){throw std::runtime_error("manifest.json is not valid JSON.");}
 if(!m.isObject())throw std::runtime_error("manifest.json is not valid JSON.");
 auto pick=[&](const char* key,std::size_t high){std::string out=meta?textField(meta->find(key),high):std::string();return out.empty()?textField(m.find(key),high):out;};
 std::string name=pick("name",100);if(name.empty())name="Custom Guy";std::string id=meta?textField(meta->find("id"),64):std::string();if(id.empty())id=slug(name);if(id.empty()||id.size()>64)id="custom-guy";
 std::string author=pick("author",100);if(author.empty())author="Unknown";std::string description=pick("description",2000);if(description.empty())description=name;std::string version=pick("version",32);if(!versionLike(version))version="1.0.0";
 json::Value mod=json::Value::makeObject();mod.set("formatVersion",json::Value::make(1));mod.set("apiVersion",json::Value::make(1));mod.set("id",json::Value::make(id));mod.set("name",json::Value::make(name));mod.set("author",json::Value::make(author));mod.set("version",json::Value::make(version));mod.set("description",json::Value::make(description));
 const std::string folder="guys/"+id+"/";json::Value package=json::Value::makeObject();package.set("formatVersion",json::Value::make(1));json::Value guys=json::Value::makeArray();guys.push(json::Value::make(folder+"manifest.json"));package.set("guys",guys);mod.set("package",package);
 std::vector<zip::Entry> out;out.push_back({"mod.json",json::dump(mod,2)+"\n"});for(auto& f:files)out.push_back({folder+f.path,std::move(f.bytes)});
 return zip::write(out);}
std::string exportZip(const json::Value& manifest,const std::vector<zip::Entry>& files){return wrapPakAsModZip(exportPak(manifest,files),&manifest);}
std::string templateZip(){return wrapPakAsModZip(templatePak(),nullptr);}
}
