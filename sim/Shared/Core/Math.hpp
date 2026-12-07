#pragma once
#include <cmath>
#include "Math/Deterministic.hpp"
namespace gf {
struct Vec2 { double x{}, y{}; Vec2 operator+(Vec2 b) const{return {x+b.x,y+b.y};} Vec2 operator-(Vec2 b)const{return{x-b.x,y-b.y};} Vec2 operator*(double s)const{return{x*s,y*s};} };
inline double dot(Vec2 a,Vec2 b){return a.x*b.x+a.y*b.y;}
inline double length(Vec2 a){return std::sqrt(dot(a,a));}
inline Vec2 normalized(Vec2 a){const double n=length(a);return n>1e-10?a*(1/n):Vec2{1,0};}
struct Bounds {double left{60},top{210},right{1220},bottom{690};};
}
