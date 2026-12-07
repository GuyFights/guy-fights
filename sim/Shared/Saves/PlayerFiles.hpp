#pragma once
// Session 123: the files the menus keep in the preferences folder, readable and writable without the menus (moved out of
// Assets/UI unchanged), so that the SDL3 game and the Godot version read and write exactly the same bytes.
// Every reader leaves its target as it was (or returns nothing) when the text is damaged, and says so.
#include "Challenges/Challenges.hpp"
#include "Gameplay/Simulation.hpp"
#include "Guys/Variants.hpp"
#include "Input/PlayerInput.hpp"
#include "Settings/Settings.hpp"
#include "UI/GuyList.hpp"
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <istream>
#include <limits>
#include <map>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>
namespace gf::files {

// ---- native-ui-state-v1.txt ("GuyFightsNativeUI 18"; versions 1 to 18 are read) -------------------------------------------
struct UiState {
 bool balanced{};std::array<int,40> picks=[]{std::array<int,40> p{};p.fill(-1);return p;}();GuyList guyList;TeamMatchSetup teams;
 bool classicCounterplay{},balancedCounterplay{true};challenge::Progress challenges;settings::Store preferences;
};
inline constexpr int uiStateVersion=18;
// unlocked: which secret Guys this player may have picked (delta-secret-v1.txt, Challenge progress).
inline std::optional<UiState> readUiState(std::istream& file,bool packUnlocked,bool cactusUnlocked){
 UiState out;std::string format;int version{},balanced{},left{},right{};if(!(file>>format>>version>>balanced>>left>>right)||format!="GuyFightsNativeUI"||version<1||version>uiStateVersion)return std::nullopt;
 if(version<18){if(left>=45)left+=addedGuyCount;if(right>=45)right+=addedGuyCount;}
 auto valid=[&](int id){return id==-1||id>=45&&id<100000||id>=4&&id<int(roster.size())&&!definition(static_cast<Guy>(id)).summon&&(!definition(static_cast<Guy>(id)).secret||packUnlocked)&&(id!=39||cactusUnlocked);};if(!valid(left)||!valid(right))return std::nullopt;auto& restored=out.picks;restored[0]=left;restored[1]=right;GuyList& list=out.guyList;
 const auto none=std::optional<UiState>{};
 if(version>=2){int mode{};std::string flags;std::vector<int> values;int value{};if(!(file>>mode>>flags))return none;const int count=int(list.custom.size())-(version<18?addedGuyCount:0);for(int i=0;i<count;++i){if(!(file>>value))return none;values.push_back(value);}if(!list.restore(mode,flags,values))return none;}
 TeamMatchSetup& teams=out.teams;if(version>=3){std::string marker;int participation{},autoScale{};if(!(file>>marker>>teams.teamCount>>participation>>autoScale>>teams.outerWidth>>teams.outerHeight)||marker!="Teams1"||participation<0||participation>1||autoScale<0||autoScale>1)return none;teams.participation=static_cast<Participation>(participation);teams.autoScale=autoScale!=0;for(int& count:teams.counts)if(!(file>>count))return none;for(int i=2;i<40;++i){if(!(file>>restored[i]))return none;if(version<18&&restored[i]>=45)restored[i]+=addedGuyCount;if(!valid(restored[i]))return none;}if(!teams.valid())return none;}
 if(version>=4){std::string marker;int enabled{},action{};if(!(file>>marker>>enabled>>teams.timer.duration>>teams.timer.damage>>action)||marker!="Timer1"||enabled<0||enabled>1||action<0||action>1)return none;teams.timer.enabled=enabled!=0;teams.timer.action=static_cast<TimeoutAction>(action);if(!teams.valid())return none;}
 if(version>=5){std::string marker;int hp{},tie{};if(!(file>>marker>>hp>>tie)||marker!="Health1"||hp<0||hp>1||tie<0||tie>1)return none;teams.hpMode=hp!=0;teams.timer.percentTieSudden=tie!=0;}
 if(version>=6){std::string marker;if(!(file>>marker)||marker!="Stats1")return none;for(auto& override:teams.stats){double hp{},damage{};if(!(file>>hp>>damage))return none;if(hp!=-1)override.hp=hp;if(damage!=-1)override.damage=damage;}if(!teams.valid())return none;}
 if(version>=7){std::string marker;int labels{},count{};if(!(file>>marker>>labels>>count)||marker!="Terrain1"||labels<0||labels>1||count<0||count>24)return none;teams.terrain.labels=labels!=0;for(int i=0;i<count;++i){terrain::Zone zone;int type{};if(!(file>>zone.id>>type>>zone.x>>zone.y>>zone.w>>zone.h>>zone.strength>>zone.direction>>zone.color)||type<0||type>9)return none;zone.type=static_cast<terrain::Type>(type);teams.terrain.zones.push_back(zone);}if(!teams.valid())return none;}
 if(version>=8){std::string marker;if(!(file>>marker)||marker!="Spawns1")return none;for(auto& spawn:teams.spawns){int position{};if(!(file>>position>>spawn.x>>spawn.y)||position<0||position>9)return none;spawn.position=static_cast<spawn::Position>(position);}if(!teams.valid())return none;}
 int classicCounterplay{},balancedCounterplay{1};if(version>=9){std::string marker;if(!(file>>marker>>classicCounterplay>>balancedCounterplay)||marker!="Counterplay1"||classicCounterplay<0||classicCounterplay>1||balancedCounterplay<0||balancedCounterplay>1)return none;}
 if(version>=10){std::string marker;if(!(file>>marker)||marker!="Sizes1")return none;for(auto& stats:teams.stats)if(!(file>>stats.sizePercent))return none;if(!teams.valid())return none;}
 challenge::Progress& progress=out.challenges;if(version>=11){std::string marker;int count{};if(!(file>>marker>>count)||marker!="Challenges1"||count<0||count>256)return none;for(int i=0;i<count;++i){std::string id;challenge::Record r;int last{};std::size_t times{};if(!(file>>id>>r.wins>>r.completedAt>>last>>r.lastRun.elapsed>>r.lastRun.damageTaken>>r.lastRun.damageDealt>>r.bestTime>>r.leastDamageTaken>>r.mostDamageDealt>>times)||last<0||last>1||times>200)return none;for(char c:id)if(!(c>='a'&&c<='z'||c>='0'&&c<='9'||c=='-'))return none;r.hasLastRun=last!=0;if(r.bestTime<0)r.bestTime=std::numeric_limits<double>::infinity();if(r.leastDamageTaken<0)r.leastDamageTaken=std::numeric_limits<double>::infinity();for(std::size_t n=0;n<times;++n){challenge::TimedRun run;if(!(file>>run.elapsed>>run.completedAt))return none;r.times.push_back(run);}progress.completed[id]=r;}progress.normalize();}
 if(version>=12){std::string marker;if(!(file>>marker>>teams.matchSpeed)||marker!="Speed1")return none;for(auto& stats:teams.stats){double speed{};if(!(file>>speed))return none;if(speed!=-1)stats.speed=speed;}if(!teams.valid())return none;}
 if(version>=13){std::string marker;if(!(file>>marker)||marker!="Cooldown1")return none;for(auto& stats:teams.stats){int off{};if(!(file>>off)||off<0||off>1)return none;stats.cooldownDisabled=off!=0;}}
 if(version>=14){std::string marker;if(!(file>>marker)||marker!="Outline1")return none;for(auto& stats:teams.stats){int on{};long long color{};if(!(file>>on>>color)||on<0||on>1||color<-1||color>0xffffff)return none;stats.outline=on!=0;if(color>=0)stats.outlineColor=std::uint32_t(color);}}
 if(version>=15){std::string marker;if(!(file>>marker)||marker!="Teams2")return none;for(int team=0;team<4;++team){std::size_t length{};long long color{};if(!(file>>length>>color)||length>160||color<-1||color>0xffffff||file.get()!=' ')return none;std::string name(length,'\0');if(length&&!file.read(name.data(),std::streamsize(length)))return none;teams.names[team]=name;if(color>=0)teams.colors[team]=std::uint32_t(color);}if(!teams.valid())return none;}
 if(version>=16){std::string marker;if(!(file>>marker)||marker!="Players1")return none;for(auto& s:teams.stats){int type{},base{},level{},stationary{},push{},aim{},move{},arrows{},zxc{},touch{},indicator{};if(!(file>>type>>base>>level>>stationary>>push>>aim>>move>>s.device>>s.controllerIndex>>s.controllerLayout>>arrows>>zxc>>touch>>indicator)||type<0||type>3||base<0||base>2||level<1||level>3||push<-1||push>1)return none;for(int flag:{stationary,aim,move,arrows,zxc,touch,indicator})if(flag<0||flag>1)return none;s.guyType=static_cast<GuyType>(type);s.advancedBase=static_cast<GuyType>(base);s.aiLevel=level;s.stationary=stationary;if(push>=0)s.pushOthers=push!=0;s.autoAim=aim;s.autoMove=move;s.arrowKeys=arrows;s.zxcKeys=zxc;s.virtualControls=touch;s.attackIndicator=indicator;}
  int join{},menus{};if(!(file>>join>>menus)||join<0||join>1||menus<0||menus>2)return none;teams.access.autoJoin=join!=0;teams.access.menus=menus;for(int i=0;i<4;++i){int on{};if(!(file>>on)||on<0||on>1)return none;teams.access.allowed[i]=i==0||on!=0;}for(int i=0;i<4;++i){int on{};if(!(file>>on)||on<0||on>1)return none;teams.sharedControls[i]=on!=0;}if(!teams.valid())return none;}
 if(version>=17){if(!out.preferences.read(file))return none;}
 for(auto& pick:restored)if(pick>=45&&(pick>=int(roster.size())||!roster[std::size_t(pick)].available))pick=-1;
 out.balanced=balanced!=0;out.classicCounterplay=classicCounterplay!=0;out.balancedCounterplay=balancedCounterplay!=0;return out;
}
// The parts to write; the menus pass their own objects, which need not be gathered in a UiState.
inline void writeUiState(std::ostream& file,bool balanced,const std::array<int,40>& picks,const GuyList& guyList,const TeamMatchSetup& setup,bool classicCounterplay,bool balancedCounterplay,const challenge::Progress& progress,const settings::Store& preferences){
 file<<std::setprecision(17);file<<"GuyFightsNativeUI 18 "<<int(balanced)<<' '<<picks[0]<<' '<<picks[1]<<' '<<int(guyList.order)<<' ';for(bool hidden:guyList.hidden)file<<(hidden?'1':'0');for(int id:guyList.custom)file<<' '<<id;file<<" Teams1 "<<setup.teamCount<<' '<<int(setup.participation)<<' '<<int(setup.autoScale)<<' '<<setup.outerWidth<<' '<<setup.outerHeight;for(int count:setup.counts)file<<' '<<count;for(int i=2;i<40;++i)file<<' '<<picks[i];file<<" Timer1 "<<int(setup.timer.enabled)<<' '<<setup.timer.duration<<' '<<setup.timer.damage<<' '<<int(setup.timer.action);file<<" Health1 "<<int(setup.hpMode)<<' '<<int(setup.timer.percentTieSudden);file<<" Stats1";for(const auto& override:setup.stats)file<<' '<<override.hp.value_or(-1)<<' '<<override.damage.value_or(-1);file<<" Terrain1 "<<int(setup.terrain.labels)<<' '<<setup.terrain.zones.size();for(const auto& zone:setup.terrain.zones)file<<' '<<zone.id<<' '<<int(zone.type)<<' '<<zone.x<<' '<<zone.y<<' '<<zone.w<<' '<<zone.h<<' '<<zone.strength<<' '<<zone.direction<<' '<<zone.color;file<<" Spawns1";for(const auto& spawn:setup.spawns)file<<' '<<int(spawn.position)<<' '<<spawn.x<<' '<<spawn.y;file<<" Counterplay1 "<<int(classicCounterplay)<<' '<<int(balancedCounterplay);file<<" Sizes1";for(const auto& stats:setup.stats)file<<' '<<stats.sizePercent;file<<" Challenges1 "<<progress.completed.size();for(const auto& [id,r]:progress.completed){file<<' '<<id<<' '<<r.wins<<' '<<r.completedAt<<' '<<int(r.hasLastRun)<<' '<<r.lastRun.elapsed<<' '<<r.lastRun.damageTaken<<' '<<r.lastRun.damageDealt<<' '<<(std::isfinite(r.bestTime)?r.bestTime:-1)<<' '<<(std::isfinite(r.leastDamageTaken)?r.leastDamageTaken:-1)<<' '<<r.mostDamageDealt<<' '<<r.times.size();for(const auto& run:r.times)file<<' '<<run.elapsed<<' '<<run.completedAt;}file<<" Speed1 "<<setup.matchSpeed;for(const auto& stats:setup.stats)file<<' '<<stats.speed.value_or(-1);file<<" Cooldown1";for(const auto& stats:setup.stats)file<<' '<<int(stats.cooldownDisabled);file<<" Outline1";for(const auto& stats:setup.stats)file<<' '<<int(stats.outline)<<' '<<(stats.outlineColor?(long long)*stats.outlineColor:-1LL);file<<" Teams2";for(int team=0;team<4;++team)file<<' '<<setup.names[team].size()<<' '<<(setup.colors[team]?(long long)*setup.colors[team]:-1LL)<<' '<<setup.names[team];file<<" Players1";for(const auto& s:setup.stats)file<<' '<<int(s.guyType)<<' '<<int(s.advancedBase)<<' '<<s.aiLevel<<' '<<int(s.stationary)<<' '<<(s.pushOthers?int(*s.pushOthers):-1)<<' '<<int(s.autoAim)<<' '<<int(s.autoMove)<<' '<<s.device<<' '<<s.controllerIndex<<' '<<s.controllerLayout<<' '<<int(s.arrowKeys)<<' '<<int(s.zxcKeys)<<' '<<int(s.virtualControls)<<' '<<int(s.attackIndicator);file<<' '<<int(setup.access.autoJoin)<<' '<<setup.access.menus;for(bool on:setup.access.allowed)file<<' '<<int(on);for(bool on:setup.sharedControls)file<<' '<<int(on);file<<' ';preferences.write(file);file<<'\n';
}

// ---- bindings-v1.txt -------------------------------------------------------------------------------------------------------
// Every binding with its allowed range, in the order the file lists them (and the Controls tab shows them).
struct BindingField {int* field;int low,high;};
inline std::vector<BindingField> bindingFields(Bindings& b){
 std::vector<BindingField> out;auto add=[&](int* field,int low,int high){out.push_back({field,low,high});};
 for(auto& v:b.wasd)add(&v,-1,511);for(auto& v:b.arrows)add(&v,-1,511);for(auto& v:b.zxc)add(&v,-1,511);for(auto& v:b.jkl)add(&v,-1,511);for(auto& v:b.mouseSpecials)add(&v,-1,511);
 for(int* v:{&b.attack,&b.attackAlt,&b.secondary,&b.secondaryAlt,&b.action3,&b.action3Alt})add(v,-1,16);
 for(auto& v:b.guitarKeys)add(&v,-1,511);for(auto& v:b.guitarArrowKeys)add(&v,-1,511);for(auto& v:b.guitarKeyMouse)add(&v,-1,mouseBase+2);for(auto& v:b.guitarMouse)add(&v,0,2);for(auto& v:b.guitarPad)add(&v,-1,16);
 return out;}
inline bool readBindings(std::istream& file,Bindings& bindings){
 std::string marker;if(!(file>>marker)||marker!="Bindings1")return false;Bindings loaded=bindings;auto rows=bindingFields(loaded);
 std::vector<int> values;int v{};while(file>>v)values.push_back(v);constexpr std::size_t oldRows=22;if(values.size()!=rows.size()&&values.size()!=oldRows)return false;   /* Session 111: a file from before the Guitar Guy lanes has the first 22 rows; the lanes keep their defaults */
 for(std::size_t i=0;i<values.size();++i)if(values[i]<rows[i].low||values[i]>rows[i].high)return false;
 for(std::size_t i=0;i<values.size();++i)*rows[i].field=values[i];bindings=loaded;return true;}
inline void writeBindings(std::ostream& out,Bindings bindings){out<<"Bindings1";for(const auto& r:bindingFields(bindings))out<<' '<<*r.field;out<<'\n';}

// ---- buttons-v1.txt --------------------------------------------------------------------------------------------------------
struct ButtonPositions {Vec2 pause{},reset{};};
inline std::optional<ButtonPositions> readButtons(std::istream& file){
 std::string marker;double a,b,c,d;if(!(file>>marker>>a>>b>>c>>d)||marker!="Buttons1")return std::nullopt;
 for(double v:{a,b,c,d})if(!std::isfinite(v)||v<0||v>100)return std::nullopt;return ButtonPositions{{a,b},{c,d}};}
inline void writeButtons(std::ostream& out,Vec2 pause,Vec2 reset){out<<"Buttons1 "<<pause.x<<' '<<pause.y<<' '<<reset.x<<' '<<reset.y<<'\n';}

// ---- skins-v1.txt and variants-v1.txt --------------------------------------------------------------------------------------
struct SkinEntry {std::string name;std::vector<std::string> files;};   // picture paths, UTF-8
struct Skins {std::map<int,std::vector<SkinEntry>> list;std::map<int,int> selected;};
// usable: whether a picture file can still be used (the menus check that it is a readable PNG).
template<class Usable> bool readSkins(std::istream& in,Skins& out,Usable usable){
 std::string line;if(!std::getline(in,line))return false;if(!line.empty()&&line.back()=='\r')line.pop_back();if(line!="Skins1")return false;int current=-1;
 while(std::getline(in,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();std::vector<std::string> parts;std::stringstream ss(line);std::string p;while(std::getline(ss,p,'\t'))parts.push_back(p);
  if(parts.size()==3&&parts[0]=="guy"){current=std::atoi(parts[1].c_str());if(current<0||current>=int(roster.size())){current=-1;continue;}out.selected[current]=std::atoi(parts[2].c_str());}
  else if(parts.size()>=3&&parts[0]=="skin"&&current>=0){SkinEntry s;s.name=parts[1];for(std::size_t i=2;i<parts.size();++i)if(usable(parts[i]))s.files.push_back(parts[i]);if(!s.files.empty()&&s.files.size()<=16)out.list[current].push_back(std::move(s));}}
 for(auto& [guy,list]:out.list){int& sel=out.selected[guy];if(sel>=int(list.size()))sel=-1;}return true;}
inline void writeSkins(std::ostream& out,const Skins& skins){
 out<<"Skins1\n";for(const auto& [guy,list]:skins.list){out<<"guy\t"<<guy<<'\t'<<(skins.selected.count(guy)?skins.selected.at(guy):-1)<<'\n';for(const auto& s:list){out<<"skin\t"<<s.name;for(const auto& f:s.files)out<<'\t'<<f;out<<'\n';}}}
inline bool readVariants(std::istream& in,std::map<int,int>& out){
 std::string line;if(!std::getline(in,line))return false;if(!line.empty()&&line.back()=='\r')line.pop_back();if(line!="Variants1")return false;
 while(std::getline(in,line)){std::stringstream ss(line);int guy=-1,value=0;if(!(ss>>guy>>value))continue;if(guy<0||guy>=int(roster.size())||value<=0||value>int(variantsOf(static_cast<Guy>(guy)).size()))continue;out[guy]=value;}return true;}
inline void writeVariants(std::ostream& out,const std::map<int,int>& variants){out<<"Variants1\n";for(const auto& [guy,value]:variants)if(value>0)out<<guy<<'\t'<<value<<'\n';}

// ---- sim-area-v1.txt -------------------------------------------------------------------------------------------------------
struct SimArea {std::string layout;int size{};double advanced{};};
inline std::optional<SimArea> readSimArea(std::istream& in){
 SimArea a;if(!(in>>a.layout>>a.size>>a.advanced)||a.layout.empty()||a.layout.size()>40||a.size<0||a.size>3||!std::isfinite(a.advanced)||a.advanced<layout::scaleLow||a.advanced>layout::scaleHigh)return std::nullopt;return a;}
inline void writeSimArea(std::ostream& out,const SimArea& a){out<<a.layout<<' '<<a.size<<' '<<a.advanced<<'\n';}

// ---- delta-secret-v1.txt ---------------------------------------------------------------------------------------------------
struct SecretState {bool egg{},seen{},visited{},guys{};};
inline std::optional<SecretState> readSecretState(std::istream& file){
 std::string marker;int egg{},seen{},visited{},guys{};if(!(file>>marker>>egg>>seen>>visited>>guys)||marker!="DeltaSecret1")return std::nullopt;
 if((egg|seen|visited|guys)&~1)return std::nullopt;return SecretState{egg!=0,seen!=0,visited!=0,guys!=0};}
inline void writeSecretState(std::ostream& out,const SecretState& d){out<<"DeltaSecret1 "<<int(d.egg)<<' '<<int(d.seen)<<' '<<int(d.visited)<<' '<<int(d.guys)<<'\n';}

// ---- challenge-tiers-v1.json -------------------------------------------------------------------------------------------------
enum class TierFile {Loaded,Newer,Damaged};   // Newer: written by a later build, to be left alone
TierFile readChallengeTiers(const std::string& text,challenge::Progress& progress,challenge::Tier& selected);
// Empty when there is nothing to write yet (no records and the usual tier).
std::string writeChallengeTiers(const challenge::Progress& progress,challenge::Tier selected,bool fileExists);
}
