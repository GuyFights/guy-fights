#pragma once
#include "Core/Math.hpp"
namespace gf::boxingLayout {
struct Arm {Vec2 point{};double width{},height{},rotation{},extension{},opacity{},blur{};bool flipY{};};
inline Arm model(Vec2 center,double bodyWidth,double bodyHeight,double left,double top,double width,double height,int facing,Vec2 aim,double time,int trail){const bool right=facing>0;const double phase=time*3.141592653589793*20,armWidth=height*bodyHeight*.88;return {center+Vec2{(left+width*(right?.38:.62)-.5)*bodyWidth,(top+height*.43-.5)*bodyHeight},armWidth,armWidth/2.46875,std::atan2(aim.y,aim.x)-3.141592653589793+(trail?std::sin(phase-trail)*.08:std::sin(phase)*.025),.76+.24*(.5+.5*std::sin(phase-trail*.9)),trail?.28/trail:1,bodyHeight*(trail?.014:.006),right};}
struct Raster {double width,height,ax,ay;};
inline Raster raster(const Arm& arm){const double scale=arm.width/133.69875798666976;return {150*scale*arm.extension,71*scale,0.9446583865777984,0.4940595699387977};}

}
