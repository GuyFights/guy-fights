#include "AI/Navigation.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
namespace gf::nav {
namespace {
bool segmentHitsBox(Vec2 a,Vec2 b,const Box& w){
 double first=0,last=1;const double dx=b.x-a.x,dy=b.y-a.y;
 if(std::abs(dx)<1e-9){if(a.x<=w.left||a.x>=w.right)return false;}else{const double p=(w.left-a.x)/dx,q=(w.right-a.x)/dx;first=std::max(first,std::min(p,q));last=std::min(last,std::max(p,q));}
 if(std::abs(dy)<1e-9){if(a.y<=w.top||a.y>=w.bottom)return false;}else{const double p=(w.top-a.y)/dy,q=(w.bottom-a.y)/dy;first=std::max(first,std::min(p,q));last=std::min(last,std::max(p,q));}
 return first<last-1e-6&&last>1e-6&&first<1-1e-6;}
void mix(std::uint64_t& h,double v){h=(h^std::uint64_t(std::llround(v*100)))*1099511628211ULL;}
}
std::uint64_t Map::keyFor(const std::vector<terrain::Zone>& zones,Bounds area,double hw,double hh){
 std::uint64_t h=1469598103934665603ULL;mix(h,area.right-area.left);mix(h,area.bottom-area.top);mix(h,std::round(hw/8)*8);mix(h,std::round(hh/8)*8);
 for(const auto& z:zones){const auto b=terrain::bounds(z,area);mix(h,double(int(z.type)));mix(h,b.left);mix(h,b.top);mix(h,b.right);mix(h,b.bottom);mix(h,z.strength);mix(h,z.direction);}return h;}
Map::Map(const std::vector<terrain::Zone>& zones,Bounds a,double hw,double hh):area(a){
 key=keyFor(zones,a,hw,hh);cols=std::max(1,int(std::ceil((a.right-a.left)/cellSize)));rows=std::max(1,int(std::ceil((a.bottom-a.top)/cellSize)));const std::size_t count=std::size_t(cols)*std::size_t(rows);
 blocked.assign(count,0);clearance.assign(count,0);choke.assign(count,0);help.assign(count,0);harm.assign(count,0);slow.assign(count,1);
 std::vector<std::pair<Bounds,const terrain::Zone*>> boxes;for(const auto& z:zones)boxes.push_back({terrain::bounds(z,a),&z});
 for(const auto& [b,z]:boxes)if(z->type==terrain::Type::Wall){walls.push_back({b.left,b.top,b.right,b.bottom});bodyWalls.push_back({b.left-hw,b.top-hh,b.right+hw,b.bottom+hh});}
 for(int y=0;y<rows;++y)for(int x=0;x<cols;++x){const std::size_t i=std::size_t(y)*std::size_t(cols)+std::size_t(x);const Vec2 c=center(int(i));
  if(c.x<a.left+hw||c.x>a.right-hw||c.y<a.top+hh||c.y>a.bottom-hh)blocked[i]=1;
  for(const auto& w:bodyWalls)if(c.x>w.left&&c.x<w.right&&c.y>w.top&&c.y<w.bottom){blocked[i]=1;break;}
  for(const auto& [b,z]:boxes){if(c.x<b.left||c.x>=b.right||c.y<b.top||c.y>=b.bottom)continue;
   switch(z->type){
    case terrain::Type::Lava:harm[i]=std::max(harm[i],float(20*z->strength));break;
    case terrain::Type::Poison:harm[i]=std::max(harm[i],float(10*z->strength));break;
    case terrain::Type::River:slow[i]=std::max(slow[i],float(1/dm::pow(.55,z->strength)));break;
    case terrain::Type::Mud:slow[i]=std::max(slow[i],float(1/dm::pow(.55,z->strength*5)));break;
    case terrain::Type::Ice:slow[i]=std::max(slow[i],1.5f);break;
    case terrain::Type::Wind:slow[i]=std::max(slow[i],1.2f);break;
    case terrain::Type::Healing:if(!help[i])help[i]=1;break;
    case terrain::Type::Shield:if(help[i]!=1)help[i]=2;break;
    case terrain::Type::Boost:if(!help[i])help[i]=3;slow[i]=std::min(slow[i],.7f);break;
    default:break;}}}
 // A body that does not fit anywhere still has to be able to stand somewhere.
 if(std::all_of(blocked.begin(),blocked.end(),[](auto v){return v!=0;}))blocked[std::size_t(cellAt({(a.left+a.right)/2,(a.top+a.bottom)/2}))]=0;
 // Clearance: distance in cells to the nearest blocked cell; passages are the narrow ridges of it.
 std::vector<int> dist(count,-1);std::vector<int> queue;queue.reserve(count);
 for(std::size_t i=0;i<count;++i)if(blocked[i]){dist[i]=0;queue.push_back(int(i));}
 for(std::size_t head=0;head<queue.size();++head){const int at=queue[head];const int x=at%cols,y=at/cols;for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){if(!dx&&!dy)continue;const int nx=x+dx,ny=y+dy;if(nx<0||ny<0||nx>=cols||ny>=rows)continue;const std::size_t n=std::size_t(ny)*std::size_t(cols)+std::size_t(nx);if(dist[n]<0){dist[n]=dist[std::size_t(at)]+1;queue.push_back(int(n));}}}
 for(std::size_t i=0;i<count;++i)clearance[i]=std::uint8_t(std::clamp(dist[i]<0?15:dist[i],0,15));
 for(int y=1;y<rows-1;++y)for(int x=1;x<cols-1;++x){const std::size_t i=std::size_t(y)*std::size_t(cols)+std::size_t(x);if(blocked[i]||clearance[i]>3)continue;bool ridge=true;for(int dy=-1;dy<=1&&ridge;++dy)for(int dx=-1;dx<=1;++dx)if(clearance[std::size_t(y+dy)*std::size_t(cols)+std::size_t(x+dx)]>clearance[i]){ridge=false;break;}choke[i]=ridge?1:0;}}
