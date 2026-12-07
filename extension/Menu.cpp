#include "Guys/PackSlots.hpp"
#include "Fight.hpp"
#include "SkinTable.hpp"
#include "Areas/LayoutEditor.hpp"
#include "Guys/Variants.hpp"
#include "Gameplay/SlotStats.hpp"
#include "Audio/SoundBank.hpp"
#include <godot_cpp/variant/packed_color_array.hpp>
#include <algorithm>
#include <cmath>
using gfbridge::text;
using gfbridge::path;
namespace {
Color rgb(std::uint32_t c){return Color(float(c>>16&255)/255.f,float(c>>8&255)/255.f,float(c&255)/255.f);}
bool guyId(int id){return id>=0&&id<int(gf::roster.size());}
}

// ---- GuyData ---------------------------------------------------------------------------------------------------------------
void GuyData::_bind_methods(){
 ClassDB::bind_static_method("GuyData",D_METHOD("guy","id"),&GuyData::guy);
 ClassDB::bind_static_method("GuyData",D_METHOD("defaults","id","balanced"),&GuyData::defaults);
 ClassDB::bind_static_method("GuyData",D_METHOD("guy_list","cactus","pack","include_hidden"),&GuyData::guy_list);
 ClassDB::bind_static_method("GuyData",D_METHOD("themes"),&GuyData::themes);
 ClassDB::bind_static_method("GuyData",D_METHOD("settings"),&GuyData::settings);
 ClassDB::bind_static_method("GuyData",D_METHOD("sounds"),&GuyData::sounds);
}
Dictionary GuyData::guy(int id){
 Dictionary out;if(!guyId(id))return out;const auto& d=gf::roster[std::size_t(id)];
 out["id"]=id;out["name"]=text(d.name);out["hp"]=d.hp;out["damage"]=d.damage;out["interval"]=d.interval;out["dummy"]=d.dummy;out["secret"]=d.secret;out["summon"]=d.summon;out["available"]=d.available;
 out["wip"]=gf::isWipGuy(id);out["mod"]=gf::isModGuy(id);out["pack"]=gf::pack::filled(id);
 if(gf::pack::isSlot(id)){const auto& a=gf::pack::art[std::size_t(id-gf::pack::firstSlot)];out["description"]=text(a.description);out["movement"]=text(a.movement);}
 else if(id<int(gf::guyCatalog.size())){out["description"]=text(gf::guyCatalog[std::size_t(id)].description);out["movement"]=text(gf::guyCatalog[std::size_t(id)].movement);}
 if(!d.frames.empty()){// The pose a Guy stands in when a fight starts, so a portrait matches the fight (Tennis Guy waits in his third frame, Camera Guy faces right).
  const std::size_t rest=std::min(id==int(gf::Guy::Tennis)?std::size_t(2):id==int(gf::Guy::Camera)?std::size_t(1):std::size_t(0),d.frames.size()-1);const auto& f=d.frames[rest];out["picture"]=text(std::string_view(gfskins::file(static_cast<gf::Guy>(id),int(rest),f.file)));out["frame"]=Rect2(float(f.left),float(f.top),float(f.width),float(f.height));}
 Array variants;for(const auto& v:gf::variantsOf(gf::Guy(id))){Dictionary item;item["name"]=text(std::string_view(v.name));item["description"]=text(std::string_view(v.description));variants.push_back(item);}out["variants"]=variants;
 return out;}
Dictionary GuyData::defaults(int id,bool balanced){
 Dictionary out;if(!guyId(id))return out;const auto guy=static_cast<gf::Guy>(id);const auto d=gf::memberDefaults(guy,balanced);out["hp"]=d.hp;out["damage"]=d.damage;out["has_attack"]=gf::hasDefaultAttack(guy);return out;}
