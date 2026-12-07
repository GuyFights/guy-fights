#pragma once
#include <algorithm>
#include "Core/Math.hpp"
namespace gf::referenceLayout {
struct Held {Vec2 point{};double width{},height{},angle{},ax{},ay{},opacity{1};bool flip{};};
inline Held sword(Vec2 center,double width,double height,int facing,double progress){return {center+Vec2{(facing<0?-.45:-.05)*width,-.68*height+.28*width},width,width*.4,facing*(-50+std::clamp(progress,0.0,1.0)*125)*3.141592653589793/180,.25,.7,1,facing<0};}
inline Held horn(Vec2 center,double width,double height,double remaining){const double progress=1-remaining/.7;return {center+Vec2{-.45*width,(.25+progress*.55)*height},width*.65,0,progress*85*3.141592653589793/180,0,0,std::clamp(1-progress,0.0,1.0),false};}
struct ForgeNumber {Vec2 point{};double fontSize{},scale{},opacity{};};
inline ForgeNumber forgeNumber(Vec2 center,double height,double age,double duration=.6){const double progress=std::clamp(age/std::max(1e-9,duration),0.0,1.0);return {center+Vec2{0,height*.68-22*progress},height*.14,std::min(1.0,std::max(0.0,age)/.1)*(1+.08*std::sin(progress*3.141592653589793)),std::clamp((1-progress)/.22,0.0,1.0)};}

}
