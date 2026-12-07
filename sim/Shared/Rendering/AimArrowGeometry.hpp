#pragma once
#include "Core/Math.hpp"
#include "UI/Colorblind.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
// Aim arrow shape, fill and hatching (Session 106). Pure geometry in the arrow's own space: x runs from the base (0) to the tip (length), y across it.
// Both the renderer and the tests use these, so what the tests measure is what is drawn.
namespace gf::aimarrow {
using Polygon=std::vector<Vec2>;
struct Shape {double length{110},shaftHalf{8},headHalf{19},headLength{34};};
inline Shape shapeFor(double bodyHeight){const double s=std::clamp(bodyHeight/162.4,.5,2.0);return {110*s,8*s,19*s,34*s};}
// The faint outline: seven points, counter-clockwise.
inline Polygon outline(const Shape& s){const double neck=s.length-s.headLength;return {{0,-s.shaftHalf},{neck,-s.shaftHalf},{neck,-s.headHalf},{s.length,0},{neck,s.headHalf},{neck,s.shaftHalf},{0,s.shaftHalf}};}
inline double area(const Polygon& p){double a=0;for(std::size_t i=0;i<p.size();++i){const auto& u=p[i];const auto& v=p[(i+1)%p.size()];a+=u.x*v.y-v.x*u.y;}return std::abs(a)/2;}
// The part of the arrow from the base up to `fraction` of its length, as two convex pieces (the shaft and the head).
inline std::vector<Polygon> fillPieces(const Shape& s,double fraction){
 std::vector<Polygon> out;fraction=std::clamp(std::isfinite(fraction)?fraction:0.0,0.0,1.0);const double reach=fraction*s.length,neck=s.length-s.headLength;if(reach<=1e-6)return out;
 out.push_back({{0,-s.shaftHalf},{std::min(reach,neck),-s.shaftHalf},{std::min(reach,neck),s.shaftHalf},{0,s.shaftHalf}});
 if(reach>neck+1e-6){const double half=s.headHalf*(s.length-reach)/s.headLength;out.push_back({{neck,-s.headHalf},{reach,-half},{reach,half},{neck,s.headHalf}});}
 return out;}
inline double fillArea(const std::vector<Polygon>& pieces){double a=0;for(const auto& p:pieces)a+=area(p);return a;}
// Sutherland-Hodgman: a polygon cut by a convex counter-clockwise polygon.
inline Polygon clipConvex(Polygon subject,const Polygon& clip){
 for(std::size_t i=0;i<clip.size()&&!subject.empty();++i){
  const Vec2 a=clip[i],b=clip[(i+1)%clip.size()];const auto side=[&](Vec2 p){return (b.x-a.x)*(p.y-a.y)-(b.y-a.y)*(p.x-a.x);};
  Polygon next;for(std::size_t j=0;j<subject.size();++j){const Vec2 p=subject[j],q=subject[(j+1)%subject.size()];const double sp=side(p),sq=side(q);
   if(sp>=0)next.push_back(p);if((sp>=0)!=(sq>=0)){const double t=sp/(sp-sq);next.push_back({p.x+(q.x-p.x)*t,p.y+(q.y-p.y)*t});}}
  subject=std::move(next);}
 return subject;}
// Diagonal stripes (the hatch) inside the filled part. `period` is the distance between stripes along the arrow; the stripes are as wide as half of it.
inline std::vector<Polygon> hatch(const Shape& s,double fraction,double period){
 std::vector<Polygon> out;const auto pieces=fillPieces(s,fraction);if(pieces.empty()||period<=1e-6)return out;
 const double tall=s.headHalf+1;const int first=int(std::floor(-tall/period))-1,last=int(std::ceil((s.length+tall)/period))+1;
 for(int k=first;k<=last;++k){const double x=k*period;const Polygon stripe{{x+tall,-tall},{x+period/2+tall,-tall},{x+period/2-tall,tall},{x-tall,tall}};
  // the stripe is clockwise or counter-clockwise depending on the sign convention; the clip needs counter-clockwise pieces
  for(const auto& piece:pieces){auto cut=clipConvex(stripe,piece);if(cut.size()>=3&&area(cut)>1e-6)out.push_back(std::move(cut));}}
 return out;}
inline Vec2 toWorld(Vec2 base,Vec2 direction,Vec2 local){const Vec2 across{-direction.y,direction.x};return {base.x+direction.x*local.x+across.x*local.y,base.y+direction.y*local.x+across.y*local.y};}
// The hatch belongs to the filling state only; a ready arrow is solid.
inline bool hatched(double ready){return ready<1-1e-9;}
// Colors (0 to 255). The filling arrow is red and hatched; the ready arrow is solid green; the two also differ in luminance so every colorblind filter keeps them apart.
struct Rgb {double r,g,b;};
inline constexpr Rgb fillingColor{150,20,20},hatchColor{255,200,200},readyColor{120,255,140},outlineColor{245,245,245};
inline double luminance(Rgb c){return (.2126*c.r+.7152*c.g+.0722*c.b)/255;}
// A color as a colorblind filter shows it (the same matrix the game applies to the whole frame).
inline Rgb filtered(Rgb c,std::string_view type,double strength){
 const auto m=colorblindMatrix(type,strength);const auto row=[&](int i){return std::clamp(m[std::size_t(i*5)]*c.r+m[std::size_t(i*5+1)]*c.g+m[std::size_t(i*5+2)]*c.b+m[std::size_t(i*5+4)]*255,0.0,255.0);};return {row(0),row(1),row(2)};}
// The player marker at the arrow's base: a disc of the player's own color with as many pips as the player's number. Colors avoid red and green.
inline constexpr std::array<Rgb,4> playerColors{{{70,140,255},{255,196,40},{190,110,235},{235,235,235}}};
}
