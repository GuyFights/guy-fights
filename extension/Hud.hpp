// What the C++ game shows over and around a match, as numbers and words for the viewer: the camera (Frontend.cpp,
// battlePresentation), the timer (MatchSettings.cpp, timerPresentation), the ready bars (AbilityHud.cpp), Weather Guy's
// banner (WeatherBanner.cpp) and the TP meters of a Guy pack's Guys (TpHud.cpp).
#pragma once
#include "Gameplay/Simulation.hpp"
#include "Rendering/MatchCamera.hpp"
#include "UI/TimerFormat.hpp"
#include "UI/PreparationLayout.hpp"
#include "Areas/Layout.hpp"
#include "Settings/SettingDescriptions.hpp"
#include "Physics/ActorMasks.hpp"
#include "Sprites.hpp"
#include <algorithm>
#include <array>
#include <cmath>
namespace gfhud {
using godot::Array;using godot::Dictionary;using godot::Rect2;using godot::Vector2;
// The arena's place in the 1280 x 800 screen before the camera moves it.
inline gf::MenuPreparationLayout layoutOf(const gf::TeamMatchSetup& match){
 std::array<int,40> picks;picks.fill(-1);for(int team=0;team<4;++team)for(int slot=0;slot<10;++slot)if(const auto pick=match.slots[std::size_t(team)][std::size_t(slot)])picks[std::size_t(gf::TeamMatchSetup::sourceIndex(team,slot))]=int(*pick);
 return gf::menuPreparationLayout(match,picks,false);}
inline double bigness(const gf::Simulation& w){
 if(!w.teamMatch())return 1;const auto& m=*w.teamMatch();double grid=1;
 if(m.layout&&m.layout->source==gf::layout::Source::BuiltIn)if(const auto* drawn=gf::layout::builtIn(m.layout->id);drawn&&drawn->width>0)grid=double(m.layout->width)/drawn->width;
 return m.areaScale*grid;}
// Follows the Guys in a bigger area and the winner at the end; the Classic box and the Static camera show it whole.
inline Rect2 camera(const gf::Simulation& w,gf::MatchCamera& view,gf::settings::Store& preferences,double elapsed){
 const auto& match=w.teamMatch();if(!match)return Rect2();const auto layout=layoutOf(*match);const double scale=layout.scale;
 const gf::Bounds base{640-layout.arenaWidth*scale/2,66+(133.3+layout.extra-66)*scale,640+layout.arenaWidth*scale/2,66+(133.3+layout.extra-66)*scale+layout.arenaHeight*scale};
 const bool still=preferences.option("cameraModeInput")=="static";
 gf::Vec2 target{(w.area.left+w.area.right)/2,(w.area.top+w.area.bottom)/2};int count=0;gf::Vec2 sum{};
 for(const auto& f:w.fighters){const double hw=(f.bodyWidth>0?f.bodyWidth:126.4)/2,hh=(f.bodyHeight>0?f.bodyHeight:162.4)/2;if(f.alive()&&f.position.x+hw>w.area.left&&f.position.x-hw<w.area.right&&f.position.y+hh>w.area.top&&f.position.y-hh<w.area.bottom){sum=sum+f.position;++count;}}
 if(count)target=sum*(1.0/count);if(w.victoryActive()&&w.victoryPoint)target=*w.victoryPoint;
 const double userZoom=preferences.get("dynamicZoomInput")/100;view.dynamicZoom=userZoom;
 if(const double grown=bigness(w);!still&&grown>1.0001){double left=1e18,top=1e18,right=-1e18,bottom=-1e18;int alive=0;
  for(const auto& f:w.fighters){if(!f.alive())continue;const double hw=(f.bodyWidth>0?f.bodyWidth:126.4)/2,hh=(f.bodyHeight>0?f.bodyHeight:162.4)/2;left=std::min(left,f.position.x-hw);right=std::max(right,f.position.x+hw);top=std::min(top,f.position.y-hh);bottom=std::max(bottom,f.position.y+hh);++alive;}
  const double width=std::max(1.0,w.area.right-w.area.left),height=std::max(1.0,w.area.bottom-w.area.top);
  const double fit=alive?std::min(width/std::max(200.0,right-left+240),height/std::max(200.0,bottom-top+240)):1.0;
  view.dynamicZoom=std::clamp(fit,std::max(1.0,.5*grown),std::max(userZoom,1.0)*grown);}
 if(still)view.advance({(w.area.left+w.area.right)/2,(w.area.top+w.area.bottom)/2},false,elapsed);else view.advance(target,true,elapsed);
 const auto out=view.projectFrame(base,match->outerWidth,match->outerHeight);return Rect2(float(out.left),float(out.top),float(out.right-out.left),float(out.bottom-out.top));}
inline Dictionary timer(const gf::Simulation& w,gf::settings::Store& p){
 Dictionary out;const auto& match=w.teamMatch();if(!match||(!match->timer.enabled&&w.hpMode))return out;
 const gf::TimerAppearance look{p.flag("showMillisecondsInput"),p.flag("alwaysMillisecondsInput"),p.flag("showMinutesInput"),p.flag("millisecondsDotInput")};const bool large=p.option("timerStyleInput")=="large";
 out["large"]=large;out["value"]=gfsprites::textOf((large?std::string():std::string("Time "))+gf::formatTimer(w.timer.remaining,look));
 const bool urgent=large&&p.flag("timerUrgencyEnabled")&&w.timer.remaining>0&&w.timer.remaining<5;out["urgent"]=urgent;out["shake"]=urgent&&w.phase==gf::Phase::Running?Vector2(float(std::sin(w.elapsed*70)*2),float(std::cos(w.elapsed*105))):Vector2();
 out["bold"]=p.flag("timerBoldInput");out["italic"]=p.flag("timerItalicInput");out["follow"]=p.flag("timerFollowInput");
 if(w.timer.slowing||w.timer.sudden){char damage[32];std::snprintf(damage,sizeof damage,"%g",match->timer.damage);out["status"]=gfsprites::textOf(w.timer.sudden?std::string("Sudden Death \xe2\x80\x94 ")+damage+" damage":std::string(match->timer.action==gf::TimeoutAction::SuddenDeath?"Time's up \xe2\x80\x94 Sudden Death next":"Time's up"));out["sudden"]=w.timer.sudden;}
 return out;}
inline Dictionary gather(const gf::Simulation& w,gf::settings::Store& p){
 Dictionary out;out["timer"]=timer(w,p);
 for(const auto& e:w.weatherEvents)if(e.age<e.announce+.5){const double total=e.announce+.5;Dictionary banner;banner["caption"]=gfsprites::textOf(gf::weatherCaption(e.kind,e.style));banner["slide"]=std::clamp(std::min(e.age,total-e.age)/.35,0.0,1.0);out["weather"]=banner;break;}
 Array tp;if(w.phase!=gf::Phase::Finished){const int teams=w.teamMatch()?std::clamp(w.teamMatch()->teamCount,2,4):2;for(int team=0;team<teams;++team){if(!std::any_of(w.fighters.begin(),w.fighters.end(),[&](const gf::Fighter& f){return f.team==team&&gf::isParty(f.guy);}))continue;Dictionary meter;meter["team"]=team;meter["teams"]=teams;meter["value"]=std::clamp(w.partyTeams[std::size_t(team)].value,0.0,100.0);tp.push_back(meter);}}out["tp"]=tp;
 Array ready;const std::string who(p.option("readinessWho")),look(p.option("readinessLook"));
 if(w.teamMatch()&&w.phase!=gf::Phase::Finished&&who!="none")for(const auto& f:w.fighters){
  if(f.guyType!=gf::GuyType::Player||!f.alive()||!f.player.attackIndicator)continue;if((who=="left"&&f.team!=0)||(who=="right"&&f.team!=1))continue;
  const auto& c=gf::definition(f.guy);const bool is=c.interval<=0||f.cooldown<=1e-9||f.cooldownDisabled;const double progress=is?1.0:std::clamp(1.0-f.cooldown/std::max(.05,c.interval),0.0,1.0);
  const std::string tag=std::string(f.team==0?"L":f.team==1?"R":f.team==2?"T":"F")+std::to_string(f.rosterSlot+1);
  std::string label=is?"Ready":"Wait "+std::to_string(int(std::ceil(f.cooldown*10))/10.0).substr(0,3)+"s";if(look=="minimal"&&!is)label=label.substr(5);
  const std::string words=look=="detailed"?tag+" "+w.guyName(f.guy)+" \xe2\x80\x94 "+label:look=="compact"?tag+" \xe2\x80\x94 "+label:label;
  Dictionary badge;badge["text"]=gfsprites::textOf(words);badge["progress"]=progress;badge["ready"]=is;badge["team"]=f.team;badge["position"]=Vector2(float(f.position.x),float(f.position.y));badge["body"]=gf::actorShape(f).height;badge["width"]=look=="minimal"?84:look=="compact"?120:178;badge["height"]=look=="minimal"?20:24;ready.push_back(badge);}
 out["ready"]=ready;out["under_guy"]=p.flag("readinessUnderGuy");out["beside"]=p.flag("readinessBesideArena");out["under_arena"]=p.flag("readinessUnderArena");
 return out;}
}
