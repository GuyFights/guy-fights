#include "Input/DeviceJoin.hpp"
#include <iostream>
#include <map>
#include <stdexcept>
// The join prompt: recognising each kind of device, its confirm button, the unknown-device tiles, keyboard schemes, one input per slot,
// controllers that are unplugged, and cancelling.
using namespace gf;using namespace gf::devices;
namespace {
Signal keyboard(int k){Signal s;s.kind=Kind::Keyboard;s.key=k;return s;}
Signal mouse(bool confirm=true,int tile=-1){Signal s;s.kind=Kind::Mouse;s.confirm=confirm;s.tile=tile;return s;}
Signal pad(int n,bool confirm=false,bool back=false,int dx=0){Signal s;s.kind=Kind::Controller;s.pad=n;s.confirm=confirm;s.back=back;s.dx=dx;return s;}
Signal touch(bool confirm=true){Signal s;s.kind=Kind::Touch;s.confirm=confirm;return s;}
Signal unknown(){return Signal{};}
}
int main(){
 int checks=0;
 try{
  auto check=[&](bool value,const std::string& text){++checks;if(!value)throw std::runtime_error(text);};
  Bindings keys;std::map<std::string,int> held;   // an input held by another slot, by name()
  auto taken=[&](const Choice& c){const auto it=held.find(name(c));return it==held.end()?-1:it->second;};
  JoinPrompt p;
  check(!p.isOpen()&&p.state()==JoinPrompt::State::Closed&&!p.feed(keyboard(key::Z)),"a closed prompt uses nothing");
  p.open(0,taken,keys,1);check(p.state()==JoinPrompt::State::Listening&&p.title()=="Press anything on your input device.","opening asks the player to press anything");
  // ---- Each device type: recognise, then ask for its confirm button --------------------------------------------------------------
  p.feed(pad(0,false));check(p.state()==JoinPrompt::State::Confirming&&p.pending().kind==Kind::Controller&&p.pending().pad==0&&p.prompt()=="Press A to confirm.","a controller is recognised and asked for A");
  p.feed(pad(0,true));check(!p.isOpen()&&p.result()&&p.result()->kind==Kind::Controller,"A on that controller assigns it");
  p.open(1,taken,keys,2);p.feed(pad(1,false));check(p.pending().pad==1&&p.title()=="Controller 2 found.","the controller number is the one that was pressed");p.feed(pad(0,true));check(p.pending().pad==0&&p.isOpen(),"another controller's A is not a confirm, it is a different device");
  p.feed(pad(0,true));check(p.result()&&p.result()->pad==0,"and confirming that other controller assigns it");
  p.open(0,taken,keys,0);p.feed(keyboard(key::Z));check(p.pending().kind==Kind::Keyboard&&p.pending().scheme==1&&p.prompt()=="Press Z to confirm.","Z identifies keyboard layout 2 (arrows) and is also its confirm key (Session 083: the layouts swapped their action keys)");
  p.feed(keyboard(key::X));check(p.isOpen(),"another key of the same keyboard does not confirm");p.feed(keyboard(key::Z));check(p.result()&&p.result()->scheme==1,"Z confirms the keyboard");
  p.open(0,taken,keys,0);p.feed(keyboard(key::Left));check(p.pending().scheme==1&&p.prompt()=="Press Z to confirm.","an arrow key identifies keyboard layout 2, which confirms with Z");
  p.feed(keyboard(key::J));check(p.pending().scheme==0&&p.prompt()=="Press J to confirm.","pressing a key of the other layout switches to that layout");p.feed(keyboard(key::J));check(p.result()&&p.result()->scheme==0,"and confirms it");
  p.open(0,taken,keys,0);p.feed(mouse(true));check(p.pending().kind==Kind::Mouse&&p.prompt().find("left mouse button")!=std::string::npos,"a click is recognised as a mouse");p.feed(mouse(false));check(p.isOpen(),"a right click does not confirm");p.feed(mouse(true));check(p.result()&&p.result()->kind==Kind::Mouse,"a left click confirms");
  p.open(0,taken,keys,0);p.feed(touch(true));check(p.pending().kind==Kind::Touch&&p.prompt().find("tap")!=std::string::npos,"a touch is recognised");p.feed(touch(true));check(p.result()&&p.result()->kind==Kind::Touch,"a tap confirms it");
  // ---- An ambiguous key: choose the layout ------------------------------------------------------------------------------------------
  p.open(0,taken,keys,0);p.feed(keyboard(key::Space));check(p.state()==JoinPrompt::State::Picking&&p.tiles().size()==2&&p.title()=="Which keys do you use?","a key that belongs to neither layout asks which layout");
  p.feed(keyboard(key::Right));check(p.selectedTile()==1,"the arrow keys move between the two layouts");p.feed(keyboard(key::Enter));
  // Session 094: picking the layout is not the end: the keyboard-found screen still follows, so the mouse can be added.
  check(!p.result()&&p.state()==JoinPrompt::State::Confirming&&p.pending().kind==Kind::Keyboard&&p.pending().scheme==1&&p.title()=="Keyboard found.","Enter picks the highlighted layout and the keyboard-found screen follows");
  p.feed(mouse(true));check(p.state()==JoinPrompt::State::Confirming&&p.pending().kind==Kind::KeyboardMouse&&p.pending().scheme==1&&p.title()=="Keyboard and mouse found.","a mouse click there adds the mouse");
  p.feed(keyboard(key::Z));check(p.result()&&p.result()->kind==Kind::KeyboardMouse&&p.result()->scheme==1,"and Z confirms Keyboard + Mouse");
  p.open(0,taken,keys,0);p.feed(keyboard(key::Space));p.feed(keyboard(key::Enter));p.feed(keyboard(key::J));check(p.result()&&p.result()->kind==Kind::Keyboard&&p.result()->scheme==0,"without the mouse, the layout's own key confirms the keyboard alone");
  // ---- An unknown device: tiles ----------------------------------------------------------------------------------------------------
  p.open(0,taken,keys,1);p.feed(unknown());check(p.state()==JoinPrompt::State::Picking&&p.title()=="Choose your input.","an unrecognised device shows tiles");
  {const auto t=p.tiles();check(t.size()==5,"keyboard layouts, mouse, controller and touch");check(t[0].choice.kind==Kind::Keyboard&&t[1].choice.scheme==1&&t[2].choice.kind==Kind::Mouse&&t[3].choice.kind==Kind::Controller&&t[4].choice.kind==Kind::Touch,"in a fixed order");check(t[3].enabled&&t[3].choice.pad==0,"the controller tile uses the first controller");}
  p.feed(pad(0,false,false,1));check(p.selectedTile()==1,"a controller's d-pad moves the selection");p.feed(mouse(false,3));check(p.selectedTile()==3,"hovering a tile with the mouse selects it");p.feed(mouse(true,-1));check(p.isOpen(),"a click away from the tiles does nothing");
  p.feed(mouse(true,3));check(p.result()&&p.result()->kind==Kind::Controller,"clicking a tile confirms it");
  p.open(0,taken,keys,0);p.feed(unknown());{const auto t=p.tiles();check(!t[3].enabled,"with no controller the controller tile is disabled");}
  p.feed(mouse(false,3));p.feed(mouse(true,3));check(p.isOpen()&&p.message().find("No controller")!=std::string::npos,"choosing it explains why it cannot be used");
  p.feed(touch(true));check(p.isOpen()||p.result(),"touch can also move through the tiles");
  p.open(0,taken,keys,0);p.feed(unknown());p.feed(keyboard(key::D));p.feed(keyboard(key::Z));check(p.selectedTile()==1&&p.result()&&p.result()->scheme==1,"a keyboard can navigate tiles with D and confirm with Z");
  // ---- One input per slot ------------------------------------------------------------------------------------------------------------
  held[name(Choice{Kind::Controller,0,-1})]=2;
  p.open(0,taken,keys,1);p.feed(pad(0,false));p.feed(pad(0,true));check(p.state()==JoinPrompt::State::Listening&&!p.result()&&p.message().find("slot 3")!=std::string::npos,"a controller held by slot 3 cannot be claimed by slot 1");
  p.feed(keyboard(key::Z));p.feed(keyboard(key::Z));check(p.result()&&p.result()->kind==Kind::Keyboard,"and the player can pick another device");
  p.open(2,taken,keys,1);p.feed(pad(0,false));p.feed(pad(0,true));check(p.result()&&p.result()->pad==0,"the slot that owns an input can confirm it again");
  held[name(Choice{Kind::Keyboard,-1,0})]=1;p.open(0,taken,keys,0);p.feed(unknown());p.feed(keyboard(key::Z));check(p.isOpen()&&p.message().find("slot 2")!=std::string::npos,"a tile that is already used reports the slot too");
  held.clear();
  p.open(0,taken,keys,2);p.feed(unknown());check(p.tiles()[3].choice.pad==0,"the first free controller comes first");held[name(Choice{Kind::Controller,0,-1})]=1;check(p.tiles()[3].choice.pad==1,"a controller that is taken is skipped");held.clear();
  // ---- Cancelling and unplugging ---------------------------------------------------------------------------------------------------
  p.open(0,taken,keys,1);p.feed(keyboard(41));check(!p.isOpen()&&p.cancelled()&&!p.result(),"Esc cancels the prompt");
  p.open(0,taken,keys,1);p.feed(pad(0,false,true));check(!p.isOpen()&&p.cancelled(),"a controller's B (East) cancels the prompt");
  p.open(0,taken,keys,1);p.feed(mouse(true));p.feed(keyboard(41));check(p.cancelled(),"Esc also cancels while confirming");
  p.open(0,taken,keys,1);p.feed(unknown());p.feed(pad(0,false,true));check(p.cancelled(),"and while choosing a tile");
  p.open(0,taken,keys,1);p.feed(pad(0,false));p.padRemoved(0);check(p.state()==JoinPrompt::State::Listening&&p.message().find("disconnected")!=std::string::npos,"a controller unplugged while it is being confirmed sends the prompt back to listening");
  p.open(0,taken,keys,2);p.feed(pad(1,false));p.padRemoved(0);check(p.state()==JoinPrompt::State::Confirming,"another controller leaving does not matter");
  // ---- Keyboard and mouse together (Session 078) ----------------------------------------------------------------------------------------
  p.open(0,taken,keys,0);check(!p.tip().empty()&&p.tip().find("keyboard and mouse")!=std::string::npos,"the prompt carries the tip about joining the keyboard and the mouse");
  p.feed(keyboard(key::J));p.feed(mouse(false));check(p.pending().kind==Kind::KeyboardMouse&&p.pending().scheme==0&&p.title()=="Keyboard and mouse found."&&p.prompt()=="Press J to confirm.","a key and then a click become Keyboard + Mouse on that layout");
  p.feed(mouse(true));check(p.isOpen()&&p.pending().kind==Kind::KeyboardMouse,"more clicks keep it Keyboard + Mouse and do not confirm");p.feed(keyboard(key::J));check(p.result()&&p.result()->kind==Kind::KeyboardMouse&&p.result()->scheme==0,"the keyboard's confirm key assigns it");
  p.open(0,taken,keys,0);p.feed(mouse(true));p.feed(keyboard(key::Left));check(p.pending().kind==Kind::KeyboardMouse&&p.pending().scheme==1&&p.prompt()=="Press Z to confirm.","a click and then an arrow key become Keyboard + Mouse on the arrows layout, which confirms with Z");
  p.feed(keyboard(key::Z));check(p.result()&&p.result()->kind==Kind::KeyboardMouse&&p.result()->scheme==1,"Z assigns it");
  p.open(0,taken,keys,0);p.feed(mouse(true));p.feed(keyboard(key::Space));check(p.pending().kind==Kind::Mouse,"a key that belongs to neither layout does not join the mouse to a keyboard");
  p.open(0,taken,keys,0);p.feed(keyboard(key::J));p.feed(mouse(true));p.feed(keyboard(key::Right));check(p.pending().scheme==1,"another layout's key changes which keyboard goes with the mouse");
  // ---- Two players on one keyboard (Session 083): J K L belong to the arrow keys once W A S D is taken ----------------------------------------------------
  held.clear();held[name(Choice{Kind::Keyboard,-1,0})]=0;p.open(1,taken,keys,0);p.feed(keyboard(key::J));check(p.pending().scheme==1,"with W A S D taken, J K L join the arrow keys' layout");
  held.clear();p.open(0,taken,keys,0);p.feed(keyboard(key::Q));check(p.pending().scheme==0,"Q E R belong to the W A S D layout");held.clear();
  std::cout<<checks<<" device join checks passed\n";return 0;
 }catch(const std::exception& error){std::cerr<<"FAILED: "<<error.what()<<" (check "<<checks<<")\n";return 1;}
}
