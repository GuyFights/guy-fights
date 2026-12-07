#include "Skins.hpp"
#include "SkinTable.hpp"
#include "Common.hpp"
#include "Mods/Json.hpp"
#include "Mods/Zip.hpp"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
using gfbridge::text;
using gfbridge::path;
namespace {
namespace fs=std::filesystem;
namespace json=gf::json;
namespace zip=gf::zip;
std::string utf8(const fs::path& p){const auto u=p.u8string();return std::string(reinterpret_cast<const char*>(u.data()),u.size());}
std::string readAll(const fs::path& p){std::ifstream in(p,std::ios::binary);return std::string((std::istreambuf_iterator<char>(in)),{});}
bool png(const fs::path& p){std::ifstream in(p,std::ios::binary);char h[8]{};in.read(h,8);return in.gcount()==8&&std::string(h,8)=="\x89PNG\r\n\x1a\n";}
bool pngBytes(const std::string& b){return b.size()>8&&b.compare(1,3,"PNG")==0;}
bool pakFile(const fs::path& p){std::string s=utf8(p.extension());for(auto& c:s)c=char(std::tolower(static_cast<unsigned char>(c)));return s==".pak";}
std::string safeName(std::string name){for(auto& c:name)if(c=='/'||c=='\\'||c==':'||c=='*'||c=='?'||c=='"'||c=='<'||c=='>'||c=='|'||static_cast<unsigned char>(c)<32)c='_';return name.empty()?"skin":name.substr(0,60);}
bool guyId(int guy){return guy>=0&&guy<int(gf::roster.size());}
gf::files::Skins& skinsOf(const Ref<GuyProfile>& profile){if(!profile->files.skins)profile->files.skins.emplace();return *profile->files.skins;}
// The chosen skin of a Guy, or null.
const gf::files::SkinEntry* chosen(const Ref<GuyProfile>& profile,int guy){
 if(profile.is_null()||!profile->files.skins)return nullptr;const auto& s=*profile->files.skins;const auto list=s.list.find(guy);const auto sel=s.selected.find(guy);
 if(list==s.list.end()||sel==s.selected.end()||sel->second<0||sel->second>=int(list->second.size()))return nullptr;return &list->second[std::size_t(sel->second)];}
// Whether a file lies inside the profile folder: only those are ever deleted.
bool own(const Ref<GuyProfile>& profile,const fs::path& file){
 if(profile->folder.is_empty())return false;std::error_code ec;const auto base=fs::weakly_canonical(path(profile->folder),ec),at=fs::weakly_canonical(file,ec);const auto rel=at.lexically_relative(base);return !rel.empty()&&*rel.begin()!="..";}
// The skin as a .pak: skin.json (format guy-fights.skin, version 1) and the sprites.
std::string package(int guy,const gf::files::SkinEntry& skin){
 json::Value m=json::Value::makeObject();m.set("format",json::Value::make("guy-fights.skin"));m.set("version",json::Value::make(1));m.set("guy",json::Value::make(std::string(gf::roster[std::size_t(guy)].name)));m.set("name",json::Value::make(skin.name));
 json::Value sprites=json::Value::makeArray();std::vector<zip::Entry> entries;int n=0;for(const auto& f:skin.files){const std::string at="sprites/"+std::to_string(++n)+".png";sprites.push(json::Value::make(at));entries.push_back({at,readAll(fs::u8path(f))});}
 m.set("sprites",sprites);entries.insert(entries.begin(),{"skin.json",json::dump(m,2)+"\n"});return zip::write(entries);}
// Stores a validated skin: the PNG sprites (what is drawn) and the .pak they came in or were packaged into.
std::string commit(const Ref<GuyProfile>& profile,int guy,const std::string& name,const std::vector<std::string>& pngs,const std::string& pak){
 if(profile->folder.is_empty())return "There is no folder to keep skins in.";auto& skins=skinsOf(profile);auto& list=skins.list[guy];if(list.size()>=24)return "Remove a skin first; up to 24 per Guy.";
 std::error_code ec;auto stamp=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();fs::path folder;do{folder=path(profile->folder)/"skins"/std::to_string(guy)/std::to_string(stamp++);}while(fs::exists(folder,ec));fs::create_directories(folder,ec);
 gf::files::SkinEntry s;s.name=name.substr(0,80);for(auto& c:s.name)if(c=='\t'||c=='\n'||c=='\r')c=' ';int n=0;
 for(const auto& bytes:pngs){const auto target=folder/(std::to_string(++n)+".png");std::ofstream out(target,std::ios::binary|std::ios::trunc);out.write(bytes.data(),std::streamsize(bytes.size()));if(!out)return "Could not store the skin.";s.files.push_back(utf8(target));}
 {const std::string packed=pak.empty()?package(guy,s):pak;std::ofstream out(folder/"skin.pak",std::ios::binary|std::ios::trunc);out.write(packed.data(),std::streamsize(packed.size()));}
 list.push_back(std::move(s));skins.selected[guy]=int(list.size())-1;GuySkins::apply(profile);return "Skin added.";}
// A skin .pak: skin.json names the Guy and the skin and lists the sprites. Nothing in it is run.
std::string importPak(const Ref<GuyProfile>& profile,const fs::path& file){
 try{std::error_code ec;const auto size=fs::file_size(file,ec);if(ec||size>40u*1024*1024)throw std::runtime_error("Choose a skin .pak up to 40 MB.");const std::string bytes=readAll(file);
  zip::Limits limits;limits.archive=40u*1024*1024;limits.entries=64;limits.file=8u*1024*1024;limits.total=64u*1024*1024;const auto entries=zip::read(bytes,limits);
  const zip::Entry* info=nullptr;for(const auto& e:entries)if(e.path=="skin.json")info=&e;if(!info)throw std::runtime_error("skin.json is missing at the root of the .pak.");
  json::Value m;try{m=json::parse(info->bytes);}catch(const json::ParseError&){throw std::runtime_error("skin.json is not valid JSON.");}
  const auto* format=m.find("format");const auto* version=m.find("version");const auto* guyName=m.find("guy");const auto* name=m.find("name");const auto* sprites=m.find("sprites");
  if(!m.isObject()||json::hasUnsafeKey(m)||!format||!format->isString()||format->string!="guy-fights.skin"||!version||!version->isNumber()||version->number!=1)throw std::runtime_error("This is not a Guy Fights skin.");
  if(!guyName||!guyName->isString()||!name||!name->isString()||name->string.empty()||name->string.size()>80||!sprites||!sprites->isArray()||sprites->array.empty()||sprites->array.size()>16)throw std::runtime_error("skin.json needs a guy, a name and 1 to 16 sprites.");
  int guy=-1;for(std::size_t i=0;i<gf::roster.size();++i)if(gf::roster[i].available&&guyName->string==gf::roster[i].name)guy=int(i);if(guy<0)throw std::runtime_error("This skin is for "+guyName->string+", who is not in this game.");
  std::vector<std::string> pngs;for(const auto& p:sprites->array){if(!p.isString()||!zip::safePath(p.string))throw std::runtime_error("skin.json names an unsafe sprite path.");const zip::Entry* sprite=nullptr;for(const auto& e:entries)if(e.path==p.string)sprite=&e;if(!sprite||!pngBytes(sprite->bytes))throw std::runtime_error("A sprite is missing or is not a PNG: "+p.string);pngs.push_back(sprite->bytes);}
  auto said=commit(profile,guy,name->string,pngs,bytes);if(said=="Skin added.")said="Skin added for "+guyName->string+".";return said;}
 catch(const std::exception& e){return std::string("Could not import the skin: ")+e.what();}}
}
void GuySkins::_bind_methods(){
 ClassDB::bind_static_method("GuySkins",D_METHOD("apply","profile"),&GuySkins::apply);ClassDB::bind_static_method("GuySkins",D_METHOD("info","profile","guy"),&GuySkins::info);
 ClassDB::bind_static_method("GuySkins",D_METHOD("choose","profile","guy","value"),&GuySkins::choose);ClassDB::bind_static_method("GuySkins",D_METHOD("add","profile","guy","files"),&GuySkins::add);
 ClassDB::bind_static_method("GuySkins",D_METHOD("export_to","profile","guy","file"),&GuySkins::export_to);ClassDB::bind_static_method("GuySkins",D_METHOD("export_name","profile","guy"),&GuySkins::export_name);
 ClassDB::bind_static_method("GuySkins",D_METHOD("localize","profile","from"),&GuySkins::localize);}
