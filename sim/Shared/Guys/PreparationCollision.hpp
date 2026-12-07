#pragma once
#include "Guys/PreparationMath.hpp"
#include "Physics/ActorMasks.hpp"
namespace gf::prep {
inline bool horizontalConeActor(Vec2 point,int facing,double half,double range,const Fighter& f){const auto shape=actorShape(f);for(auto r:shape.rects)if(horizontalCone(point,facing,half,range,bodyRect(r,f.position+collisionOffset(f),shape)))return true;return false;}
}
