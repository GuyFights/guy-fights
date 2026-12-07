// What the menus need from the game: the Guy list and texts (GuyData), the player's profile, which is the preferences
// folder in the game's formats (GuyProfile), the match a profile describes, and device input (GuyInput). The rules are the
// game's own code; the menus only show and change values.
#pragma once
#include "Common.hpp"
#include "PlayerFolder.hpp"
#include "Gameplay/Simulation.hpp"
#include "Areas/Layout.hpp"
#include "Input/PlayerInput.hpp"
#include "Settings/SettingDescriptions.hpp"
#include "UI/GuyCatalog.hpp"
#include "UI/GuyList.hpp"
#include "UI/Theme.hpp"
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
using namespace godot;

class GuyData : public RefCounted {
 GDCLASS(GuyData,RefCounted)
protected:
 static void _bind_methods();
public:
 static Dictionary guy(int id);
 // The HP and attack a Guy starts with under the chosen rules.
 static Dictionary defaults(int id,bool balanced);
 // The order the pickers use; secret Guys only when unlocked, the player's hidden Guys left out unless asked for.
 static PackedInt32Array guy_list(bool cactus,bool delta,bool include_hidden);
 static Array themes();
 static Dictionary sounds();   // sound name -> file of the game
 static Array settings();   // the settings table: one list per tab
};

// The player's preferences, loaded from and saved to a folder in the C++ game's formats.
class GuyProfile : public RefCounted {
 GDCLASS(GuyProfile,RefCounted)
protected:
 static void _bind_methods();
public:
 gfplayer::Folder files;String folder;
 // A copy of the fields every screen changes; always present, with the game's defaults when no file was loaded.
 gf::files::UiState& ui(){if(!files.ui)files.ui.emplace();return *files.ui;}
 gf::files::SimArea& area(){if(!files.simArea)files.simArea=gf::files::SimArea{"classic",0,1.5};return *files.simArea;}
 Array open(const String& folder);
 PackedStringArray save();
 Variant get_setting(const String& id);
 bool is_default(const String& id);
 bool set_setting(const String& id,const Variant& value);
 void reset_setting(const String& id);
 bool pack_unlocked()const{return files.secret.guys;}
 bool cactus_unlocked();
 // The secret encounter's record: {egg, seen, visited, guys}.
 Dictionary get_secret()const;
 void set_secret(const String& key,bool value);
 int get_pick(int team,int slot);
 void set_pick(int team,int slot,int guy);
 Dictionary get_match();
 bool set_match(const String& key,const Variant& value);
 Dictionary get_slot(int team,int slot);
 bool set_slot(int team,int slot,const String& key,const Variant& value);
 Array layouts();
 bool get_balanced_rules(){return ui().balanced;}
 int get_variant(int guy);
 void set_variant(int guy,int variant);
 Dictionary get_bindings();
 bool set_binding(int row,int code);
 void reset_bindings();
 // Where Pause and Reset are, in percent of the window: {pause: Vector2, reset: Vector2}.
 Dictionary get_buttons();
 void set_button(const String& which,Vector2 percent);
 // The match of the Simulation as it stands, ready to run: the picks, teams and rules, and the chosen Area.
 gf::TeamMatchSetup simulation_setup();
};

class GuyInput : public RefCounted {
 GDCLASS(GuyInput,RefCounted)
protected:
 static void _bind_methods();
public:
 // keys: SDL scancodes held; pads: [{buttons: PackedInt32Array, left: Vector2, right: Vector2, triggers: Vector2, name}] by controller number.
 // Returns {move, aim, aimed, attack, secondary, tertiary, lanes (bit mask)} exactly as the C++ game turns devices into input.
 // touch: the on-screen controls, {} when there are none: {joystick, move: Vector2, attack, special1, special2, lanes (bit mask)}.
 static Dictionary sample(const Ref<GuyProfile>& profile,const Dictionary& config,const PackedInt32Array& keys,int mouse_buttons,const Variant& pointer,const Array& pads,int last_device,Vector2 from,const Dictionary& touch);
};
