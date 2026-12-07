#pragma once
#include "Gameplay/Simulation.hpp"
#include "Physics/SpecializedMasks.hpp"
#include "Physics/HenchmanMask.hpp"
#include <vector>
namespace gf {
struct BodyShape{std::span<const HitRect> rects;double width,height;HitRect bounds;double scale{1},cx{256},cy{256};};   /* scale: the hit shape follows the picture size (roster "hitScale"), about the centre of the picture frame (512 units per body box) */
inline BodyShape baseActorShape(const Fighter& f){if(f.guy==Guy::Henchman)return {henchmanMask,126.4,162.4,henchmanBounds};if(f.guy!=Guy::Knight&&f.guy!=Guy::Fireworks&&f.guy!=Guy::Guitar&&f.guy!=Guy::Camera&&f.guy!=Guy::SuspiciousCactus&&f.guy!=Guy::Pirate&&f.guy!=Guy::NecromancerSkeleton)return {standardMask,126.4,162.4,baseMaskBounds};const int rotation=(static_cast<int>(std::round(f.spriteAngle/5))*5%360+360)%360;for(const auto& m:specializedMasks)if(m.guy==static_cast<int>(f.guy)&&m.pose==f.pose&&m.flip==f.flipped&&m.rotation==rotation)return {std::span(specializedMaskRects).subspan(m.offset,m.count),m.width,m.height,specializedBounds[static_cast<std::size_t>(&m-specializedMasks.data())]};return {standardMask,162.4,162.4,baseMaskBounds};}
inline BodyShape actorShape(const Fighter& f){auto shape=baseActorShape(f);if(f.bodyWidth>0)shape.width=f.bodyWidth;if(f.bodyHeight>0)shape.height=f.bodyHeight;
 const auto& def=definition(f.guy);const double k=def.value("hitScale",1.0);   // Session 111: the sprite sizes were matched to the series; the hit shape follows the picture
 if(k!=1.0&&!def.frames.empty()){const auto& fm=def.frames[std::min<std::size_t>(std::size_t(std::max(0,f.pose)),def.frames.size()-1)];shape.scale=k;shape.cx=(fm.left+fm.width/2)*512;shape.cy=(fm.top+fm.height/2)*512;
  // Session 114: Guitar Guy and Camera Guy have new pictures in other frames; their hit shapes keep the centre of the old ones.
  if(f.guy==Guy::Guitar){shape.cx=.5*512;shape.cy=.51285714271*512;}
  if(f.guy==Guy::Camera){shape.cx=.5*512;shape.cy=(f.pose>0?.53748768470:.53532851380)*512;}}
 return shape;}
inline HitRect bodyRect(HitRect r,Vec2 p,BodyShape shape){const double x=shape.width/512,y=shape.height/512;if(shape.scale!=1.0){const double k=shape.scale;r={shape.cx+(r.left-shape.cx)*k,shape.cy+(r.top-shape.cy)*k,shape.cx+(r.right-shape.cx)*k,shape.cy+(r.bottom-shape.cy)*k};}return {p.x-shape.width/2+r.left*x,p.y-shape.height/2+r.top*y,p.x-shape.width/2+r.right*x,p.y-shape.height/2+r.bottom*y};}
inline HitRect actorBounds(const Fighter& f){const auto shape=actorShape(f);return bodyRect(shape.bounds,f.position+collisionOffset(f),shape);}
// Whether any hit rectangle of one Guy overlaps any of the other's. Session 119: a rectangle that misses the box around all of the other
// Guy's rectangles cannot overlap any of them, so it is skipped. The answer is the same as comparing every pair (a mask has hundreds
// of rectangles, and this was almost all of the time of a large fight).
inline bool actorsOverlap(const Fighter& a,const Fighter& b){
 if(a.grab.holder>=0||b.grab.holder>=0||!a.targetable()||!b.targetable())return false;if(!rectanglesOverlap(actorBounds(a),actorBounds(b)))return false;
 const auto sa=actorShape(a),sb=actorShape(b);const Vec2 pa=a.position+collisionOffset(a),pb=b.position+collisionOffset(b);
 thread_local std::vector<HitRect> first,second;
 constexpr HitRect empty{1e300,1e300,-1e300,-1e300};
 const auto grow=[](HitRect& box,const HitRect& r){box.left=std::min(box.left,r.left);box.top=std::min(box.top,r.top);box.right=std::max(box.right,r.right);box.bottom=std::max(box.bottom,r.bottom);};
 first.clear();HitRect aroundFirst=empty;for(const auto& rect:sa.rects){first.push_back(bodyRect(rect,pa,sa));grow(aroundFirst,first.back());}
 second.clear();HitRect aroundSecond=empty;for(const auto& rect:sb.rects){const auto placed=bodyRect(rect,pb,sb);if(!rectanglesOverlap(placed,aroundFirst))continue;second.push_back(placed);grow(aroundSecond,placed);}
 if(second.empty())return false;
 for(const auto& ra:first){if(!rectanglesOverlap(ra,aroundSecond))continue;for(const auto& rb:second)if(rectanglesOverlap(ra,rb))return true;}
 return false;}
inline std::optional<double> projectileActorHit(Vec2 p,Vec2 d,const Fighter& f,double radius){const auto b=actorBounds(f);if(!std::isfinite(segmentRect(p,d,{b.left-radius,b.top-radius,b.right+radius,b.bottom+radius})))return {};const auto shape=actorShape(f);double first=std::numeric_limits<double>::infinity();for(auto rect:shape.rects){rect=bodyRect(rect,f.position+collisionOffset(f),shape);if(segmentRect(p,d,{rect.left-radius,rect.top-radius,rect.right+radius,rect.bottom+radius})>=first)continue;first=std::min(first,segmentRect(p,d,{rect.left-radius,rect.top,rect.right+radius,rect.bottom}));first=std::min(first,segmentRect(p,d,{rect.left,rect.top-radius,rect.right,rect.bottom+radius}));for(Vec2 c:{Vec2{rect.left,rect.top},Vec2{rect.right,rect.top},Vec2{rect.left,rect.bottom},Vec2{rect.right,rect.bottom}}){auto t=sweptCircle(p,p+d,c,radius);if(t)first=std::min(first,*t);}}if(std::isfinite(first))return first;return {};}
inline void keepActorInside(Fighter& f,Bounds area,bool manual=false){const auto b=actorBounds(f);if(b.left<area.left){f.position.x+=area.left-b.left;f.velocity.x=manual?0:std::abs(f.velocity.x);}else if(b.right>area.right){f.position.x-=b.right-area.right;f.velocity.x=manual?0:-std::abs(f.velocity.x);}if(b.top<area.top){f.position.y+=area.top-b.top;f.velocity.y=manual?0:std::abs(f.velocity.y);}else if(b.bottom>area.bottom){f.position.y-=b.bottom-area.bottom;f.velocity.y=manual?0:-std::abs(f.velocity.y);}}
}
