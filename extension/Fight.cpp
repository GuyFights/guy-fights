#include "Fight.hpp"
#include "Areas/LayoutEditor.hpp"
#include <godot_cpp/variant/packed_color_array.hpp>
#include <algorithm>
using gfbridge::text;
using gfbridge::path;
namespace {
bool slotId(int slot){return slot>=0&&slot<gf::fight::slotCount;}
gf::devices::Choice choiceOf(const gf::fight::Device& d){
 using gf::devices::Kind;gf::devices::Choice c;
 switch(d.device){case 1:c={Kind::Keyboard,-1,d.arrowKeys?1:0};break;case 2:c={Kind::Mouse,-1,-1};break;case 3:c={Kind::KeyboardMouse,-1,d.arrowKeys?1:0};break;case 4:c={Kind::Controller,d.controller,-1};break;case 5:c={Kind::Touch,-1,-1};break;default:break;}return c;}
// toFight of the C++ game's JoinFlow.cpp.
gf::fight::Device fightDevice(const gf::devices::Choice& c){
 using gf::devices::Kind;gf::fight::Device d;
 switch(c.kind){case Kind::Keyboard:d.device=1;d.arrowKeys=d.zxcKeys=c.scheme==1;break;case Kind::Mouse:d.device=2;break;case Kind::Controller:d.device=4;d.controller=std::max(0,c.pad);break;case Kind::Touch:d.device=5;break;case Kind::KeyboardMouse:d.device=3;d.arrowKeys=d.zxcKeys=c.scheme==1;break;default:break;}return d;}
}

Dictionary deviceDictionary(const gf::fight::Device& d){
 Dictionary out;out["device"]=d.device;out["controller"]=d.controller;out["arrow_keys"]=d.arrowKeys;out["zxc_keys"]=d.zxcKeys;out["label"]=text(d.label());const auto c=choiceOf(d);out["kind"]=int(c.kind);out["scheme"]=c.scheme;out["name"]=text(gf::devices::name(c));return out;}
gf::fight::Device deviceFrom(const Dictionary& d){
 gf::fight::Device out;out.device=std::clamp(int(d.get("device",0)),0,5);out.controller=std::clamp(int(d.get("controller",0)),0,15);out.arrowKeys=bool(d.get("arrow_keys",false));out.zxcKeys=bool(d.get("zxc_keys",false));return out;}
Dictionary layoutDictionary(const gf::layout::Layout& l,bool own,bool issues){
 Dictionary d;d["id"]=text(std::string_view(l.id));d["name"]=text(std::string_view(l.name));d["capacity"]=gf::layout::capacity(l);d["classic"]=l.classic;d["own"]=own;d["issues"]=issues;d["width"]=l.width;d["height"]=l.height;d["hench_spawn_count"]=int(l.henchSpawns.size());
 PackedColorArray tiles;if(l.width>0&&l.height>0&&l.tiles.size()==std::size_t(l.width)*std::size_t(l.height))for(int y=0;y<l.height;++y)for(int x=0;x<l.width;++x){Color c(0,0,0,0);std::uint32_t rgb=0;
   if(gf::layout::solidTile(l.tile(x,y))){rgb=0x59616d;c.a=1;}else if(const int z=l.zone(x,y);z>0&&z<=gf::layout::zoneKinds){rgb=gf::terrain::defaultColor(gf::layout::zoneType(z));c.a=190.f/255.f;}
   c.r=float(rgb>>16&255)/255.f;c.g=float(rgb>>8&255)/255.f;c.b=float(rgb&255)/255.f;tiles.push_back(c);}d["tiles"]=tiles;
 Array spawns;for(const auto& s:l.spawns){if(!l.inside(s.x,s.y))continue;Dictionary item;item["x"]=s.x;item["y"]=s.y;item["team"]=s.team;spawns.push_back(item);}d["spawns"]=spawns;
 Array hench;for(const auto& h:l.henchSpawns){if(!l.inside(h.x,h.y))continue;hench.push_back(Vector2i(h.x,h.y));}d["hench_spawns"]=hench;
 return d;}

