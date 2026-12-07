// The Challenges for the menus (Assets/UI/Challenges.cpp of the C++ game): the list, a Challenge's card, the records,
// and what a finished attempt means. The rules and every number come from Shared/Challenges.
#pragma once
#include "Fight.hpp"
#include "Challenges/Describe.hpp"
using namespace godot;

namespace gfchallenge {
// The records as the C++ game holds them: Normal from the settings file, the other tiers from their own file.
gf::challenge::Progress progressOf(GuyProfile& profile);
// Puts a changed set of records back where each part is saved.
void keep(GuyProfile& profile,const gf::challenge::Progress& progress);
}

class GuyChallenges : public RefCounted {
 GDCLASS(GuyChallenges,RefCounted)
protected:
 static void _bind_methods();
public:
 // In list order: measured difficulty, then name.
 static Array list(const Ref<GuyProfile>& profile);
 static Dictionary info(const Ref<GuyProfile>& profile,const String& id,int tier);
 static int selected_tier(const Ref<GuyProfile>& profile);
 static void set_tier(const Ref<GuyProfile>& profile,int tier);
 // The next Challenge in the list not yet cleared on this tier, else simply the next one.
 static String next(const Ref<GuyProfile>& profile,const String& id,int tier);
};
