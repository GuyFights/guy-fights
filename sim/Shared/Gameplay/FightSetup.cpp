#include "Gameplay/FightSetup.hpp"
#include "Mods/Json.hpp"
#include "AI/Knowledge.hpp"
#include "Henchmen/Henchmen.hpp"
#include <algorithm>
#include <cmath>
namespace gf::fight {
std::string Device::label()const{
 switch(device){
  case 1:return arrowKeys?"Keyboard (arrows, Z X C)":"Keyboard (WASD, J K L)";
  case 2:return "Mouse";
  case 3:return arrowKeys?"Keyboard + Mouse (arrows, Q E)":"Keyboard + Mouse (WASD, Q E)";
  case 4:return "Controller "+std::to_string(controller+1);
  case 5:return "Touch";
  default:return "Automatic";}}
void applyComputerDriver(SlotStats& stats,const Slot& slot){
 stats.guyType=GuyType::Computer;    // the Fight Computer (Shared/AI/FightAI.cpp)
 stats.smartAi=true;
 stats.stationary=false;
 stats.difficulty=std::clamp(slot.difficulty,1,ai::levelCount);
 if(slot.difficulty==0){stats.guyType=GuyType::Basic;stats.smartAi=false;stats.stationary=false;}}   // Session 090: Ricochet, as in the Simulation
Setup::Setup(){constexpr std::array<Guy,4> defaults{Guy::Drunk,Guy::Angry,Guy::Chef,Guy::Boxing};for(int i=0;i<slotCount;++i){slots[std::size_t(i)].guy=defaults[std::size_t(i)];slots[std::size_t(i)].team=i;slots[std::size_t(i)].difficulty=2;}}
int Setup::participants()const{int n=0;for(const auto& s:slots)if(s.kind!=Kind::Open)++n;return n;}
int Setup::simultaneous()const{if(effectiveParticipation()==Participation::All)return participants();const auto team=teamOf();std::vector<int> distinct;for(int t:team)if(t>=0&&std::find(distinct.begin(),distinct.end(),t)==distinct.end())distinct.push_back(t);return std::max(1,int(distinct.size()));}
int Setup::slotOf(const Device& d)const{for(int i=0;i<slotCount;++i){const auto& s=slots[std::size_t(i)];if(s.kind==Kind::Player&&(s.device==d||(d.resources()&&(s.device.resources()&d.resources())))) return i;}return -1;}   // a slot that uses any of the same inputs counts as the same device
int Setup::join(const Device& d){
 if(slotOf(d)>=0)return -1;
 for(int i=0;i<slotCount;++i)if(slots[std::size_t(i)].kind==Kind::Open){auto& s=slots[std::size_t(i)];s.kind=Kind::Player;s.device=d;return i;}
 return -1;}
bool Setup::joinAt(int slot,const Device& d){if(slot<0||slot>=slotCount)return false;auto& s=slots[std::size_t(slot)];if(s.kind==Kind::Computer)return false;const int owner=slotOf(d);if(owner>=0&&owner!=slot)return false;s.kind=Kind::Player;s.device=d;return true;}
bool Setup::swapDevices(int a,int b){if(a<0||b<0||a>=slotCount||b>=slotCount||a==b)return false;auto& x=slots[std::size_t(a)];auto& y=slots[std::size_t(b)];if(x.kind!=Kind::Player||y.kind!=Kind::Player)return false;std::swap(x.device,y.device);return true;}
bool Setup::leave(int slot){if(slot<0||slot>=slotCount||slots[std::size_t(slot)].kind!=Kind::Player)return false;auto& s=slots[std::size_t(slot)];s.kind=Kind::Open;s.device={};s.edit={};return true;}
bool Setup::leaveDevice(const Device& d){const int i=slotOf(d);return i>=0&&leave(i);}
bool Setup::setComputer(int slot,bool computer){
 if(slot<0||slot>=slotCount)return false;auto& s=slots[std::size_t(slot)];
 if(computer){s.kind=Kind::Computer;s.device={};return true;}
 if(s.kind==Kind::Computer){s.kind=Kind::Open;s.edit={};return true;}return false;}
void Setup::setGuy(int slot,Guy guy){if(slot<0||slot>=slotCount)return;auto& s=slots[std::size_t(slot)];if(s.guy!=guy)s.edit={};s.guy=guy;}   /* Session 107: another Guy starts without the old Guy's edits */
std::vector<int> Setup::teamOf()const{
 std::vector<int> out(slotCount,-1);
 if(coop){for(int i=0;i<slotCount;++i)if(participating(i))out[std::size_t(i)]=0;return out;}
 if(teams==Teams::FreeForAll){int rank=0;for(int i=0;i<slotCount;++i)if(participating(i))out[std::size_t(i)]=rank++;}
 else if(teams==Teams::TwoVsTwo){int rank=0;for(int i=0;i<slotCount;++i)if(participating(i))out[std::size_t(i)]=(rank++)/2;}
 else for(int i=0;i<slotCount;++i)if(participating(i))out[std::size_t(i)]=std::clamp(slots[std::size_t(i)].team,0,3);
 return out;}
std::string Setup::guySelectProblem()const{
 if(coop&&participants()<1)return "At least 1 Guy is needed. Press a button to join, or add a Computer.";
 if(!coop&&participants()<2)return "At least 2 Guys are needed. Press a button to join, or add a Computer.";
 for(int i=0;i<slotCount;++i)if(participating(i)&&!slots[std::size_t(i)].guy)return "Every Guy needs a choice.";
 return {};}
std::vector<std::string> Setup::problems()const{
 std::vector<std::string> out;if(const auto p=guySelectProblem();!p.empty())out.push_back(p);
  if(out.empty()&&!coop){
  if(teams==Teams::TwoVsTwo&&participants()!=4)out.push_back("2 vs 2 needs exactly 4 Guys.");
  const auto team=teamOf();std::vector<int> distinct;for(int t:team)if(t>=0&&std::find(distinct.begin(),distinct.end(),t)==distinct.end())distinct.push_back(t);
  if(distinct.size()<2)out.push_back("Put the Guys on at least 2 different teams.");}
 return out;}
bool Setup::build(TeamMatchSetup& base,const layout::Layout* layout,std::string* why)const{
 auto fail=[&](const std::string& t){if(why)*why=t;return false;};
 const auto issues=problems();if(!issues.empty())return fail(issues.front());
 if(layout&&!layout::valid(*layout))return fail("This layout has problems: "+layout::describe(layout::check(*layout)));
 if(!coop&&layout&&layout->classic==false&&layout::capacity(*layout)<simultaneous())return fail("This layout has room for "+std::to_string(layout::capacity(*layout))+" Guys, but "+std::to_string(simultaneous())+(effectiveParticipation()==Participation::Relay?" start in the area.":" are playing."));
 const auto team=teamOf();std::vector<int> labels;for(int t:team)if(t>=0&&std::find(labels.begin(),labels.end(),t)==labels.end())labels.push_back(t);std::sort(labels.begin(),labels.end());
 if(labels.size()>4)return fail("Too many teams.");
 for(auto& row:base.slots)row.fill(std::nullopt);base.counts={1,1,1,1};base.stats={};base.spawns={};base.colors={};base.names={};base.terrain={};
 base.teamCount=std::max<int>(2,int(labels.size()));base.participation=effectiveParticipation();base.hpMode=hpMode;base.explicitControl=true;
 std::array<int,4> filled{};
 for(int i=0;i<slotCount;++i){if(team[std::size_t(i)]<0)continue;const auto& slot=slots[std::size_t(i)];const int compact=int(std::find(labels.begin(),labels.end(),team[std::size_t(i)])-labels.begin());const int at=filled[std::size_t(compact)]++;
  if(at>=10)return fail("Too many Guys on one team.");base.slots[std::size_t(compact)][std::size_t(at)]=slot.guy;
  auto& stats=base.stats[std::size_t(TeamMatchSetup::sourceIndex(compact,at))];stats=SlotStats{};
  if(slot.kind==Kind::Player){stats.guyType=GuyType::Player;stats.device=slot.device.device;stats.controllerIndex=slot.device.controller;stats.arrowKeys=slot.device.arrowKeys;stats.zxcKeys=slot.device.zxcKeys;stats.virtualControls=slot.device.device==5;stats.autoAim=slot.device.device!=1&&slot.device.device!=5;stats.autoMove=false;}   /* Session 107: Auto Aim is on for Mouse, Keyboard + Mouse and Controller and off for Keyboard and Touch */
  else applyComputerDriver(stats,slot);
  stats.hp=slot.edit.hp;stats.damage=slot.edit.damage;stats.speed=slot.edit.speed;stats.sizePercent=slot.edit.sizePercent;stats.cooldownDisabled=slot.edit.cooldownDisabled;}
 for(int t=0;t<int(labels.size());++t){base.counts[std::size_t(t)]=std::max(1,filled[std::size_t(t)]);base.colors[std::size_t(t)]=TeamMatchSetup::defaultColors[std::size_t(labels[std::size_t(t)])];}
 // The layout as it is played at the chosen size (a redrawn preset has its own grid for each size).
 std::optional<layout::Sized> drawn;if(layout)drawn=layout::sized(*layout,scaleFor(layout));
 base.areaScale=drawn?drawn->scale:scaleFor(layout);
 if(coop){base.names[0]="The Guys";base.names[1]="Henchmen";base.timer.enabled=false;base.victory.enabled=false;base.hpMode=true;}   // one team against the Henchmen: no timer win, no victory screen
 if(drawn&&coop)base.setLayout(henchmen::coopLayout(drawn->layout,participants()));
 else if(drawn)base.setLayout(drawn->layout);else{base.layout.reset();base.outerWidth=600;base.outerHeight=600;}
 if(layout&&layout->classic&&sizeFor(layout)==AreaSize::Original){base.areaScale=1.0;base.outerWidth=originalOuterWidth;base.outerHeight=originalOuterHeight;}
 return base.valid()||fail("The match could not be set up.");}
std::string Setup::toJson()const{
 json::Value root=json::Value::makeObject();root.set("format",json::Value::make("guy-fights.fight-setup"));root.set("formatVersion",json::Value::make(1));root.set("teams",json::Value::make(int(teams)));root.set("hpMode",json::Value::make(hpMode));root.set("participation",json::Value::make(participation==Participation::All?1:0));root.set("waves",json::Value::make(waves));root.set("limit",json::Value::make(limit));root.set("henchmenAi",json::Value::make(henchmenAi));root.set("henchmenLevel",json::Value::make(henchmenLevel));root.set("layout",json::Value::make(layoutId));if(areaSize)root.set("areaPick",json::Value::make(int(*areaSize)));root.set("areaAdvanced",json::Value::make(areaAdvanced));
 json::Value list=json::Value::makeArray();for(const auto& s:slots){json::Value o=json::Value::makeObject();o.set("kind",json::Value::make(s.kind==Kind::Computer?2:0));o.set("guy",json::Value::make(s.guy?int(*s.guy):-1));o.set("team",json::Value::make(s.team));o.set("difficulty",json::Value::make(s.difficulty));if(s.edited()){json::Value e=json::Value::makeObject();if(s.edit.hp)e.set("hp",json::Value::make(*s.edit.hp));if(s.edit.damage)e.set("damage",json::Value::make(*s.edit.damage));if(s.edit.speed)e.set("speed",json::Value::make(*s.edit.speed));if(std::abs(s.edit.sizePercent-100)>1e-9)e.set("size",json::Value::make(s.edit.sizePercent));if(s.edit.cooldownDisabled)e.set("noCooldown",json::Value::make(true));o.set("edit",e);}list.push(o);}
 root.set("slots",list);return json::dump(root,1);}
Setup Setup::fromJson(const std::string& text){
 Setup out;if(text.size()>16384)return out;json::Value root;try{root=json::parse(text);}catch(...){return out;}
 if(!root.isObject())return out;const auto* format=root.find("format");if(!format||!format->isString()||format->string!="guy-fights.fight-setup")return out;
 auto integer=[&](const json::Value* v,int low,int high,int fallback){if(!v||!v->isNumber()||!std::isfinite(v->number)||std::floor(v->number)!=v->number||v->number<low||v->number>high)return fallback;return int(v->number);};
 out.teams=static_cast<Teams>(integer(root.find("teams"),0,2,0));if(const auto* h=root.find("hpMode");h&&h->isBool())out.hpMode=h->boolean;out.participation=integer(root.find("participation"),0,1,0)==1?Participation::All:Participation::Relay;if(const auto* wv=root.find("waves");wv&&wv->isBool())out.waves=wv->boolean;out.limit=integer(root.find("limit"),0,henchmen::Data::limitMax,0);if(const auto* ai=root.find("henchmenAi");ai&&ai->isBool())out.henchmenAi=ai->boolean;out.henchmenLevel=integer(root.find("henchmenLevel"),1,4,2);
 if(const auto* l=root.find("layout");l&&l->isString()&&l->string.size()<=40)out.layoutId=l->string;
 {const int pick=integer(root.find("areaPick"),-1,4,-1);if(pick>=0)out.areaSize=static_cast<AreaSize>(pick);}   // Session 090: the old "areaSize" key is ignored, so the new defaults apply
 if(const auto* a=root.find("areaAdvanced");a&&a->isNumber()&&std::isfinite(a->number)&&a->number>=layout::scaleLow&&a->number<=layout::scaleHigh)out.areaAdvanced=a->number;
 if(const auto* list=root.find("slots");list&&list->isArray())for(std::size_t i=0;i<list->array.size()&&i<std::size_t(slotCount);++i){const auto& o=list->array[i];if(!o.isObject())continue;auto& s=out.slots[i];
  s.kind=integer(o.find("kind"),0,2,0)==2?Kind::Computer:Kind::Open;const int guy=integer(o.find("guy"),-1,100000,-1);if(guy>=0&&guy<int(roster.size())&&definition(static_cast<Guy>(guy)).available&&!definition(static_cast<Guy>(guy)).dummy&&!definition(static_cast<Guy>(guy)).summon)s.guy=static_cast<Guy>(guy);
  s.team=integer(o.find("team"),0,3,int(i));s.difficulty=integer(o.find("difficulty"),0,ai::levelCount,2);
  if(const auto* e=o.find("edit");e&&e->isObject()&&s.guy){SlotStats edit;auto number=[&](const char* key)->std::optional<double>{const auto* v=e->find(key);if(v&&v->isNumber()&&std::isfinite(v->number))return v->number;return std::nullopt;};edit.hp=number("hp");edit.damage=number("damage");edit.speed=number("speed");if(const auto size=number("size"))edit.sizePercent=*size;if(const auto* c=e->find("noCooldown");c&&c->isBool())edit.cooldownDisabled=c->boolean;if(edit.valid())s.edit=edit;}}   /* a bad edit is dropped, never half applied */
 return out;}
}