// ---- GuyFightSetup ---------------------------------------------------------------------------------------------------------
void GuyFightSetup::_bind_methods(){
 ClassDB::bind_method(D_METHOD("open","profile","coop"),&GuyFightSetup::open);ClassDB::bind_method(D_METHOD("info"),&GuyFightSetup::info);
 ClassDB::bind_method(D_METHOD("join","device"),&GuyFightSetup::join);ClassDB::bind_method(D_METHOD("join_at","slot","device"),&GuyFightSetup::join_at);ClassDB::bind_method(D_METHOD("leave","slot"),&GuyFightSetup::leave);ClassDB::bind_method(D_METHOD("slot_of","device"),&GuyFightSetup::slot_of);
 ClassDB::bind_method(D_METHOD("set_computer","slot","computer"),&GuyFightSetup::set_computer);ClassDB::bind_method(D_METHOD("cycle_difficulty","slot"),&GuyFightSetup::cycle_difficulty);ClassDB::bind_method(D_METHOD("set_guy","slot","guy"),&GuyFightSetup::set_guy);
 ClassDB::bind_method(D_METHOD("swap_devices","a","b"),&GuyFightSetup::swap_devices);ClassDB::bind_method(D_METHOD("set_slot_team","slot","team"),&GuyFightSetup::set_slot_team);ClassDB::bind_method(D_METHOD("set_slot_edit","slot","edit"),&GuyFightSetup::set_slot_edit);
 ClassDB::bind_method(D_METHOD("set","key","value"),&GuyFightSetup::set);ClassDB::bind_method(D_METHOD("layout_info","id"),&GuyFightSetup::layout_info);
}
gf::fight::Setup& GuyFightSetup::setup(){
 auto& stored=coop?profile->files.henchmenSetup:profile->files.fightSetup;
 // The C++ game's starting setup (Frontend::loadFightSetup): in the Henchmen mode Computers play as Ricochet unless given a difficulty.
 if(!stored){stored.emplace();stored->coop=coop;if(coop)for(auto& slot:stored->slots)slot.difficulty=0;}
 return *stored;}
gf::layout::Layout GuyFightSetup::chosen(const std::string& id){
 if(const auto* l=gf::layout::builtIn(id))return *l;
 if(!profile->folder.is_empty())try{for(auto& e:gf::layout::Store(path(profile->folder)/"layouts").loadAll())if(e.layout.id==id)return e.layout;}catch(const std::exception&){}
 return gf::layout::builtIns().front();}
void GuyFightSetup::open(const Ref<GuyProfile>& given,bool henchmen){profile=given;coop=henchmen;if(profile.is_valid()){auto& s=setup();s.coop=coop;s.layoutId=chosen(s.layoutId).id;}}
Dictionary GuyFightSetup::info(){
 Dictionary out;if(profile.is_null())return out;const auto& s=setup();Array slots;
 for(const auto& slot:s.slots){Dictionary d;d["kind"]=int(slot.kind);d["guy"]=slot.guy?int(*slot.guy):-1;d["team"]=slot.team;d["difficulty"]=slot.difficulty;d["difficulty_name"]=text(gf::fight::difficultyName(slot.difficulty));d["device"]=deviceDictionary(slot.device);d["edited"]=slot.edited();
  const auto& e=slot.edit;d["hp"]=e.hp?Variant(*e.hp):Variant();d["damage"]=e.damage?Variant(*e.damage):Variant();d["speed"]=e.speed?Variant(*e.speed):Variant();d["size"]=e.sizePercent;d["no_cooldown"]=e.cooldownDisabled;slots.push_back(d);}
 out["slots"]=slots;out["coop"]=coop;out["teams"]=int(s.teams);out["hp_mode"]=s.hpMode;out["relay"]=s.participation==gf::Participation::Relay;out["effective_relay"]=s.effectiveParticipation()==gf::Participation::Relay;out["layout"]=text(std::string_view(s.layoutId));
 out["waves"]=s.waves;out["limit"]=s.limit;out["henchmen_ai"]=s.henchmenAi;out["henchmen_level"]=s.henchmenLevel;out["participants"]=s.participants();out["simultaneous"]=s.simultaneous();out["area_advanced"]=s.areaAdvanced;
 PackedInt32Array teams;for(int t:s.teamOf())teams.push_back(t);out["team_of"]=teams;out["guy_problem"]=text(s.guySelectProblem());PackedStringArray problems;for(const auto& p:s.problems())problems.push_back(text(p));out["problems"]=problems;
 // The line along the top of the Henchmen Guy select (Frontend::henchmenBestLine).
 if(coop){const gf::henchmen::Records records=profile->files.henchmenRecords?*profile->files.henchmenRecords:gf::henchmen::Records();std::string line=s.waves?"Best wave: ":"Most defeated: ";
  for(int p=1;p<=gf::henchmen::Data::maxPlayers;++p){const std::size_t i=std::size_t(p-1);const int time=int(s.waves?records.best[i].time:records.keep[i].time);const int count=s.waves?records.best[i].wave:records.keep[i].kills;
   const std::string clock=std::to_string(time/60)+":"+(time%60<10?"0":"")+std::to_string(time%60);const std::string value=count>0?std::to_string(count)+" ("+clock+")":std::string("-");
   line+=std::to_string(p)+(p==1?" Guy ":" Guys ")+value+(p<gf::henchmen::Data::maxPlayers?"  \xc2\xb7  ":"");}
  out["best_line"]=text(line);}
 return out;}
