// The Fight and Henchmen setup (Shared/Gameplay/FightSetup) and the "press anything on your input device" rules
// (Shared/Input/DeviceJoin) for the menus.
#pragma once
#include "Menu.hpp"
#include "Gameplay/FightSetup.hpp"
#include "Input/DeviceJoin.hpp"
#include <godot_cpp/variant/packed_string_array.hpp>
using namespace godot;

// A device as the menus pass it around: {device, controller, arrow_keys, zxc_keys, label}.
Dictionary deviceDictionary(const gf::fight::Device& d);
gf::fight::Device deviceFrom(const Dictionary& d);
// A layout with what a preview needs.
Dictionary layoutDictionary(const gf::layout::Layout& l,bool own,bool issues);

// The remembered setup of the Fight (or, with coop, of the Henchmen mode). It lives in the profile, which saves it.
class GuyFightSetup : public RefCounted {
 GDCLASS(GuyFightSetup,RefCounted)
protected:
 static void _bind_methods();
public:
 Ref<GuyProfile> profile;bool coop{};
 gf::fight::Setup& setup();
 // The chosen layout, the player's own included; the Classic box when the saved one is gone.
 gf::layout::Layout chosen(const std::string& id);
 void open(const Ref<GuyProfile>& profile,bool coop);
 Dictionary info();
 int join(const Dictionary& device);
 bool join_at(int slot,const Dictionary& device);
 bool leave(int slot);
 int slot_of(const Dictionary& device);
 bool set_computer(int slot,bool computer);
 void cycle_difficulty(int slot);
 void set_guy(int slot,int guy);
 bool swap_devices(int a,int b);
 void set_slot_team(int slot,int team);
 void set_slot_edit(int slot,const Dictionary& edit);
 void set(const String& key,const Variant& value);
 // How a layout would be played: its size choice, scale, area, and the layout at that size.
 Dictionary layout_info(const String& id);
};

class GuyJoin : public RefCounted {
 GDCLASS(GuyJoin,RefCounted)
protected:
 static void _bind_methods();
public:
 gf::devices::JoinPrompt prompt;
 void open(int slot,const Ref<GuyFightSetup>& setup,int pads);
 // One player on their own (the Challenges): no input is taken yet.
 void open_alone(const Ref<GuyProfile>& profile,int pads);
 void set_pads(int pads){prompt.setPads(pads);}
 void cancel(){prompt.cancel();}
 bool feed(const Dictionary& signal);
 Dictionary info()const;
};
