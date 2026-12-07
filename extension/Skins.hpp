// Skins (the C++ game's Skins.cpp): extra pictures for a Guy, chosen in Customize Guy. A skin dresses every copy of that
// Guy. The player's skins are listed in skins-v1.txt; their PNG files and .pak are kept in <profile folder>/skins.
#pragma once
#include "Menu.hpp"
#include <godot_cpp/variant/packed_string_array.hpp>
using namespace godot;

class GuySkins : public RefCounted {
 GDCLASS(GuySkins,RefCounted)
protected:
 static void _bind_methods();
public:
 // Puts every chosen skin on (after the profile is opened or a choice changes).
 static void apply(const Ref<GuyProfile>& profile);
 // {names: the Guy's skins, selected: -1 for the default pictures}.
 static Dictionary info(const Ref<GuyProfile>& profile,int guy);
 // 0 the default skin, 1.. that skin; one past the last removes the chosen skin.
 static void choose(const Ref<GuyProfile>& profile,int guy,int value);
 // PNG pictures (packed into a .pak) or one skin .pak. Returns what happened.
 static String add(const Ref<GuyProfile>& profile,int guy,const PackedStringArray& files);
 // The chosen skin as a .pak. Returns what happened.
 static String export_to(const Ref<GuyProfile>& profile,int guy,const String& file);
 static String export_name(const Ref<GuyProfile>& profile,int guy);
 // After the C++ game's files were copied from `from`: points the skins at the copies in the profile folder.
 static void localize(const Ref<GuyProfile>& profile,const String& from);
};
