#pragma once
#include "Core/FixedStep.hpp"
#include "Core/Math.hpp"
namespace gf {
inline double naturalSpeed(double minimum,double maximum,double random){return minimum+random*(maximum-minimum);}
inline Vec2 basicDirection(double speed,double random){const double angle=std::clamp(random,0.0,1.0)*6.283185307179586;double x=dm::cos(angle),y=dm::sin(angle);if(std::abs(x)<.25){x=x<0?-.25:.25;y=(y<0?-1:1)*std::sqrt(1-x*x);}return {x*speed,y*speed};}
}