Dictionary GuyData::sounds(){Dictionary out;for(const auto& [key,file]:gf::soundBank)out[text(key)]=text(file);return out;}
PackedInt32Array GuyData::guy_list(bool cactus,bool delta,bool include_hidden){PackedInt32Array out;for(int id:gf::GuyList{}.available(cactus,delta,include_hidden))out.push_back(id);return out;}
Array GuyData::themes(){
 Array out;for(const auto& p:gf::palettes){Dictionary item;item["id"]=text(p.id);item["label"]=text(p.label);item["dark"]=p.dark;
  const std::pair<const char*,std::uint32_t> colors[]={{"background",p.background},{"inside",p.inside},{"outline",p.outline},{"surface",p.surface},{"panel",p.panel},{"input",p.input},{"button",p.button},{"hover",p.hover},{"text",p.text},{"border",p.border},{"divider",p.divider},{"muted",p.muted},{"accent",p.accent},{"selected",p.selected},{"selectedText",p.selectedText}};
  for(const auto& [key,c]:colors)item[key]=rgb(c);out.push_back(item);}
 return out;}
Array GuyData::settings(){
 using K=gf::settings::Kind;static const char* kinds[]={"heading","help","summary","open","close","check","range","number","color","text","select","button","file"};
 Array out;for(const auto* tab:gf::settings::tabs){Array items;for(const auto& i:*tab){Dictionary d;d["kind"]=kinds[int(i.kind)];d["id"]=text(i.id);d["text"]=text(i.text);d["level"]=i.level;d["low"]=i.low;d["high"]=i.high;d["step"]=i.step;d["default"]=i.fallback;d["describe"]=text(std::string_view(gf::settings::describe(i.id)));
   if(i.kind==K::Select){Array options;for(const auto& o:i.options){Dictionary option;option["value"]=text(o.value);option["label"]=text(o.label);options.push_back(option);}d["options"]=options;}
   items.push_back(d);}out.push_back(items);}
 return out;}

// ---- GuyProfile ------------------------------------------------------------------------------------------------------------
void GuyProfile::_bind_methods(){
 ClassDB::bind_method(D_METHOD("open","folder"),&GuyProfile::open);ClassDB::bind_method(D_METHOD("save"),&GuyProfile::save);
 ClassDB::bind_method(D_METHOD("get_setting","id"),&GuyProfile::get_setting);ClassDB::bind_method(D_METHOD("is_default","id"),&GuyProfile::is_default);ClassDB::bind_method(D_METHOD("set_setting","id","value"),&GuyProfile::set_setting);ClassDB::bind_method(D_METHOD("reset_setting","id"),&GuyProfile::reset_setting);
 ClassDB::bind_method(D_METHOD("pack_unlocked"),&GuyProfile::pack_unlocked);ClassDB::bind_method(D_METHOD("cactus_unlocked"),&GuyProfile::cactus_unlocked);
 ClassDB::bind_method(D_METHOD("get_secret"),&GuyProfile::get_secret);ClassDB::bind_method(D_METHOD("set_secret","key","value"),&GuyProfile::set_secret);
 ClassDB::bind_method(D_METHOD("get_pick","team","slot"),&GuyProfile::get_pick);ClassDB::bind_method(D_METHOD("set_pick","team","slot","guy"),&GuyProfile::set_pick);
 ClassDB::bind_method(D_METHOD("get_match"),&GuyProfile::get_match);ClassDB::bind_method(D_METHOD("set_match","key","value"),&GuyProfile::set_match);
 ClassDB::bind_method(D_METHOD("get_slot","team","slot"),&GuyProfile::get_slot);ClassDB::bind_method(D_METHOD("set_slot","team","slot","key","value"),&GuyProfile::set_slot);
 ClassDB::bind_method(D_METHOD("layouts"),&GuyProfile::layouts);ClassDB::bind_method(D_METHOD("get_buttons"),&GuyProfile::get_buttons);ClassDB::bind_method(D_METHOD("set_button","which","percent"),&GuyProfile::set_button);
 ClassDB::bind_method(D_METHOD("get_variant","guy"),&GuyProfile::get_variant);ClassDB::bind_method(D_METHOD("set_variant","guy","variant"),&GuyProfile::set_variant);ClassDB::bind_method(D_METHOD("get_balanced_rules"),&GuyProfile::get_balanced_rules);
 ClassDB::bind_method(D_METHOD("get_bindings"),&GuyProfile::get_bindings);ClassDB::bind_method(D_METHOD("set_binding","row","code"),&GuyProfile::set_binding);ClassDB::bind_method(D_METHOD("reset_bindings"),&GuyProfile::reset_bindings);
}
Array GuyProfile::open(const String& where){
 folder=where;Array out;try{files.load(path(where));}catch(const std::exception& e){files={};files.note("(folder)",gfplayer::Status::Damaged,e.what());}
 // A new profile starts as the C++ game's first run does: a Guy for each side is chosen by the player.
 ui();for(const auto& r:files.reports){Dictionary item;item["file"]=text(r.file);item["status"]=gfplayer::statusName(r.status);item["detail"]=text(r.detail);out.push_back(item);}
 return out;}