void GuySkins::apply(const Ref<GuyProfile>& profile){
 auto& table=gfskins::table();table.clear();if(profile.is_null()||!profile->files.skins)return;
 for(const auto& [guy,list]:profile->files.skins->list){const auto* s=chosen(profile,guy);if(!s||!guyId(guy))continue;
  // As in the C++ game, a file that does not load is left out and the ones after it move up.
  std::vector<std::string> files;for(const auto& f:s->files)if(files.size()<gf::roster[std::size_t(guy)].frames.size()&&png(fs::u8path(f)))files.push_back(f);if(!files.empty())table[guy]=files;}}
Dictionary GuySkins::info(const Ref<GuyProfile>& profile,int guy){
 Dictionary d;PackedStringArray names;int selected=-1;
 if(profile.is_valid()&&profile->files.skins){const auto& s=*profile->files.skins;if(const auto list=s.list.find(guy);list!=s.list.end()){for(const auto& e:list->second)names.push_back(text(e.name));if(const auto sel=s.selected.find(guy);sel!=s.selected.end()&&sel->second>=0&&sel->second<int(list->second.size()))selected=sel->second;}}
 d["names"]=names;d["selected"]=selected;return d;}
void GuySkins::choose(const Ref<GuyProfile>& profile,int guy,int value){
 if(profile.is_null()||!guyId(guy))return;auto& skins=skinsOf(profile);auto& list=skins.list[guy];if(!skins.selected.count(guy))skins.selected[guy]=-1;int& sel=skins.selected[guy];
 if(value==0)sel=-1;else if(value>0&&value<=int(list.size()))sel=value-1;
 else if(sel>=0&&sel<int(list.size())){std::error_code ec;for(const auto& f:list[std::size_t(sel)].files)if(own(profile,fs::u8path(f)))fs::remove(fs::u8path(f),ec);list.erase(list.begin()+sel);sel=-1;}
 apply(profile);}
