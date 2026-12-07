#pragma once
#include "Challenges/Challenges.hpp"
#include "Mods/Json.hpp"
#include "AssetData.hpp"
#include <algorithm>
#include <deque>
// Reads the Challenges from the folders of Assets/Challenges (the text of manifest.json and challenge.json is put into the program when the game is built).
// A Challenge with an unknown Guy, rule or difficulty, or no objectives, is left out instead of half loaded.
namespace gf::challenge {
namespace detail {
struct Catalog {std::deque<std::string> text;std::vector<Definition> all;};
inline std::optional<Rule> ruleOf(const std::string& n){static const char* names[]={"abusive","family","honor","lights","overload","treasure","stress","gloves","volume","countdown","waves","onetake"};for(int i=0;i<12;++i)if(n==names[i])return Rule(i);return std::nullopt;}
inline std::optional<Guy> guyOf(const std::string& n){for(int i=0;i<builtinGuyCount&&i<int(roster.size());++i)if(n==roster[std::size_t(i)].name)return Guy(i);return std::nullopt;}
// Reads one set of tuning numbers over `t`. False when a number is out of range or of the wrong kind.
inline bool readTuning(const json::Value& o,Tuning& t){
 if(!o.isObject())return false;bool ok=true;
 const auto number=[&](const json::Value& from,const char* key,double& out,double low,double high){const auto* v=from.find(key);if(!v)return;if(!v->isNumber()||!std::isfinite(v->number)||v->number<low||v->number>high){ok=false;return;}out=v->number;};
 const auto whole=[&](const json::Value& from,const char* key,int& out,int low,int high){double v=out;number(from,key,v,low,high);if(v!=std::floor(v))ok=false;else out=int(v);};
 const auto maybe=[&](const char* key,std::optional<double>& out,double low,double high){if(!o.find(key))return;double v=0;number(o,key,v,low,high);if(ok)out=v;};
 maybe("heroHp",t.heroHp,1,1000000);maybe("heroDamage",t.heroDamage,0,1000000);maybe("foeHp",t.foeHp,1,1000000);
 number(o,"foeSize",t.foeSize,10,200);number(o,"heroPower",t.heroPower,.05,20);number(o,"foePower",t.foePower,.05,20);number(o,"foeSpeed",t.foeSpeed,.1,5);
 whole(o,"foeAi",t.foeAi,0,4);number(o,"limit",t.limit,0,86400);number(o,"gloveInterval",t.gloveInterval,.1,5);
 const auto part=[&](const char* key,auto& slot,auto read){const auto* v=o.find(key);if(!v)return;if(!v->isObject()){ok=false;return;}if(!slot)slot.emplace();read(*v,*slot);};
 part("blasts",t.blasts,[&](const json::Value& v,BlastRule& r){number(v,"interval",r.interval,.5,3600);number(v,"warning",r.warning,.1,30);number(v,"damage",r.damage,0,1000000);number(v,"radius",r.radius,.02,.5);});
 part("treasure",t.treasure,[&](const json::Value& v,TreasureRule& r){whole(v,"claims",r.claims,0,1000);number(v,"heal",r.heal,0,1000000);number(v,"respawn",r.respawn,0,3600);});
 part("stress",t.stress,[&](const json::Value& v,StressRule& r){number(v,"interval",r.interval,.5,3600);number(v,"step",r.step,0,20);number(v,"max",r.max,1,50);});
 part("volume",t.volume,[&](const json::Value& v,VolumeRule& r){number(v,"interval",r.interval,.5,3600);number(v,"duration",r.duration,0,3600);number(v,"multiplier",r.multiplier,.05,20);});
 part("lights",t.lights,[&](const json::Value& v,LightsRule& r){number(v,"interval",r.interval,.5,3600);number(v,"duration",r.duration,0,3600);number(v,"cone",r.cone,.1,5);number(v,"noteSpeed",r.noteSpeed,.25,5);});
 part("waves",t.waves,[&](const json::Value& v,WaveRule& r){whole(v,"groups",r.groups,1,10);whole(v,"size",r.size,1,3);number(v,"hp",r.hp,1,1000000);number(v,"damage",r.damage,0,1000000);});
 if(t.waves&&t.waves->groups*t.waves->size>10)ok=false;
 return ok;}
inline Catalog load(){
 Catalog c;struct Item {int order;Definition d;};std::vector<Item> items;
 const auto keep=[&](const std::string& s){c.text.push_back(s);return std::string_view(c.text.back());};
 for(const auto& file:gfChallengeFiles){if(!file[0])break;
  try{const auto manifest=json::parse(file[0]),data=json::parse(file[1]);const auto text=[&](const json::Value& o,const char* key){const auto* v=o.find(key);return v&&v->isString()?v->string:std::string();};
   if(text(manifest,"format")!="guy-fights.challenge"||text(data,"format")!="guy-fights.challenge-data")continue;
   Definition d;d.id=keep(text(data,"id"));d.name=keep(text(data,"name"));d.description=keep(text(data,"description"));d.modifier=keep(text(data,"modifier"));d.summary=keep(text(data,"summary"));
   const auto diff=text(data,"difficulty");if(diff=="Easy")d.difficulty=Difficulty::Easy;else if(diff=="Medium")d.difficulty=Difficulty::Medium;else if(diff=="Hard")d.difficulty=Difficulty::Hard;else continue;
   const auto left=guyOf(text(data,"left"));const auto rule=ruleOf(text(data,"rule"));if(!left||!rule||d.id.empty())continue;d.left=*left;d.rule=*rule;
   if(const auto* r=data.find("right");r&&r->isString()){const auto right=guyOf(r->string);if(!right)continue;d.right=*right;}else if(d.rule!=Rule::Waves)continue;
   if(const auto* u=data.find("unlocks");u&&u->isString()){const auto unlock=guyOf(u->string);if(!unlock)continue;d.unlocks=*unlock;}
   if(const auto* l=data.find("limit");l&&l->isNumber()&&std::isfinite(l->number)&&l->number>=0)d.limit=l->number;
   {Tuning normal;normal.limit=d.limit;if(const auto* base=data.find("tuning");base&&!readTuning(*base,normal))continue;
    if((d.rule==Rule::Waves)!=normal.waves.has_value())continue;
    const auto* tiers=data.find("tiers");bool good=true;for(int i=0;i<tierCount;++i){Tuning t=normal;if(tiers)if(const auto* change=tiers->find(tierKey(Tier(i))))good=good&&readTuning(*change,t);d.tiers[std::size_t(i)]=t;}if(!good)continue;d.limit=d.tuning().limit;}
   if(const auto* r=data.find("rating");r&&r->isNumber())d.rating=std::clamp(int(r->number),1,5);if(const auto* q=data.find("quickWin");q&&q->isNumber()&&std::isfinite(q->number)&&q->number>=0)d.quickWin=q->number;
   for(const char* key:{"objectives","changes"}){const auto* list=data.find(key);if(!list||!list->isArray())continue;for(const auto& v:list->array)if(v.isString())(std::string(key)=="objectives"?d.objectives:d.changes).push_back(keep(v.string));}
   if(d.objectives.empty())continue;int order=1000;if(const auto* o=manifest.find("order");o&&o->isNumber())order=int(o->number);items.push_back({order,std::move(d)});}catch(const std::exception&){}}
 std::stable_sort(items.begin(),items.end(),[](const Item& a,const Item& b){return a.order<b.order;});for(auto& i:items)c.all.push_back(std::move(i.d));return c;}
}
inline const std::vector<Definition>& catalog(){static const detail::Catalog c=detail::load();return c.all;}
}
