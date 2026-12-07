#pragma once
#include "Areas/Terrain.hpp"
namespace gf {
// Original ordered full-frame candidates, with wall rejection and overlap fallback.
inline Vec2 futurePartnerPosition(Vec2 center,double width,double height,double partnerWidth,double partnerHeight,Bounds area,const std::vector<terrain::Zone>& zones){
 const Vec2 source=center-Vec2{width/2,height/2};const double right=area.right-partnerWidth,bottom=area.bottom-partnerHeight;
 const Vec2 candidates[]={{source.x+width+12,source.y},{source.x-partnerWidth-12,source.y},{source.x,source.y+height+12},{source.x,source.y-partnerHeight-12},{area.left,area.top},{right,area.top},{area.left,bottom},{right,bottom}};
 std::optional<Vec2> best;double bestDistance=-1;
 for(const auto candidate:candidates){const Vec2 point{std::max(area.left,std::min(right,candidate.x)),std::max(area.top,std::min(bottom,candidate.y))};auto overlap=[&](Bounds box){return point.x<box.right&&point.x+partnerWidth>box.left&&point.y<box.bottom&&point.y+partnerHeight>box.top;};bool blocked=false;for(const auto& zone:zones)if(zone.type==terrain::Type::Wall&&overlap(terrain::bounds(zone,area))){blocked=true;break;}if(blocked)continue;if(!overlap({source.x,source.y,source.x+width,source.y+height})){best=point;break;}const Vec2 delta=point-source;const double distance=dot(delta,delta);if(distance>bestDistance){best=point;bestDistance=distance;}}
 return best.value_or(source)+Vec2{partnerWidth/2,partnerHeight/2};
}
}
