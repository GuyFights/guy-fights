// The short video of the achievements easter egg, decoded by the game's own decoder (UI/EasterVideo): Media Foundation
// on Windows. Elsewhere there is no decoder yet and open() returns false, as in the C++ game.
#pragma once
#include "UI/EasterVideo.hpp"
#include <godot_cpp/classes/audio_stream_wav.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <memory>
using namespace godot;

class GuyVideo : public RefCounted {
 GDCLASS(GuyVideo,RefCounted)
 std::unique_ptr<gf::video::Clip> clip;const std::uint8_t* shown{};
protected:
 static void _bind_methods();
public:
 bool open(const String& file);
 // Moves to `seconds` into the clip. {playing, frame: the newest picture (null before the first)}.
 Dictionary advance(double seconds);
 // The whole sound track (null without sound).
 Ref<AudioStreamWAV> audio()const;
};
