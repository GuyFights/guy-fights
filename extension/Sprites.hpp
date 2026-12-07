// Which pictures the C++ game draws for the Guys and their projectiles, and where (Renderer.cpp, Renderer::actors). The
// viewer fits each picture inside its box without changing its shape, as the C++ game does with the picture's own size.
#pragma once
#include "SkinTable.hpp"
#include "Gameplay/Simulation.hpp"
#include "Physics/ActorMasks.hpp"
#include "Rendering/AssetPaths.hpp"
#include <array>
#include "Guys/PackSlots.hpp"
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/variant.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <algorithm>
#include <cmath>
#include <set>
#include <string>
namespace gfsprites {
using godot::Array;using godot::Dictionary;
inline godot::String textOf(std::string_view s){return godot::String::utf8(s.data(),int(s.size()));}
// A picture of the C++ game's table of effect pictures.
inline const char* effect(std::string_view key){for(const auto& t:gf::assets::preparationTextures)if(t.key==key)return t.file;return nullptr;}
inline std::size_t tennisFrame(const gf::Simulation& world,const gf::Fighter& f){
 if(f.swingTimer>1e-9)return 3;if(f.parryCooldown>1e-9)return 1;
 if(f.swingCooldown<=1e-9){const double reach=gf::actorShape(f).width*1.4;for(const auto& t:world.fighters){if(&t==&f||!t.targetable()||t.team==f.team)continue;if(gf::length(t.position-f.position)<=reach+gf::actorShape(t).width*.5)return 0;}}
 return 2;}
inline std::size_t frameOf(const gf::Simulation& w,const gf::Fighter& f){
 const auto& c=gf::definition(f.guy);if(c.frames.empty())return 0;
 const bool airborne=f.guy==gf::Guy::BadassCool&&std::any_of(w.projectiles.begin(),w.projectiles.end(),[&](const auto& shot){return shot.owner==f.id&&shot.boomerang;});
 const auto index=f.guy==gf::Guy::Tennis?tennisFrame(w,f):airborne?std::size_t{1}:f.guy==gf::Guy::Tired?std::size_t(f.tiredAsleep):int(f.guy)>=13?std::size_t(std::max(0,f.pose)):c.drunk?std::size_t(std::floor((f.animationTime+1e-9)*2))%c.frames.size():0;
 return std::min(index,c.frames.size()-1);}
// Pink in Camera Guy's cone and in a heatwave.
inline bool pink(const gf::Simulation& w,const gf::Fighter& f){
 return std::any_of(w.fighters.begin(),w.fighters.end(),[&](const auto& c){return c.guy==gf::Guy::Camera&&c.alive()&&c.preparation.cameraAction&&c.preparation.inCone.count(f.id)>0;})
  ||std::any_of(w.weatherEvents.begin(),w.weatherEvents.end(),[&](const auto& e){const double t=e.age-e.announce;return e.kind==3&&t>=0&&t<=e.duration&&e.owner>=0&&e.owner<int(w.fighters.size())&&w.fighters[std::size_t(e.owner)].team!=f.team;});}
inline Dictionary piece(const char* file,double x,double y,double width,double height,double pivotX,double pivotY,double angle,bool flip){
 Dictionary d;d["file"]=textOf(file?file:"");d["box"]=godot::Rect2(float(x),float(y),float(width),float(height));d["pivot"]=godot::Vector2(float(pivotX),float(pivotY));d["angle"]=angle;d["flip"]=flip;d["color"]=godot::Color(1,1,1,1);return d;}
// The pictures of one Guy, back to front. "box" is in arena coordinates; "pivot" is measured from the box's corner.
inline Array fighter(const gf::Simulation& w,const gf::Fighter& f){
 Array out;const auto& c=gf::definition(f.guy);if(c.frames.empty()||f.special.vanish>0)return out;
 const auto index=frameOf(w,f);const auto& frame=c.frames[index];gf::Vec2 pos=f.position+gf::collisionOffset(f);
 if(f.guy==gf::Guy::Football&&f.encounter.phase==1){const double progress=std::clamp(1-f.encounter.remaining/1.2,0.0,1.0),amplitude=progress*progress*5;pos=pos+gf::Vec2{std::sin(progress*84)*amplitude,std::cos(progress*106)*amplitude*.55};}
 const auto shape=gf::actorShape(f);const bool reference=gf::isReference(f.guy);const double left=reference&&f.flipped?1-frame.left-frame.width:frame.left;
 const double x=pos.x-shape.width/2+left*shape.width,y=pos.y-shape.height/2+frame.top*shape.height,width=frame.width*shape.width,height=frame.height*shape.height;
 const double tilt=f.guy==gf::Guy::Blind&&f.next.pending?-(std::cos(f.next.angle)>=0?1:-1)*5*std::sin(std::clamp(f.next.age/.22,0.0,1.0)*3.141592653589793):0.0;
 const char* file=gfskins::file(f.guy,index,frame.file);
 if(gf::isParty(f.guy)){const auto& art=gf::pack::art[std::size_t(int(f.guy)-gf::pack::firstSlot)];if(const auto it=art.actEffects.find(f.party.act);it!=art.actEffects.end())file=it->second.c_str();
  if(w.phase==gf::Phase::Finished&&w.winner==f.team&&w.victoryActive()){double remaining=w.victoryAge;std::size_t step=0;while(step+1<art.victoryFrames.size()&&remaining>=art.victoryDurations[step]){remaining-=art.victoryDurations[step];++step;}if(!art.victoryFrames.empty())file=art.victoryFrames[step].c_str();}}
 Dictionary d=piece(file,x,y,width,height,reference?pos.x-x:width/2,reference?pos.y-y:height/2,f.spriteAngle+tilt,f.flipped);d["centred_pivot"]=!reference;
 if(gf::isParty(f.guy)){d["pack_factor"]=std::min(shape.width/126.4,shape.height/162.4)*1.5*(f.party.guard>0?2:1);d["foot"]=godot::Vector2(float(pos.x),float(pos.y+shape.height/2));}
 if(f.guy==gf::Guy::Angry){const double rage=gf::fighterRage(f),red=rage*.45,fade=1-rage*.85;d["color"]=godot::Color(float(1-red),float(fade),float(fade),1);d["glow"]=godot::Color(float(red),0,0,1);d["angle"]=0.0;d["flip"]=false;}
 else{godot::Color color=pink(w,f)?godot::Color(1,135.f/255.f,150.f/255.f,1):godot::Color(1,1,1,1);if(f.guy==gf::Guy::Ghost)color.a=float(f.encounter.opacity);d["color"]=color;}
 d["white"]=f.whiteFlash>0&&!gf::isParty(f.guy);
 // A 2 px outline in the team's color when teams have more than one Guy, or there are three or more.
 {const auto& match=w.teamMatch();bool outlined=match&&match->teamCount>=3;if(match&&!outlined){std::array<int,4> counts{};for(const auto& other:w.fighters)if(other.rosterSlot>=0&&++counts[std::size_t(other.team)]>1){outlined=true;break;}}
  if(outlined||f.outline){const std::uint32_t team=match?match->teamColor(std::clamp(f.team,0,3)):gf::TeamMatchSetup::defaultColors[std::size_t(std::clamp(f.team,0,3))];const std::uint32_t rgb=outlined?team:f.outlineColor;d["outline"]=godot::Color(float(rgb>>16&255)/255.f,float(rgb>>8&255)/255.f,float(rgb&255)/255.f,f.guy==gf::Guy::Ghost?float(f.encounter.opacity):1.f);}}
 out.push_back(d);
 // Blacksmith Guy's hammer, raised or down on the anvil.
 if(f.guy==gf::Guy::Blacksmith&&index<2&&!gfskins::worn(f.guy)){
  const char* picture=effect(index==0?"blacksmith-hammer-raised":"blacksmith-hammer-down");
  const gf::SpriteFrame hammer=index==0?gf::SpriteFrame{"",0.349611132,0.4914823072,-0.01996741506,0.2447272522}:gf::SpriteFrame{"",0.5468035449,0.278464726,0.001451552208,0.5152067175};
  const double across=f.flipped?1-hammer.left-hammer.width:hammer.left;const double bx=pos.x-shape.width/2+across*shape.width,by=pos.y-shape.height/2+hammer.top*shape.height;
  Dictionary held=piece(picture,bx,by,hammer.width*shape.width,hammer.height*shape.height,pos.x-bx,pos.y-by,f.spriteAngle,f.flipped);held["stretch"]=true;if(pink(w,f))held["color"]=godot::Color(1,135.f/255.f,150.f/255.f,1);held["white"]=f.whiteFlash>0;out.push_back(held);}
 // Chef Guy holds the knives that are not in the air.
 if(f.guy==gf::Guy::Chef&&c.projectile){const auto owned=std::count_if(w.projectiles.begin(),w.projectiles.end(),[&](const auto& shot){return shot.owner==f.id&&shot.knife;});const int remaining=std::max(0,2-int(owned));
  for(int side=0;side<2;++side){if(side==0?remaining<2:remaining<1)continue;const double size=162.4*.46;Dictionary held=piece(c.projectile,pos.x+(side?.28:-.28)*162.4-size/2,pos.y+.24*162.4-size/2,size,size,size/2,size/2,side?0:-90,false);held["stretch"]=true;out.push_back(held);}}
 return out;}
// A projectile: the C++ game fills its box with the picture. A tracer is a line instead.
inline Dictionary projectile(const gf::Simulation& w,const gf::Projectile& p){
 Dictionary d;const auto v=p.position;
 if(p.cardRank>=1&&p.cardRank<=14){const int index=std::clamp(p.cardSuit,0,3)*14+std::clamp(p.cardRank,1,14)-1;d["card"]=p.cardRank;d["file"]=textOf(effect("dealer-cards-atlas"));d["region"]=godot::Rect2(float(index%8*168),float(index/8*168),168,168);d["angle"]=p.angle;d["box"]=godot::Rect2(float(v.x-p.radius),float(v.y-p.radius),float(p.radius*2),float(p.radius*2));return d;}
 if(p.seriesPellet||p.tracer){const auto direction=gf::normalized(p.velocity);const double length=27*(p.seriesPellet?p.projectileScale:1);d["from"]=godot::Vector2(float(v.x),float(v.y));d["to"]=godot::Vector2(float(v.x-direction.x*length),float(v.y-direction.y*length));return d;}
 double x=v.x-p.radius,y=v.y-p.radius,width=p.radius*2,height=p.radius*2;if(p.arc||p.preparationKind||p.chessPiece>=0||p.traffic){x=v.x-p.renderWidth/2;y=v.y-p.renderHeight/2;width=p.renderWidth;height=p.renderHeight;}
 if(p.owner>=0&&p.owner<int(w.fighters.size())&&!p.arc&&!p.preparationKind&&p.chessPiece<0&&!p.traffic&&!p.cardRank){const double visual=gf::definition(w.fighters[std::size_t(p.owner)].guy).value("projectileVisual",1.0);if(visual!=1.0){x-=width*(visual-1)/2;y-=height*(visual-1)/2;width*=visual;height*=visual;}}
 static const char* pieces[]={"pawn","bishop","knight","rook","queen"};const char* file=nullptr;
 if(p.pingPong)file=effect("ping-pong-ball");
 if(p.arc&&gf::pack::isSlot(p.visualGuy)){const auto& art=gf::pack::art[std::size_t(p.visualGuy-gf::pack::firstSlot)];if(!art.arcFrames.empty())file=art.arcFrames[std::size_t(std::clamp(int(p.age/art.arcFrameSeconds),0,int(art.arcFrames.size())-1))].c_str();}
 if(p.chessPiece>=0)file=effect(std::string("chess-")+(p.team==0||p.chessPiece==4?"white-":"black-")+pieces[p.chessPiece]);
 if(p.traffic){file=effect(p.visualVariant==0?"traffic-car-white":p.visualVariant==1?"traffic-car-yellow":"traffic-car-red");
  // The part of the car pictures that is drawn (Rendering/CarBounds.hpp).
  static const float cars[3][4]={{14,79,804,1731},{164,49,671,1470},{25,35,823,1734}};const auto& r=cars[std::clamp(p.visualVariant,0,2)];d["region"]=godot::Rect2(r[0],r[1],r[2],r[3]);}
 if(!file&&p.preparationKind)file=effect(p.preparationKind==1?"fireworks_rocket":p.preparationKind==2?"cactus_spike":"pirate_pellet");
 if(!file&&p.paper)file=gf::assets::businessPaper;
 if(!file&&p.visualGuy>=0&&p.visualGuy<int(gf::roster.size())){const auto* own=gf::definition(static_cast<gf::Guy>(p.visualGuy)).projectile;if(own&&*own)file=own;}
 if(!file)file=gf::assets::throwBall;
 d["file"]=textOf(file);d["box"]=godot::Rect2(float(x),float(y),float(width),float(height));d["angle"]=p.angle;return d;}
}