PackedStringArray GuyProfile::save(){
 PackedStringArray out;if(folder.is_empty())return out;
 // A file that could not be read is the player's: it is only replaced once it has been set aside.
 try{for(const auto& r:files.reports)if(r.status==gfplayer::Status::Newer&&r.file=="native-ui-state-v1.txt")return out;
  for(const auto& r:files.reports)if(r.status==gfplayer::Status::Damaged){std::error_code ec;const auto file=path(folder)/std::filesystem::u8path(r.file);auto aside=file;aside+=".unreadable";if(std::filesystem::exists(file,ec)&&!std::filesystem::exists(aside,ec))std::filesystem::copy_file(file,aside,ec);}
  if(files.reportOf("delta-secret-v1.txt")!=gfplayer::Status::Loaded&&(files.secret.egg||files.secret.guys||files.secret.seen||files.secret.visited))files.note("delta-secret-v1.txt",gfplayer::Status::Loaded);
  for(const auto& name:files.save(path(folder)))out.push_back(text(name));}
 catch(const std::exception&){}
 return out;}
namespace {
const char* orderName(gf::GuyList::Order o){using O=gf::GuyList::Order;return o==O::Series?"series":o==O::Release?"game":o==O::Alphabetical?"alpha":"custom";}
void syncVictory(gf::files::UiState& u){u.teams.victory.enabled=u.preferences.flag("winnerFocusEnabled");u.teams.victory.duration=std::max(.1,u.preferences.get("winnerFocusDuration"));}
}
bool GuyProfile::is_default(const String& id){return ui().preferences.isDefault(text(id));}
Variant GuyProfile::get_setting(const String& id){
 if(id=="guyListOrder")return String(orderName(ui().guyList.order));
 const std::string key=text(id);const auto* item=gf::settings::find(key);if(!item)return Variant();auto& s=ui().preferences;
 using K=gf::settings::Kind;if(item->kind==K::Check)return s.flag(key);if(item->kind==K::Select)return text(s.option(key));if(item->kind==K::Text)return text(std::string_view(s.text(key)));
 return s.get(key);}
bool GuyProfile::set_setting(const String& id,const Variant& value){
 if(id=="guyListOrder"){using O=gf::GuyList::Order;for(const auto o:{O::Series,O::Release,O::Alphabetical,O::Custom})if(String(value)==orderName(o)){ui().guyList.order=o;return true;}return false;}
 if(id=="winnerFocusEnabled"||id=="winnerFocusDuration"){const bool ok=ui().preferences.set(text(id),double(value));syncVictory(ui());return ok;}
 const std::string key=text(id);const auto* item=gf::settings::find(key);if(!item)return false;auto& s=ui().preferences;using K=gf::settings::Kind;
 if(item->kind==K::Select&&value.get_type()==Variant::STRING)return s.setOption(key,text(String(value)));
 if(item->kind==K::Text)return s.setText(key,text(String(value)));
 return s.set(key,double(value));}
