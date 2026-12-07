#pragma once
#include "Input/LaneIcon.hpp"
#include "Core/Math.hpp"
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
// Per-player input mapping (0.7.1 INPUT_DEFAULTS, normalizePlayerConfig, controllerCombatIndex). SDL-free: the
// platform layer fills an InputSnapshot, and each player's configured device turns it into one InputFrame.
namespace gf {
// Keyboard keys are indexed by SDL scancode (checked against SDL's constants in Input.cpp).
namespace key {
constexpr int A=4,B=5,C=6,D=7,E=8,F=9,G=10,J=13,K=14,L=15,Q=20,R=21,S=22,V=25,W=26,X=27,Z=29,Enter=40,Space=44,Right=79,Left=80,Down=81,Up=82;
}
enum class Device {Automatic,Keyboard,Mouse,KeyboardMouse,Controller,Touch};
enum class PadLayout {Xbox,Nintendo,PlayStation};
struct PlayerConfig {Device device{Device::Automatic};int controllerIndex{};PadLayout layout{PadLayout::Xbox};bool arrowKeys{},zxcKeys{},virtualControls{},attackIndicator{true},autoAim{true},autoMove{},sharedKeyboard{};};   /* sharedKeyboard: another player uses the other half of the keyboard; set while sampling, never saved */
struct PadState {int index{};std::string name;std::array<bool,17> buttons{};double leftX{},leftY{},rightX{},rightY{},leftTrigger{},rightTrigger{};};
struct TouchState {bool joystick{};Vec2 move{};bool aimed{};Vec2 aim{};bool attack{},special1{},special2{};std::array<bool,5> lanes{};};   /* Session 111: lanes: Guitar Guy's five buttons */
// Guitar Guy's five lanes (green, red, yellow, blue, orange), one input each (Session 111). A mouse button inside a key list is written mouseBase + button (0 left, 1 middle, 2 right).
inline constexpr int mouseBase=512;
inline constexpr std::array<int,5> guitarPadDefault{0,1,5,2,3};   // A, B, right bumper, X, Y (Nintendo layouts swap A and B, X and Y as for the other buttons)
// Editable bindings (0.7.1 inputMappings). A key of -1 is unbound.
struct Bindings {
 std::array<int,4> wasd{key::W,key::S,key::A,key::D},arrows{key::Up,key::Down,key::Left,key::Right};std::array<int,3> zxc{key::Z,key::X,key::C},jkl{key::J,key::K,key::L},qer{key::Q,key::E,key::R};std::array<int,2> mouseSpecials{key::Q,key::E};
 std::array<int,3> mouse{0,1,2}; // attack, special 1, special 2 → left, middle, right
 int attack{2},attackAlt{7},secondary{0},secondaryAlt{4},action3{1},action3Alt{5},moveStick{0},aimStick{2};
 // Session 111: Guitar Guy. Keyboard: F G Space J K (WASD player; none of them is a movement key) and Z X C V B (arrow-key player); mouse and keyboard: Q E Space, left and right mouse button; mouse only: left button for the two left lanes, middle for the centre, right for the two right lanes; controller: A B right bumper X Y.
 std::array<int,5> guitarKeys{key::F,key::G,key::Space,key::J,key::K},guitarArrowKeys{key::Z,key::X,key::C,key::V,key::B},guitarKeyMouse{key::Q,key::E,key::Space,mouseBase,mouseBase+2},guitarMouse{0,0,1,2,2},guitarPad{0,1,5,2,3};
 bool operator==(const Bindings&)const=default;
};
// Session 083: the keyboard actions. Alone, WASD has J K L and the arrow keys have Z X C. When two players share the keyboard, WASD has Q E R and the arrow keys have J K L.
inline std::array<int,3> keyboardActions(const PlayerConfig& c,const Bindings& b){if(c.sharedKeyboard)return c.arrowKeys?b.jkl:b.qer;return c.zxcKeys?b.zxc:b.jkl;}
struct InputSnapshot {
 std::array<bool,512> keys{};std::array<bool,3> mouse{};std::optional<Vec2> pointer; // pointer in arena coordinates
 std::vector<PadState> pads;TouchState touch;Device lastDevice{Device::Keyboard};int lastPad{};
 bool key(int code)const{return code>=0&&code<512&&keys[static_cast<std::size_t>(code)];}
};
// controllerCombatIndex: Nintendo layouts swap A/B and X/Y when the binding is still the default.
inline int combatButton(int binding,int defaultBinding,PadLayout layout){if(layout==PadLayout::Nintendo&&binding==defaultBinding&&binding>=0&&binding<=3){constexpr int swap[]={1,0,3,2};return swap[binding];}return binding;}
inline Device resolveDevice(const PlayerConfig& c,const InputSnapshot& s){return c.device==Device::Automatic?s.lastDevice:c.device;}
inline std::optional<double> trigger(const PadState& p,int index){if(index==6)return p.leftTrigger;if(index==7)return p.rightTrigger;return std::nullopt;}
inline bool padButton(const PadState& p,int index){if(auto t=trigger(p,index))return *t>.5;return index>=0&&index<17&&p.buttons[static_cast<std::size_t>(index)];}
struct PlayerFrame {Vec2 movement{};bool attack{},secondary{},tertiary{};Vec2 aim{};bool aimed{};std::array<bool,5> lanes{};};
inline Vec2 deadzone(double x,double y,double dead){const double m=std::hypot(x,y);if(m<=dead)return {};const double scaled=std::min(1.0,(m-dead)/(1-dead));return {x/m*scaled,y/m*scaled};}
// The configured player's input for one fixed step. `from` is the fighter centre (arena space) for pointer aiming.
inline PlayerFrame samplePlayer(const PlayerConfig& config,const Bindings& b,const InputSnapshot& s,Vec2 from,double controllerDeadzone=.18){
 PlayerFrame f;const Device device=resolveDevice(config,s);
 auto keyboardMove=[&]{const auto& m=config.arrowKeys?b.arrows:b.wasd;f.movement={double(s.key(m[3]))-double(s.key(m[2])),double(s.key(m[1]))-double(s.key(m[0]))};};
 auto keyboardAim=[&]{const auto& m=config.arrowKeys?b.wasd:b.arrows;const Vec2 a{double(s.key(m[3]))-double(s.key(m[2])),double(s.key(m[1]))-double(s.key(m[0]))};if(a.x||a.y){f.aim=normalized(a);f.aimed=true;}};
 auto pointer=[&]{if(s.pointer){const Vec2 d=*s.pointer-from;if(length(d)>1){f.aim=normalized(d);f.aimed=true;}}};
 switch(device){
  case Device::Keyboard:{keyboardMove();keyboardAim();const auto a=keyboardActions(config,b);f.attack=s.key(a[0])||s.key(key::Enter);f.secondary=s.key(a[1]);f.tertiary=s.key(a[2]);break;}
  case Device::Mouse:{pointer();f.attack=s.mouse[static_cast<std::size_t>(b.mouse[0])];f.secondary=s.mouse[static_cast<std::size_t>(b.mouse[1])];f.tertiary=s.mouse[static_cast<std::size_t>(b.mouse[2])];if(f.attack&&f.aimed)f.movement=f.aim;break;} // hold Attack to move toward the pointer
  case Device::KeyboardMouse:{keyboardMove();pointer();f.attack=s.mouse[static_cast<std::size_t>(b.mouse[0])];f.secondary=s.key(b.mouseSpecials[0]);f.tertiary=s.key(b.mouseSpecials[1]);
   // Session 120: Automatic does not know which of the two the player means to fight with, so the keyboard's own action keys work as well.
   if(config.device==Device::Automatic){const auto a=keyboardActions(config,b);f.attack=f.attack||s.key(a[0])||s.key(key::Enter);f.secondary=f.secondary||s.key(a[1]);f.tertiary=f.tertiary||s.key(a[2]);}break;}
  case Device::Controller:{const PadState* pad=nullptr;for(const auto& p:s.pads)if(p.index==config.controllerIndex)pad=&p;if(!pad)break;
   const bool right=b.moveStick==2;const Vec2 move=deadzone(right?pad->rightX:pad->leftX,right?pad->rightY:pad->leftY,controllerDeadzone),aim=deadzone(b.aimStick==0?pad->leftX:pad->rightX,b.aimStick==0?pad->leftY:pad->rightY,controllerDeadzone);
   f.movement=move;if(aim.x||aim.y){f.aim=normalized(aim);f.aimed=true;}
   auto pressed=[&](int binding,int dflt,int alt,int altDefault){return padButton(*pad,combatButton(binding,dflt,config.layout))||padButton(*pad,combatButton(alt,altDefault,config.layout));};
   f.attack=pressed(b.attack,2,b.attackAlt,7);f.secondary=pressed(b.secondary,0,b.secondaryAlt,4);f.tertiary=pressed(b.action3,1,b.action3Alt,5);break;}
  case Device::Touch:{f.movement=s.touch.move;f.aim=s.touch.aim;f.aimed=s.touch.aimed;f.attack=s.touch.attack;f.secondary=s.touch.special1;f.tertiary=s.touch.special2;break;}
  default:break;}
 // Session 111: Guitar Guy's lanes, from the same device
 {const auto mouseButton=[&](int i){return i>=0&&i<3&&s.mouse[std::size_t(i)];};
  switch(device){
   case Device::Keyboard:{const auto& keys=config.arrowKeys?b.guitarArrowKeys:b.guitarKeys;for(std::size_t i=0;i<5;++i)f.lanes[i]=s.key(keys[i]);break;}
   case Device::Mouse:for(std::size_t i=0;i<5;++i)f.lanes[i]=mouseButton(b.guitarMouse[i]);break;
   case Device::KeyboardMouse:for(std::size_t i=0;i<5;++i){const int v=b.guitarKeyMouse[i];f.lanes[i]=v>=mouseBase?mouseButton(v-mouseBase):s.key(v);if(config.device==Device::Automatic)f.lanes[i]=f.lanes[i]||s.key((config.arrowKeys?b.guitarArrowKeys:b.guitarKeys)[i]);}break;
   case Device::Controller:{const PadState* pad=nullptr;for(const auto& p:s.pads)if(p.index==config.controllerIndex)pad=&p;if(pad)for(std::size_t i=0;i<5;++i)f.lanes[i]=padButton(*pad,combatButton(b.guitarPad[i],guitarPadDefault[i],config.layout));break;}
   case Device::Touch:f.lanes=s.touch.lanes;break;
   default:break;}}
 return f;}
}
