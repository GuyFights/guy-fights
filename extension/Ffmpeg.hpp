// Video import (FfmpegSetup.cpp): which ffmpeg the Music Player's video import uses. The game does not download it; the
// player puts ffmpeg.exe in an "ffmpeg" folder beside the game (or has it on the PATH).
#pragma once
#include "Menu.hpp"
#include "Audio/Ffmpeg.hpp"
using namespace godot;

class GuyFfmpeg : public RefCounted {
 GDCLASS(GuyFfmpeg,RefCounted)
protected:
 static void _bind_methods();
public:
 // {tool, found, mine (a copy in the data folder, as an older version downloaded)}.
 Dictionary status(const Ref<GuyProfile>& profile)const;
 String remove(const Ref<GuyProfile>& profile);
};
