#include "Music.hpp"
#include "Common.hpp"
#include "Audio/Decode.hpp"
#include <godot_cpp/classes/audio_server.hpp>
#include <godot_cpp/classes/os.hpp>
#include "Audio/Ffmpeg.hpp"
#include <functional>
#include <godot_cpp/classes/audio_stream_mp3.hpp>
#include <godot_cpp/classes/audio_stream_ogg_vorbis.hpp>
#include <godot_cpp/classes/audio_stream_player.hpp>
#include <godot_cpp/classes/audio_stream_wav.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>
using gfbridge::text;
using gfbridge::path;
namespace {
namespace fs=std::filesystem;
namespace music=gf::music;
std::string utf8(const fs::path& p){const auto u=p.u8string();return std::string(reinterpret_cast<const char*>(u.data()),u.size());}
// One playing track: a Godot player of its own under the host node. Paused is stopped with the place remembered.
class GodotVoice final:public music::Voice {
 uint64_t id_{};double length_{},at_{};bool paused_{true};
 AudioStreamPlayer* node()const{return Object::cast_to<AudioStreamPlayer>(ObjectDB::get_instance(id_));}
public:
 GodotVoice(Node* host,const Ref<AudioStream>& stream,double length):length_(length){auto* n=memnew(AudioStreamPlayer);n->set_stream(stream);host->add_child(n);id_=n->get_instance_id();}
 ~GodotVoice()override{if(auto* n=node()){n->stop();n->queue_free();}}
 double duration()const override{return length_;}
 double position()const override{
  if(paused_)return at_;auto* n=node();if(!n||!n->is_playing())return length_;
  return std::clamp(double(n->get_playback_position())+AudioServer::get_singleton()->get_time_since_last_mix(),0.0,std::max(0.0,length_));}
 void seek(double seconds)override{at_=std::clamp(seconds,0.0,std::max(0.0,length_));if(!paused_)if(auto* n=node())n->play(float(at_));}
 void play()override{paused_=false;if(auto* n=node();n&&n->is_inside_tree())n->play(float(at_));}
 void pause()override{if(paused_)return;at_=position();paused_=true;if(auto* n=node())n->stop();}
 bool paused()const override{return paused_;}
 bool ended()const override{if(paused_)return false;auto* n=node();return !n||!n->is_playing();}
 void setVolume(float volume)override{if(auto* n=node())n->set_volume_db(volume<=.0001f?-80.f:20.f*std::log10(volume));}
};
// FLAC and WAV are decoded by the game's own decoder; Godot streams OGG and MP3 itself.
Ref<AudioStream> decoded(const fs::path& file,std::string& error){
 auto source=gf::audio::open(file,&error);if(!source)return {};const auto info=source->info();if(info.channels<1||info.frames==0||info.frames>std::uint64_t(info.sampleRate)*1800)return {};
 const int keep=std::min(info.channels,2);PackedByteArray data;data.resize(int64_t(info.frames)*keep*2);std::vector<std::int16_t> chunk(std::size_t(4096)*std::size_t(info.channels));std::size_t done=0;
 while(done<info.frames){const auto n=source->read(chunk.data(),std::min<std::size_t>(4096,std::size_t(info.frames)-done));if(!n)break;auto* out=reinterpret_cast<std::int16_t*>(data.ptrw())+done*std::size_t(keep);for(std::size_t f=0;f<n;++f)for(int c=0;c<keep;++c)out[f*std::size_t(keep)+std::size_t(c)]=chunk[f*std::size_t(info.channels)+std::size_t(c)];done+=n;}
 data.resize(int64_t(done)*keep*2);Ref<AudioStreamWAV> wav;wav.instantiate();wav->set_format(AudioStreamWAV::FORMAT_16_BITS);wav->set_mix_rate(info.sampleRate);wav->set_stereo(keep==2);wav->set_data(data);return wav;}
Ref<AudioStream> fileStream(const std::string& at,std::string& error){
 Ref<AudioStream> stream;const fs::path file=fs::u8path(at);std::ifstream in(file,std::ios::binary);char head[4]{};in.read(head,4);
 if(in.gcount()==4){const String name=text(at);
  if(std::memcmp(head,"OggS",4)==0)stream=AudioStreamOggVorbis::load_from_file(name);
  else if(std::memcmp(head,"ID3",3)==0||(static_cast<unsigned char>(head[0])==0xff&&(static_cast<unsigned char>(head[1])&0xe0)==0xe0))stream=AudioStreamMP3::load_from_file(name);
  else stream=decoded(file,error);}
 return stream;}
class GodotBackend final:public music::Backend {
 uint64_t host_{};
public:
 explicit GodotBackend(Node* host):host_(host->get_instance_id()){}
 std::unique_ptr<music::Voice> open(const music::Track& track,std::string& error)override{
  auto* host=Object::cast_to<Node>(ObjectDB::get_instance(host_));if(!host){error="No sound device is available.";return nullptr;}
  if(track.path.empty()){error="Choose this local file again to restore playback.";return nullptr;}
  Ref<AudioStream> stream;
  if(track.path.rfind("res://",0)==0){const String at=text(track.path);if(ResourceLoader::get_singleton()->exists(at))stream=ResourceLoader::get_singleton()->load(at);}
  else stream=fileStream(track.path,error);
  const double length=stream.is_valid()?stream->get_length():0;
  if(stream.is_null()||length<=0){if(error.empty())error="Could not play this local file.";return nullptr;}
  return std::make_unique<GodotVoice>(host,stream,length);}
};
// A file's details for the library (Application.cpp, inspectTrack).
std::optional<music::Track> inspect(const fs::path& file,std::string& error){
 auto source=gf::audio::open(file,&error);if(!source)return std::nullopt;
 music::Track track;track.name=utf8(file.filename());track.path=utf8(file);std::error_code ec;track.size=double(fs::file_size(file,ec));
 const auto written=fs::last_write_time(file,ec);track.lastModified=ec?0:double(std::chrono::duration_cast<std::chrono::milliseconds>(written.time_since_epoch()).count());
 track.duration=source->info().seconds();std::string ext=utf8(file.extension());if(!ext.empty())ext.erase(ext.begin());std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return char(std::toupper(c));});track.type=ext;
 std::ifstream in(file,std::ios::binary);std::string head(262144,' ');in.read(head.data(),std::streamsize(head.size()));head.resize(std::size_t(in.gcount()));const auto tags=gf::audio::readTags(head);
 track.title=tags.title.empty()?utf8(file.stem()):tags.title;track.artist=tags.artist;track.album=tags.album;
 track.added=double(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count());return track;}
