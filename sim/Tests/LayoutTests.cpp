#include "Areas/LayoutEditor.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <set>
#include <stdexcept>
// Layout data: validation (every error), hostile files, compiling to walls and zones, spawn assignment, the editor model and the folder.
using namespace gf;
namespace {
layout::Layout open(int w=12,int h=12){layout::Layout l(w,h);l.id="test";l.name="Test";l.spawns={{1,2,0,0},{1,9,0,1},{10,2,1,0},{10,9,1,1}};return l;}
bool has(const std::vector<layout::Issue>& issues,layout::Problem p){return std::any_of(issues.begin(),issues.end(),[&](const auto& i){return i.problem==p;});}
void solid(layout::Layout& l,int x0,int y0,int x1,int y1){for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){l.tiles[l.index(x,y)]=layout::Solid;l.zones[l.index(x,y)]=0;}}
}
int main(){
 int checks=0;
 try{
  auto check=[&](bool value,const std::string& text){++checks;if(!value)throw std::runtime_error(text);};
  // ---- The built-ins ----------------------------------------------------------------------------------------------------------
  {const auto& all=layout::builtIns();check(all.size()>=6&&all.front().id=="classic"&&all.front().classic,"Classic is first and flagged");
   std::set<std::string> ids,names;for(const auto& l:all){check(ids.insert(l.id).second&&names.insert(l.name).second,"unique built-in id and name: "+l.id);check(layout::check(l).empty(),"built-in "+l.id+" is valid: "+layout::describe(layout::check(l)));check(l.source==layout::Source::BuiltIn,"built-in source "+l.id);check(layout::capacity(l)>=2,"capacity "+l.id);}
   check(all.size()-1>=5,"at least five presets besides Classic");
   const auto& c=layout::classic();check(c.width==12&&c.height==12&&std::all_of(c.tiles.begin(),c.tiles.end(),[](auto t){return t==layout::Empty;})&&std::all_of(c.zones.begin(),c.zones.end(),[](auto z){return z==0;}),"Classic is an empty 12x12 grid");
   const auto compiled=layout::compile(c);check(compiled.zones.empty()&&compiled.outerWidth==600&&compiled.outerHeight==600,"Classic compiles to no zones and the 600 px box");
   check(layout::builtIn("pillar-hall")&&!layout::builtIn("nope"),"lookup by id");
   std::size_t challenges=0;for(const char* id:{"abusive-relationship","family-traditions","an-honorable-duel","lights-camera-action","the-grand-finale","the-wrong-treasure","the-blacksmiths-challenge","a-thorny-situation","battle-of-the-bands","the-last-firework","last-line-of-defense","the-perfect-shot"}){const auto* l=layout::forChallenge(id);check(l!=nullptr,std::string("challenge layout ")+id);if(!l)continue;++challenges;check(l->source==layout::Source::Challenge&&layout::check(*l).empty(),std::string("challenge layout valid ")+id+": "+layout::describe(layout::check(*l)));check(!l->classic&&!l->name.empty(),std::string("challenge layout is an original layout, not the box: ")+id);}
   check(challenges==12&&!layout::forChallenge("nope"),"twelve challenge layouts");
   for(const auto& l:all){std::cout<<l.id<<" ("<<l.name<<", "<<l.width<<"x"<<l.height<<", capacity "<<layout::capacity(l)<<")\n"<<layout::ascii(l);}}
  // ---- Every error case --------------------------------------------------------------------------------------------------------
  {check(layout::check(open()).empty(),"the plain test layout is valid");
   {auto l=open();l.version=3;check(has(layout::check(l),layout::Problem::BadVersion),"wrong version (Session 089: version 2 is the file with Henchman markers, so the first unknown version is 3)");}
   {auto l=open(7,12);check(has(layout::check(l),layout::Problem::BadSize),"too narrow");}{auto l=open(12,33);check(has(layout::check(l),layout::Problem::BadSize),"too tall");}{layout::Layout l;l.width=40;l.height=40;check(has(layout::check(l),layout::Problem::BadSize),"far too big");}
   {auto l=open();l.tiles.pop_back();check(has(layout::check(l),layout::Problem::BadShape),"tile data does not match");}
   {auto l=open();l.name="";check(has(layout::check(l),layout::Problem::BadName),"empty name");}{auto l=open();l.name=std::string(41,'a');check(has(layout::check(l),layout::Problem::BadName),"long name");}{auto l=open();l.name="Bad\x01name";check(has(layout::check(l),layout::Problem::BadName),"control character in the name");}
   {auto l=open();l.tiles[5]=7;check(has(layout::check(l),layout::Problem::UnknownTile),"unknown tile id");}
   {auto l=open();l.zones[5]=42;check(has(layout::check(l),layout::Problem::UnknownZone),"unknown zone id");}
   {auto l=open();solid(l,5,5,5,5);l.zones[l.index(5,5)]=2;check(has(layout::check(l),layout::Problem::ZoneOnSolid),"zone on a solid tile");}
   {layout::Layout l(8,8);l.name="Small";l.spawns={{1,1,0,0},{6,6,1,0}};solid(l,0,0,7,7);for(int y=2;y<4;++y)for(int x=2;x<6;++x){l.tiles[l.index(x,y)]=layout::Empty;}check(has(layout::check(l),layout::Problem::TooSmall),"too few open tiles");}
   {layout::Layout l(12,12);l.name="Strips";l.spawns={{1,1,0,0},{10,10,1,0}};for(int y=0;y<12;++y)for(int x=0;x<12;++x)if(x%2==1||y%2==1)l.tiles[l.index(x,y)]=layout::Solid;for(int y=0;y<12;y+=2)for(int x=0;x<12;++x)if(y>=0)l.tiles[l.index(x,y)]=layout::Empty;check(has(layout::check(l),layout::Problem::NoOpenSpace)||has(layout::check(l),layout::Problem::TooSmall),"no room for a Guy");}
   {auto l=open();solid(l,0,5,11,6);check(has(layout::check(l),layout::Problem::Disconnected),"open space split in two");}
   {auto l=open();l.spawns={{1,1,0,0}};check(has(layout::check(l),layout::Problem::TooFewSpawns),"one spawn");}{auto l=open();l.spawns.clear();check(has(layout::check(l),layout::Problem::TooFewSpawns),"no spawns");}
   {auto l=open();for(int i=0;i<9;++i)l.spawns.push_back({i+1,5,i%4,i/4});check(has(layout::check(l),layout::Problem::TooManySpawns),"too many spawns");}
   {auto l=open();l.spawns[0].x=-1;check(has(layout::check(l),layout::Problem::SpawnOffGrid),"spawn off the grid");}{auto l=open();l.spawns[0].y=12;check(has(layout::check(l),layout::Problem::SpawnOffGrid),"spawn below the grid");}
   {auto l=open();solid(l,1,2,1,2);check(has(layout::check(l),layout::Problem::SpawnOnSolid),"spawn on a solid tile");}
   {auto l=open();solid(l,2,2,2,2);check(has(layout::check(l),layout::Problem::SpawnCrowded),"spawn next to a wall");}
   {auto l=open();l.zones[l.index(1,2)]=1+int(terrain::Type::Lava);check(has(layout::check(l),layout::Problem::SpawnHurts),"spawn in lava");}{auto l=open();l.zones[l.index(2,3)]=1+int(terrain::Type::Poison);check(has(layout::check(l),layout::Problem::SpawnHurts),"spawn next to poison");}
   {auto l=open();l.spawns[1]={1,2,0,1};check(has(layout::check(l),layout::Problem::SpawnTwice),"two spawns on one tile");}
   {auto l=open();l.spawns[1].team=0;l.spawns[1].slot=0;check(has(layout::check(l),layout::Problem::SpawnSlotTaken),"same team and slot twice");}
   {auto l=open();l.spawns[0].team=4;check(has(layout::check(l),layout::Problem::SpawnBadSlot),"team out of range");}{auto l=open();l.spawns[0].slot=-1;check(has(layout::check(l),layout::Problem::SpawnBadSlot),"slot out of range");}
   {auto l=open(16,12);solid(l,6,0,7,11);l.spawns={{1,2,0,0},{13,2,1,0}};const auto issues=layout::check(l);check(has(issues,layout::Problem::Disconnected)&&has(issues,layout::Problem::SpawnUnreachable),"a spawn on the other side of a full wall is unreachable");}
   {auto l=open();l.name="";l.spawns.clear();const auto issues=layout::check(l);check(issues.size()>=2&&!layout::describe(issues).empty(),"several problems are all reported in plain words");for(const auto& i:issues)check(!i.text.empty()&&i.text.back()=='.',"messages are sentences: "+i.text);}}
  // ---- Files: round trips and hostile input ------------------------------------------------------------------------------------
  {for(const auto& l:layout::builtIns()){const auto loaded=layout::fromJson(layout::toJson(l));check(loaded.ok(),"round trip loads "+l.id+": "+layout::describe(loaded.issues));auto back=*loaded.layout;back.id=l.id;back.source=l.source;back.classic=l.classic;check(back==l,"round trip is exact for "+l.id);}
   const std::string good=layout::toJson(open());
   check(layout::fromJson(good).ok(),"a plain file loads");
   check(!layout::fromJson("").layout&&!layout::fromJson("not json").layout&&!layout::fromJson("[1,2,3]").layout&&!layout::fromJson("{").layout,"garbage is refused");
   {std::string noise;std::mt19937 rng(7);for(int i=0;i<4096;++i)noise+=char(rng()&255);check(!layout::fromJson(noise).layout,"random bytes are refused");}
   check(has(layout::fromJson(std::string(layout::maxFileBytes+1,' ')).issues,layout::Problem::FileTooBig),"an oversized file is refused");
   check(!layout::fromJson(std::string(200000,'[')).layout,"deep nesting is refused");
   auto replace=[&](std::string text,const std::string& from,const std::string& to){const auto at=text.find(from);if(at==std::string::npos)throw std::runtime_error("test text missing "+from);text.replace(at,from.size(),to);return text;};
   check(has(layout::fromJson(replace(good,"\"formatVersion\": 1","\"formatVersion\": 3")).issues,layout::Problem::BadVersion),"a newer format is refused with its own message");
   check(!layout::fromJson(replace(good,"guy-fights.area-layout","other")).layout,"a different format is refused");
   check(has(layout::fromJson(replace(good,"\"width\": 12","\"width\": 99999")).issues,layout::Problem::BadSize),"a huge width is refused");
   check(has(layout::fromJson(replace(good,"\"height\": 12","\"height\": 4")).issues,layout::Problem::BadSize),"a tiny height is refused");
   check(!layout::fromJson(replace(good,"\"width\": 12","\"width\": 1e308")).layout,"a silly number is refused");
   check(!layout::fromJson(replace(good,"\"width\": 12","\"width\": 12.5")).layout,"a fractional size is refused");
   check(!layout::fromJson(replace(good,"\"width\": 12","\"width\": \"12\"")).layout,"a string size is refused");
   check(has(layout::fromJson(replace(good,"............","...........?")).issues,layout::Problem::UnknownTile),"an unknown tile symbol is refused");
   check(has(layout::fromJson(replace(good,"............","...........")).issues,layout::Problem::BadShape),"a short row is refused");
   check(has(layout::fromJson(replace(good,"\"zones\": [\n  \"............\"","\"zones\": [\n  \"...........X\"")).issues,layout::Problem::UnknownZone),"an unknown zone symbol is refused");
   {auto l=open();l.name="Name";auto text=layout::toJson(l);std::string many="[";for(int i=0;i<40;++i)many+=std::string(i?",":"")+"{\"x\":1,\"y\":1,\"team\":0,\"slot\":0}";many+="]";const auto at=text.find("\"spawns\"");text=text.substr(0,at)+"\"spawns\": "+many+"}";check(has(layout::fromJson(text).issues,layout::Problem::TooManySpawns),"forty spawns are refused");}
   check(!layout::fromJson(replace(good,"\"x\": 1","\"x\": null")).layout,"a null spawn coordinate is refused");
   check(layout::fromJson(replace(good,"\"windDegrees\": 0","\"windDegrees\": 400")).layout==std::nullopt,"a wind direction out of range is refused");
   {const auto loaded=layout::fromJson(replace(good,"\"name\": \"Test\"","\"name\": \"A\\u0001B\\u0000C\""));check(loaded.layout&&loaded.layout->name=="ABC","control characters are stripped from names");}
   {const auto loaded=layout::fromJson(replace(good,"\"name\": \"Test\"","\"name\": \""+std::string(500,'x')+"\""));check(!loaded.layout,"an absurdly long name is refused");}
   check(layout::fromJson(replace(good,"\"spawns\"","\"script\": \"alert(1)\",\"spawns\"")).ok(),"unknown keys are ignored and nothing is ever run");
   {auto text=good;text.insert(1,"\"__proto__\":{\"x\":1},");check(layout::fromJson(text).ok(),"a prototype-style key is just ignored");}}
  // ---- Compiling to walls and zones ----------------------------------------------------------------------------------------------
  {for(const auto& l:layout::builtIns()){const auto compiled=layout::compile(l);const int expectW=int(std::lround(l.width*layout::tilePixels))+42,expectH=int(std::lround(l.height*layout::tilePixels))+42;check(compiled.outerWidth==expectW&&compiled.outerHeight==expectH,"outer size for "+l.id);
    if(l.classic)continue;
    std::vector<int> wallCover(l.tiles.size(),0),zoneCover(l.tiles.size(),0);std::set<int> ids;
    for(const auto& z:compiled.zones){check(terrain::valid(z),"compiled zone is a valid zone in "+l.id);check(ids.insert(z.id).second,"unique zone ids in "+l.id);
     const int x0=int(std::lround(z.x*l.width/100)),y0=int(std::lround(z.y*l.height/100)),x1=int(std::lround((z.x+z.w)*l.width/100)),y1=int(std::lround((z.y+z.h)*l.height/100));
     for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x){if(z.type==terrain::Type::Wall)++wallCover[l.index(x,y)];else{++zoneCover[l.index(x,y)];check(l.zone(x,y)==1+int(z.type),"zone type matches the layer in "+l.id);}}}
    for(int y=0;y<l.height;++y)for(int x=0;x<l.width;++x){const bool s=layout::solidTile(l.tile(x,y));check(wallCover[l.index(x,y)]==(s?1:0),"every solid tile is covered by exactly one wall in "+l.id);check(zoneCover[l.index(x,y)]==(l.zone(x,y)?1:0),"every zone tile is covered once in "+l.id);}
    const auto again=layout::compile(l);check(again.zones.size()==compiled.zones.size()&&std::equal(again.zones.begin(),again.zones.end(),compiled.zones.begin(),[](const auto& a,const auto& b){return a.id==b.id&&a.type==b.type&&a.x==b.x&&a.y==b.y&&a.w==b.w&&a.h==b.h;}),"compiling twice gives the same zones for "+l.id);
    check(layout::hash(l)==layout::hash(l),"stable hash");}
   {auto a=open();auto b=open();check(layout::hash(a)==layout::hash(b),"equal layouts hash alike");b.tiles[30]=layout::Solid;check(layout::hash(a)!=layout::hash(b),"a tile changes the hash");b=open();b.zones[40]=3;check(layout::hash(a)!=layout::hash(b),"a zone changes the hash");b=open();b.spawns[0].x=2;check(layout::hash(a)!=layout::hash(b),"a spawn changes the hash");b=open();b.windDegrees=90;check(layout::hash(a)!=layout::hash(b),"the wind changes the hash");}
   {auto l=open(16,12);solid(l,2,5,3,6);const auto compiled=layout::compile(l);int walls=0;for(const auto& z:compiled.zones)if(z.type==terrain::Type::Wall)++walls;check(walls==1,"adjacent solid tiles merge into one wall");}}
  // ---- Spawn assignment for one to four players, in teams or alone ----------------------------------------------------------------
  {for(const auto& l:layout::builtIns()){if(l.classic)continue;const int capacity=layout::capacity(l);
    for(int players=1;players<=std::min(4,capacity);++players){std::vector<std::pair<int,int>> ffa;for(int i=0;i<players;++i)ffa.push_back({i,0});const auto picks=layout::assignSpawns(l,ffa);std::set<int> used;for(int p:picks){check(p>=0&&p<int(l.spawns.size()),"every player gets a marker in "+l.id);used.insert(p);}check(int(used.size())==players,"no two players share a marker in "+l.id+" with "+std::to_string(players));
     check(layout::assignSpawns(l,ffa)==picks,"assignment is deterministic in "+l.id);}
    if(capacity>=4){const auto teams=layout::assignSpawns(l,{{0,0},{0,1},{1,0},{1,1}});std::set<int> used(teams.begin(),teams.end());check(used.size()==4&&!used.count(-1),"two teams of two all get markers in "+l.id);
     const auto a=l.spawns[std::size_t(teams[0])],b=l.spawns[std::size_t(teams[1])],c=l.spawns[std::size_t(teams[2])];
     auto distance=[](const layout::Spawn& p,const layout::Spawn& q){return std::abs(p.x-q.x)+std::abs(p.y-q.y);};if(l.id!="diamond-ring")check(distance(a,b)<=distance(a,c),"teammates start closer to each other than to the enemy in "+l.id);}
    if(capacity>=3){const auto picks=layout::assignSpawns(l,{{0,0},{1,0},{2,0}});std::set<int> used(picks.begin(),picks.end());check(used.size()==3&&!used.count(-1),"three teams all get markers in "+l.id);}
    // A team of three against one.
    if(capacity>=4){const auto picks=layout::assignSpawns(l,{{0,0},{0,1},{0,2},{1,0}});std::set<int> used(picks.begin(),picks.end());check(used.size()==4&&!used.count(-1),"three against one all get markers in "+l.id);}
    const auto excess=layout::assignSpawns(l,std::vector<std::pair<int,int>>(std::size_t(capacity)+2,std::pair<int,int>{0,0}));check(int(std::count(excess.begin(),excess.end(),-1))==2,"extra members get no marker and fall back to the usual spots in "+l.id);}
   {layout::Layout none(12,12);none.name="x";check(layout::assignSpawns(none,{{0,0}})==std::vector<int>{-1},"no markers means no assignment");}
   {const auto p=layout::spawnPercent(layout::classic(),layout::Spawn{0,0,0,0});check(std::abs(p.x-100.0/24)<1e-9&&std::abs(p.y-100.0/24)<1e-9,"spawn percent is the tile centre");}}
  // ---- The editor ---------------------------------------------------------------------------------------------------------------------
  {layout::Editor e(open());check(!e.dirty()&&!e.canUndo()&&!e.canRedo(),"a new editor is clean");
   check(e.paintSolid(5,5,true)&&e.layout().tile(5,5)==layout::Solid&&e.dirty()&&e.canUndo(),"paint a solid tile");check(!e.paintSolid(5,5,true),"painting the same tile again changes nothing");
   check(!e.paintSolid(-1,0,true)&&!e.paintSolid(0,99,true),"painting outside does nothing");
   check(!e.paintZone(5,5,2),"zones refuse solid tiles");check(e.paintZone(6,6,3)&&e.layout().zone(6,6)==3,"paint a zone");check(!e.paintZone(6,6,99)&&!e.paintZone(6,6,-1),"unknown zones are refused");check(e.paintZone(6,6,0)&&e.layout().zone(6,6)==0,"erase a zone");
   e.paintZone(7,7,2);e.paintSolid(7,7,true);check(e.layout().zone(7,7)==0,"a wall painted over a zone clears the zone");
   check(e.undo()&&e.layout().tile(7,7)==layout::Empty&&e.layout().zone(7,7)==2,"undo restores the tile and its zone");check(e.redo()&&e.layout().tile(7,7)==layout::Solid,"redo repeats it");
   e.beginStroke();for(int x=0;x<6;++x)e.paintSolid(x,10,true);e.endStroke();check(e.layout().tile(3,10)==layout::Solid,"a stroke paints several tiles");check(e.undo()&&e.layout().tile(3,10)==layout::Empty&&e.layout().tile(7,7)==layout::Solid,"one undo reverts the whole stroke");
   while(e.undo()){}check(e.layout()==open()&&!e.canUndo(),"undoing everything returns to the start");check(!e.dirty(),"and the editor is clean again");while(e.redo()){}check(e.layout().tile(5,5)==layout::Solid&&e.layout().tile(3,10)==layout::Solid,"redoing everything returns to the end");
   e.undo();check(e.canRedo(),"can redo after an undo");e.paintSolid(9,9,true);check(!e.canRedo(),"a new edit clears redo");
   {layout::Editor s(open());check(s.placeSpawn(5,5,2,0)&&s.layout().spawns.size()==5,"add a spawn");check(s.placeSpawn(6,5,2,0)&&s.layout().spawns.size()==5&&s.layout().spawns.back().x==6,"placing the same team and slot moves it");check(!s.placeSpawn(1,2,3,3),"a tile with a marker takes no second marker");check(!s.placeSpawn(99,2,3,3)&&!s.placeSpawn(2,2,4,0),"invalid markers are refused");
    check(s.removeSpawnAt(6,5)&&s.layout().spawns.size()==4&&!s.removeSpawnAt(6,5),"remove a spawn");s.undo();check(s.layout().spawns.size()==5,"undo a removed spawn");
    for(int i=0;i<10;++i)s.placeSpawn(3+i%6,7+i/6,i%4,(i/4)%4);check(int(s.layout().spawns.size())<=layout::maxSpawns,"spawn count stays within the limit");}
   {layout::Editor s(open());s.paintSolid(11,11,true);s.paintZone(10,10,6);check(s.resize(16,14)&&s.layout().width==16&&s.layout().height==14&&s.layout().tile(11,11)==layout::Solid&&s.layout().zone(10,10)==6,"growing keeps the tiles");check(s.resize(8,8)&&s.layout().width==8&&s.layout().spawns.size()==1,"shrinking drops spawns that fall outside");check(s.resize(100,100)&&s.layout().width==layout::maxSide&&s.layout().height==layout::maxSide,"resize is clamped to the maximum");check(s.resize(1,1)&&s.layout().width==layout::minSide,"resize is clamped to the minimum");check(!s.resize(layout::minSide,layout::minSide),"resizing to the same size changes nothing");check(layout::check(s.layout()).size()>=0,"a resized layout can be checked");s.undo();s.undo();s.undo();s.undo();check(s.layout().width==12&&s.layout().height==12&&s.layout().tile(11,11)==layout::Solid,"undo restores the size");}
   {layout::Editor s(open(12,12));s.paintSolid(2,3,true);s.paintZone(3,4,6);s.mirrorHorizontal();check(s.layout().tile(9,3)==layout::Solid&&s.layout().zone(8,4)==6,"mirror horizontally copies the left half onto the right");s.mirrorVertical();check(s.layout().tile(2,8)==layout::Solid&&s.layout().tile(9,8)==layout::Solid&&s.layout().zone(8,7)==6,"mirror vertically copies the top half onto the bottom");s.undo();check(s.layout().tile(2,8)==layout::Empty,"mirror can be undone");
    s.clearTiles();check(std::none_of(s.layout().tiles.begin(),s.layout().tiles.end(),[](auto t){return t==layout::Solid;})&&s.layout().spawns.size()==4,"clear empties the tiles and keeps the spawns");s.undo();check(s.layout().tile(2,3)==layout::Solid,"clear can be undone");
    s.rename("  New  name\x02 ");check(s.layout().name=="New  name","rename strips and trims");s.setWind(450);check(s.layout().windDegrees==90,"wind wraps around");}
   {layout::Editor s(open());s.paintSolid(0,0,true);check(s.dirty(),"dirty after an edit");s.markSaved();check(!s.dirty(),"clean after saving");s.undo();check(s.dirty(),"dirty again after an undo past the save");}}
  // ---- The folder: save, list, duplicate, delete, import, export ------------------------------------------------------------
  {const auto temporary=std::filesystem::temp_directory_path()/("guy-fights-layouts-"+std::to_string(std::chrono::system_clock::now().time_since_epoch().count()));std::filesystem::create_directories(temporary);
   layout::Store store(temporary/"layouts");check(store.loadAll().empty(),"a missing folder lists nothing");
   auto mine=open(16,12);mine.id.clear();mine.name="My Arena";solid(mine,6,4,9,7);mine.spawns={{1,5,0,0},{14,6,1,0}};std::string error;
   check(store.save(mine,&error)&&mine.id=="custom-1"&&std::filesystem::exists(temporary/"layouts"/"custom-1.json"),"save gives an id and writes the file: "+error);
   {auto draft=open();draft.id.clear();draft.name="Broken draft";draft.spawns.clear();check(store.save(draft)&&draft.id=="custom-2","a draft with problems can still be saved");}
   {auto listed=store.loadAll();check(listed.size()==2&&listed[0].layout.name=="Broken draft"&&listed[1].layout.name=="My Arena","layouts are listed by name");check(!listed[0].issues.empty()&&listed[1].issues.empty(),"the draft shows its problems and the good one has none");check(listed[1].layout.tiles==mine.tiles&&listed[1].layout.spawns==mine.spawns&&listed[1].layout.source==layout::Source::Player,"a saved layout loads back exactly");}
   {auto unnamed=open();unnamed.id.clear();unnamed.name="   ";check(!store.save(unnamed,&error)&&!error.empty(),"saving needs a name");}
   {auto bad=open();bad.id="Bad/Id";check(!store.save(bad,&error),"an invalid id is refused");}
   {const auto copy=store.duplicate("custom-1",&error);check(copy&&copy->name=="My Arena copy"&&copy->id=="custom-3"&&copy->tiles==mine.tiles,"duplicate makes a copy with its own id");check(!store.duplicate("custom-99",&error)&&!store.duplicate("../x",&error),"duplicating a missing layout fails");}
   check(store.remove("custom-3")&&!store.remove("custom-3")&&!store.remove("../custom-1")&&store.loadAll().size()==2,"delete removes one file and nothing else");
   {const auto path=temporary/"export.json";check(layout::Store::exportFile(mine,path,&error),"export writes a file");auto imported=store.importFile(path,&error);check(imported.ok()&&imported.layout->tiles==mine.tiles&&imported.layout->id.empty(),"import reads it back without trusting the id");}
   {const auto path=temporary/"hostile.json";{std::ofstream out(path,std::ios::binary);out<<std::string(layout::maxFileBytes+10,'x');}auto imported=store.importFile(path,&error);check(!imported.layout&&!error.empty(),"an oversized import is refused with a message");
    {std::ofstream out(path,std::ios::binary|std::ios::trunc);out<<"{\"format\":\"guy-fights.area-layout\",\"formatVersion\":1,\"name\":\"x\",\"width\":32,\"height\":32,\"tiles\":[]}";}imported=store.importFile(path,&error);check(!imported.layout,"a truncated import is refused");
    check(!store.importFile(temporary/"missing.json",&error).layout,"a missing file is refused");}
   {std::ofstream out(temporary/"layouts"/"notes.txt");out<<"not a layout";}{std::ofstream out(temporary/"layouts"/"Weird Name.json");out<<layout::toJson(mine);}{std::ofstream out(temporary/"layouts"/"junk.json");out<<"{ this is not json";}
   {std::vector<std::string> skipped;const auto listed=store.loadAll(&skipped);check(listed.size()==2&&skipped.size()==2,"junk and oddly named files are skipped and reported");}
   std::filesystem::remove_all(temporary);}
  std::cout<<checks<<" layout data checks passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<"Layout check "<<checks<<": "<<e.what()<<'\n';return 1;}
}
