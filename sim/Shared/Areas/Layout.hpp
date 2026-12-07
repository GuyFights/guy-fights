#pragma once
#include "Areas/Terrain.hpp"
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
// Area layouts: a blocky tile grid (solid or empty tiles), a zone layer using the existing zone types, and spawn markers.
// A layout is plain data. It is compiled into the existing wall and zone rectangles (terrain::Zone), so every Guy, projectile,
// effect and summon collides with it through the physics that already exists.
//
// File format (JSON, version 1, or version 2 when the optional Henchman spawn markers are present; see layout::toJson). Tile rows use one symbol per tile through the tile table below, so new tile
// kinds (diagonals and others) can be added later with new ids and symbols; a version 1 reader rejects ids it does not know with a
// plain message instead of guessing, and a newer format version is refused with its own message.
namespace gf::layout {
inline constexpr int formatVersion=1,maxFormatVersion=2,maxHenchSpawns=16,minSide=8,maxSide=32,maxSpawns=8,maxNameLength=40,maxFileBytes=65536,minEmptyTiles=64,maxLayoutsOnDisk=200;
// One tile is 46.5 px: twelve tiles are exactly the Classic box interior (558 px).
inline constexpr double tilePixels=46.5;
inline constexpr const char* formatName="guy-fights.area-layout";
// ---- Tile ids -------------------------------------------------------------------------------------------------------------
struct TileKind {std::uint8_t id;char symbol;std::string_view name;bool solid;};
inline constexpr std::array<TileKind,2> tileKinds={{{0,'.',"Empty",false},{1,'#',"Solid",true}}};
inline const TileKind* tileKind(std::uint8_t id){for(const auto& k:tileKinds)if(k.id==id)return &k;return nullptr;}
inline const TileKind* tileKindBySymbol(char c){for(const auto& k:tileKinds)if(k.symbol==c)return &k;return nullptr;}
inline bool solidTile(std::uint8_t id){const auto* k=tileKind(id);return k&&k->solid;}
inline constexpr std::uint8_t Empty=0,Solid=1;
// ---- Zone layer -------------------------------------------------------------------------------------------------------------
// 0 is no zone; 1..9 are the existing zone types (Water, Lava, Mud, Ice, Poison, Healing, Speed Boost, Wind, Shield). The Wall zone
// type is not a zone here: a solid tile is the wall.
inline constexpr int zoneKinds=9;
inline constexpr std::array<char,10> zoneSymbols={'.','r','l','m','i','p','h','b','w','s'};
inline int zoneBySymbol(char c){for(int i=0;i<int(zoneSymbols.size());++i)if(zoneSymbols[std::size_t(i)]==c)return i;return -1;}
inline terrain::Type zoneType(int value){return static_cast<terrain::Type>(value-1);}
// ---- The layout -------------------------------------------------------------------------------------------------------------
// `team` is the side group the marker belongs to (0..3, markers with the same value sit together); `slot` is its order inside the group.
struct Spawn {int x{},y{},team{},slot{};bool operator==(const Spawn&)const=default;};
// Session 089: an optional marker where Henchmen can arrive in the Henchmen mode. Layouts without any pick their own spots.
struct HenchSpawn {int x{},y{};bool operator==(const HenchSpawn&)const=default;};
enum class Source {BuiltIn,Player,Challenge};
struct Layout {
 int version{formatVersion};std::string id,name;int width{12},height{12};
 std::vector<std::uint8_t> tiles,zones;std::vector<Spawn> spawns;std::vector<HenchSpawn> henchSpawns;int windDegrees{};
 // Not part of the file: where it came from. `classic` marks the Classic box, which must behave exactly like the original Area.
 Source source{Source::Player};bool classic{};
 Layout()=default;
 Layout(int w,int h):width(w),height(h),tiles(std::size_t(std::max(0,w))*std::size_t(std::max(0,h)),Empty),zones(tiles.size(),0){}
 std::size_t index(int x,int y)const{return std::size_t(y)*std::size_t(width)+std::size_t(x);}
 bool inside(int x,int y)const{return x>=0&&y>=0&&x<width&&y<height;}
 std::uint8_t tile(int x,int y)const{return tiles[index(x,y)];}
 std::uint8_t zone(int x,int y)const{return zones[index(x,y)];}
 bool operator==(const Layout&)const=default;
};
// ---- Validation ---------------------------------------------------------------------------------------------------------------
enum class Problem {BadVersion,BadSize,BadName,BadShape,UnknownTile,UnknownZone,TooSmall,NoOpenSpace,Disconnected,TooFewSpawns,TooManySpawns,SpawnOffGrid,SpawnOnSolid,SpawnUnreachable,SpawnCrowded,SpawnHurts,SpawnTwice,SpawnSlotTaken,SpawnBadSlot,ZoneOnSolid,FileTooBig,BadFile,TooManyHenchSpawns,HenchSpawnOffGrid,HenchSpawnOnSolid,HenchSpawnHurts,HenchSpawnTwice,HenchSpawnUnreachable};
struct Issue {Problem problem;std::string text;};
std::vector<Issue> check(const Layout&);
inline bool valid(const Layout& l){return check(l).empty();}
std::string describe(const std::vector<Issue>&);
// ---- Files --------------------------------------------------------------------------------------------------------------------
struct Loaded {std::optional<Layout> layout;std::vector<Issue> issues;bool ok()const{return layout&&issues.empty();}};
// Never throws and never trusts the input: size limits, the tile table, strict shapes. The result is validated before it is returned as ok.
Loaded fromJson(const std::string& text);
std::string toJson(const Layout&);
// ---- Compiling and spawns ----------------------------------------------------------------------------------------------------
struct Compiled {std::vector<terrain::Zone> zones;int outerWidth{600},outerHeight{600};};
// The area scale chosen at match setup (never stored in a layout file): the world, that is the walls, zones and spawn points, is this many
// times bigger. Guy sizes do not change. 1 is the layout as drawn. The scale is limited so the area stays between 360 x 260 and 2400 x 2400.
inline constexpr double scaleLow=.5,scaleHigh=3.0;
double effectiveScale(const Layout&,double requested);
double largestScale(const Layout&);
Compiled compile(const Layout&,double scale=1.0);
// Where each member of a match starts. `members` are (team, slot) pairs in roster order; the result holds one spawn index per member
// (into layout.spawns), or -1 when the layout has no marker left. Deterministic.
std::vector<int> assignSpawns(const Layout&,const std::vector<std::pair<int,int>>& members);
inline Vec2 spawnPercent(const Layout& l,const Spawn& s){return {(s.x+.5)*100.0/l.width,(s.y+.5)*100.0/l.height};}
std::uint64_t hash(const Layout&);
int capacity(const Layout&);
// ---- Built-in layouts ---------------------------------------------------------------------------------------------------------
const std::vector<Layout>& builtIns();   // Classic first, then the presets
const Layout* builtIn(std::string_view id);
const Layout& classic();
// One original layout per Challenge (id "challenge-<challenge id>"); not shown in the Fight list.
const Layout* forChallenge(std::string_view challengeId);
// ---- Sizes --------------------------------------------------------------------------------------------------------------------
// The built-in presets (all but the Classic box) are drawn again on a bigger grid for a bigger size (Areas/ArenaDesigns.hpp), with
// walls and lanes in proportion. Every other layout is scaled as drawn, as before.
bool redrawn(const Layout&);
struct Sized;                                           // the layout to play and the world scale to compile it with
Sized sized(const Layout&,double requested);
double largestSize(const Layout&);                     // the biggest size that can be asked for
double shownSize(const Layout&,double requested);      // the size the player really gets
std::string ascii(const Layout&);          // for tests and reports
std::string sanitizeName(std::string_view);
struct Sized {Layout layout;double scale{1};};
}
