// Settings actions of the C++ game that need the game's own readers: the Guy List (which Guys the pickers show, and in
// what order), progress saves (Assets/UI/SavesIO.cpp) and custom themes (Assets/UI/CustomTheme.cpp).
#pragma once
#include "Menu.hpp"
using namespace godot;

// The portable progress save as the menus and the cloud use it (SavesIO.cpp). applying returns what happened.
std::string gfProgressJson(GuyProfile& profile);
std::string gfApplyProgress(GuyProfile& profile,const std::string& bytes);

class GuyExtras : public RefCounted {
 GDCLASS(GuyExtras,RefCounted)
protected:
 static void _bind_methods();
public:
 // The Guys in the player's order.
 static PackedInt32Array guy_list(const Ref<GuyProfile>& profile,bool include_hidden);
 static bool guy_hidden(const Ref<GuyProfile>& profile,int id);
 static void toggle_hidden(const Ref<GuyProfile>& profile,int id);
 static void move_guy(const Ref<GuyProfile>& profile,int id,int direction);
 static void reset_guy_list(const Ref<GuyProfile>& profile);
 // "" or what went wrong.
 static String export_progress(const Ref<GuyProfile>& profile,const String& file);
 // {ok, message}: whether the file is a progress save. Nothing changes.
 static Dictionary check_progress(const String& file);
 // Replaces the settings, Challenge progress, match speed and records with the save's. Returns {ok, message}.
 static Dictionary import_progress(const Ref<GuyProfile>& profile,const String& file);
 // The loaded custom theme as a palette (see GuyData.themes) with its "name", or {}.
 static Dictionary theme(const Ref<GuyProfile>& profile);
 static Dictionary load_theme(const Ref<GuyProfile>& profile,const String& file);   // {ok, message}
 static String remove_theme(const Ref<GuyProfile>& profile);                        // what happened
 // The player's own Sudden Death sound, copied beside the preferences: its file, or "".
 static String sudden_sound(const Ref<GuyProfile>& profile);
 static Dictionary set_sudden_sound(const Ref<GuyProfile>& profile,const String& file);   // {ok, message}
 static String clear_sudden_sound(const Ref<GuyProfile>& profile);                        // what happened
 static String save_theme_example(const String& file);                              // "" or what went wrong
};
