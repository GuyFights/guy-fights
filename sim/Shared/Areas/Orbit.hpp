#pragma once
#include "Areas/Terrain.hpp"
namespace gf::terrain {
// Source gravityWallPosition: slide along the first blocking face in zone order.
inline Vec2 orbitPosition(Vec2 previous,Vec2 next,double radius,std::span<const Zone> zones,Bounds area){
 auto clamp=[&](Vec2 p){return Vec2{std::max(area.left+radius,std::min(area.right-radius,p.x)),std::max(area.top+radius,std::min(area.bottom-radius,p.y))};};next=clamp(next);
 for(const auto& z:zones){if(z.type!=Type::Wall)continue;auto wall=bounds(z,area);wall.left-=radius;wall.right+=radius;wall.top-=radius;wall.bottom+=radius;const auto d=next-previous;double first=0,last=1;bool blocked=true;for(int axis=0;axis<2;++axis){const double p=axis?previous.y:previous.x,v=axis?d.y:d.x,lo=axis?wall.top:wall.left,hi=axis?wall.bottom:wall.right;if(std::abs(v)<1e-12){if(p<lo||p>hi){blocked=false;break;}continue;}const double a=(lo-p)/v,b=(hi-p)/v;first=std::max(first,std::min(a,b));last=std::min(last,std::max(a,b));if(first>last){blocked=false;break;}}if(!blocked)continue;
 if(previous.x<=wall.left&&d.x>0)next.x=std::min(next.x,wall.left);else if(previous.x>=wall.right&&d.x<0)next.x=std::max(next.x,wall.right);else if(previous.y<=wall.top&&d.y>0)next.y=std::min(next.y,wall.top);else if(previous.y>=wall.bottom&&d.y<0)next.y=std::max(next.y,wall.bottom);else if(next.x>wall.left&&next.x<wall.right&&next.y>wall.top&&next.y<wall.bottom){const double distances[]={next.x-wall.left,wall.right-next.x,next.y-wall.top,wall.bottom-next.y};int edge=0;for(int i=1;i<4;++i)if(distances[i]<distances[edge])edge=i;if(edge==0)next.x=wall.left;else if(edge==1)next.x=wall.right;else if(edge==2)next.y=wall.top;else next.y=wall.bottom;}
 }return clamp(next);
}
}
