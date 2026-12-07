#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
namespace gf {
inline std::array<int,3> percentHealthColor(double value){const std::array<std::array<int,4>,5> stops{{{0,255,255,255},{500,255,255,128},{1000,255,128,0},{1500,192,0,0},{2000,128,0,0}}};value=std::isfinite(value)?std::max(0.0,value):0;if(value>=2000)return {128,0,0};int end=1;while(value>=stops[end][0])++end;const auto& a=stops[end-1];const auto& b=stops[end];const double t=(value-a[0])/(b[0]-a[0]);return {int(std::round(a[1]+(b[1]-a[1])*t)),int(std::round(a[2]+(b[2]-a[2])*t)),int(std::round(a[3]+(b[3]-a[3])*t))};}
inline std::string percentHealthText(double value){std::ostringstream out;out<<std::fixed<<std::setprecision(1)<<std::max(0.0,std::round(value*10)/10);auto text=out.str();if(text.ends_with(".0"))text.resize(text.size()-2);return text;}
}
