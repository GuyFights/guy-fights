#pragma once
#include "AI/Navigation.hpp"
#include "Areas/ArenaDesigns.hpp"
#include <functional>
#include <set>
#include <string>
// The arena rules of Docs/ARENA_DESIGN.md as automatic checks. Each returned string is one broken rule, in plain words.
namespace gf::arena {
inline constexpr double bodyWidth=126.4,bodyHeight=162.4,familyScale=1.5;
inline bool open(const layout::Layout& l,int x,int y){return l.inside(x,y)&&!layout::solidTile(l.tile(x,y));}
inline bool openRect(const layout::Layout& l,int x,int y,int w,int h){for(int j=y;j<y+h;++j)for(int i=x;i<x+w;++i)if(!open(l,i,j))return false;return true;}
inline std::string tileName(int x,int y){return "column "+std::to_string(x+1)+", row "+std::to_string(y+1);}
// Minimum lane width: every open tile lies inside some open block of laneW x laneH tiles.
inline void checkLanes(const layout::Layout& l,int laneW,int laneH,std::vector<std::string>& out){
 for(int y=0;y<l.height;++y)for(int x=0;x<l.width;++x){if(!open(l,x,y))continue;bool covered=false;
  for(int j=y-laneH+1;j<=y&&!covered;++j)for(int i=x-laneW+1;i<=x;++i)if(openRect(l,i,j,laneW,laneH)){covered=true;break;}
  if(!covered){out.push_back("lane too narrow at "+tileName(x,y));return;}}}
// Several routes: the places a lane-sized block can stand are all connected, and no single step between two of them is the only way.
inline void checkRoutes(const layout::Layout& l,int laneW,int laneH,std::vector<std::string>& out){
 const int w=l.width-laneW+1,h=l.height-laneH+1;if(w<1||h<1){out.push_back("no room for a body");return;}
 std::vector<int> found(std::size_t(w*h),-1),low(std::size_t(w*h),0);int clock=0,bridges=0,first=-1,places=0;
 auto stands=[&](int x,int y){return x>=0&&y>=0&&x<w&&y<h&&openRect(l,x,y,laneW,laneH);};
 for(int y=0;y<h;++y)for(int x=0;x<w;++x)if(stands(x,y)){++places;if(first<0)first=y*w+x;}
 if(first<0){out.push_back("no room for a body");return;}
 std::function<void(int,int)> walk=[&](int at,int parent){found[std::size_t(at)]=low[std::size_t(at)]=clock++;const int x=at%w,y=at/w;const int nx[4]={x-1,x+1,x,x},ny[4]={y,y,y-1,y+1};
  for(int k=0;k<4;++k){if(!stands(nx[k],ny[k]))continue;const int n=ny[k]*w+nx[k];if(n==parent)continue;
   if(found[std::size_t(n)]<0){walk(n,at);low[std::size_t(at)]=std::min(low[std::size_t(at)],low[std::size_t(n)]);if(low[std::size_t(n)]>found[std::size_t(at)])++bridges;}
   else low[std::size_t(at)]=std::min(low[std::size_t(at)],found[std::size_t(n)]);}};
 walk(first,-1);
 if(clock<places)out.push_back("some places cannot be reached by a body");
 if(bridges)out.push_back("only one route somewhere ("+std::to_string(bridges)+" single-file steps)");}
inline nav::Map navigation(const layout::Layout& l,double scale){const auto compiled=layout::compile(l,1.0);const Bounds area{0,0,l.width*layout::tilePixels,l.height*layout::tilePixels};return nav::Map(compiled.zones,area,bodyWidth*scale/2,bodyHeight*scale/2);}
inline Vec2 tileCentre(int x,int y){return {(x+.5)*layout::tilePixels,(y+.5)*layout::tilePixels};}
// A body of this size fits with its centre exactly here (inside the Area and clear of every wall).
inline bool standsAt(const nav::Map& map,Vec2 p,double scale){const double hw=bodyWidth*scale/2,hh=bodyHeight*scale/2;if(p.x<map.area.left+hw||p.x>map.area.right-hw||p.y<map.area.top+hh||p.y>map.area.bottom-hh)return false;
 for(const auto& w:map.bodyWalls)if(p.x>w.left&&p.x<w.right&&p.y>w.top&&p.y<w.bottom)return false;return true;}
// The AI's own navigation: one connected space, every start on it, and every open tile within a body's reach.
inline void checkNavigation(const layout::Layout& l,double scale,std::vector<std::string>& out){
 const auto map=navigation(l,scale);if(l.spawns.empty())return;
 const int start=map.nearestWalkable(map.cellAt(tileCentre(l.spawns[0].x,l.spawns[0].y)));if(!map.walkable(start)){out.push_back("the AI has nowhere to stand");return;}
 const auto field=map.search(start,0);
 for(int i=0;i<map.cols*map.rows;++i)if(map.walkable(i)&&!std::isfinite(field.cost[std::size_t(i)])){out.push_back("the AI cannot reach every place it can stand");break;}
 for(std::size_t i=0;i<l.spawns.size();++i)if(!standsAt(map,tileCentre(l.spawns[i].x,l.spawns[i].y),scale))out.push_back("a body does not fit at spawn "+std::to_string(i+1));
 const double rx=bodyWidth*scale/2+layout::tilePixels/2,ry=bodyHeight*scale/2+layout::tilePixels/2;std::vector<char> reached(l.tiles.size(),0);
 for(int i=0;i<map.cols*map.rows;++i){if(!map.walkable(i)||!std::isfinite(field.cost[std::size_t(i)]))continue;const Vec2 p=map.center(i);
  for(int y=0;y<l.height;++y)for(int x=0;x<l.width;++x){const Vec2 t=tileCentre(x,y);if(std::abs(t.x-p.x)<rx&&std::abs(t.y-p.y)<ry)reached[l.index(x,y)]=1;}}
 for(int y=0;y<l.height;++y)for(int x=0;x<l.width;++x)if(open(l,x,y)&&!reached[l.index(x,y)]){out.push_back("the AI cannot touch "+tileName(x,y));return;}}
// Symmetric designs must really be symmetric: walls, zones, and starts (a partner start belongs to another team).
inline void checkSymmetry(const layout::Layout& l,Symmetry s,std::vector<std::string>& out){
 if(s==Symmetry::None)return;if(s==Symmetry::Rot90&&l.width!=l.height){out.push_back("a quarter-turn arena must be square");return;}
 for(int y=0;y<l.height;++y)for(int x=0;x<l.width;++x)for(const auto& [a,b]:images(s,x,y,l.width,l.height))if(l.tile(x,y)!=l.tile(a,b)||l.zone(x,y)!=l.zone(a,b)){out.push_back("not symmetric at "+tileName(x,y));return;}
 // Fair starts: one symmetry of the arena swaps the teams while keeping the set of starting places.
 bool fair=false;const auto copies=images(s,0,0,l.width,l.height).size();
 for(std::size_t k=1;k<copies&&!fair;++k){bool all=true;for(const auto& a:l.spawns){const auto p=images(s,a.x,a.y,l.width,l.height)[k];bool partner=false;for(const auto& b:l.spawns)if(b.x==p.first&&b.y==p.second&&b.team!=a.team)partner=true;if(!partner){all=false;break;}}fair=all;}
 if(!fair)out.push_back("the starts do not mirror onto the other team");}
// Solid pieces: connected groups of wall tiles.
inline std::vector<std::vector<int>> pieces(const layout::Layout& l){
 std::vector<std::vector<int>> all;std::vector<char> seen(l.tiles.size(),0);
 for(std::size_t i=0;i<l.tiles.size();++i){if(seen[i]||!layout::solidTile(l.tiles[i]))continue;std::vector<int> group{int(i)};seen[i]=1;
  for(std::size_t head=0;head<group.size();++head){const int x=group[head]%l.width,y=group[head]/l.width;const int nx[4]={x-1,x+1,x,x},ny[4]={y,y,y-1,y+1};
   for(int k=0;k<4;++k){if(!l.inside(nx[k],ny[k]))continue;const auto n=l.index(nx[k],ny[k]);if(!seen[n]&&layout::solidTile(l.tiles[n])){seen[n]=1;group.push_back(int(n));}}}
  std::sort(group.begin(),group.end());all.push_back(std::move(group));}
 return all;}
// No stray tiles (every piece has 2 or more), and at most two kinds of landmark: symmetric copies count once, corner cut-offs not at all.
inline void checkPieces(const layout::Layout& l,Symmetry s,std::vector<std::string>& out){
 std::set<std::vector<int>> kinds;
 for(const auto& p:pieces(l)){if(p.size()<2){out.push_back("a single stray wall tile at "+tileName(p[0]%l.width,p[0]/l.width));continue;}
  bool left=false,right=false,top=false,bottom=false;for(int i:p){const int x=i%l.width,y=i/l.width;left|=x==0;right|=x==l.width-1;top|=y==0;bottom|=y==l.height-1;}
  if((left||right)&&(top||bottom)&&p.size()>=4){bool corner=false;for(int i:p){const int x=i%l.width,y=i/l.width;if((x==0||x==l.width-1)&&(y==0||y==l.height-1))corner=true;}if(corner)continue;}
  std::vector<int> best;const auto copies=images(s,0,0,l.width,l.height).size();
  for(std::size_t k=0;k<copies;++k){std::vector<int> moved;for(int i:p){const auto q=images(s,i%l.width,i/l.width,l.width,l.height)[k];moved.push_back(int(l.index(q.first,q.second)));}std::sort(moved.begin(),moved.end());if(best.empty()||moved<best)best=moved;}
  kinds.insert(best);}
 if(kinds.size()>2)out.push_back("more than two kinds of landmark ("+std::to_string(kinds.size())+")");}
// Starts: a body stands clear, no straight run to an opponent, and (when lopsided) a walk to the middle within the limit.
inline void checkSpawns(const layout::Layout& l,const Design& d,std::vector<std::string>& out){
 const auto map=navigation(l,1.0);double shortest=1e30,longest=0;int middle=map.nearestWalkable(map.cellAt({l.width*layout::tilePixels/2,l.height*layout::tilePixels/2}));const auto field=map.search(middle,0);
 for(std::size_t i=0;i<l.spawns.size();++i){const auto& a=l.spawns[i];
  if(!openRect(l,a.x-d.laneW/2+(d.laneW%2?0:1),a.y-d.laneH/2+(d.laneH%2?0:1),d.laneW-1,d.laneH-1))out.push_back("spawn "+std::to_string(i+1)+" has a wall too close");
  const double walk=field.cost[std::size_t(map.nearestWalkable(map.cellAt(tileCentre(a.x,a.y))))];shortest=std::min(shortest,walk);longest=std::max(longest,walk);
  for(std::size_t j=0;j<i;++j){const auto& b=l.spawns[j];if(a.team==b.team)continue;
   if(std::abs(a.x-b.x)+std::abs(a.y-b.y)<6&&!d.directStart)out.push_back("opposing spawns "+std::to_string(j+1)+" and "+std::to_string(i+1)+" are too close");
   // In a quarter-turn arena the neighbours round the ring see each other by design; the starts facing across must not.
   const bool across=d.symmetry!=Symmetry::Rot90||(a.x+b.x==l.width-1&&a.y+b.y==l.height-1);
   if(across&&!d.openField&&!d.directStart&&map.bodyClear(tileCentre(a.x,a.y),tileCentre(b.x,b.y)))out.push_back("straight run between spawns "+std::to_string(j+1)+" and "+std::to_string(i+1));}}
 // Symmetric arenas are fair by construction (checkSymmetry); lopsided ones are labelled as such and may favour a side, within a limit.
 if(d.symmetry==Symmetry::None&&shortest>0&&longest/shortest>2.5)out.push_back("starts are uneven: walks to the middle differ by "+std::to_string(int((longest/shortest-1)*100+.5))+"%");}
// Every rule for one generated arena.
inline std::vector<std::string> inspect(const layout::Layout& l,const Design& d){
 std::vector<std::string> out;for(const auto& i:layout::check(l))out.push_back(i.text);
 const double big=d.laneW>4?familyScale:1.0;
 checkLanes(l,d.laneW,d.laneH,out);checkRoutes(l,d.laneW,d.laneH,out);checkNavigation(l,big,out);checkSymmetry(l,d.symmetry,out);checkPieces(l,d.symmetry,out);checkSpawns(l,d,out);
 return out;}
}
