// Achievements and play statistics (Shared/Achievements), kept in the profile: what a match adds to them
// (Frontend::trackAchievements of the C++ game) and what the Stats screen shows.
#pragma once
#include "Challenges.hpp"
#include <chrono>
using namespace godot;

// What has been recorded of one match so far.
struct MatchTracker {
 bool started{},finished{},sudden{},human{};int firstTeam{-1};
};
void trackMatch(const gf::Simulation& w,GuyProfile& profile,MatchTracker& tracker);

class GuyStats : public RefCounted {
 GDCLASS(GuyStats,RefCounted)
protected:
 static void _bind_methods();
public:
 // The numbers, the achievements (a secret one only once unlocked) and the Challenges completed.
 static Dictionary info(const Ref<GuyProfile>& profile);
 // Things that are not matches: "tree", "egg", "pack", "groovy".
 static void event(const Ref<GuyProfile>& profile,const String& name);
};
