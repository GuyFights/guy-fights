#pragma once
#include "Gameplay/Simulation.hpp"
#include "Guys/PackSlots.hpp"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>
// Player ability HUD (0.7.1 playerAbilityRows / playerAbilityName / playerAbilityBinding / playerAbilityStatus).
namespace gf {
struct AbilityRow {int action{};std::string name,binding,status;bool ready{true};};
inline std::string mouseLabel(int button){constexpr const char* labels[]={"LMB","MMB","RMB"};return button>=0&&button<3?labels[button]:"Button "+std::to_string(button+1);}
inline std::string keyLabel(int code){switch(code){case key::W:return "W";case key::A:return "A";case key::S:return "S";case key::D:return "D";case key::J:return "J";case key::K:return "K";case key::L:return "L";case key::Z:return "Z";case key::X:return "X";case key::C:return "C";case key::Q:return "Q";case key::E:return "E";case key::Space:return "Spacebar";case key::Up:return "Arrow Up";case key::Down:return "Arrow Down";case key::Left:return "Arrow Left";case key::Right:return "Arrow Right";default:if(code>=key::A&&code<=key::Z)return std::string(1,char('A'+code-key::A));return code<0?"Unbound":"Key "+std::to_string(code);}}
inline std::string padLabel(int button,PadLayout layout){static const char* names[3][8]={{"A","B","X","Y","LB","RB","LT","RT"},{"B","A","Y","X","L","R","ZL","ZR"},{"Cross","Circle","Square","Triangle","L1","R1","L2","R2"}};return button>=0&&button<8?names[int(layout)][button]:"Button "+std::to_string(button);}
inline std::string abilityName(const Simulation& w,const Fighter& f,int action){
 if(w.challenge&&w.challenge->rule()==challenge::Rule::Honor&&f.guy==Guy::Pirate)return action==1?"Cutlass":"Special "+std::to_string(action-1);
 switch(f.guy){
  case Guy::Pirate:return action==1?"Cutlass":action==2?"Flintlock":"Special 2";case Guy::Fireworks:return "Arm firework";case Guy::Guitar:return "Hit notes";
  case Guy::Party1:case Guy::Party2:case Guy::Party3:return action>=1&&action<=3?pack::art[std::size_t(int(f.guy)-pack::firstSlot)].labels[std::size_t(action-1)]:"Special";
  case Guy::Boxing:return action==1?"Punch":action==2?"Dodge left":"Dodge right";case Guy::Magician:return action==1?"Magic attack":"Teleport";
  case Guy::Shotgun:return "Fire shotgun";case Guy::Blacksmith:return "Forge and swing";case Guy::Detective:return "Investigate";case Guy::Bowling:return "Roll a strike";
  case Guy::Blind:return "Cane sweep";case Guy::Necromancer:return "Raise skeleton";case Guy::Priest:return "Call lightning";case Guy::Chess:return "Play a piece";
  case Guy::TrafficConductor:return "Signal a car";case Guy::Football:return "Charge";case Guy::Ghost:return "Haunt";case Guy::Exploding:return "Light fuse";
  case Guy::Gravity:return w.defensiveCounterplayEnabled()?"Grab and throw":"Gravity active";case Guy::Tennis:return "Parry";
  default:return action>1?(action==2?"Special 1":"Special 2"):"Attack";}}
// Which of the three actions the Guy uses (characterControlButtons).
inline std::vector<int> abilityActions(const Simulation& w,const Fighter& f){
 if(definition(f.guy).dummy)return {};
 if(w.challenge&&w.challenge->rule()==challenge::Rule::Honor&&f.guy==Guy::Pirate)return {1};
 switch(f.guy){case Guy::Pirate:return {1,2};case Guy::Party1:case Guy::Party2:case Guy::Party3:return {1,2,3};case Guy::Boxing:return {1,2,3};case Guy::Magician:return {1,2};case Guy::Megaphone:return {};case Guy::Gravity:return w.defensiveCounterplayEnabled()?std::vector<int>{1}:std::vector<int>{0};default:return {1};}}
inline std::string abilityBinding(const PlayerConfig& c,const Bindings& b,int action,const std::string& name){
 const int index=action-1;
 switch(c.device){
  case Device::Keyboard:return keyLabel(keyboardActions(c,b)[std::size_t(index)]);
  case Device::KeyboardMouse:return action==1?mouseLabel(b.mouse[0]):keyLabel(b.mouseSpecials[std::size_t(index-1)]);
  case Device::Mouse:return mouseLabel(b.mouse[std::size_t(index)]);
  case Device::Controller:{const int a[3]={b.attack,b.secondary,b.action3},alt[3]={b.attackAlt,b.secondaryAlt,b.action3Alt},d[3]={2,0,1},da[3]={7,4,5};const int first=combatButton(a[index],d[index],c.layout),second=combatButton(alt[index],da[index],c.layout);return padLabel(first,c.layout)+(second!=first&&second>=0?" / "+padLabel(second,c.layout):"");}
  default:return "Touch · "+name;}}
// Session 111: what Guitar Guy's five lanes are pressed with, for the ability card (green, red, yellow, blue, orange)
inline std::string guitarBinding(const PlayerConfig& c,const Bindings& b){
 const auto key=[](int code){return code==key::Space?std::string("Space"):code<0?std::string("-"):code>=mouseBase?mouseLabel(code-mouseBase):keyLabel(code);};
 const auto join=[&](auto&& get){std::string out;for(int i=0;i<5;++i){if(i)out+=" ";out+=get(i);}return out;};
 switch(c.device){
  case Device::Keyboard:{const auto& keys=c.arrowKeys?b.guitarArrowKeys:b.guitarKeys;return join([&](int i){return key(keys[std::size_t(i)]);});}
  case Device::KeyboardMouse:return join([&](int i){return key(b.guitarKeyMouse[std::size_t(i)]);});
  case Device::Mouse:return join([&](int i){return mouseLabel(b.guitarMouse[std::size_t(i)]);});
  case Device::Controller:return join([&](int i){return padLabel(combatButton(b.guitarPad[std::size_t(i)],guitarPadDefault[std::size_t(i)],c.layout),c.layout);});
  default:return "Touch · five buttons";}}
// The five lanes' icons for the receptors: a key cap, a mouse button or a controller button (touch has its own buttons on the screen, so no icons).
inline bool guitarLaneIcons(const PlayerConfig& c,const Bindings& b,std::array<GuitarLaneIcon,5>& out){
 const auto mouse=[](int button){return GuitarLaneIcon{button==0?"LMB":button==1?"MMB":button==2?"RMB":"-",1};};
 const auto code=[&](int v){if(v>=mouseBase)return mouse(v-mouseBase);if(v<0)return GuitarLaneIcon{"-",0};return GuitarLaneIcon{v==key::Space?std::string("Space"):keyLabel(v),0};};
 switch(c.device){
  case Device::Keyboard:for(std::size_t i=0;i<5;++i)out[i]=code((c.arrowKeys?b.guitarArrowKeys:b.guitarKeys)[i]);return true;
  case Device::KeyboardMouse:for(std::size_t i=0;i<5;++i)out[i]=code(b.guitarKeyMouse[i]);return true;
  case Device::Mouse:for(std::size_t i=0;i<5;++i)out[i]=mouse(b.guitarMouse[i]);return true;
  case Device::Controller:for(std::size_t i=0;i<5;++i){const int button=combatButton(b.guitarPad[i],guitarPadDefault[i],c.layout);out[i]={padLabel(button,c.layout),2,int(c.layout),button>=0&&button<8?button:-1};}return true;
  default:return false;}}
inline std::vector<AbilityRow> abilityRows(const Simulation& w,const Fighter& f,const Bindings& b){
 std::vector<AbilityRow> rows;const auto actions=abilityActions(w,f);
 for(int action:actions){AbilityRow r;r.action=action;if(action==0){r.name="Gravity active";r.binding="Automatic";r.status="Automatic";rows.push_back(r);continue;}
  r.name=abilityName(w,f,action);{PlayerConfig shown=f.player;int keyboards=0;for(const auto& other:w.fighters)if(other.guyType==GuyType::Player&&other.player.device==Device::Keyboard)++keyboards;shown.sharedKeyboard=keyboards>1;r.binding=f.guy==Guy::Guitar?guitarBinding(shown,b):abilityBinding(shown,b,action,r.name);}
  const auto profile=w.aiProfile(f);const double wait=f.cooldownDisabled?0:profile.cooldown/std::max(1e-9,f.timeScale);
  if(f.sleepRemaining>0){r.ready=false;r.status="Wait "+[&]{char s[16];std::snprintf(s,sizeof s,"%.1f",f.sleepRemaining);return std::string(s);}()+"s";}
  else if(action==1&&wait>1e-6){r.ready=false;char s[16];std::snprintf(s,sizeof s,"%.1f",wait);r.status="Wait "+std::string(s)+"s";}else r.status="Ready";
  rows.push_back(r);}
 if(rows.empty()){AbilityRow r;r.name="No attack";r.binding="Automatic";r.status="No attack";rows.push_back(r);}
 return rows;}
}
