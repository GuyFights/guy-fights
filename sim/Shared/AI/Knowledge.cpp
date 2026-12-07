#include "AI/Knowledge.hpp"
#include "GuyAiData.hpp"
#include "Mods/Json.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <mutex>
namespace gf::ai {
namespace {
struct Data {std::array<Level,levelCount> levels;std::map<std::string,Profile> guys;};
double number(const json::Value& o,const char* key,double fallback,double low,double high){const auto* v=o.find(key);if(!v||!v->isNumber()||!std::isfinite(v->number))return fallback;return std::clamp(v->number,low,high);}
std::vector<std::string> words(const json::Value& o,const char* key){std::vector<std::string> out;const auto* v=o.find(key);if(v&&v->isArray())for(const auto& item:v->array)if(item.isString()&&item.string.size()<32&&out.size()<12)out.push_back(item.string);return out;}
bool flag(const json::Value& o,const char* key){const auto* v=o.find(key);return v&&v->isBool()&&v->boolean;}
std::string word(const json::Value& o,const char* key,const std::string& fallback){const auto* v=o.find(key);return v&&v->isString()&&v->string.size()<24?v->string:fallback;}
Data parse(const std::string& text){
 Data d;d.levels={Level{"Easy",.55,.34,.15,.2,.3,.15,.6,.12,.55,.3,0,0},Level{"Normal"},Level{"Hard",.22,.07,.85,.85,.8,.8,.24,.3,.95,.85,.85,2},Level{"Expert",.15,.025,1,1,1.1,.95,.15,.33,1,1,1,2}};
 try{const auto root=json::parse(text);if(!root.isObject())return d;
  if(const auto* lv=root.find("levels");lv&&lv->isArray())for(std::size_t i=0;i<lv->array.size()&&i<d.levels.size();++i){const auto& o=lv->array[i];if(!o.isObject())continue;auto& l=d.levels[i];
   l.name=word(o,"name",l.name);l.reaction=number(o,"reaction",l.reaction,.12,2);l.aimError=number(o,"aimError",l.aimError,0,1);l.lead=number(o,"lead",l.lead,0,1);l.knowledge=number(o,"knowledge",l.knowledge,0,1);l.horizon=number(o,"horizon",l.horizon,.1,3);l.dodge=number(o,"dodge",l.dodge,0,1);l.replan=number(o,"replan",l.replan,.05,2);l.retreat=number(o,"retreat",l.retreat,0,.9);l.nerve=number(o,"nerve",l.nerve,0,1);l.plan=number(o,"plan",l.plan,0,1);l.focus=number(o,"focus",l.focus,0,1);l.zones=int(number(o,"zones",l.zones,0,2));}
  if(const auto* g=root.find("guys");g&&g->isObject())for(const auto& [name,o]:g->object){if(!o.isObject()||name.size()>48)continue;Profile p;p.fromData=true;p.role=word(o,"role",p.role);p.style=word(o,"style",p.style);p.threat=word(o,"threat",p.threat);p.range=number(o,"range",p.range,0,12);p.reach=number(o,"reach",p.reach,0,4);p.align=flag(o,"align");p.parries=flag(o,"parries");p.returns=flag(o,"returns");p.pickup=flag(o,"pickup");p.aboveProof=flag(o,"aboveProof");p.hurtsAllies=flag(o,"hurtsAllies");
   if(const auto* dg=o.find("dodges");dg&&dg->isBool())p.dodges=dg->boolean;p.rangeFactor=number(o,"rangeFactor",1,.05,4);p.fireWhen=words(o,"fireWhen");p.leadFrom=words(o,"leadFrom");p.rangeFrom=words(o,"rangeFrom");p.commitFrom=words(o,"commitFrom");p.needs=words(o,"requires");
   if(const auto* mv=o.find("moves");mv&&mv->isArray())for(const auto& item:mv->array){if(!item.isObject()||p.moves.size()>=6)continue;Profile::Move m;m.when=words(item,"when");m.act=word(item,"do","approach");m.range=number(item,"range",0,0,12);p.moves.push_back(m);}
   d.guys[name]=p;}}
 catch(...){}
 return d;}
std::string& override(){static std::string text;return text;}
Data& data(){static Data d=parse(guyAiJson);return d;}
std::map<int,Profile>& cache(){static std::map<int,Profile> c;return c;}
std::mutex& cacheLock(){static std::mutex m;return m;}   // the bot harness plays many fights at once
}
void useData(const std::string& json){cache().clear();override()=json;data()=parse(json.empty()?std::string(guyAiJson):json);}
const std::array<Level,levelCount>& levels(){return data().levels;}
double stat(Guy guy,const std::string& name,bool* found){
 if(found)*found=true;const int id=int(guy);if(id<0||std::size_t(id)>=roster.size()){if(found)*found=false;return 0;}const auto& c=roster[std::size_t(id)];
 if(name=="damage")return c.damage;if(name=="interval")return c.interval;if(name=="hp")return c.hp;if(name=="size")return c.size;if(name=="speed")return (c.minSpeed+c.maxSpeed)/2;
 if(auto it=c.values.find(name);it!=c.values.end())return it->second;if(found)*found=false;return 0;}
std::vector<std::string> missingStats(Guy guy){std::vector<std::string> out;const auto& p=profileFor(guy);auto check=[&](const std::vector<std::string>& names){for(const auto& n:names){bool found=false;stat(guy,n,&found);if(!found&&std::find(out.begin(),out.end(),n)==out.end())out.push_back(n);}};check(p.needs);check(p.commitFrom);check(p.leadFrom);check(p.rangeFrom);return out;}
const Level& level(int oneToFour){return data().levels[std::size_t(std::clamp(oneToFour,1,levelCount)-1)];}
const Profile& profileFor(Guy guy){
 const int id=int(guy);const std::lock_guard<std::mutex> held(cacheLock());if(auto it=cache().find(id);it!=cache().end())return it->second;
 Profile p;if(id>=0&&std::size_t(id)<roster.size()){const auto& c=roster[std::size_t(id)];if(auto it=data().guys.find(c.name);it!=data().guys.end())p=it->second;
  else{p.fromData=false;if(c.interval>0&&c.speed>0){p.role="shooter";p.style="kite";p.threat="line";p.range=4.5;}else{p.role="melee";p.style="brawl";p.threat="contact";p.reach=.5;}}}
 return cache()[id]=p;}
}
