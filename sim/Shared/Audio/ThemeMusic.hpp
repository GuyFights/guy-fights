#pragma once
#include "Audio/MusicPlayer.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <functional>
#include <map>
// Tracks tied to a place rather than the Music Player library (the web version's themeMusicKind): the tree room's music,
// and a Guy pack theme's menu and fight music. One plays at a time; menu and fight remember where they stopped.
namespace gf::music {
enum class Place {None,Room,Menu,Fight,Guitar};   // Session 110: Guitar is his own song, played while he is in a fight, in step with his note clock
class ThemeMusic {
 Backend& backend_;std::function<double()> master_,music_;std::map<Place,std::filesystem::path> files_;std::map<Place,double> resume_;
 int sinceSync_{1000};Place current_{Place::None};std::unique_ptr<Voice> voice_;bool failed_{};
 static double gainFor(Place p){return p==Place::Room?3.5:1.0;}
 void drop(){if(voice_&&current_!=Place::Room&&current_!=Place::Guitar&&current_!=Place::None)resume_[current_]=voice_->position();voice_.reset();current_=Place::None;}
 public:
 ThemeMusic(Backend& backend,std::function<double()> master,std::function<double()> music):backend_(backend),master_(std::move(master)),music_(std::move(music)){}
 void setFile(Place place,std::filesystem::path file){files_[place]=std::move(file);}
 Place current()const{return current_;}bool playing()const{return voice_&&!voice_->paused();}
 // `wanted` is the place whose music should sound now (None for silence); `held` keeps it open but paused (the pause menu).
 // `clock` (Guitar only): the seconds on his note clock, so the song starts and stays where the notes are (the clock stops while he is asleep or grabbed, and the song follows it).
 void update(Place wanted,bool held=false,double clock=-1){
  if(wanted!=current_){drop();failed_=false;}
  if(wanted==Place::None)return;
  if(!voice_&&!failed_){const auto it=files_.find(wanted);if(it==files_.end()){failed_=true;return;}Track t;t.id=std::string("theme-")+std::to_string(int(wanted));t.name=t.title=t.id;t.path=it->second.string();std::string error;voice_=backend_.open(t,error);
   if(!voice_){failed_=true;return;}current_=wanted;const auto saved=resume_.find(wanted);if(wanted==Place::Guitar){sinceSync_=0;if(clock>=0&&voice_->duration()>0)voice_->seek(std::fmod(clock,voice_->duration()));}else if(saved!=resume_.end()&&voice_->duration()>0)voice_->seek(std::fmod(saved->second,voice_->duration()));voice_->play();}
  if(!voice_)return;
  voice_->setVolume(float(std::max(0.0,master_?master_():1.0)*std::max(0.0,music_?music_():1.0)*gainFor(current_)));
  if(voice_->ended()){voice_->seek(0);voice_->play();}
  if(current_==Place::Guitar&&clock>=0&&voice_->duration()>0){const double length=voice_->duration(),expected=std::fmod(clock,length);double drift=std::abs(voice_->position()-expected);drift=std::min(drift,length-drift);++sinceSync_;if(drift>.5||(drift>.06&&sinceSync_>=30)){voice_->seek(expected);sinceSync_=0;}}   /* Session 111: 60 ms is the most the notes and the song may drift apart; seeking too often would click, so at most every 30 updates (half a second), and at once for a big jump */
  if(held&&!voice_->paused())voice_->pause();else if(!held&&voice_->paused())voice_->play();}
};
}
