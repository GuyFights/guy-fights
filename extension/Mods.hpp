// Installed mods (Shared/Mods), with what the C++ game's Mods and "Create a Guy" screens do with them. A mod is data:
// none of its code is ever run. The mods live in <profile folder>/Mods, as in the C++ game.
// Registering a mod adds its Guys to the program's Guy list, so open() comes before the player files are read
// (a saved pick may name a mod's Guy).
#pragma once
#include "Menu.hpp"
#include <godot_cpp/variant/packed_byte_array.hpp>
using namespace godot;

class GuyMods : public RefCounted {
 GDCLASS(GuyMods,RefCounted)
protected:
 static void _bind_methods();
public:
 // folder: the profile folder. built_in: the folder holding the packs that come with the game.
 static void open(const String& folder,const String& built_in,bool secret);
 // What the mods change for this player: clears picks of Guys that are gone and follows the packs' round time.
 static void apply(const Ref<GuyProfile>& profile);
 // [{id, name, version, built_in, enabled, guys, problem, notes, themes, controls: [{id, label, help, type, value, shown, options, selected, low, high}]}]
 static Array list();
 // The calls below return "" or what went wrong; install returns {id, message, ok}.
 static Dictionary install(const Ref<GuyProfile>& profile,const String& file);
 static void set_enabled(const Ref<GuyProfile>& profile,const String& id,bool enabled);
 static void uninstall(const Ref<GuyProfile>& profile,const String& id);
 // id: a mod's id, "__template" (a starting .zip) or "__manual" (the manual).
 static String save_to(const String& id,const String& file);
 // A mod's mod.json, or ("__manual") the manual.
 static String data(const String& id);
 // For the Music Player: {name, folder, menu, fight} of a mod (the paths of the music it carries, when it has any).
 static Dictionary music(const String& id);
 // The first theme a mod carries, as a file.
 static String theme_file(const String& id);
 // value: bool (checkbox), int (the option of a select), float (number, range) or String (text).
 static void set_setting(const String& id,const String& control,const Variant& value);
 // "Create a Guy": {name, description, hp, damage, width, height, speed_min, speed_max, movement, attack, interval,
 // speed, size, sprite (PNG bytes), projectile (PNG bytes)}. Returns {ok, id, message}.
 static Dictionary create(const Ref<GuyProfile>& profile,const Dictionary& draft);
 // The installed Guy pack (Mods/<pack> beside the game, or the folder in GUY_FIGHTS_PACKS): {id, name, folder, info: its "pack" section}; empty without one.
 static Dictionary pack();
};
