#pragma once
#include "Core/Math.hpp"
#include <algorithm>
namespace gf::dealerLayout {
inline constexpr double spacing=.13333333333333333,travel=.1,flipStart=4*spacing+travel,flipDuration=.3,revealAt=flipStart+flipDuration+.2,hold=.26666666666666666,launchAt=revealAt+hold;
struct Position {Vec2 point{};double radius{},scale{};};
inline Position position(Vec2 center,double width,double height,Bounds area,int index,double age){const double w=area.right-area.left,h=area.bottom-area.top,scale=height/162.4,size=std::max(.2,std::min({40*scale,w/8,h/8})),radius=size/2,gap=6*scale,step=std::min(size+gap,std::max(size,(w-size-2)/4)),span=4*step+size;auto clamp=[](double value,double lo,double hi){return std::max(lo,std::min(hi,value));};const double cx=clamp(center.x,area.left+span/2+1,area.right-span/2-1);const Vec2 destination{cx+(index-2)*step,clamp(center.y+height/2+radius+6*scale,area.top+radius+1,area.bottom-radius-1)},origin{clamp(center.x,area.left+radius+1,area.right-radius-1),clamp(center.y,area.top+radius+1,area.bottom-radius-1)};const double progress=std::clamp((age-index*spacing)/travel,0.0,1.0),ease=1-dm::pow(1-progress,3);return {origin+(destination-origin)*ease,radius,scale};}
struct Flip {double scale{1};bool back{true};};inline Flip flip(double age){const double progress=std::clamp((age-flipStart)/flipDuration,0.0,1.0);return {std::max(.02,std::abs(std::cos(3.141592653589793*progress))),progress<.5};}
inline Vec2 discard(Vec2 point,double radius,double age,double duration=.32){const double progress=std::clamp(age/duration,0.0,1.0);return point+Vec2{0,radius*2*(.5*progress+.9*progress*progress)};}
}