int GuyFightSetup::join(const Dictionary& d){return profile.is_null()?-1:setup().join(deviceFrom(d));}
bool GuyFightSetup::join_at(int slot,const Dictionary& d){return profile.is_valid()&&setup().joinAt(slot,deviceFrom(d));}
bool GuyFightSetup::leave(int slot){return profile.is_valid()&&setup().leave(slot);}
int GuyFightSetup::slot_of(const Dictionary& d){return profile.is_null()?-1:setup().slotOf(deviceFrom(d));}
bool GuyFightSetup::set_computer(int slot,bool computer){return profile.is_valid()&&setup().setComputer(slot,computer);}
// Easy, Medium, Hard, Expert, Ricochet, then round again.
void GuyFightSetup::cycle_difficulty(int slot){if(profile.is_null()||!slotId(slot))return;auto& d=setup().slots[std::size_t(slot)].difficulty;d=d==0?1:d==gf::ai::levelCount?0:d+1;}
void GuyFightSetup::set_guy(int slot,int guy){
 if(profile.is_null()||!slotId(slot))return;if(guy<0){auto& s=setup().slots[std::size_t(slot)];s.guy.reset();s.edit={};}else if(guy<int(gf::roster.size()))setup().setGuy(slot,static_cast<gf::Guy>(guy));}
bool GuyFightSetup::swap_devices(int a,int b){return profile.is_valid()&&setup().swapDevices(a,b);}
void GuyFightSetup::set_slot_team(int slot,int team){if(profile.is_valid()&&slotId(slot))setup().slots[std::size_t(slot)].team=std::clamp(team,0,3);}
void GuyFightSetup::set_slot_edit(int slot,const Dictionary& d){
 if(profile.is_null()||!slotId(slot))return;auto& e=setup().slots[std::size_t(slot)].edit;e={};auto number=[&](const char* key)->std::optional<double>{const Variant v=d.get(key,Variant());if(v.get_type()==Variant::NIL)return std::nullopt;return double(v);};
 e.hp=number("hp");e.damage=number("damage");e.speed=number("speed");e.sizePercent=double(d.get("size",100.0));e.cooldownDisabled=bool(d.get("no_cooldown",false));}
void GuyFightSetup::set(const String& name,const Variant& value){
 if(profile.is_null())return;auto& s=setup();const std::string key=text(name);const int n=value.get_type()==Variant::STRING?0:int(double(value));
 if(key=="teams")s.teams=static_cast<gf::fight::Teams>(std::clamp(n,0,2));else if(key=="hp_mode")s.hpMode=n!=0;else if(key=="relay")s.participation=n!=0?gf::Participation::Relay:gf::Participation::All;
 else if(key=="layout")s.layoutId=text(String(value));else if(key=="area_size")s.areaSize=static_cast<gf::fight::AreaSize>(std::clamp(n,0,4));else if(key=="area_advanced")s.areaAdvanced=std::clamp(double(value),gf::layout::scaleLow,gf::layout::scaleHigh);
 else if(key=="waves")s.waves=n!=0;else if(key=="limit")s.limit=std::clamp(n,0,gf::henchmen::Data::limitMax);else if(key=="henchmen_ai")s.henchmenAi=n!=0;else if(key=="henchmen_level")s.henchmenLevel=std::clamp(n,1,4);}