void GuyProfile::reset_setting(const String& id){if(id=="guyListOrder"){ui().guyList.order=gf::GuyList::Order::Series;return;}ui().preferences.reset(text(id));if(id=="winnerFocusEnabled"||id=="winnerFocusDuration")syncVictory(ui());}
bool GuyProfile::cactus_unlocked(){auto p=ui().challenges;if(files.tierProgress)for(const auto& [id,r]:files.tierProgress->completed)p.completed.emplace(id,r);return p.cactusUnlocked();}
Dictionary GuyProfile::get_secret()const{Dictionary d;d["egg"]=files.secret.egg;d["seen"]=files.secret.seen;d["visited"]=files.secret.visited;d["guys"]=files.secret.guys;return d;}
void GuyProfile::set_secret(const String& key,bool value){if(key=="egg")files.secret.egg=value;else if(key=="seen")files.secret.seen=value;else if(key=="visited")files.secret.visited=value;else if(key=="guys")files.secret.guys=value;}
int GuyProfile::get_pick(int team,int slot){if(team<0||team>=4||slot<0||slot>=10)return -1;return ui().picks[std::size_t(gf::TeamMatchSetup::sourceIndex(team,slot))];}
void GuyProfile::set_pick(int team,int slot,int guy){if(team<0||team>=4||slot<0||slot>=10||guy<-1||guy>=int(gf::roster.size()))return;ui().picks[std::size_t(gf::TeamMatchSetup::sourceIndex(team,slot))]=guy;}
Dictionary GuyProfile::get_match(){
 const auto& u=ui();const auto& t=u.teams;Dictionary d;d["teams"]=t.teamCount;PackedInt32Array counts;for(int c:t.counts)counts.push_back(c);d["counts"]=counts;d["hp_mode"]=t.hpMode;d["balanced"]=u.balanced;d["relay"]=t.participation==gf::Participation::Relay;
 d["timer"]=t.timer.enabled;d["timer_duration"]=t.timer.duration;d["timer_damage"]=t.timer.damage;d["sudden_death"]=t.timer.action==gf::TimeoutAction::SuddenDeath;d["tie_sudden"]=t.timer.percentTieSudden;d["speed"]=t.matchSpeed;d["width"]=t.outerWidth;d["height"]=t.outerHeight;d["auto_scale"]=t.autoScale;
 d["victory"]=t.victory.enabled;d["victory_duration"]=t.victory.duration;d["counterplay"]=u.balanced?u.balancedCounterplay:u.classicCounterplay;
 d["area"]=text(std::string_view(area().layout));d["area_size"]=area().size;d["area_advanced"]=area().advanced;
 Array names;for(int i=0;i<4;++i){std::string n=t.names[std::size_t(i)];if(n.empty()){const char* usual[]={"Left Team","Right Team","Third Team","Fourth Team"};n=t.teamCount>2&&i<2?(i==0?"First Team":"Second Team"):usual[i];}names.push_back(text(std::string_view(n)));}d["names"]=names;PackedColorArray colors;for(int i=0;i<4;++i)colors.push_back(rgb(t.teamColor(i)));d["colors"]=colors;
 {const int size=area().size;double real=std::clamp(size==0?1.0:size==1?1.5:size==2?2.0:area().advanced,gf::layout::scaleLow,gf::layout::scaleHigh);std::string label="Classic box";double top=gf::layout::scaleHigh;
  const std::string id=area().layout;const gf::layout::Layout* l=gf::layout::builtIn(id);std::optional<gf::layout::Layout> own;
  if(!l&&!folder.is_empty())try{for(auto& e:gf::layout::Store(path(folder)/"layouts").loadAll())if(e.layout.id==id){own=std::move(e.layout);l=&*own;break;}}catch(const std::exception&){}
  if(l&&!l->classic){label=l->name;top=std::min(top,std::max(1.0,gf::layout::largestSize(*l)));real=gf::layout::shownSize(*l,real);}
  d["area_name"]=text(std::string_view(label));d["area_real"]=real;d["area_top"]=top;}
 return d;}
