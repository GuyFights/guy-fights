#pragma once
#include "Guys/Roster.hpp"
#include "Guys/ReleaseOrder.hpp"
#include <array>
#include <algorithm>
#include <numeric>
#include <vector>
#include <string>
namespace gf {
struct GuyList {
 enum class Order {Release,Alphabetical,Custom,Series};Order order{Order::Series};std::array<bool,51> hidden{};std::vector<int> custom;
 GuyList(){reset();}
 void reset(){order=Order::Series;hidden={};custom.clear();for(int i=5;i<=40;++i){if(i!=29&&i!=39)custom.push_back(i);if(i==35)custom.push_back(45);if(i==40)for(int added=46;added<=50;++added)custom.push_back(added);}custom.push_back(4);custom.push_back(39);for(int i=41;i<44;++i)custom.push_back(i);}
 std::vector<int> available(bool cactus,bool delta,bool includeHidden=false)const{auto result=custom;if(order!=Order::Custom){GuyList defaults;result=defaults.custom;if(order==Order::Series){auto rank=[](int id){const int r=seriesConfirmedRank(definition(static_cast<Guy>(id)).name);return r<0?100000:r;};std::stable_sort(result.begin(),result.end(),[&](int a,int b){return rank(a)<rank(b);});}   // the Guys after the confirmed 14 keep the game's own order (Guys/ReleaseOrder.hpp)
else if(order==Order::Alphabetical)std::stable_sort(result.begin(),result.end(),[](int a,int b){return std::string(definition(static_cast<Guy>(a)).name)<definition(static_cast<Guy>(b)).name;});}std::erase_if(result,[&](int id){return id==39&&!cactus||id>=41&&id<=43&&!delta||!roster[std::size_t(id)].available||!includeHidden&&hidden[std::size_t(id)];});{std::vector<int> mod;for(std::size_t id=std::size_t(builtinGuyCount);id<roster.size();++id)if(roster[id].available&&!roster[id].summon)mod.push_back(int(id));auto rank=[](int id){const auto it=std::find(modGuyOrder.begin(),modGuyOrder.end(),std::string(roster[std::size_t(id)].name));return it==modGuyOrder.end()?std::size_t(100000):std::size_t(it-modGuyOrder.begin());};std::stable_sort(mod.begin(),mod.end(),[&](int x,int y){return rank(x)<rank(y);});result.insert(result.end(),mod.begin(),mod.end());}return result;}
 std::vector<int> randomCandidates(bool cactus,bool delta)const{auto result=available(cactus,delta);std::erase_if(result,[](int id){return definition(static_cast<Guy>(id)).dummy;});return result;}
 bool move(int id,int direction,bool cactus,bool delta){auto list=available(cactus,delta,true);const auto found=std::find(list.begin(),list.end(),id);if(found==list.end())return false;const int at=int(found-list.begin()),to=at+direction;if(to<0||to>=int(list.size()))return false;std::swap(list[at],list[to]);for(int value:custom)if(std::find(list.begin(),list.end(),value)==list.end())list.push_back(value);custom=std::move(list);order=Order::Custom;return true;}
 // A list saved before the final six were added (44 flags, 40 ids) is accepted: the new Guys take their default places.
 bool restore(int mode,const std::string& flagsIn,const std::vector<int>& valuesIn){GuyList defaults;std::string flags=flagsIn;std::vector<int> values=valuesIn;
  if(flags.size()==44&&values.size()+6==defaults.custom.size()){flags.append(7,'0');std::vector<int> grown;for(int id:values){grown.push_back(id);if(id==35)grown.push_back(45);if(id==40)for(int added=46;added<=50;++added)grown.push_back(added);}values=std::move(grown);}
  if(mode<0||mode>3||flags.size()!=51||values.size()!=defaults.custom.size())return false;auto expected=defaults.custom,actual=values;std::sort(expected.begin(),expected.end());std::sort(actual.begin(),actual.end());if(expected!=actual||std::any_of(flags.begin(),flags.end(),[](char c){return c!='0'&&c!='1';}))return false;order=static_cast<Order>(mode);custom=values;for(int i=0;i<51;++i)hidden[i]=flags[i]=='1';return true;}
};
}
