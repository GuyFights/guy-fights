#include "Areas/Layout.hpp"
#include "Mods/Json.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <sstream>
namespace gf::layout {
namespace {
std::string number(int v){return std::to_string(v);}
// The open tiles reachable from `start` (4-neighbour).
std::vector<char> flood(const Layout& l,int start){
 std::vector<char> seen(l.tiles.size(),0);if(start<0||start>=int(l.tiles.size())||solidTile(l.tiles[std::size_t(start)]))return seen;
 std::vector<int> stack{start};seen[std::size_t(start)]=1;
 while(!stack.empty()){const int at=stack.back();stack.pop_back();const int x=at%l.width,y=at/l.width;const int nx[4]={x-1,x+1,x,x},ny[4]={y,y,y-1,y+1};
  for(int k=0;k<4;++k){if(!l.inside(nx[k],ny[k]))continue;const int to=int(l.index(nx[k],ny[k]));if(seen[std::size_t(to)]||solidTile(l.tiles[std::size_t(to)]))continue;seen[std::size_t(to)]=1;stack.push_back(to);}}
 return seen;}
bool openBlock(const Layout& l,int bw,int bh){
 for(int y=0;y+bh<=l.height;++y)for(int x=0;x+bw<=l.width;++x){bool ok=true;for(int j=0;j<bh&&ok;++j)for(int i=0;i<bw;++i)if(solidTile(l.tile(x+i,y+j))){ok=false;break;}if(ok)return true;}
 return false;}
struct Rect {int value,x0,y0,x1,y1;};
std::vector<Rect> rectangles(const std::vector<std::uint8_t>& grid,int w,int h){
 std::vector<Rect> all;std::vector<int> previous;
 for(int y=0;y<h;++y){std::vector<int> current;int x=0;
  while(x<w){const int v=grid[std::size_t(y)*std::size_t(w)+std::size_t(x)];if(!v){++x;continue;}int e=x;while(e+1<w&&grid[std::size_t(y)*std::size_t(w)+std::size_t(e+1)]==v)++e;
   int found=-1;for(int i:previous)if(all[std::size_t(i)].value==v&&all[std::size_t(i)].x0==x&&all[std::size_t(i)].x1==e&&all[std::size_t(i)].y1==y-1){found=i;break;}
   if(found>=0){all[std::size_t(found)].y1=y;current.push_back(found);}else{all.push_back({v,x,y,e,y});current.push_back(int(all.size())-1);}
   x=e+1;}
  previous=current;}
 return all;}
void mix(std::uint64_t& h,std::uint64_t v){h^=v+0x9e3779b97f4a7c15ULL+(h<<6)+(h>>2);h*=0x100000001b3ULL;}
}
std::string sanitizeName(std::string_view in){
 std::string out;for(unsigned char c:in)if(c>=0x20&&c!=0x7f)out+=char(c);
 while(!out.empty()&&out.front()==' ')out.erase(out.begin());while(!out.empty()&&out.back()==' ')out.pop_back();
 if(int(out.size())>maxNameLength){std::size_t cut=maxNameLength;while(cut>0&&(static_cast<unsigned char>(out[cut])&0xC0)==0x80)--cut;out.resize(cut);while(!out.empty()&&out.back()==' ')out.pop_back();}
 return out;}
int capacity(const Layout& l){return std::min<int>(4,int(l.spawns.size()));}
std::vector<Issue> check(const Layout& l){
 std::vector<Issue> out;auto add=[&](Problem p,std::string t){out.push_back({p,std::move(t)});};
 if(l.version<formatVersion||l.version>maxFormatVersion){add(Problem::BadVersion,"This layout uses format version "+number(l.version)+", but this game reads versions "+number(formatVersion)+" to "+number(maxFormatVersion)+".");return out;}
 if(l.width<minSide||l.height<minSide||l.width>maxSide||l.height>maxSide){add(Problem::BadSize,"The grid must be between "+number(minSide)+" and "+number(maxSide)+" tiles wide and tall (it is "+number(l.width)+" by "+number(l.height)+").");return out;}
 const std::size_t count=std::size_t(l.width)*std::size_t(l.height);
 if(l.tiles.size()!=count||l.zones.size()!=count){add(Problem::BadShape,"The tile data does not match the grid size.");return out;}
 if(l.name.empty()||int(l.name.size())>maxNameLength||sanitizeName(l.name)!=l.name)add(Problem::BadName,"The layout needs a name of 1 to "+number(maxNameLength)+" characters without special characters.");
 for(std::size_t i=0;i<count;++i)if(!tileKind(l.tiles[i])){add(Problem::UnknownTile,"Column "+number(int(i%std::size_t(l.width))+1)+", row "+number(int(i/std::size_t(l.width))+1)+" uses a tile type this version does not know.");return out;}
 for(std::size_t i=0;i<count;++i)if(l.zones[i]>zoneKinds){add(Problem::UnknownZone,"Column "+number(int(i%std::size_t(l.width))+1)+", row "+number(int(i/std::size_t(l.width))+1)+" uses a zone type this version does not know.");return out;}
 {int bad=0,first=-1;for(std::size_t i=0;i<count;++i)if(l.zones[i]&&solidTile(l.tiles[i])){if(first<0)first=int(i);++bad;}
  if(bad)add(Problem::ZoneOnSolid,"Zones can only be placed on open tiles; "+number(bad)+(bad==1?" zone sits":" zones sit")+" on a solid tile (first at column "+number(first%l.width+1)+", row "+number(first/l.width+1)+").");}
 int empty=0,firstEmpty=-1;for(std::size_t i=0;i<count;++i)if(!solidTile(l.tiles[i])){if(firstEmpty<0)firstEmpty=int(i);++empty;}
 if(empty<minEmptyTiles)add(Problem::TooSmall,"The playable area is too small: it has "+number(empty)+" open tiles and needs at least "+number(minEmptyTiles)+".");
 else if(!openBlock(l,4,4))add(Problem::NoOpenSpace,"There is no open space 4 tiles wide and 4 tiles tall, so the Guys would have nowhere to fight.");
 std::vector<char> main;
 if(firstEmpty>=0){main=flood(l,firstEmpty);int reached=0;for(char c:main)reached+=c;if(reached<empty){int parts=1;std::vector<char> seen=main;for(std::size_t i=0;i<count;++i)if(!solidTile(l.tiles[i])&&!seen[i]){auto next=flood(l,int(i));for(std::size_t j=0;j<count;++j)if(next[j])seen[j]=1;++parts;}
   add(Problem::Disconnected,"The open space is split into "+number(parts)+" separate parts. Every open tile has to connect to the rest so the Guys can reach each other.");}}
 if(int(l.spawns.size())>maxSpawns)add(Problem::TooManySpawns,"A layout can have at most "+number(maxSpawns)+" spawn markers.");
 if(int(l.spawns.size())<2)add(Problem::TooFewSpawns,"Place at least 2 spawn markers so two Guys can start.");
 std::vector<int> seatable;
 for(std::size_t i=0;i<l.spawns.size()&&int(i)<maxSpawns;++i){const auto& s=l.spawns[i];const std::string label="Spawn "+number(int(i)+1);
  if(s.team<0||s.team>3||s.slot<0||s.slot>3){add(Problem::SpawnBadSlot,label+" has a team or slot outside 1 to 4.");continue;}
  if(!l.inside(s.x,s.y)){add(Problem::SpawnOffGrid,label+" is outside the grid.");continue;}
  if(solidTile(l.tile(s.x,s.y))){add(Problem::SpawnOnSolid,label+" is on a solid tile. Move it to an open tile.");continue;}
  bool crowded=false,hurts=l.zone(s.x,s.y)==1+int(terrain::Type::Lava)||l.zone(s.x,s.y)==1+int(terrain::Type::Poison);
  for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){if(!l.inside(s.x+dx,s.y+dy))continue;if(solidTile(l.tile(s.x+dx,s.y+dy)))crowded=true;const int z=l.zone(s.x+dx,s.y+dy);if(z==1+int(terrain::Type::Lava)||z==1+int(terrain::Type::Poison))hurts=true;}
  if(hurts)add(Problem::SpawnHurts,label+" is in or next to lava or poison, which would hurt a Guy the moment the match starts.");
  if(crowded)add(Problem::SpawnCrowded,label+" has a wall right next to it. Leave a one-tile gap around every spawn so a Guy can stand there.");
  seatable.push_back(int(i));}
 for(std::size_t i=0;i<l.spawns.size()&&int(i)<maxSpawns;++i)for(std::size_t j=0;j<i;++j){const auto& a=l.spawns[i];const auto& b=l.spawns[j];
  if(a.x==b.x&&a.y==b.y)add(Problem::SpawnTwice,"Spawns "+number(int(j)+1)+" and "+number(int(i)+1)+" are on the same tile.");
  else if(a.team==b.team&&a.slot==b.slot)add(Problem::SpawnSlotTaken,"Spawns "+number(int(j)+1)+" and "+number(int(i)+1)+" both use the same team and slot.");}
 // Every spawn must reach the others through open tiles.
 {int anchor=-1;for(int i:seatable){const auto& s=l.spawns[std::size_t(i)];if(!solidTile(l.tile(s.x,s.y))){anchor=i;break;}}
  if(anchor>=0){const auto& a=l.spawns[std::size_t(anchor)];const auto reach=flood(l,int(l.index(a.x,a.y)));for(int i:seatable){const auto& s=l.spawns[std::size_t(i)];if(!reach[l.index(s.x,s.y)])add(Problem::SpawnUnreachable,"Spawn "+number(i+1)+" cannot be reached from spawn "+number(anchor+1)+". Open a path between them.");}}}
 // The optional Henchman spawn markers (Session 089): on open ground that does not hurt, one per tile, reachable from the rest.
 if(int(l.henchSpawns.size())>maxHenchSpawns)add(Problem::TooManyHenchSpawns,"A layout can have at most "+number(maxHenchSpawns)+" Henchman spawn markers.");
 {std::vector<char> reach;{int first=-1;for(std::size_t i=0;i<count;++i)if(!solidTile(l.tiles[i])){first=int(i);break;}if(first>=0)reach=flood(l,first);}
  for(std::size_t i=0;i<l.henchSpawns.size()&&int(i)<maxHenchSpawns;++i){const auto& s=l.henchSpawns[i];const std::string label="Henchman spawn "+number(int(i)+1);
   if(!l.inside(s.x,s.y)){add(Problem::HenchSpawnOffGrid,label+" is outside the grid.");continue;}
   if(solidTile(l.tile(s.x,s.y))){add(Problem::HenchSpawnOnSolid,label+" is on a solid tile. Move it to an open tile.");continue;}
   const int zone=l.zone(s.x,s.y);if(zone==1+int(terrain::Type::Lava)||zone==1+int(terrain::Type::Poison))add(Problem::HenchSpawnHurts,label+" is in lava or poison. Henchmen would arrive hurt.");
   for(std::size_t j=0;j<i;++j)if(l.henchSpawns[j]==s)add(Problem::HenchSpawnTwice,"Henchman spawns "+number(int(j)+1)+" and "+number(int(i)+1)+" are on the same tile.");
   if(!reach.empty()&&!reach[l.index(s.x,s.y)])add(Problem::HenchSpawnUnreachable,label+" cannot be reached from the rest of the area.");}}
 return out;}
