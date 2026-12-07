#include "Gameplay/Simulation.hpp"
#include "Input/PlayerInput.hpp"
#include "UI/AbilityHud.hpp"
#include "Challenges/Challenges.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
// Independent player inputs against 0.7.1 INPUT_DEFAULTS and normalizePlayerConfig.
using namespace gf;
int main(){int checks=0;auto check=[&](bool ok,const std::string& message){++checks;if(!ok)throw std::runtime_error(message);};
 try{
 Bindings b;InputSnapshot s;auto press=[&](std::initializer_list<int> keys){s.keys={};for(int k:keys)s.keys[std::size_t(k)]=true;};
 // Session 111: Guitar Guy's five lanes, one input each, per device and customizable
 {Bindings gb;InputSnapshot gs;PlayerConfig c;
  const auto lanes=[&](PlayerConfig cfg){return samplePlayer(cfg,gb,gs,{}).lanes;};
  const auto only=[&](std::array<bool,5> l,int n){for(int i=0;i<5;++i)if(l[std::size_t(i)]!=(i==n))return false;return true;};
  c.device=Device::Keyboard;for(int i=0;i<5;++i){gs.keys={};gs.keys[std::size_t(gb.guitarKeys[std::size_t(i)])]=true;check(only(lanes(c),i),"keyboard lane "+std::to_string(i)+" (F G Space J K)");}
  check(gb.guitarKeys[0]==key::F&&gb.guitarKeys[1]==key::G&&gb.guitarKeys[3]==key::J&&gb.guitarKeys[4]==key::K,"keyboard defaults are F G Space J K");
  {bool clash=false;for(int k:gb.guitarKeys)for(int m:gb.wasd)clash|=k==m;for(int k:gb.guitarArrowKeys)for(int m:gb.arrows)clash|=k==m;for(int k:gb.guitarKeys)for(int m:gb.arrows)clash|=k==m;for(int k:gb.guitarArrowKeys)for(int m:gb.wasd)clash|=k==m;check(!clash,"no Guitar Guy lane key is a movement key (WASD or arrows)");}   /* Session 111: the lane defaults keep clear of the movement keys */
  c.arrowKeys=true;gs.keys={};gs.keys[key::Z]=true;check(only(lanes(c),0),"arrow-key player lane 0 is Z");
  c=PlayerConfig{};c.device=Device::KeyboardMouse;gs.keys={};gs.keys[key::Q]=true;check(only(lanes(c),0),"keyboard and mouse: Q is the first lane");gs.keys={};gs.keys[key::E]=true;check(only(lanes(c),1),"keyboard and mouse: E is the second lane");
  gs.keys={};gs.mouse={};gs.mouse[0]=true;check(only(lanes(c),3),"keyboard and mouse: left mouse button is the fourth lane");gs.mouse={};gs.mouse[2]=true;check(only(lanes(c),4),"keyboard and mouse: right mouse button is the fifth lane");
  gs.mouse={};gs.keys[key::Space]=true;check(only(lanes(c),2),"keyboard and mouse: Space is the centre lane");gs.keys={};
  c=PlayerConfig{};c.device=Device::Mouse;gs.mouse={};gs.mouse[0]=true;{auto l=lanes(c);check(l[0]&&l[1]&&!l[2]&&!l[3]&&!l[4],"mouse: left button hits the two left lanes");}
  gs.mouse={};gs.mouse[1]=true;check(only(lanes(c),2),"mouse: middle button is the centre lane");gs.mouse={};gs.mouse[2]=true;{auto l=lanes(c);check(!l[0]&&!l[1]&&!l[2]&&l[3]&&l[4],"mouse: right button hits the two right lanes");}
  gs.mouse={};gs.touch.lanes[3]=true;c=PlayerConfig{};c.device=Device::Touch;check(only(lanes(c),3),"touch: its own lane button");gs.touch.lanes={};
  // customizing: any lane can be moved to another key, a mouse button, or unbound
  c=PlayerConfig{};c.device=Device::Keyboard;gb.guitarKeys[0]=key::B;gs.keys={};gs.keys[key::B]=true;check(only(lanes(c),0),"a rebound keyboard lane follows the new key");gs.keys={};gs.keys[key::D]=true;check(!lanes(c)[0],"the old key no longer hits it");
  c.device=Device::KeyboardMouse;gb.guitarKeyMouse[1]=mouseBase+2;gs.keys={};gs.mouse={};gs.mouse[2]=true;{auto l=lanes(c);check(l[1]&&l[4],"a lane moved to the right mouse button");}
  gb.guitarKeyMouse[1]=-1;gs.mouse={};check(!lanes(c)[1],"an unbound lane never fires");
 }
 // Keyboard layouts.
 {PlayerConfig c;c.device=Device::Keyboard;press({key::D,key::S,key::J});auto f=samplePlayer(c,b,s,{});check(f.movement.x==1&&f.movement.y==1&&f.attack&&!f.secondary,"WASD movement and J attack");
  press({key::Left,key::K,key::L});c.arrowKeys=true;f=samplePlayer(c,b,s,{});check(f.movement.x==-1&&f.secondary&&f.tertiary,"Arrow Keys movement, K and L specials");
  press({key::W});f=samplePlayer(c,b,s,{});check(f.aimed&&f.aim.y==-1,"WASD aims when the arrows move");
  press({key::Z,key::X,key::C});c.zxcKeys=true;c.arrowKeys=false;f=samplePlayer(c,b,s,{});check(f.attack&&f.secondary&&f.tertiary,"Z / X / C action keys");
  press({key::Enter});f=samplePlayer({Device::Keyboard,0,PadLayout::Xbox,false,false},b,s,{});check(f.attack,"Enter attacks with J / K / L");
  // Session 083: alone, WASD has J K L and the arrow keys have Z X C; when two share the keyboard WASD has Q E R and the arrow keys J K L.
  {PlayerConfig wasd;wasd.device=Device::Keyboard;PlayerConfig arrows;arrows.device=Device::Keyboard;arrows.arrowKeys=true;arrows.zxcKeys=true;
   press({key::Z,key::X,key::C});check(samplePlayer(arrows,b,s,{}).attack&&samplePlayer(arrows,b,s,{}).tertiary&&!samplePlayer(wasd,b,s,{}).attack,"alone, the arrow keys use Z X C");
   press({key::J,key::K,key::L});check(samplePlayer(wasd,b,s,{}).attack&&samplePlayer(wasd,b,s,{}).tertiary&&!samplePlayer(arrows,b,s,{}).attack,"alone, W A S D uses J K L");
   wasd.sharedKeyboard=arrows.sharedKeyboard=true;
   check(samplePlayer(arrows,b,s,{}).attack&&samplePlayer(arrows,b,s,{}).secondary&&!samplePlayer(wasd,b,s,{}).attack,"sharing, the arrow keys use J K L");
   press({key::Q,key::E,key::R});check(samplePlayer(wasd,b,s,{}).attack&&samplePlayer(wasd,b,s,{}).secondary&&samplePlayer(wasd,b,s,{}).tertiary&&!samplePlayer(arrows,b,s,{}).attack,"sharing, W A S D uses Q E R");}}
 // Mouse: attack with the pointer; holding Attack also moves toward it.
 {PlayerConfig c;c.device=Device::Mouse;s.keys={};s.mouse={true,false,false};s.pointer=Vec2{300,100};auto f=samplePlayer(c,b,s,{100,100});check(f.attack&&f.aimed&&f.aim.x==1&&f.movement.x==1,"Mouse attack aims and moves toward the pointer");
  s.mouse={false,true,true};f=samplePlayer(c,b,s,{100,100});check(!f.attack&&f.secondary&&f.tertiary&&f.movement.x==0,"MMB and RMB are the specials");s.mouse={};}
 // Keyboard + Mouse: WASD moves, LMB attacks, Q and E are the specials.
 {PlayerConfig c;c.device=Device::KeyboardMouse;press({key::A,key::Q});s.mouse={true,false,false};s.pointer=Vec2{100,300};auto f=samplePlayer(c,b,s,{100,100});check(f.movement.x==-1&&f.attack&&f.secondary&&!f.tertiary&&f.aim.y==1,"Keyboard + Mouse");s.mouse={};}
 // Controller: defaults X / RT attack, A / LB special 1, B / RB special 2; sticks move and aim.
 {PlayerConfig c;c.device=Device::Controller;c.controllerIndex=1;PadState pad;pad.index=1;pad.leftX=1;pad.rightY=-1;pad.buttons[2]=true;s.pads={pad};s.keys={};auto f=samplePlayer(c,b,s,{});check(f.movement.x==1&&f.attack&&!f.secondary&&f.aimed&&f.aim.y==-1,"Controller sticks and X attack");
  pad.buttons={};pad.buttons[0]=true;pad.rightTrigger=1;s.pads={pad};f=samplePlayer(c,b,s,{});check(f.secondary&&f.attack,"A is special 1; RT attacks");
  pad.buttons={};pad.buttons[5]=true;s.pads={pad};f=samplePlayer(c,b,s,{});check(f.tertiary,"RB is special 2 (alt)");
  PadState other=pad;other.index=0;other.leftX=-1;s.pads={other,pad};f=samplePlayer(c,b,s,{});check(f.movement.x==1,"A player reads only its own controller (index 1), not controller 0");
  pad.buttons={};pad.rightTrigger=0;pad.buttons[2]=true;pad.leftX=.1;s.pads={pad};c.layout=PadLayout::Nintendo;f=samplePlayer(c,b,s,{});check(!f.attack&&f.movement.x==0,"Nintendo swaps the default X / Y: the physical X is no longer Attack, and the stick dead zone holds");
  pad.buttons={};pad.buttons[3]=true;s.pads={pad};f=samplePlayer(c,b,s,{});check(f.attack,"Nintendo attack is the other face button");
  s.pads={};f=samplePlayer(c,b,s,{});check(!f.attack&&f.movement.x==0,"A missing controller gives no input");}
 // Automatic follows the last-used device.
 {PlayerConfig c;s.keys={};press({key::D,key::J});s.lastDevice=Device::Keyboard;auto f=samplePlayer(c,b,s,{});check(f.movement.x==1&&f.attack,"Automatic uses the keyboard");s.lastDevice=Device::Controller;f=samplePlayer(c,b,s,{});check(f.movement.x==0&&!f.attack,"Automatic follows the controller when it was used last");}
 // Session 120: Automatic after both the keyboard and the mouse were used: either one fights. A chosen Mouse + Keyboard stays as it was.
 {PlayerConfig c;InputSnapshot m;m.lastDevice=Device::KeyboardMouse;m.keys[key::D]=true;m.keys[key::J]=true;auto f=samplePlayer(c,b,m,{});check(f.movement.x==1&&f.attack,"Automatic with keyboard and mouse: WASD moves and J attacks");
  m.keys={};m.mouse[0]=true;m.keys[key::W]=true;f=samplePlayer(c,b,m,{});check(f.movement.y==-1&&f.attack,"Automatic with keyboard and mouse: the left button attacks while W moves");
  m.mouse={};m.keys={};m.keys[key::K]=true;m.keys[key::L]=true;f=samplePlayer(c,b,m,{});check(f.secondary&&f.tertiary,"Automatic with keyboard and mouse: K and L are the specials too");
  m.keys={};m.keys[key::F]=true;check(samplePlayer(c,b,m,{}).lanes[0],"Automatic with keyboard and mouse: the keyboard's guitar lanes work too");
  c.device=Device::KeyboardMouse;m.keys={};m.keys[key::J]=true;m.keys[key::F]=true;f=samplePlayer(c,b,m,{});check(!f.attack&&!f.lanes[0],"a chosen Mouse + Keyboard attacks with the mouse only");
  m.keys={};m.keys[key::A]=true;m.keys[key::Q]=true;m.mouse[0]=true;m.pointer=Vec2{100,0};f=samplePlayer(c,b,m,{});check(f.movement.x==-1&&f.secondary&&f.attack&&f.aimed&&f.aim.x>.9,"a chosen Mouse + Keyboard: A moves, Q is a special, the pointer aims and the left button attacks");}
 // Remapping is data: an unbound key gives nothing.
 {Bindings m;m.wasd[3]=-1;PlayerConfig c;c.device=Device::Keyboard;press({key::D});auto f=samplePlayer(c,m,s,{});check(f.movement.x==0,"Unbound key");m.wasd[3]=key::Q;press({key::Q});f=samplePlayer(c,m,s,{});check(f.movement.x==1,"Remapped key");}
 // Two players in one match: each Guy reads only its own input.
 {TeamMatchSetup t;t.slots[0][0]=Guy::Test;t.slots[1][0]=Guy::Test;for(int i=0;i<2;++i){auto& st=t.stats[TeamMatchSetup::sourceIndex(i,0)];st.guyType=GuyType::Player;st.device=1;}Simulation w;check(w.configureTeams(t),"two-player setup");for(auto& f:w.fighters)f.entering=false;w.start();
  check(w.playerControlled(w.fighters[0])&&w.playerControlled(w.fighters[1]),"both Guys are player-controlled");
  w.playerInputs.assign(2,{});w.playerInputs[0].movement={1,0};w.playerInputs[1].movement={-1,0};const double x0=w.fighters[0].position.x,x1=w.fighters[1].position.x;for(int i=0;i<30;++i)w.tick(1.0/120);
  check(w.fighters[0].position.x>x0&&w.fighters[1].position.x<x1,"each player moves only its own Guy");
  w.playerInputs.clear();InputFrame shared;shared.movement={0,1};const double y0=w.fighters[0].position.y;for(int i=0;i<30;++i)w.tick(1.0/120,shared);check(w.fighters[0].position.y!=y0,"without per-player frames the shared input drives the first player (the old single-input behaviour)");}
 // Manual aim fires toward the aim direction when Auto Aim is off.
 {TeamMatchSetup t;t.slots[0][0]=Guy::Throw;t.slots[1][0]=Guy::Dummy;auto& st=t.stats[0];st.guyType=GuyType::Player;st.device=2;st.autoAim=false;Simulation w;w.cactusUnlocked=true;w.configureTeams(t);for(auto& f:w.fighters)f.entering=false;w.start();
  w.playerInputs.assign(2,{});w.playerInputs[0].attack=true;w.playerInputs[0].aim={0,-1};w.playerInputs[0].aimed=true;for(int i=0;i<10&&w.projectiles.empty();++i)w.tick(1.0/120);check(!w.projectiles.empty()&&w.projectiles[0].velocity.y<0&&std::abs(w.projectiles[0].velocity.x)<1e-6,"manual aim fires straight up");}
 // Ability HUD rows (0.7.1 playerAbilityRows / Name / Binding) and the Challenge control details.
 {Bindings bd;auto fighter=[&](Guy g,Device d,PadLayout l=PadLayout::Xbox){TeamMatchSetup t;t.slots[0][0]=g;t.slots[1][0]=Guy::Dummy;auto& st=t.stats[0];st.guyType=GuyType::Player;st.device=int(d);st.controllerLayout=int(l);Simulation w;w.cactusUnlocked=w.packUnlocked=true;w.configureTeams(t);return w;};
  {auto w=fighter(Guy::Pirate,Device::Keyboard);const auto rows=abilityRows(w,w.fighters[0],bd);check(rows.size()==2&&rows[0].name=="Cutlass"&&rows[0].binding=="J"&&rows[1].name=="Flintlock"&&rows[1].binding=="K","Pirate Guy: Cutlass J, Flintlock K");}
  {auto w=fighter(Guy::Boxing,Device::Keyboard);const auto rows=abilityRows(w,w.fighters[0],bd);check(rows.size()==3&&rows[0].name=="Punch"&&rows[1].name=="Dodge left"&&rows[2].name=="Dodge right"&&rows[2].binding=="L","Boxing Guy: Punch, Dodge left, Dodge right");}
  {auto w=fighter(Guy::Throw,Device::Controller);const auto rows=abilityRows(w,w.fighters[0],bd);check(rows.size()==1&&rows[0].binding=="X / RT"&&rows[0].status=="Ready","Controller bindings read X / RT");}
  {auto w=fighter(Guy::Throw,Device::Controller,PadLayout::Nintendo);check(abilityRows(w,w.fighters[0],bd)[0].binding=="X / ZR","Nintendo layout swaps the default face buttons (index 3 is X on its labels)");}
  {auto w=fighter(Guy::Throw,Device::KeyboardMouse);const auto rows=abilityRows(w,w.fighters[0],bd);check(rows[0].binding=="LMB","Keyboard + Mouse attacks with LMB");}
  {auto w=fighter(Guy::Dummy,Device::Keyboard);check(abilityRows(w,w.fighters[0],bd)[0].name=="No attack","a Guy without attacks shows No attack");}
  {Simulation w;w.cactusUnlocked=true;w.beginChallenge(*challenge::find("an-honorable-duel"));const auto rows=abilityRows(w,w.fighters[0],bd);check(rows.size()==1&&rows[0].name=="Cutlass","An Honorable Duel shows only the Cutlass button");}
  for(const auto& d:challenge::catalog()){Simulation w;w.cactusUnlocked=true;check(w.beginChallenge(d),std::string(d.id)+" starts");const auto& hero=w.fighters[0];check(hero.guyType==GuyType::Player&&hero.player.autoAim&&!hero.player.autoMove&&(w.fighters[1].guyType==GuyType::Basic||w.fighters[1].guyType==GuyType::Computer),std::string(d.id)+": the left Guy is the player with Auto Aim on and Auto Move off");}} std::cout<<checks<<" player input checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<'\n';return 1;}}
