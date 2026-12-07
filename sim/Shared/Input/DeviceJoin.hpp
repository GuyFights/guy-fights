#pragma once
// Picking an input device for a player: "Press anything on your input device.", recognise it, ask for that device's confirm button, and
// when the device cannot be told apart show tiles to choose from. No SDL and no drawing: the Frontend turns SDL events into Signals and
// draws state(); every rule (recognition, the confirm button per device, the keyboard scheme, one device per slot, cancelling) is tested here.
#include "Input/PlayerInput.hpp"
#include <algorithm>
#include <functional>
#include <optional>
#include <string>
#include <vector>
namespace gf::devices {
enum class Kind {Unknown,Keyboard,Mouse,Controller,Touch,KeyboardMouse};
// A device the game can hand to a player. scheme: keyboard 0 = W A S D (with J K L, or Q E R when two players share the keyboard), 1 = arrow keys (with Z X C, or J K L when shared). pad: the controller number (0 based).
struct Choice {
 Kind kind{Kind::Unknown};int pad{-1};int scheme{-1};
 bool operator==(const Choice&)const=default;
};
inline std::string kindName(Kind k){switch(k){case Kind::Keyboard:return "Keyboard";case Kind::Mouse:return "Mouse";case Kind::Controller:return "Controller";case Kind::Touch:return "Touch screen";default:return "Unknown device";}}
inline std::string name(const Choice& c){switch(c.kind){case Kind::Keyboard:return c.scheme==1?"Keyboard (arrows, Z X C)":"Keyboard (W A S D, J K L)";case Kind::KeyboardMouse:return c.scheme==1?"Keyboard + Mouse (arrows, Q E)":"Keyboard + Mouse (W A S D, Q E)";case Kind::Controller:return "Controller "+std::to_string(c.pad+1);default:return kindName(c.kind);}}
// One thing a player did. Keyboards report the key; controllers report A / B / the d-pad as confirm / back / dx,dy; a mouse click or a tap is confirm.
struct Signal {
 Kind kind{Kind::Unknown};int pad{-1};int key{-1};bool confirm{false};bool back{false};int dx{},dy{};int tile{-1};   // tile: the tile under the pointer or finger, -1 none
};
struct Tile {Choice choice;std::string label,detail;bool enabled{true};};
class JoinPrompt {
 public:
  enum class State {Closed,Listening,Confirming,Picking};
  // taken(choice): the slot (0 based) that already holds this input, or -1. Used for the one-input-per-slot rule.
  using Taken=std::function<int(const Choice&)>;
  void open(int slot,Taken taken,const Bindings& bindings,int padCount){slot_=slot;taken_=std::move(taken);keys_=bindings;pads_=padCount;state_=State::Listening;message_.clear();result_.reset();cancelled_=false;pending_=Choice{};selected_=0;keyboardOnly_=false;}
  void cancel(){state_=State::Closed;cancelled_=true;result_.reset();}
  State state()const{return state_;}
  bool isOpen()const{return state_!=State::Closed;}
  int slot()const{return slot_;}
  const Choice& pending()const{return pending_;}
  std::optional<Choice> result()const{return result_;}
  bool cancelled()const{return cancelled_;}
  const std::string& message()const{return message_;}
  int selectedTile()const{return selected_;}
  void setPads(int count){pads_=count;}
  // The controller that was being identified disappeared.
  void padRemoved(int pad){if(state_==State::Confirming&&pending_.kind==Kind::Controller&&pending_.pad==pad){state_=State::Listening;message_="That controller was disconnected. Press anything on another device.";}if(state_==State::Picking)clampSelection();}
  // A hint for the screen: the keyboard and the mouse can be joined together.
  std::string tip()const{if(state_==State::Listening||(state_==State::Confirming&&(pending_.kind==Kind::Keyboard||pending_.kind==Kind::Mouse)))return "Tip: to use the keyboard and mouse together, press a key and click the mouse.";return {};}
  std::string title()const{switch(state_){
   case State::Listening:return "Press anything on your input device.";
   case State::Confirming:return pending_.kind==Kind::KeyboardMouse?"Keyboard and mouse found.":pending_.kind==Kind::Keyboard?"Keyboard found.":pending_.kind==Kind::Mouse?"Mouse found.":pending_.kind==Kind::Controller?"Controller "+std::to_string(pending_.pad+1)+" found.":"Touch screen found.";
   case State::Picking:return keyboardOnly_?"Which keys do you use?":"Choose your input.";
   default:return "";}}
  std::string prompt()const{switch(state_){
   case State::Listening:return "Esc or B cancels.";
   case State::Confirming:return "Press "+confirmLabel(pending_)+" to confirm.";
   case State::Picking:return keyboardOnly_?"That key works on both layouts. Pick yours, then confirm.":"We could not tell what kind of device that was. Select yours with any input, then confirm.";
   default:return "";}}
  // The label of the key or button that confirms this device.
  std::string confirmLabel(const Choice& c)const{switch(c.kind){case Kind::Controller:return "A";case Kind::Keyboard:case Kind::KeyboardMouse:return c.scheme==1?"Z":"J";case Kind::Mouse:return "the left mouse button";case Kind::Touch:return "the screen (tap)";default:return "Enter";}}
  std::vector<Tile> tiles()const{
   std::vector<Tile> out;out.push_back({{Kind::Keyboard,-1,0},"Keyboard","W A S D, J K L",true});out.push_back({{Kind::Keyboard,-1,1},"Keyboard","Arrows, Z X C",true});
   if(keyboardOnly_)return out;
   out.push_back({{Kind::Mouse,-1,-1},"Mouse","Click to attack",true});
   const int pad=freePad();out.push_back({{Kind::Controller,pad,-1},"Controller",pad>=0?"Controller "+std::to_string(pad+1):"None connected",pad>=0});
   out.push_back({{Kind::Touch,-1,-1},"Touch","Tap the screen",true});return out;}
  // Returns true when the signal was used (the prompt swallows everything while it is open).
  bool feed(const Signal& s){
   if(state_==State::Closed)return false;
   if(s.back||(s.kind==Kind::Keyboard&&s.key==escape)){cancel();return true;}
   switch(state_){
    case State::Listening:recognise(s);break;
    case State::Confirming:confirming(s);break;
    case State::Picking:picking(s);break;
    default:break;}
   return true;}
 private:
  static constexpr int escape=41;
  // Session 083: W A S D (and J K L, or Q E R) is the first layout, the arrow keys (and Z X C) the second. J K L belong to the second layout once the first is taken.
  int scheme(int key)const{const auto has=[&](const auto& list){return std::find(list.begin(),list.end(),key)!=list.end();};
   if(has(keys_.jkl)){const bool firstTaken=taken_&&taken_(Choice{Kind::Keyboard,-1,0})>=0&&taken_(Choice{Kind::Keyboard,-1,0})!=slot_,secondFree=!taken_||taken_(Choice{Kind::Keyboard,-1,1})<0;return firstTaken&&secondFree?1:0;}
   if(has(keys_.wasd)||has(keys_.qer))return 0;if(has(keys_.arrows)||has(keys_.zxc))return 1;return -1;}
  int confirmKey(int sch)const{return sch==1?keys_.zxc[0]:keys_.jkl[0];}
  int freePad()const{for(int i=0;i<pads_;++i)if(!taken_||taken_(Choice{Kind::Controller,i,-1})<0)return i;return pads_>0?0:-1;}
  void recognise(const Signal& s){
   message_.clear();
   switch(s.kind){
    case Kind::Keyboard:{const int sch=scheme(s.key);if(sch>=0){pending_={Kind::Keyboard,-1,sch};state_=State::Confirming;}else{keyboardOnly_=true;selected_=0;state_=State::Picking;}break;}
    case Kind::Mouse:pending_={Kind::Mouse,-1,-1};state_=State::Confirming;break;
    case Kind::Controller:pending_={Kind::Controller,s.pad<0?0:s.pad,-1};state_=State::Confirming;break;
    case Kind::Touch:pending_={Kind::Touch,-1,-1};state_=State::Confirming;break;
    default:keyboardOnly_=false;selected_=0;state_=State::Picking;break;}}
  bool isConfirm(const Signal& s)const{
   switch(pending_.kind){
    case Kind::Keyboard:case Kind::KeyboardMouse:return s.kind==Kind::Keyboard&&s.key==confirmKey(pending_.scheme);
    case Kind::Mouse:return s.kind==Kind::Mouse&&s.confirm;
    case Kind::Controller:return s.kind==Kind::Controller&&s.pad==pending_.pad&&s.confirm;
    case Kind::Touch:return s.kind==Kind::Touch&&s.confirm;
    default:return false;}}
  void confirming(const Signal& s){
   if(isConfirm(s)){finish(pending_);return;}
   // A keyboard and a mouse pressed together become one player input.
   if(pending_.kind==Kind::Keyboard&&s.kind==Kind::Mouse){pending_={Kind::KeyboardMouse,-1,pending_.scheme};return;}
   if(pending_.kind==Kind::Mouse&&s.kind==Kind::Keyboard&&scheme(s.key)>=0){pending_={Kind::KeyboardMouse,-1,scheme(s.key)};return;}
   if(pending_.kind==Kind::KeyboardMouse){if(s.kind==Kind::Mouse||(s.kind==Kind::Keyboard&&scheme(s.key)<0))return;if(s.kind==Kind::Keyboard&&scheme(s.key)>=0&&scheme(s.key)!=pending_.scheme){pending_.scheme=scheme(s.key);return;}if(s.kind==Kind::Keyboard)return;}
   // Another device or another key: identify that one instead (the player may have picked up a different controller).
   const bool same=s.kind==pending_.kind&&(s.kind!=Kind::Controller||s.pad==pending_.pad)&&(s.kind!=Kind::Keyboard||scheme(s.key)==pending_.scheme||scheme(s.key)<0);
   if(!same||(s.kind==Kind::Keyboard&&scheme(s.key)>=0&&scheme(s.key)!=pending_.scheme))recognise(s);}
  void picking(const Signal& s){
   const auto list=tiles();if(list.empty())return;int dx=s.dx;
   if(s.kind==Kind::Keyboard){if(s.key==keys_.wasd[2]||s.key==keys_.arrows[2])dx=-1;else if(s.key==keys_.wasd[3]||s.key==keys_.arrows[3])dx=1;}
   if(s.tile>=0&&s.tile<int(list.size()))selected_=s.tile;else if(dx){selected_=std::clamp(selected_+dx,0,int(list.size())-1);}
   bool confirm=s.confirm;if(s.kind==Kind::Keyboard&&(s.key==key::Enter||s.key==key::Space||s.key==keys_.zxc[0]||s.key==keys_.jkl[0]))confirm=true;
   if(s.kind==Kind::Mouse&&s.confirm&&s.tile<0)confirm=false;   // a click away from the tiles does nothing
   if(!confirm)return;
   const auto& t=list[std::size_t(std::clamp(selected_,0,int(list.size())-1))];
   if(!t.enabled){message_=t.choice.kind==Kind::Controller?"No controller is connected. Connect one and try again.":"That input is not available.";return;}
   // Session 094: after "Which keys do you use?" the keyboard-found screen still comes, so a mouse click can add the mouse (Keyboard + Mouse) before confirming.
   if(keyboardOnly_&&t.choice.kind==Kind::Keyboard){pending_=t.choice;state_=State::Confirming;return;}
   finish(t.choice);}
  void finish(const Choice& c){
   if(taken_){const int owner=taken_(c);if(owner>=0&&owner!=slot_){message_="That input is already used by slot "+std::to_string(owner+1)+". Press anything on a different device.";state_=State::Listening;return;}}
   result_=c;state_=State::Closed;}
  void clampSelection(){const int n=int(tiles().size());selected_=std::clamp(selected_,0,std::max(0,n-1));}
  State state_{State::Closed};int slot_{},pads_{},selected_{};Taken taken_;Bindings keys_;Choice pending_;std::optional<Choice> result_;bool cancelled_{},keyboardOnly_{};std::string message_;
};
}