std::string describe(const std::vector<Issue>& issues){std::string text;for(const auto& i:issues){if(!text.empty())text+="\n";text+=i.text;}return text;}
// ---- Files ---------------------------------------------------------------------------------------------------------------------
std::string toJson(const Layout& l){
 using json::Value;Value root=Value::makeObject();root.set("format",Value::make(formatName));root.set("formatVersion",Value::make(l.henchSpawns.empty()?formatVersion:maxFormatVersion));root.set("name",Value::make(l.name));
 root.set("width",Value::make(l.width));root.set("height",Value::make(l.height));root.set("windDegrees",Value::make(l.windDegrees));
 Value rows=Value::makeArray(),zones=Value::makeArray();
 for(int y=0;y<l.height;++y){std::string t,z;for(int x=0;x<l.width;++x){const auto* k=tileKind(l.tile(x,y));t+=k?k->symbol:'?';const int v=l.zone(x,y);z+=v>=0&&v<int(zoneSymbols.size())?zoneSymbols[std::size_t(v)]:'?';}rows.push(Value::make(t));zones.push(Value::make(z));}
 root.set("tiles",rows);root.set("zones",zones);
 Value spawns=Value::makeArray();for(const auto& s:l.spawns){Value o=Value::makeObject();o.set("x",Value::make(s.x));o.set("y",Value::make(s.y));o.set("team",Value::make(s.team));o.set("slot",Value::make(s.slot));spawns.push(o);}
 root.set("spawns",spawns);
 if(!l.henchSpawns.empty()){Value foes=Value::makeArray();for(const auto& s:l.henchSpawns){Value o=Value::makeObject();o.set("x",Value::make(s.x));o.set("y",Value::make(s.y));foes.push(o);}root.set("henchmanSpawns",foes);}
 return json::dump(root,1);}