bool GuyProfile::set_match(const String& name,const Variant& value){
 const std::string key=text(name);auto& u=ui();auto t=u.teams;const double n=value.get_type()==Variant::STRING?0:double(value);const bool on=n!=0;
 if(key=="teams")t.teamCount=int(n);else if(key.rfind("count",0)==0&&key.size()==6){const int team=key[5]-'0';if(team<0||team>3)return false;t.counts[std::size_t(team)]=int(n);}
 else if(key=="hp_mode")t.hpMode=on;else if(key=="balanced"){u.balanced=on;return true;}else if(key=="relay")t.participation=on?gf::Participation::Relay:gf::Participation::All;
 else if(key=="timer")t.timer.enabled=on;else if(key=="timer_duration")t.timer.duration=n;else if(key=="timer_damage")t.timer.damage=n;else if(key=="sudden_death")t.timer.action=on?gf::TimeoutAction::SuddenDeath:gf::TimeoutAction::End;else if(key=="tie_sudden")t.timer.percentTieSudden=on;
 else if(key=="speed")t.matchSpeed=n;else if(key=="width")t.outerWidth=int(n);else if(key=="height")t.outerHeight=int(n);else if(key=="auto_scale")t.autoScale=on;else if(key=="victory")t.victory.enabled=on;else if(key=="victory_duration")t.victory.duration=n;
 else if(key=="counterplay"){(u.balanced?u.balancedCounterplay:u.classicCounterplay)=on;return true;}
 else if(key.rfind("name",0)==0&&key.size()==5){const int team=key[4]-'0';if(team<0||team>3)return false;const std::string given=text(String(value).strip_edges().left(40));const char* usual[]={"Left Team","Right Team","Third Team","Fourth Team"};t.names[std::size_t(team)]=given==usual[team]?std::string{}:given;}
 else if(key.rfind("color",0)==0&&key.size()==6){const int team=key[5]-'0';if(team<0||team>3)return false;if(value.get_type()==Variant::NIL)t.colors[std::size_t(team)].reset();else t.colors[std::size_t(team)]=std::uint32_t(int64_t(value))&0xffffffu;}
 else if(key=="reset_team"){const int team=int(n);if(team<0||team>3)return false;for(int slot=0;slot<10;++slot){const auto source=std::size_t(gf::TeamMatchSetup::sourceIndex(team,slot));t.stats[source]={};t.spawns[source]={};}t.names[std::size_t(team)].clear();t.colors[std::size_t(team)].reset();}
 else if(key=="area"){const std::string id=text(String(value));if(!gf::layout::builtIn(id)&&!gf::layout::Store::validId(id))return false;area().layout=id;return true;}
 else if(key=="area_size"){if(n<0||n>3)return false;area().size=int(n);return true;}else if(key=="area_advanced"){if(n<gf::layout::scaleLow||n>gf::layout::scaleHigh)return false;area().advanced=n;return true;}
 else return false;
 if(!t.valid())return false;u.teams=t;return true;}
Dictionary GuyProfile::get_slot(int team,int slot){
 Dictionary d;if(team<0||team>=4||slot<0||slot>=10)return d;const auto& s=ui().teams.stats[std::size_t(gf::TeamMatchSetup::sourceIndex(team,slot))];
 d["type"]=int(s.guyType);d["ai_level"]=s.aiLevel;d["smart"]=s.smartAi;d["difficulty"]=s.difficulty;d["stationary"]=s.stationary;d["device"]=s.device;d["controller"]=s.controllerIndex;d["pad_layout"]=s.controllerLayout;d["arrow_keys"]=s.arrowKeys;d["zxc_keys"]=s.zxcKeys;d["auto_aim"]=s.autoAim;d["auto_move"]=s.autoMove;d["attack_indicator"]=s.attackIndicator;
 d["hp"]=s.hp?Variant(*s.hp):Variant();d["damage"]=s.damage?Variant(*s.damage):Variant();d["speed"]=s.speed?Variant(*s.speed):Variant();d["size"]=s.sizePercent;d["no_cooldown"]=s.cooldownDisabled;
 return d;}
bool GuyProfile::set_slot(int team,int slot,const String& name,const Variant& value){
 if(team<0||team>=4||slot<0||slot>=10)return false;auto& u=ui();auto t=u.teams;auto& s=t.stats[std::size_t(gf::TeamMatchSetup::sourceIndex(team,slot))];const std::string key=text(name);const bool none=value.get_type()==Variant::NIL;const double n=none?0:double(value);const bool on=n!=0;
 if(key=="type")s.guyType=static_cast<gf::GuyType>(std::clamp(int(n),0,3));else if(key=="ai_level")s.aiLevel=std::clamp(int(n),1,3);else if(key=="smart")s.smartAi=on;else if(key=="difficulty")s.difficulty=std::clamp(int(n),1,4);else if(key=="stationary")s.stationary=on;
 else if(key=="device")s.device=std::clamp(int(n),0,5);else if(key=="controller")s.controllerIndex=std::clamp(int(n),0,15);else if(key=="pad_layout")s.controllerLayout=std::clamp(int(n),0,2);else if(key=="arrow_keys")s.arrowKeys=on;else if(key=="zxc_keys")s.zxcKeys=on;else if(key=="auto_aim")s.autoAim=on;else if(key=="auto_move")s.autoMove=on;else if(key=="attack_indicator")s.attackIndicator=on;
 else if(key=="hp"){if(none)s.hp.reset();else s.hp=n;}else if(key=="damage"){if(none)s.damage.reset();else s.damage=n;}else if(key=="speed"){if(none)s.speed.reset();else s.speed=n;}else if(key=="size")s.sizePercent=n;else if(key=="no_cooldown")s.cooldownDisabled=on;else return false;
 if(!t.valid())return false;u.teams=t;return true;}
