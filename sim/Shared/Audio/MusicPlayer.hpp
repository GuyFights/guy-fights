#pragma once
#include "Audio/MusicLibrary.hpp"
#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <vector>
// The Music Player controller, ported from music-player.js (0.7.1): one engine for the built-in menu track and personal files,
// with fades, crossfades, a menu context and a fight context, and the game events (start, pause, resume, finish, reset).
// Sound output is behind Backend/Voice so the behaviour is testable without a sound device.
namespace gf::music {
class Voice {
 public:virtual ~Voice()=default;
 virtual double duration()const=0;virtual double position()const=0;virtual void seek(double seconds)=0;
 virtual void play()=0;virtual void pause()=0;virtual bool paused()const=0;virtual bool ended()const=0;virtual void setVolume(float volume)=0;
};
class Backend {
 public:virtual ~Backend()=default;
 // Opens the track's file. Returns null and fills `error` when it cannot be played.
 virtual std::unique_ptr<Voice> open(const Track& track,std::string& error)=0;
};
struct Hooks {
 std::function<bool()> menuAllowed;           // the built-in menu music may play on this screen
 std::function<double()> master,music;        // Master Volume and Music volume from General Settings
 std::function<void()> changed;               // something worth saving changed
};
class Player {
 struct Node {std::unique_ptr<Voice> voice;std::string id;double gain{};double from{},to{},left{},total{};std::function<void()> done;bool ramping{},dead{};};
 Library lib_;Backend& backend_;Hooks hooks_;std::vector<std::unique_ptr<Node>> nodes_;Node* media_{};
 bool suppressed_{},resumeAfterReference_{},pausedByGame_{},nearEnd_{},menuManaged_{},menuAutoplayBlocked_{},manualPlayback_{},inFight_{},menuResume_{},sharedFight_{},defaultMenu_{};
 bool returnResume_{},failed_{};double returnTimer_{-1},sinceSave_{};std::string message_;bool dirty_{};
 static bool builtInTheme(const std::string&){return false;}
 bool builtIn(const std::string& id)const{return defaultMenu_&&id==defaultMenuId;}
 const Settings& s()const{return lib_.state().settings;}
 void changed(){dirty_=true;if(hooks_.changed)hooks_.changed();}
 void say(std::string m){message_=std::move(m);}
 double mix()const{const double master=hooks_.master?hooks_.master():1,music=hooks_.music?hooks_.music():1;return s().muted?0:std::clamp(master*music*s().volume,0.0,1.0);}
 void volumes(){for(auto& n:nodes_)if(!n->dead&&n->voice)n->voice->setVolume(float(std::clamp(n->gain*mix(),0.0,1.0)));}
 void dispose(Node* n){if(!n||n->dead)return;n->dead=true;if(n->voice)n->voice->pause();if(media_==n)media_=nullptr;}
 Node* find(Voice* v){for(auto& n:nodes_)if(n->voice.get()==v)return n.get();return nullptr;}
 void ramp(Node* n,double gain,double seconds,std::function<void()> done={}){if(!n)return;n->ramping=false;n->done=nullptr;if(!(seconds>0)){n->gain=gain;volumes();if(done)done();return;}n->from=n->gain;n->to=gain;n->left=n->total=seconds;n->done=std::move(done);n->ramping=true;}
 bool defaultMenuChoice()const{return defaultMenu_&&!manualPlayback_&&!lib_.fightContext()&&lib_.playingSlot().activePlaylist==defaultPlaylistId&&(lib_.state().menu.current.empty()||builtIn(lib_.state().menu.current));}
 void alignContext(){if(lib_.fightContext()!=lib_.fightView()){menuManaged_=false;pause(true);lib_.setContext(lib_.fightView());}}
 bool fightEnabled()const{return s().enabled&&s().fightMode==FightMode::Playlist;}
 bool mediaPlaying()const{return media_&&media_->voice&&!media_->voice->paused();}
 void committed(double position=0,bool crossfade=false);
 void endFight();
 public:
 Player(Library library,Backend& backend,Hooks hooks,bool hasDefaultMenu):lib_(std::move(library)),backend_(backend),hooks_(std::move(hooks)),defaultMenu_(hasDefaultMenu){}
 Library& library(){return lib_;}const Library& library()const{return lib_;}
 const std::string& message()const{return message_;}bool takeDirty(){const bool d=dirty_;dirty_=false;return d;}
 bool playing()const{return mediaPlaying();}bool inFight()const{return inFight_;}bool defaultMenuIsAvailable()const{return defaultMenu_;}
 // The built-in choice is selected for menus or fights, so a theme may supply its own tracks (a Guy pack's theme: its menu and fight music).
 bool themeMenuOpen()const{if(!defaultMenu_)return !manualPlayback_&&lib_.state().menu.current.empty();return s().enabled&&!manualPlayback_&&lib_.state().menu.activePlaylist==defaultPlaylistId&&(lib_.state().menu.current.empty()||builtIn(lib_.state().menu.current));}
 bool themeFightOpen()const{if(!defaultMenu_)return lib_.state().fight.current.empty();return s().enabled&&(lib_.state().fight.activePlaylist.empty()||lib_.state().fight.activePlaylist==defaultPlaylistId)&&(lib_.state().fight.current.empty()||builtIn(lib_.state().fight.current));}
 const Track* currentTrack()const{return lib_.find(lib_.playingSlot().current);}
 double position()const{return media_&&media_->voice?media_->voice->position():lib_.playingSlot().position;}
 double duration()const{if(media_&&media_->voice&&media_->voice->duration()>0)return media_->voice->duration();const auto* t=currentTrack();return t?t->duration:0;}
 void seek(double seconds){if(media_&&media_->voice){media_->voice->seek(std::clamp(seconds,0.0,std::max(0.0,duration())));}}
 void update(double dt);
 void play(bool automatic=false);void playId(const std::string& id);void next(bool ended=false,bool fade=false);void previous();
 void pause(bool immediate=false);void stop();void toggle();void remove(const std::string& id);
 void setSetting(const std::string& key,double value){if(lib_.setting(key,value)){volumes();changed();}}
 void refresh(){volumes();}
 // Reference performances (the Guitar) take over the soundtrack.
 void referenceChanged(bool value);
 void gameEvent(const std::string& event);
 void syncMenu();
 void resetDefaultPlaylists();
 void importedFirst();
 void viewChanged(bool fight){lib_.setView(fight);}
 // Playlist change from the player: choosing Default for menus selects the built-in track again.
 void selectPlaylist(const std::string& id);
 void touch(){changed();}
 // Importing: before the first file (leave the Default menu music for My Music) and after the last.
 void prepareImport();void finishImport(int imported,const std::string& lastError);
};
inline void Player::update(double dt){
 for(auto& n:nodes_){if(n->dead||!n->ramping)continue;n->left-=dt;const double f=n->total>0?std::clamp(1-n->left/n->total,0.0,1.0):1;n->gain=n->from+(n->to-n->from)*f;volumes();if(f>=1){n->ramping=false;auto done=std::move(n->done);n->done=nullptr;if(done)done();}}
 volumes();
 if(media_&&!media_->dead&&media_->voice){
  const double pos=media_->voice->position();lib_.playingSlotMutable().position=pos;
  sinceSave_+=dt;if(sinceSave_>2){sinceSave_=0;dirty_=true;}
  const double seconds=s().crossfade,length=media_->voice->duration();
  if(!nearEnd_&&seconds>0&&!media_->voice->paused()&&length>seconds*2&&length-pos<=seconds){nearEnd_=true;next(true,true);}
  else if(media_&&media_->voice->ended()&&!nearEnd_)next(true);
 }
 if(returnTimer_>=0){returnTimer_-=dt;if(returnTimer_<0){returnTimer_=-1;if(!inFight_){if(defaultMenuChoice())syncMenu();else if(returnResume_&&s().enabled)play(true);}returnResume_=false;}}
 std::erase_if(nodes_,[&](const std::unique_ptr<Node>& n){return n->dead;});
}
}