// An MP4 or WebM's sound as a WAV in the profile folder, made by ffmpeg on this computer (Frontend::convertVideo).
fs::path convertVideo(const fs::path& data,const fs::path& file,std::string& error){
 if(data.empty()){error="There is no folder to keep the sound in.";return {};}
 const auto folder=data/"music-converted";std::error_code ec;fs::create_directories(folder,ec);
 const auto stamp=std::to_string(std::hash<std::string>{}(utf8(file))%1000000007ull);const auto out=folder/fs::u8path(utf8(file.stem())+"-"+stamp+".wav");
 if(fs::exists(out,ec))return out;
 const auto game=fs::u8path(gfbridge::text(OS::get_singleton()->get_executable_path())).parent_path();const std::string tool=gf::ffmpeg::locate(data,game);
 PackedStringArray args;for(const std::string& a:{std::string("-y"),std::string("-v"),std::string("error"),std::string("-i"),utf8(file),std::string("-vn"),std::string("-ac"),std::string("2"),std::string("-ar"),std::string("44100"),utf8(out)})args.push_back(gfbridge::text(a));
 const int code=OS::get_singleton()->execute(gfbridge::text(tool),args);
 if(code<0){error="Video import needs ffmpeg. Open Music Player > Options > Video import and choose Download ffmpeg, or choose an audio file.";return {};}
 if(code!=0||!fs::exists(out,ec)){fs::remove(out,ec);error="This video has no audio ffmpeg could read.";return {};}return out;}
std::string label(const music::Player& player,const music::Track* track){
 if(!track)return "No track selected";return track->title.empty()?track->name:track->title;}
bool builtInList(const std::string& id){return id==music::defaultPlaylistId||id==music::fightPlaylistId;}
std::string lower(std::string s){std::transform(s.begin(),s.end(),s.begin(),[](unsigned char c){return char(std::tolower(c));});return s;}
}
Ref<AudioStream> GuyMusic::load_stream(const String& file){std::string error;return fileStream(text(file),error);}
void GuyMusic::_bind_methods(){
 ClassDB::bind_static_method("GuyMusic",D_METHOD("load_stream","file"),&GuyMusic::load_stream);
 ClassDB::bind_method(D_METHOD("open","profile","host","tracks"),&GuyMusic::open);ClassDB::bind_method(D_METHOD("close"),&GuyMusic::close);ClassDB::bind_method(D_METHOD("save","force"),&GuyMusic::save);
 ClassDB::bind_method(D_METHOD("tick","delta","now"),&GuyMusic::tick);ClassDB::bind_method(D_METHOD("now_playing"),&GuyMusic::now_playing);ClassDB::bind_method(D_METHOD("info","shown"),&GuyMusic::info);ClassDB::bind_method(D_METHOD("tracks","search","sort"),&GuyMusic::tracks);
 ClassDB::bind_method(D_METHOD("act","action","a","b"),&GuyMusic::act,DEFVAL(Variant()),DEFVAL(Variant()));ClassDB::bind_method(D_METHOD("import_files","files"),&GuyMusic::import_files);ClassDB::bind_method(D_METHOD("add_mod","music"),&GuyMusic::add_mod);ClassDB::bind_method(D_METHOD("remove_under","folder"),&GuyMusic::remove_under);}