Dictionary GuyProfile::get_buttons(){
 const gf::files::ButtonPositions at=files.buttons?*files.buttons:gf::files::ButtonPositions{{100,0},{100,100}};
 Dictionary d;d["pause"]=Vector2(float(at.pause.x),float(at.pause.y));d["reset"]=Vector2(float(at.reset.x),float(at.reset.y));return d;}
void GuyProfile::set_button(const String& which,Vector2 percent){
 if(!files.buttons)files.buttons=gf::files::ButtonPositions{{100,0},{100,100}};const gf::Vec2 p{std::clamp(double(percent.x),0.0,100.0),std::clamp(double(percent.y),0.0,100.0)};
 if(which=="pause")files.buttons->pause=p;else if(which=="reset")files.buttons->reset=p;}
int GuyProfile::get_variant(int guy){if(!files.variants)return 0;const auto it=files.variants->find(guy);return it==files.variants->end()?0:it->second;}
void GuyProfile::set_variant(int guy,int variant){if(!guyId(guy)||variant<0||variant>int(gf::variantsOf(gf::Guy(guy)).size()))return;if(!files.variants)files.variants.emplace();if(variant==0)files.variants->erase(guy);else (*files.variants)[guy]=variant;}
// The built-in layouts and the player's own, each with the colors of its tiles for a preview (transparent: floor).
Array GuyProfile::layouts(){
 Array out;for(const auto& l:gf::layout::builtIns())out.push_back(layoutDictionary(l,false,false));
 if(!folder.is_empty())try{for(const auto& e:gf::layout::Store(path(folder)/"layouts").loadAll())out.push_back(layoutDictionary(e.layout,true,!e.issues.empty()));}catch(const std::exception&){}
 return out;}
Dictionary GuyProfile::get_bindings(){
 if(!files.bindings)files.bindings.emplace();Dictionary d;PackedInt32Array values;for(const auto& f:gf::files::bindingFields(*files.bindings))values.push_back(*f.field);d["values"]=values;d["mouse_base"]=gf::mouseBase;return d;}
bool GuyProfile::set_binding(int row,int code){
 if(!files.bindings)files.bindings.emplace();auto rows=gf::files::bindingFields(*files.bindings);if(row<0||row>=int(rows.size())||code<rows[std::size_t(row)].low||code>rows[std::size_t(row)].high)return false;*rows[std::size_t(row)].field=code;return true;}
void GuyProfile::reset_bindings(){files.bindings.emplace();}
// Frontend::applyRoster and simAreaSync of the C++ game, without the screens.
gf::TeamMatchSetup GuyProfile::simulation_setup(){
 auto& u=ui();gf::TeamMatchSetup setup=u.teams;
 for(int team=0;team<4;++team)for(int slot=0;slot<10;++slot){const int source=gf::TeamMatchSetup::sourceIndex(team,slot),pick=u.picks[std::size_t(source)];
  const bool usable=pick>=0&&pick<int(gf::roster.size())&&gf::roster[std::size_t(pick)].available;setup.slots[std::size_t(team)][std::size_t(slot)]=usable?std::optional(static_cast<gf::Guy>(pick)):std::nullopt;}
 const std::string id=area().layout;const gf::layout::Layout* l=gf::layout::builtIn(id);std::optional<gf::layout::Layout> own;
 if(!l&&!folder.is_empty())try{for(auto& e:gf::layout::Store(path(folder)/"layouts").loadAll())if(e.layout.id==id){own=std::move(e.layout);l=&*own;break;}}catch(const std::exception&){}
 if(l&&l->classic)l=nullptr;
 int guys=0;for(int team=0;team<setup.teamCount;++team){int inTeam=0;for(int slot=0;slot<setup.counts[std::size_t(team)];++slot)if(setup.slots[std::size_t(team)][std::size_t(slot)])++inTeam;guys+=setup.hpMode&&setup.participation==gf::Participation::Relay?std::min(inTeam,1):inTeam;}
 const int size=area().size;const double asked=std::clamp(size==0?1.0:size==1?1.5:size==2?2.0:area().advanced,gf::layout::scaleLow,gf::layout::scaleHigh);
 if(l){const auto drawn=gf::layout::sized(*l,asked);if(gf::layout::valid(*l)&&gf::layout::capacity(*l)>=std::max(1,guys)){setup.areaScale=drawn.scale;setup.setLayout(drawn.layout);}else{setup.areaScale=asked;setup.layout.reset();}}
 else{setup.areaScale=asked;setup.layout.reset();}
 return setup;}