// Frontend::addSkin.
String GuySkins::add(const Ref<GuyProfile>& profile,int guy,const PackedStringArray& files){
 if(profile.is_null()||!guyId(guy)||files.is_empty())return "Choose PNG images up to 8 MB each, or a skin .pak.";
 try{if(files.size()==1&&pakFile(path(files[0])))return text(importPak(profile,path(files[0])));
  std::vector<std::string> pngs;std::error_code ec;for(int i=0;i<files.size()&&pngs.size()<16;++i){const auto f=path(files[i]);if(fs::file_size(f,ec)>8u*1024*1024||ec)continue;auto bytes=readAll(f);if(pngBytes(bytes))pngs.push_back(std::move(bytes));}
  if(pngs.empty())return "Choose PNG images up to 8 MB each, or a skin .pak.";return text(commit(profile,guy,utf8(path(files[0]).stem()),pngs,""));}
 catch(const std::exception& e){return text(std::string("Could not add the skin: ")+e.what());}}
String GuySkins::export_to(const Ref<GuyProfile>& profile,int guy,const String& file){
 const auto* skin=guyId(guy)?chosen(profile,guy):nullptr;if(!skin||skin->files.empty())return "Choose a skin first.";
 try{std::string bytes;const auto packed=fs::u8path(skin->files.front()).parent_path()/"skin.pak";std::error_code ec;if(fs::exists(packed,ec))bytes=readAll(packed);if(bytes.empty())bytes=package(guy,*skin);
  std::ofstream out(path(file),std::ios::binary|std::ios::trunc);out.write(bytes.data(),std::streamsize(bytes.size()));return out?"Skin exported.":"Could not write the file.";}
 catch(const std::exception&){return "Could not write the file.";}}
String GuySkins::export_name(const Ref<GuyProfile>& profile,int guy){const auto* skin=chosen(profile,guy);return text(safeName(skin?skin->name:std::string("skin"))+".pak");}
void GuySkins::localize(const Ref<GuyProfile>& profile,const String& from){
 if(profile.is_null()||!profile->files.skins||profile->folder.is_empty())return;std::error_code ec;const auto source=fs::weakly_canonical(path(from),ec),target=path(profile->folder);
 for(auto& [guy,list]:profile->files.skins->list)for(auto& skin:list)for(auto& f:skin.files){const auto rel=fs::weakly_canonical(fs::u8path(f),ec).lexically_relative(source);if(rel.empty()||*rel.begin()=="..")continue;const auto copy=target/rel;if(fs::is_regular_file(copy,ec))f=utf8(copy);}
 apply(profile);}
