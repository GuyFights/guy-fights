#pragma once
#include "Core/Math.hpp"
#include <algorithm>
#include <cmath>
namespace gf {
// 0.7.1 updateCamera: separate tracked-center, pan and zoom easing.
struct MatchCamera {
 Vec2 center{279,279},follow{279,279};double zoom{1},dynamicZoom{1.4};
 void reset(double width=558,double height=558){center=follow={width/2,height/2};zoom=1;}
 bool advance(Vec2 target,bool following,double elapsed){if(!std::isfinite(elapsed)||elapsed<0)return false;const double dt=elapsed<1.0/300?0:std::min(.05,elapsed);if(following){if(length(target-follow)>.35)follow=follow+(target-follow)*(-std::expm1(-7*dt));}else follow=target;center=center+(follow-center)*(-std::expm1(-9*dt));const double targetZoom=following?dynamicZoom:1;zoom+=(targetZoom-zoom)*(-std::expm1(-7*dt));if(std::abs(follow.x-center.x)<.02&&std::abs(follow.y-center.y)<.02&&std::abs(targetZoom-zoom)<.0001){center=follow;zoom=targetZoom;}return dt>0;}
 Bounds projectFrame(Bounds base,double outerWidth,double outerHeight,double outline=21)const{const double scale=(base.right-base.left)/outerWidth,z=renderZoom(),x=base.left+scale*(outerWidth/2-(center.x+outline)*z),y=base.top+scale*(outerHeight/2-(center.y+outline)*z);return {x,y,x+(base.right-base.left)*z,y+(base.bottom-base.top)*z};}
 double renderZoom()const{return std::round(zoom*8192)/8192;}
};
}
