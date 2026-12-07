#pragma once
#include "Core/Math.hpp"
#include <algorithm>
namespace gf::specialLayout {
struct Shot {Vec2 point{};double radius{},speed{},scale{1};};
inline Shot projectile(Vec2 center,double width,double height,Vec2 origin,double radius,double speed,Bounds area){const double scale=height/162.4;radius=std::max(.1,std::min({radius*scale,(area.right-area.left)/4,(area.bottom-area.top)/4}));Vec2 point=center+Vec2{(origin.x-.5)*width,(origin.y-.5)*height};point.x=std::clamp(point.x,area.left+radius,area.right-radius);point.y=std::clamp(point.y,area.top+radius,area.bottom-radius);return {point,radius,speed*scale,scale};}
inline Shot ping(Vec2 center,double height,Bounds area){const double scale=height/162.4,radius=std::clamp(29*scale/2,8.0,18.0);return {{std::clamp(center.x,area.left+radius,area.right-radius),std::clamp(center.y-height*.12,area.top+radius,area.bottom-radius)},radius,620,scale};}
inline Shot clock(Vec2 center,double width,double height,double speed,Bounds area){const double scale=height/162.4;return projectile(center,width,height,{.74,.44},42*1.25/2,std::max(60.0,speed*1.2/scale),area);}
struct Puff {Vec2 point{};double size{},opacity{};};
inline Puff puff(Vec2 center,double width,double height,double age,double duration=.5){const double progress=std::clamp(age/duration,0.0,1.0);return {center+Vec2{0,-height*.05},width*1.8*(.9+.35*progress),.9*(1-progress)};}
}
