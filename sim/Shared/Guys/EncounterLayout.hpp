#pragma once
#include "Core/Math.hpp"
#include <algorithm>
namespace gf::encounterLayout {
struct Car{Vec2 point{},velocity{};double radius{},width{},height{},scale{};};
inline Car car(double height,bool balanced,bool left,Bounds area){const double scale=height/162.4,radius=std::max(2.0,std::min(200*scale*(balanced?.9:1)/2,(area.right-area.left)/5));return {{area.left+(area.right-area.left)*(left?.25:.75),left?area.top-radius*2.4:area.bottom+radius*2.4},{0,(left?1:-1)*1500*scale*(balanced?.78:1)},radius,radius*2,radius*4.4,scale};}
inline double footballDamage(double width,double height,double speed,double damage,double distance){const double reach=std::max(1.0,1100*speed/250*.65),gap=std::max(0.0,distance-std::max(width,height));return damage*std::round(250-50*std::clamp(gap/reach,0.0,1.0))/225;}
inline double blastSize(double width,double height,Bounds area){return std::min(std::max(width,height)*4,std::max(area.right-area.left,area.bottom-area.top));}
}