int Map::cellAt(Vec2 p)const{const int x=std::clamp(int((p.x-area.left)/cellSize),0,cols-1),y=std::clamp(int((p.y-area.top)/cellSize),0,rows-1);return y*cols+x;}
Vec2 Map::center(int cell)const{const int x=cell%cols,y=cell/cols;return {area.left+(x+.5)*cellSize,area.top+(y+.5)*cellSize};}
int Map::nearestWalkable(int cell)const{
 if(walkable(cell))return cell;const int x0=cell%cols,y0=cell/cols;int best=-1;double bestDistance=1e30;
 for(int y=0;y<rows;++y)for(int x=0;x<cols;++x){const int i=y*cols+x;if(!walkable(i))continue;const double d=double(x-x0)*(x-x0)+double(y-y0)*(y-y0);if(d<bestDistance){bestDistance=d;best=i;}}
 return best<0?cell:best;}
bool Map::bodyClear(Vec2 a,Vec2 b)const{for(const auto& w:bodyWalls)if(segmentHitsBox(a,b,w))return false;return true;}
bool Map::shotClear(Vec2 a,Vec2 b,double radius)const{for(const auto& w:walls){const Box g{w.left-radius,w.top-radius,w.right+radius,w.bottom+radius};if(segmentHitsBox(a,b,g))return false;}return true;}
Map::Field Map::search(int from,int zones)const{
 Field f;f.from=from;const std::size_t count=std::size_t(cols)*std::size_t(rows);f.cost.assign(count,std::numeric_limits<float>::infinity());f.parent.assign(count,-1);
 if(from<0||std::size_t(from)>=count)return f;using Item=std::pair<float,int>;std::priority_queue<Item,std::vector<Item>,std::greater<Item>> heap;f.cost[std::size_t(from)]=0;heap.push({0,from});
 while(!heap.empty()){const auto [cost,at]=heap.top();heap.pop();if(cost>f.cost[std::size_t(at)])continue;const int x=at%cols,y=at/cols;
  for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){if(!dx&&!dy)continue;const int nx=x+dx,ny=y+dy;if(nx<0||ny<0||nx>=cols||ny>=rows)continue;const int n=ny*cols+nx;if(blocked[std::size_t(n)]&&n!=from)continue;
   if(dx&&dy&&(blocked[std::size_t(y*cols+nx)]||blocked[std::size_t(ny*cols+x)]))continue;   // no cutting corners
   double step=(dx&&dy?1.4142:1.0)*cellSize;
   if(zones>=1){step*=slow[std::size_t(n)];step+=harm[std::size_t(n)]*cellSize*.2;}
   if(zones>=2&&help[std::size_t(n)]==3)step*=.8;
   const float next=cost+float(step);if(next<f.cost[std::size_t(n)]){f.cost[std::size_t(n)]=next;f.parent[std::size_t(n)]=at;heap.push({next,n});}}}
 return f;}
std::vector<Vec2> Map::path(const Field& f,int to)const{
 std::vector<Vec2> out;if(to<0||std::size_t(to)>=f.parent.size()||!std::isfinite(f.cost[std::size_t(to)]))return out;
 for(int at=to;at>=0&&int(out.size())<cols*rows;at=f.parent[std::size_t(at)]){out.push_back(center(at));if(at==f.from)break;}
 std::reverse(out.begin(),out.end());return out;}
}
