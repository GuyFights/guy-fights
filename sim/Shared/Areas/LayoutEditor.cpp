#include "Areas/LayoutEditor.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>
namespace gf::layout {
Editor::Editor(Layout start):current_(std::move(start)),saved_(current_){}
void Editor::remember(){if(stroke_){if(strokeSaved_)return;strokeSaved_=true;}undo_.push_back(current_);if(undo_.size()>96)undo_.erase(undo_.begin());redo_.clear();}
void Editor::beginStroke(){stroke_=true;strokeSaved_=false;}
void Editor::endStroke(){stroke_=false;strokeSaved_=false;}
bool Editor::paintSolid(int x,int y,bool solid){
 if(!current_.inside(x,y))return false;auto& tile=current_.tiles[current_.index(x,y)];const std::uint8_t wanted=solid?Solid:Empty;if(tile==wanted)return false;
 remember();tile=wanted;if(solid)current_.zones[current_.index(x,y)]=0;return true;}
bool Editor::paintZone(int x,int y,int value){
 if(!current_.inside(x,y)||value<0||value>zoneKinds||solidTile(current_.tile(x,y)))return false;auto& zone=current_.zones[current_.index(x,y)];if(zone==value)return false;remember();zone=std::uint8_t(value);return true;}
bool Editor::placeSpawn(int x,int y,int team,int slot){
 if(!current_.inside(x,y)||team<0||team>3||slot<0||slot>3)return false;
 for(auto& s:current_.spawns)if(s.team==team&&s.slot==slot){if(s.x==x&&s.y==y)return false;remember();s.x=x;s.y=y;return true;}
 for(auto& s:current_.spawns)if(s.x==x&&s.y==y)return false;
 if(int(current_.spawns.size())>=maxSpawns)return false;remember();current_.spawns.push_back({x,y,team,slot});return true;}
bool Editor::removeSpawnAt(int x,int y){
 for(std::size_t i=0;i<current_.spawns.size();++i)if(current_.spawns[i].x==x&&current_.spawns[i].y==y){remember();current_.spawns.erase(current_.spawns.begin()+std::ptrdiff_t(i));return true;}return false;}
bool Editor::placeHenchSpawn(int x,int y){
 if(!current_.inside(x,y))return false;for(const auto& s:current_.henchSpawns)if(s.x==x&&s.y==y)return false;if(int(current_.henchSpawns.size())>=maxHenchSpawns)return false;remember();current_.henchSpawns.push_back({x,y});return true;}
bool Editor::removeHenchSpawnAt(int x,int y){
 for(std::size_t i=0;i<current_.henchSpawns.size();++i)if(current_.henchSpawns[i].x==x&&current_.henchSpawns[i].y==y){remember();current_.henchSpawns.erase(current_.henchSpawns.begin()+std::ptrdiff_t(i));return true;}return false;}
bool Editor::resize(int width,int height){
 width=std::clamp(width,minSide,maxSide);height=std::clamp(height,minSide,maxSide);if(width==current_.width&&height==current_.height)return false;remember();
 Layout next(width,height);next.id=current_.id;next.name=current_.name;next.windDegrees=current_.windDegrees;next.source=current_.source;next.version=current_.version;
 for(int y=0;y<std::min(height,current_.height);++y)for(int x=0;x<std::min(width,current_.width);++x){next.tiles[next.index(x,y)]=current_.tile(x,y);next.zones[next.index(x,y)]=current_.zone(x,y);}
 for(const auto& s:current_.spawns)if(s.x<width&&s.y<height)next.spawns.push_back(s);
 for(const auto& s:current_.henchSpawns)if(s.x<width&&s.y<height)next.henchSpawns.push_back(s);
 current_=std::move(next);return true;}
void Editor::clearTiles(){remember();std::fill(current_.tiles.begin(),current_.tiles.end(),Empty);std::fill(current_.zones.begin(),current_.zones.end(),std::uint8_t(0));}
void Editor::mirrorHorizontal(){remember();for(int y=0;y<current_.height;++y)for(int x=0;x<current_.width/2;++x){const int to=current_.width-1-x;current_.tiles[current_.index(to,y)]=current_.tile(x,y);current_.zones[current_.index(to,y)]=current_.zone(x,y);}}
void Editor::mirrorVertical(){remember();for(int y=0;y<current_.height/2;++y)for(int x=0;x<current_.width;++x){const int to=current_.height-1-y;current_.tiles[current_.index(x,to)]=current_.tile(x,y);current_.zones[current_.index(x,to)]=current_.zone(x,y);}}
void Editor::rename(const std::string& name){const auto clean=sanitizeName(name);if(clean==current_.name)return;remember();current_.name=clean;}
void Editor::setWind(int degrees){degrees=((degrees%360)+360)%360;if(degrees==current_.windDegrees)return;remember();current_.windDegrees=degrees;}
bool Editor::undo(){if(undo_.empty())return false;redo_.push_back(current_);current_=std::move(undo_.back());undo_.pop_back();return true;}
bool Editor::redo(){if(redo_.empty())return false;undo_.push_back(current_);current_=std::move(redo_.back());redo_.pop_back();return true;}
// ---- The folder --------------------------------------------------------------------------------------------------------------------
bool Store::validId(const std::string& id){if(id.empty()||id.size()>40)return false;for(char c:id)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'))return false;return true;}
std::vector<Store::Entry> Store::loadAll(std::vector<std::string>* skipped)const{
 std::vector<Entry> out;std::error_code ec;if(!std::filesystem::is_directory(folder_,ec))return out;
 std::vector<std::filesystem::path> files;for(const auto& item:std::filesystem::directory_iterator(folder_,ec)){if(ec)break;if(item.is_regular_file(ec)&&item.path().extension()==".json")files.push_back(item.path());if(files.size()>std::size_t(maxLayoutsOnDisk)*2)break;}
 std::sort(files.begin(),files.end());
 for(const auto& file:files){if(int(out.size())>=maxLayoutsOnDisk)break;const auto id=file.stem().string();if(!validId(id)){if(skipped)skipped->push_back(file.filename().string()+": the file name is not a valid layout id");continue;}
  std::error_code size_ec;const auto bytes=std::filesystem::file_size(file,size_ec);if(size_ec||bytes>std::uintmax_t(maxFileBytes)){if(skipped)skipped->push_back(file.filename().string()+": too big");continue;}
  std::ifstream in(file,std::ios::binary);std::ostringstream data;data<<in.rdbuf();auto loaded=fromJson(data.str());
  if(!loaded.layout){if(skipped)skipped->push_back(file.filename().string()+": "+describe(loaded.issues));continue;}
  loaded.layout->id=id;loaded.layout->source=Source::Player;out.push_back({std::move(*loaded.layout),std::move(loaded.issues)});}
 std::stable_sort(out.begin(),out.end(),[](const Entry& a,const Entry& b){return a.layout.name<b.layout.name;});
 return out;}
std::string Store::freshId()const{for(int n=1;n<100000;++n){const std::string id="custom-"+std::to_string(n);std::error_code ec;if(!std::filesystem::exists(folder_/(id+".json"),ec))return id;}return "custom-overflow";}
bool Store::save(Layout& layout,std::string* error)const{
 auto fail=[&](const std::string& t){if(error)*error=t;return false;};
 if(layout.id.empty())layout.id=freshId();if(!validId(layout.id))return fail("That layout id is not valid.");
 layout.name=sanitizeName(layout.name);if(layout.name.empty())return fail("Give the layout a name before saving.");
 if(layout.width<minSide||layout.height<minSide||layout.width>maxSide||layout.height>maxSide)return fail("The grid size is outside the allowed range.");
 const auto text=toJson(layout);if(text.size()>std::size_t(maxFileBytes))return fail("The layout is too big to save.");
 std::error_code ec;std::filesystem::create_directories(folder_,ec);if(ec)return fail("The layouts folder could not be created.");
 auto target=folder_/(layout.id+".json"),temporary=target;temporary+=".tmp";
 {std::ofstream out(temporary,std::ios::binary|std::ios::trunc);if(!out)return fail("The layout could not be written.");out<<text;if(!out)return fail("The layout could not be written.");}
 std::filesystem::rename(temporary,target,ec);if(ec){std::filesystem::remove(target,ec);ec.clear();std::filesystem::rename(temporary,target,ec);if(ec)return fail("The layout could not be saved.");}
 layout.source=Source::Player;return true;}
bool Store::remove(const std::string& id)const{if(!validId(id))return false;std::error_code ec;return std::filesystem::remove(folder_/(id+".json"),ec)&&!ec;}
std::optional<Layout> Store::duplicate(const std::string& id,std::string* error)const{
 if(!validId(id)){if(error)*error="That layout id is not valid.";return std::nullopt;}
 for(auto& entry:loadAll())if(entry.layout.id==id){Layout copy=entry.layout;copy.id.clear();copy.name=sanitizeName(copy.name+" copy");if(!save(copy,error))return std::nullopt;return copy;}
 if(error)*error="That layout was not found.";return std::nullopt;}
bool Store::exportFile(const Layout& layout,const std::filesystem::path& to,std::string* error){
 std::ofstream out(to,std::ios::binary|std::ios::trunc);if(!out){if(error)*error="The file could not be written.";return false;}out<<toJson(layout);if(!out){if(error)*error="The file could not be written.";return false;}return true;}
Loaded Store::importFile(const std::filesystem::path& from,std::string* error)const{
 std::error_code ec;const auto bytes=std::filesystem::file_size(from,ec);
 if(ec){if(error)*error="The file could not be read.";Loaded r;r.issues.push_back({Problem::BadFile,"The file could not be read."});return r;}
 if(bytes>std::uintmax_t(maxFileBytes)){Loaded r;r.issues.push_back({Problem::FileTooBig,"This file is too big to be a layout (limit "+std::to_string(maxFileBytes/1024)+" KB)."});if(error)*error=r.issues.front().text;return r;}
 std::ifstream in(from,std::ios::binary);std::ostringstream data;data<<in.rdbuf();auto loaded=fromJson(data.str());if(loaded.layout){loaded.layout->id.clear();loaded.layout->source=Source::Player;}
 if(!loaded.issues.empty()&&error)*error=describe(loaded.issues);return loaded;}
}