Dictionary GuyFightSetup::layout_info(const String& id){
 Dictionary out;if(profile.is_null())return out;const auto& s=setup();const auto l=chosen(text(id));const double scale=s.scaleFor(&l);const auto outer=s.outerFor(&l);
 out=layoutDictionary(l,l.source==gf::layout::Source::Player,false);const auto found=gf::layout::check(l);const bool valid=gf::layout::valid(l);out["valid"]=valid;out["problems"]=valid?String():text(gf::layout::describe(found));
 out["size_choice"]=int(s.sizeFor(&l));out["scale"]=scale;out["area_width"]=outer.first-42;out["area_height"]=outer.second-42;out["largest"]=std::max(1.0,gf::layout::largestSize(l));
 out["sized"]=layoutDictionary(gf::layout::sized(l,scale).layout,false,false);return out;}

// ---- GuyJoin ---------------------------------------------------------------------------------------------------------------
void GuyJoin::_bind_methods(){
 ClassDB::bind_method(D_METHOD("open","slot","setup","pads"),&GuyJoin::open);ClassDB::bind_method(D_METHOD("open_alone","profile","pads"),&GuyJoin::open_alone);ClassDB::bind_method(D_METHOD("set_pads","pads"),&GuyJoin::set_pads);ClassDB::bind_method(D_METHOD("cancel"),&GuyJoin::cancel);ClassDB::bind_method(D_METHOD("feed","signal"),&GuyJoin::feed);ClassDB::bind_method(D_METHOD("info"),&GuyJoin::info);
}
void GuyJoin::open(int slot,const Ref<GuyFightSetup>& setup,int pads){
 gf::Bindings bindings;if(setup.is_valid()&&setup->profile.is_valid()&&setup->profile->files.bindings)bindings=*setup->profile->files.bindings;
 Ref<GuyFightSetup> kept=setup;
 prompt.open(slot,[kept](const gf::devices::Choice& c)mutable{return kept.is_valid()&&kept->profile.is_valid()?kept->setup().slotOf(fightDevice(c)):-1;},bindings,pads);}
void GuyJoin::open_alone(const Ref<GuyProfile>& profile,int pads){
 gf::Bindings bindings;if(profile.is_valid()&&profile->files.bindings)bindings=*profile->files.bindings;
 prompt.open(0,[](const gf::devices::Choice&){return -1;},bindings,pads);}
// signal: {kind 1 keyboard, 2 mouse, 3 controller, 4 touch, 0 unknown; pad, key (SDL scancode), confirm, back, dx, tile}
bool GuyJoin::feed(const Dictionary& d){
 gf::devices::Signal s;s.kind=static_cast<gf::devices::Kind>(std::clamp(int(d.get("kind",0)),0,4));s.pad=int(d.get("pad",-1));s.key=int(d.get("key",-1));s.confirm=bool(d.get("confirm",false));s.back=bool(d.get("back",false));s.dx=int(d.get("dx",0));s.tile=int(d.get("tile",-1));return prompt.feed(s);}
Dictionary GuyJoin::info()const{
 Dictionary out;out["open"]=prompt.isOpen();out["state"]=int(prompt.state());out["title"]=text(prompt.title());out["prompt"]=text(prompt.prompt());out["message"]=text(prompt.message());out["tip"]=text(prompt.tip());out["slot"]=prompt.slot();out["selected"]=prompt.selectedTile();
 const auto& p=prompt.pending();out["pending_kind"]=int(p.kind);out["pending_scheme"]=p.scheme;out["pending_name"]=text(gf::devices::name(p));
 Array tiles;if(prompt.state()==gf::devices::JoinPrompt::State::Picking)for(const auto& t:prompt.tiles()){Dictionary d;d["kind"]=int(t.choice.kind);d["scheme"]=t.choice.scheme;d["label"]=text(t.label);d["detail"]=text(t.detail);d["enabled"]=t.enabled;tiles.push_back(d);}out["tiles"]=tiles;
 const auto result=prompt.result();out["result"]=result?Variant(deviceDictionary(fightDevice(*result))):Variant();out["cancelled"]=prompt.cancelled();return out;}
