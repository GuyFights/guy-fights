// The layout creator and the player's layout files: the game's own editor model and store (Areas/LayoutEditor), for the
// menus. The layouts live in <profile folder>/layouts, one file each, as in the C++ game.
#pragma once
#include "Fight.hpp"
#include "Areas/LayoutEditor.hpp"
#include <optional>
using namespace godot;

class GuyCreator : public RefCounted {
 GDCLASS(GuyCreator,RefCounted)
protected:
 static void _bind_methods();
public:
 Ref<GuyProfile> profile;std::optional<gf::layout::Editor> editor;
 // how: 0 a new empty layout, 1 the player's own layout `id`, 2 a copy of layout `id` that is not saved yet.
 bool open(const Ref<GuyProfile>& profile,const String& id,int how);
 // The layout as a preview needs it, with {name, wind, dirty, saved_id, problems, can_undo, can_redo, valid, zone_colors}.
 Dictionary info()const;
 void begin_stroke();void end_stroke();
 // tool: 0 wall, 1 erase wall, 2 zone, 3 erase zone, 4 spawn, 5 remove spawn, 6 Henchman spawn, 7 remove Henchman spawn.
 void paint(int x,int y,int tool,int zone,int team,int slot);
 void undo();void redo();void clear_tiles();void mirror(bool horizontal);void resize(int width,int height);void rename(const String& name);void turn_wind();
 // Each returns {ok, id, message}; the message is what the creator shows.
 Dictionary save();
 Dictionary duplicate();
 bool remove();
 Dictionary export_to(const String& file);
 // The same for the layout lists. import_file adds the file to the player's layouts.
 static Dictionary import_file(const Ref<GuyProfile>& profile,const String& file);
 static Dictionary export_layout(const Ref<GuyProfile>& profile,const String& id,const String& file);
 static Dictionary duplicate_layout(const Ref<GuyProfile>& profile,const String& id);
 static bool remove_layout(const Ref<GuyProfile>& profile,const String& id);
};
