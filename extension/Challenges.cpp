#include "Challenges.hpp"
#include "Areas/ArenaDesigns.hpp"
#include "Sprites.hpp"
#include <godot_cpp/variant/packed_string_array.hpp>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
using gfbridge::text;
namespace {
namespace ch=gf::challenge;
std::string lower(std::string_view s){std::string out(s);for(auto& c:out)c=char(std::tolower(static_cast<unsigned char>(c)));return out;}
std::vector<const ch::Definition*> sorted(){std::vector<const ch::Definition*> out;for(const auto& d:ch::catalog())out.push_back(&d);std::stable_sort(out.begin(),out.end(),[](auto a,auto b){if(a->rating!=b->rating)return a->rating<b->rating;const auto x=lower(a->name),y=lower(b->name);return x!=y?x<y:a->id<b->id;});return out;}
std::string runTime(double seconds){const long long hundredths=std::llround(seconds*100),whole=hundredths/100;char out[48];std::snprintf(out,sizeof out,"%lld:%02lld.%02lld",whole/60,whole%60,hundredths%100);return out;}
PackedStringArray lines(const std::vector<std::string>& in){PackedStringArray out;for(const auto& s:in)out.push_back(text(s));return out;}
PackedStringArray lines(const std::vector<std::string_view>& in){PackedStringArray out;for(const auto& s:in)out.push_back(text(s));return out;}
ch::Tier tierOf(int tier){return ch::Tier(std::clamp(tier,0,ch::tierCount-1));}
}
namespace gfchallenge {
gf::challenge::Progress progressOf(GuyProfile& profile){
 auto out=profile.ui().challenges;
 if(const auto& kept=profile.files.tierProgress){for(const auto& [id,r]:kept->completed)out.completed.emplace(id,r);out.other=kept->other;out.assisted=kept->assisted;}
 return out;}
void keep(GuyProfile& profile,const gf::challenge::Progress& progress){
 profile.ui().challenges.completed=progress.completed;
 bool others=false;for(int t=0;t<ch::tierCount;++t)others=others||!progress.other[std::size_t(t)].empty()||!progress.assisted[std::size_t(t)].empty();
 if(others||profile.files.tierProgress){if(!profile.files.tierProgress)profile.files.tierProgress.emplace();profile.files.tierProgress->other=progress.other;profile.files.tierProgress->assisted=progress.assisted;}}
}

void GuyChallenges::_bind_methods(){
 ClassDB::bind_static_method("GuyChallenges",D_METHOD("list","profile"),&GuyChallenges::list);ClassDB::bind_static_method("GuyChallenges",D_METHOD("info","profile","id","tier"),&GuyChallenges::info);
 ClassDB::bind_static_method("GuyChallenges",D_METHOD("selected_tier","profile"),&GuyChallenges::selected_tier);ClassDB::bind_static_method("GuyChallenges",D_METHOD("set_tier","profile","tier"),&GuyChallenges::set_tier);
 ClassDB::bind_static_method("GuyChallenges",D_METHOD("next","profile","id","tier"),&GuyChallenges::next);
}
Array GuyChallenges::list(const Ref<GuyProfile>& profile){
 Array out;if(profile.is_null())return out;const auto progress=gfchallenge::progressOf(*profile.ptr());
 for(const auto* d:sorted()){Dictionary item;item["id"]=text(d->id);item["name"]=text(d->name);item["rating"]=d->rating;item["rating_name"]=text(ch::ratingName(d->rating));item["done"]=progress.done(d->id);item["locked"]=d->unlocks.has_value()&&!progress.earned(d->id);out.push_back(item);}
 return out;}
Dictionary GuyChallenges::info(const Ref<GuyProfile>& profile,const String& id,int given){
 Dictionary out;if(profile.is_null())return out;const std::string key=text(id);const auto* d=ch::find(key);if(!d)return out;const auto progress=gfchallenge::progressOf(*profile.ptr());const auto tier=tierOf(given);const auto& tune=d->tuning(tier);
 out["id"]=id;out["name"]=text(d->name);out["rating"]=d->rating;out["rating_name"]=text(ch::ratingName(d->rating));out["done"]=progress.done(d->id);
 out["objectives"]=lines(d->objectives);out["limit_line"]=text(ch::limitLine(*d,tier));out["summary"]=text(d->summary);out["tier_lines"]=lines(ch::tierLines(*d,tier));out["changes"]=lines(d->changes);out["description"]=text(d->description);
 out["left"]=int(d->left);out["right"]=d->right?int(*d->right):-1;out["honor"]=d->rule==ch::Rule::Honor;out["foe_size"]=tune.foeSize;out["wave_groups"]=tune.waves?tune.waves->groups:0;out["wave_size"]=tune.waves?tune.waves->size:0;
 if(d->unlocks){out["unlocks"]=text(std::string_view(gf::definition(*d->unlocks).name));out["earned"]=progress.earned(d->id);}
 for(const auto& design:gf::arena::challenges())if(design.id==d->id){out["arena_name"]=text(std::string_view(design.name));out["arena_purpose"]=text(std::string_view(design.purpose));break;}
 if(const auto* area=gf::layout::forChallenge(d->id))out["layout"]=layoutDictionary(*area,false,false);
 Array tiers;for(int i=0;i<ch::tierCount;++i){const auto t=ch::Tier(i);const auto* clean=progress.find(d->id,t);const auto* helped=progress.find(d->id,t,true);Dictionary item;item["name"]=text(std::string_view(ch::tierName(t)));item["cleared"]=progress.cleared(d->id,t);
  std::string best=clean&&!clean->times.empty()?runTime(clean->bestTime):"-";if(helped&&!helped->times.empty())best+="   (with help "+runTime(helped->bestTime)+")";item["best"]=text(best);tiers.push_back(item);}
 out["tiers"]=tiers;
 PackedStringArray times;int wins=0;if(const auto* r=progress.find(d->id,tier);r&&!r->times.empty()){wins=r->wins;int rank=1;for(const auto& run:r->times){if(rank++>10)break;times.push_back(text(runTime(run.elapsed)));}}
 out["wins"]=wins;out["times"]=times;
 // For the little scene of the card.
 out["henchman"]=int(gf::Guy::Henchman);out["pirate"]=int(gf::Guy::Pirate);out["pirate_reach"]=gf::definition(gf::Guy::Pirate).value("reach",1.0);out["cutlass"]=gfsprites::textOf(gfsprites::effect("pirate_cutlass"));out["pistol"]=gfsprites::textOf(gfsprites::effect("pirate_pistol"));
 return out;}
int GuyChallenges::selected_tier(const Ref<GuyProfile>& profile){return profile.is_null()?1:int(profile->files.selectedTier);}
void GuyChallenges::set_tier(const Ref<GuyProfile>& profile,int tier){
 if(profile.is_null())return;profile->files.selectedTier=tierOf(tier);if(!profile->files.tierProgress&&profile->files.selectedTier!=ch::Tier::Normal)profile->files.tierProgress.emplace();}
String GuyChallenges::next(const Ref<GuyProfile>& profile,const String& id,int given){
 if(profile.is_null())return String();const auto progress=gfchallenge::progressOf(*profile.ptr());const auto all=sorted();const std::string key=text(id);std::size_t at=0;for(std::size_t i=0;i<all.size();++i)if(all[i]->id==key)at=i;
 for(std::size_t step=1;step<all.size();++step){const auto* d=all[(at+step)%all.size()];if(!progress.cleared(d->id,tierOf(given)))return text(d->id);}
 return text(all[(at+1)%all.size()]->id);}
