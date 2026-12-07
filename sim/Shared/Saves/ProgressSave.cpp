#include "Saves/ProgressSave.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stdexcept>
namespace gf::saves {
namespace {
using json::Value;
bool good(double v){return std::isfinite(v)&&v>=0&&v<=1e12;}
bool stamp(double v){return std::isfinite(v)&&v>=0&&v<=1e15;}
const Value* member(const Value& v,const char* key){return v.find(key);}
void readRecords(const Value& done,challenge::Progress::Records& map){
  for(const auto& [id,entry]:done.object){if(id.empty()||id.size()>64||!entry.isObject())continue;const auto* at=entry.find("completedAt");if(!at||!at->isNumber()||!stamp(at->number))continue;
   challenge::Record r;r.completedAt=at->number;const auto* wins=entry.find("wins");r.wins=wins&&wins->isNumber()?int(std::clamp(std::round(wins->number),1.0,1e6)):1;
   if(const auto* last=entry.find("lastRun");last&&last->isObject()){const auto* e=last->find("elapsed");const auto* t=last->find("damageTaken");const auto* d=last->find("damageDealt");if(e&&t&&d&&e->isNumber()&&t->isNumber()&&d->isNumber()&&good(e->number)&&good(t->number)&&good(d->number)){r.hasLastRun=true;r.lastRun={e->number,t->number,d->number};}}
   auto num=[&](const char* key,double fallback){const auto* v=entry.find(key);return v&&v->isNumber()&&good(v->number)?v->number:fallback;};
   r.bestTime=num("bestTime",std::numeric_limits<double>::infinity());r.leastDamageTaken=num("leastDamageTaken",std::numeric_limits<double>::infinity());r.mostDamageDealt=num("mostDamageDealt",0);
   if(const auto* times=entry.find("times");times&&times->isArray())for(const auto& t:times->array){if(r.times.size()>=200)break;const auto* e=t.find("elapsed");const auto* c2=t.find("completedAt");if(e&&c2&&e->isNumber()&&c2->isNumber()&&good(e->number)&&stamp(c2->number))r.times.push_back({e->number,c2->number});}
   map[id]=r;}
}
Value writeRecords(const challenge::Progress::Records& map){Value completed=Value::makeObject();
 for(const auto& [id,r]:map){Value e=Value::makeObject();e.set("completedAt",Value::make(r.completedAt));e.set("wins",Value::make(r.wins));
  if(r.hasLastRun){Value last=Value::makeObject();last.set("elapsed",Value::make(r.lastRun.elapsed));last.set("damageTaken",Value::make(r.lastRun.damageTaken));last.set("damageDealt",Value::make(r.lastRun.damageDealt));e.set("lastRun",last);e.set("bestTime",Value::make(r.bestTime));e.set("leastDamageTaken",Value::make(r.leastDamageTaken));e.set("mostDamageDealt",Value::make(r.mostDamageDealt));}
  Value times=Value::makeArray();for(const auto& t:r.times){Value x=Value::makeObject();x.set("elapsed",Value::make(t.elapsed));x.set("completedAt",Value::make(t.completedAt));times.push(x);}e.set("times",times);completed.set(id,e);}
 return completed;}
std::string tierName(int t,bool assist){return std::string(challenge::tierKey(challenge::Tier(t)))+(assist?"Assisted":"");}
}
Value validate(const std::string& text){
 if(text.size()>maxBytes)throw std::runtime_error("Progress save exceeds 2 MiB.");
 Value save;try{save=json::parse(text);}catch(const json::ParseError&){throw std::runtime_error("Unsupported Guy Fights progress save.");}
 const auto* format=member(save,"format");const auto* version=member(save,"formatVersion");const auto* settings=member(save,"settings");
 if(!save.isObject()||!format||!format->isString()||format->string!="guy-fights.progress-save"||!version||!version->isNumber()||version->number!=1||!settings||!settings->isObject()||!member(*settings,"schema")||!member(*settings,"schema")->isNumber()||member(*settings,"schema")->number!=1)throw std::runtime_error("Unsupported Guy Fights progress save.");
 std::size_t entries=0;
 struct Walk {std::size_t& entries;void operator()(const Value& v,int depth)const{if(depth>36||++entries>120000)throw std::runtime_error("Progress save is too complex.");
   if(v.isObject()){for(const auto& [k,x]:v.object){if(k=="__proto__"||k=="prototype"||k=="constructor")throw std::runtime_error("Unsafe progress save key.");(*this)(x,depth+1);}}else if(v.isArray())for(const auto& x:v.array)(*this)(x,depth+1);}};
 Walk{entries}(save,0);return save;}
Value writeTiers(const challenge::Progress& progress){
 Value out=Value::makeObject();
 for(int t=0;t<challenge::tierCount;++t)for(const bool assist:{false,true}){const auto& map=progress.records(challenge::Tier(t),assist);if(!map.empty()&&!(t==int(challenge::Tier::Normal)&&!assist))out.set(tierName(t,assist),writeRecords(map));}
 return out;}
void readTiers(const Value& tiers,challenge::Progress& progress){
 if(!tiers.isObject())return;
 for(int t=0;t<challenge::tierCount;++t)for(const bool assist:{false,true}){if(t==int(challenge::Tier::Normal)&&!assist)continue;auto& map=progress.records(challenge::Tier(t),assist);map.clear();if(const auto* v=tiers.find(tierName(t,assist));v&&v->isObject())readRecords(*v,map);challenge::Progress::normalize(map);}}
ProgressData read(const Value& save){
 ProgressData out;const Value& settings=*save.find("settings");
 if(const auto* v=save.find("gameVersion");v&&v->isString())out.gameVersion=v->string;
 if(const auto* v=settings.find("build");v&&v->isNumber())out.gameBuild=v->number;
 if(const auto* v=settings.find("savedAt");v&&v->isNumber()&&stamp(v->number))out.savedAt=v->number;
 if(const auto* fields=settings.find("fields");fields&&fields->isObject())for(const auto& [id,v]:fields->object){if(id.empty()||id.size()>80)continue;if(v.isBool())out.fields[id]=v.boolean?"true":"false";else if(v.isNumber()){char b[40];std::snprintf(b,sizeof b,"%.17g",v.number);out.fields[id]=b;}else if(v.isString()&&v.string.size()<=4096)out.fields[id]=v.string;}
 if(const auto* v=settings.find("matchSpeed");v&&v->isNumber()&&v->number>=.1&&v->number<=1000000)out.matchSpeed=v->number;
 if(const auto* delta=settings.find("delta");delta&&delta->isObject())if(const auto* g=delta->find("guys");g&&g->isBool())out.packGuys=g->boolean;
 if(const auto* a=settings.find("achievements");a&&a->isObject()){achievements::Progress p;auto count=[&](const char* key){const auto* v=a->find(key);return v&&v->isNumber()?int(std::clamp(std::round(v->number),0.0,1e6)):0;};auto flag=[&](const char* key){const auto* v=a->find(key);return v&&v->isBool()&&v->boolean;};
  p.matchesStarted=count("matchesStarted");p.matchesFinished=count("matchesFinished");p.wins=count("wins");p.teamMatch=flag("teamMatch");p.zoneCreated=flag("zoneCreated");p.guyCreated=flag("guyCreated");p.modEnabled=flag("modEnabled");p.suddenDeath=flag("suddenDeath");p.boxingMatch=flag("boxingMatch");p.clearLoser=flag("clearLoser");p.treeRoom=flag("treeRoom");p.eggReceived=flag("eggReceived");p.packGuys=flag("deltaGuys");p.groovy=flag("groovy");
  if(const auto* u=a->find("unlocked");u&&u->isObject())for(const auto& [id,t]:u->object)if(id.size()<=64&&t.isNumber()&&stamp(t.number))p.unlocked[id]=t.number;
  achievements::evaluate(p,0);out.achievements=p;}
 if(const auto* st=settings.find("stats");st&&st->isObject()){stats::Stats s;auto count=[&](const char* key){const auto* v=st->find(key);return v&&v->isNumber()&&std::isfinite(v->number)?static_cast<long>(std::clamp(std::round(v->number),0.0,1e9)):0L;};auto number=[&](const char* key){const auto* v=st->find(key);return v&&v->isNumber()&&std::isfinite(v->number)?std::clamp(v->number,0.0,1e18):0.0;};
  s.started=count("started");s.simulations=count("simulations");s.fights=count("fights");s.finished=count("finished");s.won=count("won");s.lost=count("lost");s.drawn=count("drawn");s.suddenDeaths=count("suddenDeaths");s.streak=count("streak");s.bestStreak=count("bestStreak");s.seconds=number("seconds");s.longest=number("longest");s.since=number("since");
  if(const auto* g=st->find("guys");g&&g->isObject())for(const auto& [name,n]:g->object)if(!name.empty()&&name.size()<=80&&n.isNumber()&&std::isfinite(n.number)&&s.guys.size()<200)s.guys[name]=static_cast<long>(std::clamp(std::round(n.number),0.0,1e9));
  out.stats=s;}
 if(const auto* c=settings.find("challenges");c&&c->isObject())if(const auto* done=c->find("completed");done&&done->isObject()){
  readRecords(*done,out.challenges.completed);
  if(const auto* tiers=c->find("tiers");tiers&&tiers->isObject()){readTiers(*tiers,out.challenges);out.hasTiers=true;}
  out.challenges.normalize();out.hasChallenges=true;}
 return out;}
std::string write(const ProgressData& data,double exportedAt,const std::string& gameVersion){
 Value save=Value::makeObject();save.set("format",Value::make("guy-fights.progress-save"));save.set("formatVersion",Value::make(1));save.set("gameVersion",Value::make(gameVersion));save.set("exportedAt",Value::make(exportedAt));
 Value settings=Value::makeObject();settings.set("schema",Value::make(1));settings.set("version",Value::make(gameVersion));settings.set("build",Value::make(data.gameBuild));settings.set("savedAt",Value::make(exportedAt));
 Value fields=Value::makeObject();for(const auto& [id,text]:data.fields){if(text=="true")fields.set(id,Value::make(true));else if(text=="false")fields.set(id,Value::make(false));else fields.set(id,Value::make(text));}settings.set("fields",fields);
 if(data.matchSpeed)settings.set("matchSpeed",Value::make(*data.matchSpeed));
 Value challenges=Value::makeObject();
 challenges.set("completed",writeRecords(data.challenges.completed));challenges.set("tiers",writeTiers(data.challenges));settings.set("challenges",challenges);
 if(data.achievements){const auto& p=*data.achievements;Value a=Value::makeObject();a.set("matchesStarted",Value::make(p.matchesStarted));a.set("matchesFinished",Value::make(p.matchesFinished));a.set("wins",Value::make(p.wins));a.set("teamMatch",Value::make(p.teamMatch));a.set("zoneCreated",Value::make(p.zoneCreated));a.set("guyCreated",Value::make(p.guyCreated));a.set("modEnabled",Value::make(p.modEnabled));a.set("suddenDeath",Value::make(p.suddenDeath));a.set("boxingMatch",Value::make(p.boxingMatch));a.set("clearLoser",Value::make(p.clearLoser));a.set("treeRoom",Value::make(p.treeRoom));a.set("eggReceived",Value::make(p.eggReceived));a.set("deltaGuys",Value::make(p.packGuys));a.set("groovy",Value::make(p.groovy));Value u=Value::makeObject();for(const auto& [id,t]:p.unlocked)u.set(id,Value::make(t));a.set("unlocked",u);settings.set("achievements",a);}
 if(data.stats){const auto& s=*data.stats;Value st=Value::makeObject();const std::pair<const char*,long> counters[]={{"started",s.started},{"simulations",s.simulations},{"fights",s.fights},{"finished",s.finished},{"won",s.won},{"lost",s.lost},{"drawn",s.drawn},{"suddenDeaths",s.suddenDeaths},{"streak",s.streak},{"bestStreak",s.bestStreak}};
  for(const auto& [key,value]:counters)st.set(key,Value::make(double(value)));st.set("seconds",Value::make(s.seconds));st.set("longest",Value::make(s.longest));st.set("since",Value::make(s.since));
  Value guys=Value::makeObject();for(const auto& [name,n]:s.guys)guys.set(name,Value::make(double(n)));st.set("guys",guys);settings.set("stats",st);}
 if(data.packGuys){Value delta=Value::makeObject();delta.set("guys",Value::make(*data.packGuys));settings.set("delta",delta);}
 save.set("settings",settings);return json::dump(save,1)+"\n";}
}