Loaded fromJson(const std::string& text){
 Loaded result;auto fail=[&](Problem p,std::string t){result.layout.reset();result.issues.push_back({p,std::move(t)});return result;};
 if(text.size()>std::size_t(maxFileBytes))return fail(Problem::FileTooBig,"This file is too big to be a layout (limit "+number(maxFileBytes/1024)+" KB).");
 json::Value root;try{root=json::parse(text);}catch(const std::exception&){return fail(Problem::BadFile,"This file is not a valid layout file (it could not be read as JSON).");}catch(...){return fail(Problem::BadFile,"This file is not a valid layout file.");}
 if(!root.isObject())return fail(Problem::BadFile,"This file is not a layout file.");
 const auto* fmt=root.find("format");if(!fmt||!fmt->isString()||fmt->string!=formatName)return fail(Problem::BadFile,"This file is not a Guy Fights area layout.");
 auto integer=[&](const json::Value* v,int low,int high,int& out){if(!v||!v->isNumber()||!std::isfinite(v->number)||std::floor(v->number)!=v->number||v->number<low||v->number>high)return false;out=int(v->number);return true;};
 int version=0;if(!integer(root.find("formatVersion"),1,1000000,version))return fail(Problem::BadFile,"The layout file has no valid format version.");
 if(version>maxFormatVersion)return fail(Problem::BadVersion,"This layout was made with a newer version of the game (format "+number(version)+"). Update the game to open it.");
 Layout l;l.version=version;l.source=Source::Player;
 const auto* name=root.find("name");if(!name||!name->isString())return fail(Problem::BadName,"The layout file has no name.");
 if(int(name->string.size())>maxNameLength*4)return fail(Problem::BadName,"The layout name is too long.");l.name=sanitizeName(name->string);
 if(!integer(root.find("width"),1,100000,l.width)||!integer(root.find("height"),1,100000,l.height))return fail(Problem::BadSize,"The layout file has no valid grid size.");
 if(l.width<minSide||l.height<minSide||l.width>maxSide||l.height>maxSide)return fail(Problem::BadSize,"The grid must be between "+number(minSide)+" and "+number(maxSide)+" tiles wide and tall (the file says "+number(l.width)+" by "+number(l.height)+").");
 if(const auto* wind=root.find("windDegrees")){int degrees=0;if(!integer(wind,0,359,degrees))return fail(Problem::BadFile,"The wind direction must be a whole number from 0 to 359.");l.windDegrees=degrees;}
 const auto* rows=root.find("tiles");if(!rows||!rows->isArray()||int(rows->array.size())!=l.height)return fail(Problem::BadShape,"The tile rows do not match the grid height.");
 l.tiles.assign(std::size_t(l.width)*std::size_t(l.height),Empty);l.zones.assign(l.tiles.size(),0);
 for(int y=0;y<l.height;++y){const auto& row=rows->array[std::size_t(y)];if(!row.isString()||int(row.string.size())!=l.width)return fail(Problem::BadShape,"Tile row "+number(y+1)+" does not match the grid width.");
  for(int x=0;x<l.width;++x){const auto* k=tileKindBySymbol(row.string[std::size_t(x)]);if(!k)return fail(Problem::UnknownTile,"Column "+number(x+1)+", row "+number(y+1)+" uses a tile type this version does not know.");l.tiles[l.index(x,y)]=k->id;}}
 if(const auto* zones=root.find("zones")){if(!zones->isArray()||int(zones->array.size())!=l.height)return fail(Problem::BadShape,"The zone rows do not match the grid height.");
  for(int y=0;y<l.height;++y){const auto& row=zones->array[std::size_t(y)];if(!row.isString()||int(row.string.size())!=l.width)return fail(Problem::BadShape,"Zone row "+number(y+1)+" does not match the grid width.");
   for(int x=0;x<l.width;++x){const int z=zoneBySymbol(row.string[std::size_t(x)]);if(z<0)return fail(Problem::UnknownZone,"Column "+number(x+1)+", row "+number(y+1)+" uses a zone type this version does not know.");l.zones[l.index(x,y)]=std::uint8_t(z);}}}
 if(const auto* spawns=root.find("spawns")){if(!spawns->isArray())return fail(Problem::BadFile,"The spawn list is not a list.");if(int(spawns->array.size())>maxSpawns)return fail(Problem::TooManySpawns,"A layout can have at most "+number(maxSpawns)+" spawn markers.");
  for(const auto& item:spawns->array){Spawn s;if(!item.isObject()||!integer(item.find("x"),-1000000,1000000,s.x)||!integer(item.find("y"),-1000000,1000000,s.y)||!integer(item.find("team"),-1000000,1000000,s.team)||!integer(item.find("slot"),-1000000,1000000,s.slot))return fail(Problem::BadFile,"A spawn marker is missing a number.");l.spawns.push_back(s);}}
 if(const auto* foes=root.find("henchmanSpawns")){if(!foes->isArray())return fail(Problem::BadFile,"The Henchman spawn list is not a list.");if(int(foes->array.size())>maxHenchSpawns)return fail(Problem::TooManyHenchSpawns,"A layout can have at most "+number(maxHenchSpawns)+" Henchman spawn markers.");
  for(const auto& item:foes->array){HenchSpawn s;if(!item.isObject()||!integer(item.find("x"),-1000000,1000000,s.x)||!integer(item.find("y"),-1000000,1000000,s.y))return fail(Problem::BadFile,"A Henchman spawn marker is missing a number.");l.henchSpawns.push_back(s);}}
 result.issues=check(l);result.layout=std::move(l);return result;}