GuyMusic::~GuyMusic(){close();}
double GuyMusic::volume_of(const char* setting)const{return profile.is_null()?1.0:profile->ui().preferences.get(setting)/100.0;}
// Application.cpp, startMusic.
void GuyMusic::open(const Ref<GuyProfile>& given,Node* host,const Dictionary& tracks){
 close();profile=given;if(profile.is_null()||!host)return;
 try{
  file=profile->folder.is_empty()?fs::path():path(profile->folder)/"music-library-v1.txt";music::State state;
  if(!file.empty()){std::ifstream in(file,std::ios::binary);if(in){const std::string content((std::istreambuf_iterator<char>(in)),{});if(auto parsed=music::parse(content))state=*parsed;}}
  // 1.0.0 ships no default menu track: an older library that still lists it is cleaned up (MusicLibrary.hpp).
  state=music::freshLaunch(music::withoutDefaultMenu(std::move(state)));
  backend=std::make_unique<GodotBackend>(host);
  music::Hooks hooks;hooks.menuAllowed=[this]{return menu_allowed;};hooks.master=[this]{return volume_of("masterVolumeInput");};hooks.music=[this]{return volume_of("musicVolumeInput");};
  player=std::make_unique<music::Player>(music::Library(std::move(state)),*backend,hooks,false);
  theme=std::make_unique<music::ThemeMusic>(*backend,[this]{return volume_of("masterVolumeInput");},[this]{return volume_of("musicVolumeInput");});
  const std::pair<music::Place,const char*> places[]={{music::Place::Room,"room"},{music::Place::Menu,"menu"},{music::Place::Fight,"fight"},{music::Place::Guitar,"guitar"}};
  for(const auto& [place,use]:places){const String at=tracks.get(use,"");if(!at.is_empty())theme->setFile(place,fs::path(text(at)));}
 }catch(const std::exception&){theme.reset();player.reset();backend.reset();}}
void GuyMusic::close(){save(true);theme.reset();player.reset();backend.reset();was_active=was_paused=was_finished=false;since_sync=since_save=0;menu_allowed=false;}
void GuyMusic::save(bool force){
 if(!player||file.empty())return;const bool dirty=player->takeDirty();if(!dirty&&!force)return;
 try{std::ofstream out(file,std::ios::binary|std::ios::trunc);if(out)out<<music::serialize(player->library().state());}catch(const std::exception&){}}
void GuyMusic::tick(double delta,const Dictionary& now){
 if(!player||profile.is_null())return;const double dt=std::clamp(delta,0.0,.25);auto& prefs=profile->ui().preferences;
 const bool battle=now.get("battle",false),counting=bool(now.get("counting",false))&&prefs.flag("musicAfterCountdown"),paused_screen=now.get("paused",false),finished=now.get("finished",false),from_pause=now.get("from_pause",false),pack_theme=now.get("pack_theme",false),secret=now.get("secret",false),video=now.get("video",false);
 menu_allowed=prefs.flag("menuMusicEnabled")&&!battle&&!from_pause&&!pack_theme&&!secret&&!video;
 player->update(dt);
 const bool active=battle&&!counting,paused=battle&&paused_screen;
 if(active&&!was_active)player->gameEvent("start");
 if(active){if(paused&&!was_paused)player->gameEvent("pause");if(!paused&&was_paused)player->gameEvent("resume");if(finished&&!was_finished)player->gameEvent("finish");}
 if(!active&&was_active)player->gameEvent("reset");
 was_active=active;was_paused=paused;was_finished=finished;
 // A Guy pack theme's own music, and Guitar Guy's song.
 using music::Place;Place want=Place::None;bool held=false;const bool guitar=active&&bool(now.get("guitar",false));player->referenceChanged(guitar);
 if(secret)want=Place::Room;else if(pack_theme){if(battle&&!counting){if(prefs.flag("fightMusicEnabled")&&player->themeFightOpen()&&!player->playing()){want=Place::Fight;held=paused;}}else if(prefs.flag("menuMusicEnabled")&&player->themeMenuOpen())want=Place::Menu;}
 if(guitar){want=Place::Guitar;held=paused;}
 theme->update(want,held,double(now.get("guitar_clock",0.0))+std::clamp(prefs.get("guitarSongOffset"),-300.0,300.0)/1000.0);
 since_sync+=dt;if(since_sync>.25){since_sync=0;if(!player->inFight())player->syncMenu();}
 since_save+=dt;if(since_save>1){since_save=0;save(false);}}
