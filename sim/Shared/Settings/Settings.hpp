#pragma once
#include "Settings/SettingsTable.hpp"
#include <algorithm>
#include <cmath>
#include <istream>
#include <optional>
#include <map>
#include <ostream>
#include <string>
#include <unordered_map>
// General Settings values with the 0.7.1 defaults, ranges and option lists (SettingsTable.hpp is generated from game.html).
namespace gf::settings {
inline const Item* find(std::string_view id){static const auto index=[]{std::unordered_map<std::string_view,const Item*> m;for(const auto* tab:tabs)for(const auto& item:*tab)if(item.kind>=Kind::Check&&item.kind<=Kind::Select&&!item.id.empty())m.emplace(item.id,&item);return m;}();const auto at=index.find(id);return at==index.end()?nullptr:at->second;}
inline bool numeric(Kind k){return k==Kind::Check||k==Kind::Range||k==Kind::Number||k==Kind::Color||k==Kind::Select;}
// A value is valid when it is finite and inside the control's range (select: a real option index; check: 0 or 1; color: 24-bit).
inline std::optional<double> normalize(const Item& item,double value){
 if(!std::isfinite(value))return std::nullopt;
 switch(item.kind){
  case Kind::Check:return value==0||value==1?std::optional(value):std::nullopt;
  case Kind::Select:return value>=0&&value<double(item.options.size())&&value==std::floor(value)?std::optional(value):std::nullopt;
  case Kind::Color:return value>=0&&value<=16777215&&value==std::floor(value)?std::optional(value):std::nullopt;
  case Kind::Range:case Kind::Number:{double v=std::clamp(value,item.low,item.high);if(item.kind==Kind::Range&&item.step>0)v=std::clamp(std::round((v-item.low)/item.step)*item.step+item.low,item.low,item.high);return v;}
  default:return std::nullopt;}}
// Session 120: the one theme list of earlier versions became a theme and a Light or Dark choice.
struct LegacyTheme {std::string_view old,style,mode;};
inline constexpr LegacyTheme legacyThemes[]={{"system","classic","system"},{"light","classic","light"},{"lighter","classic","light"},{"simple-dark","classic","dark"},{"darker","night","dark"},{"cyber","cyber","dark"}};
class Store {
 std::map<std::string,double,std::less<>> values_;std::map<std::string,std::string,std::less<>> text_;
 public:
 double get(std::string_view id)const{const auto* item=find(id);if(!item)return 0;const auto at=values_.find(id);return at==values_.end()?item->fallback:at->second;}
 bool flag(std::string_view id)const{return get(id)!=0;}
 // Select controls: the option's value string (for example "simple-dark").
 std::string_view option(std::string_view id)const{const auto* item=find(id);if(!item||item->kind!=Kind::Select||item->options.empty())return {};const auto index=std::size_t(get(id));return item->options[std::min(index,item->options.size()-1)].value;}
 std::string_view text(std::string_view id)const{const auto at=text_.find(id);return at==text_.end()?std::string_view{}:std::string_view(at->second);}
 bool set(std::string_view id,double value){const auto* item=find(id);if(!item||!numeric(item->kind))return false;const auto v=normalize(*item,value);if(!v)return false;if(*v==item->fallback)values_.erase(std::string(id));else values_[std::string(id)]=*v;return true;}
 bool setOption(std::string_view id,std::string_view value){const auto* item=find(id);if(!item||item->kind!=Kind::Select)return false;for(std::size_t i=0;i<item->options.size();++i)if(item->options[i].value==value)return set(id,double(i));return false;}
 bool setLegacyTheme(std::string_view old){for(const auto& t:legacyThemes)if(t.old==old){setOption("themeStyleInput",t.style);setOption("themeModeInput",t.mode);return true;}return false;}
 bool setText(std::string_view id,std::string value){const auto* item=find(id);if(!item||item->kind!=Kind::Text||value.size()>64)return false;if(value.empty())text_.erase(std::string(id));else text_[std::string(id)]=std::move(value);return true;}
 void reset(std::string_view id){values_.erase(std::string(id));text_.erase(std::string(id));}
 void resetAll(){values_.clear();text_.clear();}
 bool isDefault(std::string_view id)const{return !values_.contains(id)&&!text_.contains(id);}
 std::size_t changed()const{return values_.size()+text_.size();}
 // "Settings1 <n> (id value)… <m> (id length text)…": only changed values are written.
 void write(std::ostream& out)const{const auto precision=out.precision(17);out<<"Settings1 "<<values_.size();for(const auto& [id,v]:values_)out<<' '<<id<<' '<<v;out<<' '<<text_.size();for(const auto& [id,v]:text_)out<<' '<<id<<' '<<v.size()<<' '<<v;out.precision(precision);}
 // Strict: any unknown id, bad value or malformed record rejects the whole record and leaves the store unchanged.
 bool read(std::istream& in){std::string marker;std::size_t count{};if(!(in>>marker>>count)||marker!="Settings1"||count>1024)return false;Store next;
  for(std::size_t i=0;i<count;++i){std::string id;double v{};if(!(in>>id>>v))return false;if(id=="themeInput"){if(v!=0&&v!=1&&v!=2&&v!=3&&v!=4&&v!=5)return false;next.setLegacyTheme(legacyThemes[int(v)].old);continue;}if(!next.set(id,v))return false;}
  std::size_t texts{};if(!(in>>texts)||texts>64)return false;for(std::size_t i=0;i<texts;++i){std::string id;std::size_t length{};if(!(in>>id>>length)||length>64||in.get()!=' ')return false;std::string value(length,'\0');if(length&&!in.read(value.data(),std::streamsize(length)))return false;if(!next.setText(id,std::move(value)))return false;}
  *this=std::move(next);return true;}
};
}