// ---- Compiling -------------------------------------------------------------------------------------------------------------------
double largestScale(const Layout& l){const double wide=l.width>0?(2400.0-42)/(double(l.width)*tilePixels):scaleHigh,tall=l.height>0?(2400.0-42)/(double(l.height)*tilePixels):scaleHigh;return std::min({scaleHigh,wide,tall});}
double effectiveScale(const Layout& l,double requested){if(!std::isfinite(requested))return 1.0;const double smallest=std::max({scaleLow,l.width>0?(360.0-42)/(double(l.width)*tilePixels):scaleLow,l.height>0?(260.0-42)/(double(l.height)*tilePixels):scaleLow});return std::clamp(requested,std::min(smallest,1.0),std::max(1.0,largestScale(l)));}
Compiled compile(const Layout& l,double scale){
 scale=effectiveScale(l,scale);
 Compiled out;out.outerWidth=int(std::lround(l.width*tilePixels*scale))+42;out.outerHeight=int(std::lround(l.height*tilePixels*scale))+42;
 if(l.classic||l.width<=0||l.height<=0||l.tiles.size()!=std::size_t(l.width)*std::size_t(l.height))return out;
 auto zone=[&](terrain::Type type,const Rect& r){terrain::Zone z;z.id=int(out.zones.size())+1;z.type=type;z.x=100.0*r.x0/l.width;z.y=100.0*r.y0/l.height;z.w=std::min(100.0*(r.x1-r.x0+1)/l.width,100.0-z.x);z.h=std::min(100.0*(r.y1-r.y0+1)/l.height,100.0-z.y);z.color=terrain::defaultColor(type);z.strength=terrain::defaultStrength(type);z.direction=type==terrain::Type::Wind?double(((l.windDegrees%360)+360)%360):0;out.zones.push_back(z);};
 std::vector<std::uint8_t> solid(l.tiles.size(),0);for(std::size_t i=0;i<solid.size();++i)solid[i]=solidTile(l.tiles[i])?1:0;
 for(const auto& r:rectangles(solid,l.width,l.height))zone(terrain::Type::Wall,r);
 std::vector<std::uint8_t> layer(l.zones.size(),0);for(std::size_t i=0;i<layer.size();++i)layer[i]=solid[i]?0:l.zones[i];
 for(const auto& r:rectangles(layer,l.width,l.height))if(r.value>=1&&r.value<=zoneKinds)zone(zoneType(r.value),r);
 return out;}
