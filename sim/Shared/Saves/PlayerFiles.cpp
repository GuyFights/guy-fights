#include "Saves/PlayerFiles.hpp"
#include "Saves/ProgressSave.hpp"
#include "Mods/Json.hpp"
namespace gf::files {
TierFile readChallengeTiers(const std::string& text,challenge::Progress& progress,challenge::Tier& selected){
 try{if(text.size()>saves::maxBytes)throw std::runtime_error("too big");const auto root=json::parse(text);const auto* format=root.find("format");const auto* version=root.find("formatVersion");
  if(!format||!format->isString()||format->string!="guy-fights.challenge-tiers"||!version||!version->isNumber())throw std::runtime_error("not a tier file");
  if(version->number!=1)return TierFile::Newer;
  if(const auto* t=root.find("selectedTier");t&&t->isNumber()&&t->number>=0&&t->number<challenge::tierCount)selected=challenge::Tier(int(t->number));
  if(const auto* t=root.find("tiers"))saves::readTiers(*t,progress);return TierFile::Loaded;}
 catch(const std::exception&){return TierFile::Damaged;}}
std::string writeChallengeTiers(const challenge::Progress& progress,challenge::Tier selected,bool fileExists){
 const auto tiers=saves::writeTiers(progress);if(tiers.object.empty()&&selected==challenge::Tier::Normal&&!fileExists)return {};
 auto root=json::Value::makeObject();root.set("format",json::Value::make("guy-fights.challenge-tiers"));root.set("formatVersion",json::Value::make(1));root.set("selectedTier",json::Value::make(int(selected)));root.set("tiers",tiers);
 return json::dump(root,1)+"\n";}
}
