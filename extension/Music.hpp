// The Music Player: the game's own player, library and place-bound music (Audio/MusicPlayer, MusicLibrary, ThemeMusic),
// with Godot doing the sound output. The library is <profile folder>/music-library-v1.txt, as in the C++ game: track
// details and file paths only, never audio.
#pragma once
#include "Menu.hpp"
#include "Audio/MusicPlayer.hpp"
#include "Audio/ThemeMusic.hpp"
#include <godot_cpp/classes/audio_stream.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <filesystem>
#include <memory>
using namespace godot;

class GuyMusic : public RefCounted {
 GDCLASS(GuyMusic,RefCounted)
 Ref<GuyProfile> profile;std::filesystem::path file;
 std::unique_ptr<gf::music::Backend> backend;std::unique_ptr<gf::music::Player> player;std::unique_ptr<gf::music::ThemeMusic> theme;
 bool menu_allowed{},was_active{},was_paused{},was_finished{};double since_sync{},since_save{};
 double volume_of(const char* setting)const;
protected:
 static void _bind_methods();
public:
 ~GuyMusic();
 // A sound file of the player's as a stream (OGG, MP3, WAV or FLAC); null when it cannot be read.
 static Ref<AudioStream> load_stream(const String& file);
 // host: the node the sound players are put under. tracks: {default: {path, title, artist, duration}, room, menu, fight,
 // guitar: paths}.
 void open(const Ref<GuyProfile>& profile,Node* host,const Dictionary& tracks);
 void close();
 void save(bool force);
 // One frame (Application.cpp, tickMusic). now: {battle (a match is on screen), counting (its countdown holds the music
 // back), paused, finished, from_pause (the Music Player was opened from the pause card), pack_theme, guitar (Guitar Guy
 // is in the fight), guitar_clock}.
 void tick(double delta,const Dictionary& now);
 // What the compact player shows: {caption, label, artist, position, duration, playing, volume}, and the place whose own
 // music is open (theme: 0 none, 1 room, 2 menu, 3 fight, 4 Guitar Guy's song).
 Dictionary now_playing()const;
 // Everything the Music Player screen shows. shown: the playlist whose songs are listed ("" for the active one).
 Dictionary info(const String& shown)const;
 // The imported tracks, filtered and ordered: sort 0 title, 1 artist, 2 duration, 3 recently added.
 Array tracks(const String& search,int sort)const;
 // The player's own actions (MusicScreen.cpp, musicAction). Returns the id of a playlist it made, else "".
 String act(const String& action,const Variant& a,const Variant& b);
 // Reads each file's details and adds it to the library. Returns how many were added.
 int import_files(const PackedStringArray& files);
 // A mod's menu and fight music joins the library; `music` is GuyMods.music(id).
 void add_mod(const Dictionary& music);
 void remove_under(const String& folder);
};