std::vector<int> assignSpawns(const Layout& l,const std::vector<std::pair<int,int>>& members){
 std::vector<int> result(members.size(),-1);if(l.spawns.empty())return result;std::vector<char> used(l.spawns.size(),0);
 std::vector<int> groups;for(const auto& s:l.spawns)if(std::find(groups.begin(),groups.end(),s.team)==groups.end())groups.push_back(s.team);std::sort(groups.begin(),groups.end());
 std::vector<int> teams;for(const auto& m:members)if(std::find(teams.begin(),teams.end(),m.first)==teams.end())teams.push_back(m.first);std::sort(teams.begin(),teams.end());
 std::vector<std::size_t> order(members.size());for(std::size_t i=0;i<order.size();++i)order[i]=i;std::stable_sort(order.begin(),order.end(),[&](std::size_t a,std::size_t b){return members[a]<members[b];});
 for(std::size_t index:order){const int rank=int(std::find(teams.begin(),teams.end(),members[index].first)-teams.begin());const int group=groups[std::size_t(rank)%groups.size()];
  int best=-1;for(std::size_t i=0;i<l.spawns.size();++i)if(!used[i]&&l.spawns[i].team==group&&(best<0||l.spawns[i].slot<l.spawns[std::size_t(best)].slot))best=int(i);
  if(best<0){int reference=-1;for(std::size_t i=0;i<l.spawns.size();++i)if(l.spawns[i].team==group&&(reference<0||l.spawns[i].slot<l.spawns[std::size_t(reference)].slot))reference=int(i);
   int distance=1<<30;for(std::size_t i=0;i<l.spawns.size();++i)if(!used[i]){const int d=std::abs(l.spawns[i].x-l.spawns[std::size_t(reference)].x)+std::abs(l.spawns[i].y-l.spawns[std::size_t(reference)].y);if(d<distance){distance=d;best=int(i);}}}
  if(best>=0){used[std::size_t(best)]=1;result[index]=best;}}
 return result;}