// ---- GuyInput --------------------------------------------------------------------------------------------------------------
void GuyInput::_bind_methods(){ClassDB::bind_static_method("GuyInput",D_METHOD("sample","profile","config","keys","mouse_buttons","pointer","pads","last_device","from","touch"),&GuyInput::sample,DEFVAL(Dictionary()));}
Dictionary GuyInput::sample(const Ref<GuyProfile>& profile,const Dictionary& config,const PackedInt32Array& keys,int mouse_buttons,const Variant& pointer,const Array& pads,int last_device,Vector2 from,const Dictionary& touch){
 gf::PlayerConfig c;c.device=static_cast<gf::Device>(std::clamp(int(config.get("device",0)),0,5));c.controllerIndex=int(config.get("controller",0));c.layout=static_cast<gf::PadLayout>(std::clamp(int(config.get("pad_layout",0)),0,2));c.arrowKeys=bool(config.get("arrow_keys",false));c.zxcKeys=bool(config.get("zxc_keys",false));c.sharedKeyboard=bool(config.get("shared_keyboard",false));
 gf::InputSnapshot s;for(int i=0;i<keys.size();++i){const int k=keys[i];if(k>=0&&k<512)s.keys[std::size_t(k)]=true;}for(int i=0;i<3;++i)s.mouse[std::size_t(i)]=(mouse_buttons>>i&1)!=0;
 if(pointer.get_type()==Variant::VECTOR2){const Vector2 p=pointer;s.pointer=gf::Vec2{p.x,p.y};}
 for(int i=0;i<pads.size();++i){const Dictionary d=pads[i];gf::PadState p;p.index=i;const PackedInt32Array held=d.get("buttons",PackedInt32Array());for(int b=0;b<held.size();++b)if(held[b]>=0&&held[b]<17)p.buttons[std::size_t(held[b])]=true;const Vector2 l=d.get("left",Vector2()),r=d.get("right",Vector2()),t=d.get("triggers",Vector2());p.leftX=l.x;p.leftY=l.y;p.rightX=r.x;p.rightY=r.y;p.leftTrigger=t.x;p.rightTrigger=t.y;s.pads.push_back(p);}
 s.lastDevice=static_cast<gf::Device>(std::clamp(last_device,0,5));
 if(!touch.is_empty()){auto& t=s.touch;t.joystick=bool(touch.get("joystick",false));const Vector2 m=touch.get("move",Vector2());t.move={m.x,m.y};t.attack=bool(touch.get("attack",false));t.special1=bool(touch.get("special1",false));t.special2=bool(touch.get("special2",false));const int lanes=int(touch.get("lanes",0));for(int i=0;i<5;++i)t.lanes[std::size_t(i)]=(lanes>>i&1)!=0;
  if(bool(touch.get("virtual",false)))c.virtualControls=true;}
 gf::Bindings bindings;double dead=.18;if(profile.is_valid()){if(profile->files.bindings)bindings=*profile->files.bindings;dead=profile->ui().preferences.get("controllerDeadzone")/100.0;if(dead<=0||dead>=1)dead=.18;}
 const auto f=gf::samplePlayer(c,bindings,s,{from.x,from.y},dead);
 Dictionary out;out["move"]=Vector2(float(f.movement.x),float(f.movement.y));out["move_x"]=f.movement.x;out["move_y"]=f.movement.y;out["aim_x"]=f.aim.x;out["aim_y"]=f.aim.y;out["aimed"]=f.aimed;
 int buttons=int(f.attack)|int(f.secondary)<<1|int(f.tertiary)<<2|int(f.aimed)<<3;for(int i=0;i<5;++i)buttons|=int(f.lanes[std::size_t(i)])<<(4+i);out["buttons"]=buttons;
 return out;}
