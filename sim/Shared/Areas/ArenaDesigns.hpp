#pragma once
#include "Areas/Layout.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
// Arena designs (Challenges rework). The files in Assets/Areas and the "area" of each Challenge are these designs at their Small size
// (the arena_designs test keeps them the same); the built-in presets are redrawn from here for bigger sizes (layout::sized).
// Rules and archetypes: Docs/ARENA_DESIGN.md.
//
// Each design is written once, in "base" tiles (the Small size). generate(design, factor) redraws it on a grid `factor` times bigger:
// positions and lengths grow, walls stay one tile thick (two from factor 1.75), and the design's symmetry is applied by the canvas.
namespace gf::arena {
enum class Symmetry {None,MirrorLR,Mirror4,Rot180,Rot90};
inline const char* symmetryName(Symmetry s){switch(s){case Symmetry::MirrorLR:return "left-right mirror";case Symmetry::Mirror4:return "four-way mirror";case Symmetry::Rot180:return "half-turn";case Symmetry::Rot90:return "quarter-turn";default:return "lopsided on purpose";}}
// The images of a tile (or of a spawn) under a symmetry, as (x, y) maps on a w by h grid.
inline std::vector<std::pair<int,int>> images(Symmetry s,int x,int y,int w,int h){
 std::vector<std::pair<int,int>> out{{x,y}};
 if(s==Symmetry::MirrorLR)out.push_back({w-1-x,y});
 if(s==Symmetry::Mirror4){out.push_back({w-1-x,y});out.push_back({x,h-1-y});out.push_back({w-1-x,h-1-y});}
 if(s==Symmetry::Rot180)out.push_back({w-1-x,h-1-y});
 if(s==Symmetry::Rot90){out.push_back({w-1-y,x});out.push_back({w-1-x,h-1-y});out.push_back({y,h-1-x});}   // square grids only
 return out;}
inline constexpr int zoneRiver=1,zoneLava=2,zoneMud=3,zoneIce=4,zoneHealing=6,zoneBoost=7;
class Canvas {
 public:
  layout::Layout out;Symmetry symmetry;double f;int t;   // t: thickness of a "thin" wall
  Canvas(int w,int h,Symmetry s,double factor):out(w,h),symmetry(s),f(factor),t(factor>=1.75?2:1){}
  int W()const{return out.width;}int H()const{return out.height;}
  int S(double base)const{return int(std::lround(base*f));}
  // Raw tile rectangle, copied to every symmetric position.
  void wall(int x,int y,int w,int h){paint(x,y,w,h,[&](int i,int j){out.tiles[out.index(i,j)]=layout::Solid;out.zones[out.index(i,j)]=0;});}
  void zone(int type,int x,int y,int w,int h){paint(x,y,w,h,[&](int i,int j){if(!layout::solidTile(out.tile(i,j)))out.zones[out.index(i,j)]=std::uint8_t(type);});}
  // A piece centred on the grid: its size is nudged by one tile where needed so that it sits exactly in the middle.
  int fitW(int w)const{return (W()-w)%2?w+1:w;}int fitH(int h)const{return (H()-h)%2?h+1:h;}
  void centreWall(int w,int h){w=fitW(w);h=fitH(h);wall((W()-w)/2,(H()-h)/2,w,h);}
  void centreZone(int type,int w,int h){w=fitW(w);h=fitH(h);zone(type,(W()-w)/2,(H()-h)/2,w,h);}
  void clearZone(int x,int y,int w,int h){paint(x,y,w,h,[&](int i,int j){out.zones[out.index(i,j)]=0;});}
  // A start marker at base position (bx, by). With a symmetry the partner marker of the other team is added too.
  void spawn(double bx,double by,int team,int slot){const int x=at(bx),y=at(by);out.spawns.push_back({x,y,team,slot});}
  // Two teams of two on a four-way mirrored (or left-right mirrored) grid: base (bx, by) is team 1's first marker.
  void sidePairs(double bx,double by){const int x=at(bx),y=at(by);out.spawns={{x,y,0,0},{x,H()-1-y,0,1},{W()-1-x,y,1,0},{W()-1-x,H()-1-y,1,1}};}
  void duel(double bx,double by){const int x=at(bx),y=at(by);out.spawns={{x,y,0,0},{W()-1-x,symmetry==Symmetry::Rot180?H()-1-y:y,1,0}};}
  void henchTopBottom(){out.henchSpawns={{W()/2,0},{W()/2,H()-1}};}
  int at(double base)const{return int(std::lround((base+.5)*f-.5));}
 private:
  template<class Fn> void paint(int x,int y,int w,int h,Fn fn){for(int j=y;j<y+h;++j)for(int i=x;i<x+w;++i){if(!out.inside(i,j))continue;for(const auto& [a,b]:images(symmetry,i,j,W(),H()))if(out.inside(a,b))fn(a,b);}}
};
struct Design {
 std::string id,name,archetype,purpose;Symmetry symmetry;int width,height;std::function<void(Canvas&)> build;
 // The widest and tallest body that must be able to move everywhere, in tiles. 4 x 5 fits a Guy (126 x 162 px on 46.5 px tiles).
 int laneW{4},laneH{5};
 bool openField{},directStart{};   // openField: no cover expected. directStart: the fight begins face to face by design.
};
// The grid is redrawn up to this factor; anything beyond it (the Advanced slider goes to 3) scales the world as before.
inline double largestGridFactor(const Design& d){return std::min(2.0,double(layout::maxSide)/std::max(d.width,d.height));}
inline double gridFactor(const Design& d,double requested){return std::clamp(requested,1.0,largestGridFactor(d));}
inline double worldScale(const Design& d,double requested){return requested/gridFactor(d,requested);}
inline layout::Layout generate(const Design& d,double requested=1.0){
 const double f=gridFactor(d,requested);const int w=std::min(layout::maxSide,int(std::lround(d.width*f))),h=std::min(layout::maxSide,int(std::lround(d.height*f)));
 Canvas c(w,h,d.symmetry,f);d.build(c);c.out.id=d.id;c.out.name=d.name;if(!c.out.henchSpawns.empty())c.out.version=layout::maxFormatVersion;return c.out;}
// ---- The Area presets ------------------------------------------------------------------------------------------------------------
// Classic Box is not here: it stays exactly as it is (the "open field" archetype).
inline const std::vector<Design>& presets(){
 static const std::vector<Design> all={
  {"pillar-hall","Pillar Hall","Cover","Four pillars hide the straight shots; the middle is the fast route and the healing prize.",Symmetry::Mirror4,18,19,[](Canvas& c){
    c.wall(c.S(4),c.S(5),c.S(2),c.S(2));c.centreZone(zoneHealing,c.S(2),c.S(3));c.sidePairs(1,5);c.henchTopBottom();}},
  {"plus-arena","Plus Arena","Crossroads","Four arms meet around one post: pick an arm, or circle the post to break aim.",Symmetry::Rot90,18,18,[](Canvas& c){
    c.wall(0,0,c.S(4),c.S(4));c.centreWall(c.S(2),c.S(2));c.zone(zoneBoost,c.S(5),c.S(8),c.S(1),c.S(2));
    c.out.spawns={{c.at(2),c.at(7),0,0},{c.at(7),c.at(2),0,1},{c.W()-1-c.at(2),c.H()-1-c.at(7),1,0},{c.W()-1-c.at(7),c.H()-1-c.at(2),1,1}};
    c.out.henchSpawns={{c.at(10),0},{0,c.at(7)},{c.at(7),c.H()-1},{c.W()-1,c.at(10)}};}},
  {"moat-keep","Moat Keep","Chokepoint","A walled courtyard with four gates. Hold the healing inside, or catch people at a gate. The moat slows the outside route.",Symmetry::Mirror4,20,21,[](Canvas& c){
    const int x=c.S(4),y=c.S(5),ax=(c.W()-2*x-std::max(4,c.S(4)))/2,ay=(c.H()-2*y-std::max(5,c.S(5)))/2;   // the gates keep their width
    c.wall(x,y,ax,c.t);c.wall(x,y,c.t,ay);
    c.zone(zoneRiver,x,y-c.S(1),ax,c.S(1));c.zone(zoneRiver,x-c.S(1),y,c.S(1),ay);c.centreZone(zoneHealing,c.S(2),c.S(3));c.sidePairs(1,6);c.henchTopBottom();}},
  {"twin-rooms","Twin Rooms","Split","Two rooms joined by two doors. Whoever watches one door can be flanked through the other.",Symmetry::Mirror4,20,17,[](Canvas& c){
    const int wall=c.fitW(c.S(2)),x=(c.W()-wall)/2,top=c.S(2);c.wall(x,0,wall,top);c.centreWall(wall,c.S(3));c.zone(zoneBoost,x,top+c.S(1),wall,c.S(3));c.sidePairs(2,2);
    c.out.henchSpawns={{c.at(5),0},{c.W()-1-c.at(5),c.H()-1},{0,c.H()/2},{c.W()-1,c.H()/2}};}},
  {"diamond-ring","Diamond Ring","Ring","One big diamond in the middle: always two ways round, and no view straight across.",Symmetry::Rot90,20,20,[](Canvas& c){
    c.wall(0,0,c.S(3),c.S(3));const double mid=(c.W()-1)/2.0,reach=5.2*c.f,flat=3.6*c.f;for(int y=0;y<c.H();++y)for(int x=0;x<c.W();++x)if(std::abs(x-mid)+std::abs(y-mid)<=reach&&std::max(std::abs(x-mid),std::abs(y-mid))<=flat)c.wall(x,y,1,1);
    c.zone(zoneBoost,c.W()/2-c.S(1),c.S(1),c.S(2),c.S(1));
    const int near=c.at(2),centre=int(std::floor(mid));c.out.spawns={{centre,near,0,0},{c.W()-1-near,centre,1,0},{c.W()-1-centre,c.H()-1-near,2,0},{near,c.H()-1-centre,3,0}};}},
  {"duel-strip","Duel Strip","Cover","A long lane for two: staggered walls force a weave, and each side owns one shortcut.",Symmetry::Rot180,24,12,[](Canvas& c){
    c.wall(c.S(7),0,c.t,c.S(6));c.zone(zoneBoost,c.S(11),c.S(1),c.S(2),c.S(2));c.duel(2,3);
    c.out.henchSpawns={{c.W()/2-1,0},{c.W()/2,c.H()-1}};}},
  {"lava-lake","Lava Lake","Hazard center","Lava in the middle on a slippery rim. The short way across can kill; four stones give cover on the safe way round.",Symmetry::Mirror4,20,19,[](Canvas& c){
    c.wall(c.S(4),c.S(5),c.S(2),c.S(2));c.centreZone(zoneIce,c.S(8),c.S(7));c.centreZone(zoneLava,c.S(2),c.S(3));c.sidePairs(1,5);c.henchTopBottom();}}};
 return all;}
// ---- The twelve Challenge layouts (id = the Challenge's id). The hero starts on the left. --------------------------------------------
inline const std::vector<Design>& challenges(){
 static const std::vector<Design> all=[]{
  std::vector<Design> d={
  {"abusive-relationship","The Kitchen","Cover","A kitchen counter to put between you and the Drunk Guy's random charges.",Symmetry::None,18,17,[](Canvas& c){
    c.wall(6,5,1,5);c.wall(7,9,4,1);c.spawn(2,7,0,0);c.spawn(15,8,1,0);}},
  {"family-traditions","The Boxing Gym","Cover","Two ring posts break the briefcase bursts; every lane is wide enough for the oversized Business Guy.",Symmetry::Mirror4,22,20,[](Canvas& c){
    c.wall(6,9,2,1);c.duel(2,7);},5,6},
  {"an-honorable-duel","The Dueling Ground","Open duel","Nothing between the duellists. Two low walls, above and below, are the only places to break off.",Symmetry::Mirror4,18,17,[](Canvas& c){
    c.wall(6,5,3,1);c.duel(5,8);}},
  {"lights-camera-action","The Stage","Cover","Two curtains to step behind when the camera swings your way, with an open front stage.",Symmetry::MirrorLR,20,17,[](Canvas& c){
    c.wall(5,0,1,6);c.wall(7,11,3,1);c.duel(2,3);}},
  {"the-grand-finale","The Launch Pad","Cover","Two corner screens block the camera; the open middle keeps you moving between firework blasts.",Symmetry::Rot180,18,18,[](Canvas& c){
    c.wall(5,5,3,1);c.wall(5,6,1,2);c.duel(2,7);}},
  {"the-wrong-treasure","The Buried Island","Chokepoint","Two reefs make narrows and two ruins make hiding spots, so each treasure run is a route choice.",Symmetry::Rot180,24,20,[](Canvas& c){
    c.wall(8,0,1,5);c.wall(5,10,4,1);c.wall(5,11,1,3);c.duel(1,6);}},
  {"the-blacksmiths-challenge","The Forge","Ring","One anvil to circle: keep it between you and the hammer as the strikes grow stronger.",Symmetry::Mirror4,16,18,[](Canvas& c){
    c.centreWall(2,2);c.duel(2,8);}},
  {"a-thorny-situation","The Desert Gym","Cover","Two staggered rocks let the boxer close the distance in hops, out of the spine fire.",Symmetry::Rot180,20,16,[](Canvas& c){
    c.wall(6,0,2,5);c.duel(2,3);}},
  {"battle-of-the-bands","The Concert Hall","Cover","One speaker stack in a tight hall: step behind it during the loud seconds, step out between them.",Symmetry::Mirror4,18,15,[](Canvas& c){
    c.centreWall(2,3);c.duel(2,7);}},
  {"the-last-firework","The Rooftop","Cover","Tight and readable for a 45-second race: two chimneys shape the angles without giving anywhere to stall.",Symmetry::Rot180,16,15,[](Canvas& c){
    c.wall(5,0,1,5);c.duel(2,3);}},
  {"last-line-of-defense","The Gatehouse","Chokepoint","A gate wall to defend: Henchmen come through the top or bottom gap, and the left side is your fallback corner.",Symmetry::None,22,20,[](Canvas& c){
    c.wall(8,7,1,6);c.wall(4,7,4,1);c.spawn(2,9,0,0);c.spawn(18,9,1,0);}},
  {"the-perfect-shot","The Photo Studio","Cover","Two light stands frame one shooting lane: readable angles for a moving subject in 60 seconds.",Symmetry::MirrorLR,16,15,[](Canvas& c){
    c.wall(5,6,1,3);c.duel(2,7);}}};
  return d;}();
 return all;}
}