std::uint64_t hash(const Layout& l){
 std::uint64_t h=0xcbf29ce484222325ULL;if(l.classic)return h;
 for(unsigned char c:l.id)mix(h,c);mix(h,std::uint64_t(l.width));mix(h,std::uint64_t(l.height));mix(h,std::uint64_t(l.windDegrees));for(auto t:l.tiles)mix(h,t);for(auto z:l.zones)mix(h,z);
 for(const auto& s:l.spawns){mix(h,std::uint64_t(s.x));mix(h,std::uint64_t(s.y));mix(h,std::uint64_t(s.team));mix(h,std::uint64_t(s.slot));}
 for(const auto& s:l.henchSpawns){mix(h,0xf0e5ULL);mix(h,std::uint64_t(s.x));mix(h,std::uint64_t(s.y));}return h;}
std::string ascii(const Layout& l){
 std::string out;for(int y=0;y<l.height;++y){for(int x=0;x<l.width;++x){char c=solidTile(l.tile(x,y))?'#':'.';const int z=l.zone(x,y);if(z>0&&z<int(zoneSymbols.size()))c=zoneSymbols[std::size_t(z)];for(std::size_t i=0;i<l.spawns.size();++i)if(l.spawns[i].x==x&&l.spawns[i].y==y)c=char('1'+int(i%9));out+=c;}out+='\n';}return out;}
}