Dictionary GuyMusic::now_playing()const{
 Dictionary d;if(!player)return d;const auto* track=player->currentTrack();std::string caption=label(*player,track);if(track&&!track->artist.empty()&&track->id!=music::defaultMenuId)caption+=" \xe2\x80\x94 "+track->artist;
 d["caption"]=text(caption);d["label"]=text(label(*player,track));d["artist"]=track&&track->id!=music::defaultMenuId?text(track->artist):String();d["position"]=player->position();d["duration"]=player->duration();d["playing"]=player->playing();d["volume"]=player->library().state().settings.volume;d["theme"]=theme?int(theme->current()):0;return d;}
Dictionary GuyMusic::info(const String& shownId)const{
 Dictionary d=now_playing();if(!player)return d;const auto& lib=player->library();const auto& s=lib.state().settings;
 d["message"]=text(player->message());d["shuffle"]=s.shuffle;d["muted"]=s.muted;d["repeat"]=int(s.repeat);d["fade"]=s.fade;d["crossfade"]=s.crossfade;d["fight_mode"]=int(s.fightMode);d["pause_game"]=s.pauseWithGame;d["stop_match"]=s.stopAfterMatch;d["continue"]=s.continueBetweenMatches;d["fight_view"]=lib.fightView();
 std::string shown=text(shownId),active;bool found=false;for(const auto& list:lib.state().playlists)if(list.id==shown)found=true;if(!found)shown=lib.active().id;d["shown"]=text(shown);
 for(const auto& list:lib.state().playlists)if(list.id==lib.playingSlot().activePlaylist)active=list.name;d["playing_playlist"]=text(active);
 Array lists;for(const auto& list:lib.state().playlists){Dictionary item;item["id"]=text(list.id);item["name"]=text(list.name);item["count"]=int(list.tracks.size());item["built_in"]=builtInList(list.id);
  if(list.id==shown){PackedStringArray songs;for(std::size_t i=0;i<list.tracks.size()&&i<1000;++i)songs.push_back(text(label(*player,lib.find(list.tracks[i]))));item["songs"]=songs;}lists.push_back(item);}d["playlists"]=lists;
 PackedStringArray queue;for(const auto& id:lib.viewSlot().queue)queue.push_back(text(label(*player,lib.find(id))));d["queue"]=queue;d["library"]=int(lib.state().tracks.size());return d;}
Array GuyMusic::tracks(const String& search,int sort)const{
 Array out;if(!player)return out;const auto& state=player->library().state();const std::string needle=lower(text(search));std::vector<const music::Track*> list;
 for(const auto& t:state.tracks){if(!needle.empty()&&lower(t.name+"\n"+t.title+"\n"+t.artist+"\n"+t.album).find(needle)==std::string::npos)continue;list.push_back(&t);}
 std::stable_sort(list.begin(),list.end(),[&](const music::Track* a,const music::Track* b){if(sort==2)return a->duration<b->duration;if(sort==3)return a->added>b->added;return lower(sort==1?a->artist:a->title)<lower(sort==1?b->artist:b->title);});
 for(const auto* t:list){if(out.size()>=3000)break;const bool own=t->id==music::defaultMenuId;bool ready=own;if(!ready&&!t->path.empty()){std::error_code ec;ready=fs::exists(fs::u8path(t->path),ec);}
  Dictionary item;item["id"]=text(t->id);item["label"]=text(label(*player,t));item["artist"]=own?String():text(t->artist);item["duration"]=t->duration;item["ready"]=ready;item["built_in"]=own;out.push_back(item);}
 return out;}
