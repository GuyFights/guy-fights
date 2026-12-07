#pragma once
#include "Core/Math.hpp"
#include <optional>
namespace gf {
// Earliest swept-circle contact; protects fast projectiles from tunnelling.
inline std::optional<double> sweptCircle(Vec2 a,Vec2 b,Vec2 center,double radius){
 const Vec2 d=b-a,m=a-center;const double c=dot(m,m)-radius*radius;
 if(c<=0)return 0;const double aa=dot(d,d);if(aa<1e-12)return {};
 const double bb=dot(m,d),disc=bb*bb-aa*c;if(disc<0)return {};
 const double t=(-bb-std::sqrt(disc))/aa;if(t<0||t>1)return {};return t;
}
inline void bounce(Vec2& p,Vec2& v,const Bounds& b,double r){
 if(p.x<b.left+r){p.x=b.left+r;v.x=std::abs(v.x);}else if(p.x>b.right-r){p.x=b.right-r;v.x=-std::abs(v.x);}
 if(p.y<b.top+r){p.y=b.top+r;v.y=std::abs(v.y);}else if(p.y>b.bottom-r){p.y=b.bottom-r;v.y=-std::abs(v.y);}
}
}
