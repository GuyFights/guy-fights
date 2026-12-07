#include "Areas/ArenaDesigns.hpp"
#include "Mods/Json.hpp"
#include "AssetData.hpp"
#include <algorithm>
// The built-in layouts: the Classic box and the presets (Assets/Areas/<id>/manifest.json + area.json), and one layout for each Challenge
// (the "area" of Assets/Challenges/<id>/challenge.json). The files are put into the program when the game is built (CMakeLists.txt).
// A folder whose files are damaged or fail the layout checks is left out; the Classic box must be there.
namespace gf::layout {
namespace {
struct Entry {int order{};Layout layout;};
std::vector<Layout> loadAreas(){
 std::vector<Entry> found;
 for(const auto& file:gfAreaFiles){if(!file[0])break;
  try{const auto manifest=json::parse(file[0]);const auto* format=manifest.find("format");if(!format||!format->isString()||format->string!="guy-fights.area")continue;
   auto loaded=fromJson(file[1]);if(!loaded.ok())continue;Layout l=*loaded.layout;l.source=Source::BuiltIn;
   if(const auto* id=manifest.find("id");id&&id->isString())l.id=id->string;if(const auto* name=manifest.find("name");name&&name->isString())l.name=name->string;
   if(const auto* c=manifest.find("classic");c&&c->isBool())l.classic=c->boolean;int order=1000;if(const auto* o=manifest.find("order");o&&o->isNumber())order=int(o->number);
   found.push_back({order,std::move(l)});}catch(const std::exception&){}}
 std::stable_sort(found.begin(),found.end(),[](const Entry& a,const Entry& b){return a.order<b.order;});
 std::vector<Layout> all;for(auto& e:found)all.push_back(std::move(e.layout));return all;}
struct Story {std::string challenge;Layout layout;};
std::vector<Story> loadStories(){
 std::vector<Story> all;
 for(const auto& file:gfChallengeFiles){if(!file[0])break;
  try{const auto data=json::parse(file[1]);const auto* id=data.find("id");const auto* area=data.find("area");if(!id||!id->isString()||!area||!area->isObject())continue;
   auto loaded=fromJson(json::dump(*area));if(!loaded.ok())continue;Layout l=*loaded.layout;l.source=Source::Challenge;l.id="challenge-"+id->string;all.push_back({id->string,std::move(l)});}catch(const std::exception&){}}
 return all;}
}
const std::vector<Layout>& builtIns(){static const std::vector<Layout> all=loadAreas();return all;}
const Layout& classic(){return builtIns().front();}
const Layout* builtIn(std::string_view id){for(const auto& l:builtIns())if(l.id==id)return &l;return nullptr;}
const Layout* forChallenge(std::string_view challengeId){static const std::vector<Story> all=loadStories();for(const auto& s:all)if(challengeId==s.challenge)return &s.layout;return nullptr;}
namespace {
const arena::Design* designOf(const Layout& l){if(l.source!=Source::BuiltIn||l.classic)return nullptr;for(const auto& d:arena::presets())if(d.id==l.id)return &d;return nullptr;}
}
bool redrawn(const Layout& l){return designOf(l)!=nullptr;}
Sized sized(const Layout& l,double requested){
 const auto* d=designOf(l);if(!d)return {l,effectiveScale(l,requested)};
 Layout drawn=arena::generate(*d,requested);drawn.source=Source::BuiltIn;
 const double scale=effectiveScale(drawn,arena::worldScale(*d,requested));return {std::move(drawn),scale};}
double largestSize(const Layout& l){
 const auto* d=designOf(l);if(!d)return largestScale(l);const double grid=arena::largestGridFactor(*d);
 return std::min(scaleHigh,grid*largestScale(arena::generate(*d,grid)));}
double shownSize(const Layout& l,double requested){return redrawn(l)?std::clamp(requested,scaleLow,std::max(1.0,largestSize(l))):effectiveScale(l,requested);}
}