String GuyMusic::act(const String& actionName,const Variant& a,const Variant& b){
 if(!player)return String();auto& p=*player;auto& lib=p.library();const std::string action=text(actionName);
 const auto word=[](const Variant& v){return v.get_type()==Variant::STRING?text(String(v)):std::string();};const auto number=[](const Variant& v){return v.get_type()==Variant::NIL||v.get_type()==Variant::STRING?0.0:double(v);};
 const auto touched=[&]{p.touch();};
 if(action=="previous")p.previous();else if(action=="toggle")p.toggle();else if(action=="next")p.next();else if(action=="stop")p.stop();
 else if(action=="seek"){if(p.duration()>0)p.seek(std::clamp(number(a),0.0,1.0)*p.duration());}
 else if(action=="setting")p.setSetting(word(a),number(b));
 else if(action=="view")p.viewChanged(number(a)!=0);
 else if(action=="play")p.playId(word(a));
 else if(action=="queue"){lib.enqueue(word(a),number(b)!=0);touched();}
 else if(action=="add"){lib.addToPlaylist(word(a),word(b));touched();}
 else if(action=="remove")p.remove(word(a));
 else if(action=="play_playlist"){const std::string id=word(a);for(const auto& list:lib.state().playlists)if(list.id==id){const auto songs=list.tracks;p.selectPlaylist(id);if(!songs.empty())p.playId(songs.front());break;}}
 else if(action=="queue_playlist"){for(const auto& list:lib.state().playlists)if(list.id==word(a))for(const auto& t:list.tracks)lib.enqueue(t);touched();}
 else if(action=="create"){const auto* made=lib.createPlaylist(word(a).empty()?"New playlist":word(a));const String id=made?text(made->id):String();touched();return id;}
 else if(action=="rename"){if(!word(b).empty())lib.renamePlaylist(word(a),word(b));touched();}
 else if(action=="duplicate"){const auto* made=lib.duplicatePlaylist(word(a));const String id=made?text(made->id):String();touched();return id;}
 else if(action=="delete"){if(!builtInList(word(a))){lib.deletePlaylist(word(a));touched();}}
 else if(action=="reorder"){lib.reorder(word(a),int(number(b))/2,int(number(b))%2?1:-1);touched();}
 else if(action=="remove_from"){lib.removeFromPlaylist(int(number(b)),word(a));touched();}
 else if(action=="remove_queued"){lib.removeQueued(int(number(a)));touched();}
 else if(action=="clear_queue"){lib.clearQueue();touched();}
 else if(action=="reset")p.resetDefaultPlaylists();
 return String();}
// Frontend::importMusic (MusicScreen.cpp). Video files are not converted by this version.
int GuyMusic::import_files(const PackedStringArray& files){
 if(!player)return 0;auto& p=*player;int imported=0;std::string last;p.prepareImport();
 for(int i=0;i<files.size();++i){const fs::path from=path(files[i]);std::string error;
  try{fs::path source=from;std::string ext=utf8(from.extension());for(auto& c:ext)c=char(std::tolower(static_cast<unsigned char>(c)));
   if(ext==".mp4"||ext==".m4v"||ext==".webm"){source=convertVideo(file.empty()?fs::path():file.parent_path(),from,error);if(source.empty()){last=utf8(from.filename())+": "+error;continue;}}
   auto track=inspect(source,error);if(track&&source!=from){track->name=utf8(from.filename());track->title=utf8(from.stem());track->type="VIDEO";}
   if(!track){last=utf8(from.filename())+": "+(error.empty()?"Could not read this file.":error);continue;}if(p.library().addTrack(*track))++imported;}
  catch(const std::exception& e){last=utf8(from.filename())+": "+e.what();}}
 p.finishImport(imported,last);return imported;}
// Frontend::addModMusic and removeModMusic (ModsScreen.cpp).
void GuyMusic::add_mod(const Dictionary& d){
 if(!player)return;auto& lib=player->library();const bool wasFight=lib.fightView();const std::string name=text(String(d.get("name","")));
 for(const char* slot:{"menu","fight"}){const String at=d.get(slot,"");if(at.is_empty())continue;std::string error;try{auto track=inspect(path(at),error);if(!track)continue;track->title=name+" ("+std::string(slot)+" music)";track->artist=name;lib.setView(std::string(slot)=="fight");lib.addTrack(*track);}catch(const std::exception&){}}
 lib.setView(wasFight);player->touch();}
void GuyMusic::remove_under(const String& folder){
 if(!player||folder.is_empty())return;const std::string base=utf8(path(folder));std::vector<std::string> doomed;for(const auto& t:player->library().state().tracks)if(!t.path.empty()&&t.path.rfind(base,0)==0)doomed.push_back(t.id);for(const auto& id:doomed)player->remove(id);}
