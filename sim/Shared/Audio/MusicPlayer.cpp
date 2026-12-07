#include "Audio/MusicPlayer.hpp"
namespace gf::music {
void Player::committed(double position,bool crossfade){
 const std::string id=lib_.playingSlot().current;const Track* track=lib_.find(id);if(!track)return;
 say("Loading local track…");std::string error;auto voice=backend_.open(*track,error);
 if(!voice){failed_=true;say(error.empty()?"Could not play this local file.":error);changed();return;}failed_=false;
 if(suppressed_){say("Reference performance owns the soundtrack. Personal music will resume afterward.");return;}
 auto node=std::make_unique<Node>();node->voice=std::move(voice);node->id=id;node->gain=0;Node* fresh=node.get();nodes_.push_back(std::move(node));
 for(auto& n:nodes_)if(n.get()!=fresh&&n.get()!=media_&&!n->dead)dispose(n.get());
 if(position>0&&position<fresh->voice->duration())fresh->voice->seek(position);
 fresh->voice->setVolume(0);fresh->voice->play();
 Node* old=media_;media_=fresh;nearEnd_=false;const double seconds=crossfade?s().crossfade:s().fade;
 ramp(fresh,1,seconds);
 if(old&&old!=fresh){if(crossfade)ramp(old,0,seconds,[this,old]{dispose(old);});else dispose(old);}
 say("Playing local music.");changed();}
void Player::pause(bool immediate){
 for(auto& n:nodes_)if(n.get()!=media_)dispose(n.get());
 if(media_){Node* a=media_;if(immediate){a->ramping=false;a->voice->pause();}else ramp(a,0,s().fade,[this,a]{if(a->voice)a->voice->pause();a->gain=1;});}
 dirty_=true;}
void Player::stop(){pause(true);if(media_)media_->voice->seek(0);lib_.playingSlotMutable().position=0;changed();}
void Player::toggle(){if(mediaPlaying()){menuAutoplayBlocked_=true;pause();}else play();}
void Player::play(bool automatic){
 if(!automatic){alignContext();manualPlayback_=true;menuManaged_=false;menuAutoplayBlocked_=false;failed_=false;}
 if(!automatic&&!s().enabled){lib_.setting("enabled",1);changed();}
 if(suppressed_){say("The Guitar reference performance has soundtrack priority.");return;}
 const auto& slot=lib_.playingSlot();
 if(media_&&media_->id==slot.current&&!media_->voice->paused())return;
 if(media_&&media_->id==slot.current&&media_->voice->paused()){media_->ramping=false;media_->gain=0;media_->voice->play();ramp(media_,1,s().fade);say("Playing local music.");changed();return;}
 if(slot.current.empty()&&!lib_.next(false)){say("Import a local audio file first.");return;}
 committed(lib_.playingSlot().position);}
void Player::playId(const std::string& id){alignContext();manualPlayback_=true;menuManaged_=false;menuAutoplayBlocked_=false;pause(true);lib_.select(id);lib_.setting("enabled",1);changed();committed();}
void Player::next(bool ended,bool fade){
 if(!ended){alignContext();manualPlayback_=true;menuManaged_=false;menuAutoplayBlocked_=false;}
 if(!lib_.next(ended)){if(ended)menuAutoplayBlocked_=true;stop();say("End of playlist.");return;}
 if(!defaultMenuChoice()&&!s().enabled){menuManaged_=false;lib_.setting("enabled",1);changed();}
 committed(0,fade);}
void Player::previous(){
 alignContext();manualPlayback_=true;menuManaged_=false;menuAutoplayBlocked_=false;
 if(media_&&media_->voice->position()>3){media_->voice->seek(0);return;}
 if(lib_.previous()){if(!s().enabled){lib_.setting("enabled",1);changed();}committed();}}
void Player::remove(const std::string& id){if(builtIn(id))return;if(lib_.playingSlot().current==id){stop();if(media_)dispose(media_);}lib_.removeTrack(id);changed();}
void Player::prepareImport(){
 if(!defaultMenuChoice())return;menuManaged_=false;pause(true);
 const Playlist* personal=nullptr;for(const auto& p:lib_.state().playlists)if(p.id=="my-music")personal=&p;if(!personal)personal=lib_.createPlaylist("My Music");
 lib_.selectPlaylist(personal->id);Slot& slot=lib_.playingSlotMutable();slot.current.clear();slot.position=0;slot.cursor=-1;}
void Player::finishImport(int imported,const std::string& lastError){
 if(!lastError.empty())say(lastError);else if(imported>0)say("Imported local tracks. Files are played from their current location.");changed();}
void Player::selectPlaylist(const std::string& id){
 if(lib_.fightView()==false&&lib_.fightContext())alignContext();
 const bool same=lib_.viewSlot().activePlaylist==id&&builtIn(lib_.viewSlot().current);
 if(id==defaultPlaylistId&&!lib_.fightView()&&lib_.find(defaultMenuId)){
  if(!same){pause(true);if(media_)dispose(media_);}
  lib_.selectPlaylist(id);if(!same)lib_.select(defaultMenuId);else lib_.mutableState().menu.cursor=0;
  lib_.setting("repeat",1);manualPlayback_=false;menuAutoplayBlocked_=false;menuManaged_=true;
 }else lib_.selectPlaylist(id);
 changed();}
void Player::referenceChanged(bool value){
 if(suppressed_==value)return;suppressed_=value;
 if(value){resumeAfterReference_=mediaPlaying();pause(true);}
 else if(resumeAfterReference_&&s().enabled){resumeAfterReference_=false;play(true);}}
void Player::syncMenu(){
 if(!defaultMenuChoice()||!(hooks_.menuAllowed?hooks_.menuAllowed():true)||suppressed_){if(menuManaged_){menuManaged_=false;pause(true);}return;}
 if(!menuAutoplayBlocked_&&!failed_&&!mediaPlaying()){menuManaged_=true;play(true);}}
void Player::resetDefaultPlaylists(){
 pause(true);if(media_)dispose(media_);returnTimer_=-1;
 lib_.resetToDefault();lib_.setting("enabled",1);lib_.setting("fightMode",1);lib_.setting("repeat",1);lib_.setting("shuffle",0);lib_.setting("muted",0);
 if(defaultMenu_){lib_.mutableState().menu.current=defaultMenuId;lib_.mutableState().fight.current=defaultMenuId;
  manualPlayback_=true;menuManaged_=false;menuAutoplayBlocked_=false;pausedByGame_=false;sharedFight_=false;changed();play(true);}
 // Without a default track there is nothing to start: the player goes quiet, and a theme's own music may play again.
 else{lib_.mutableState().menu.current.clear();lib_.mutableState().fight.current.clear();manualPlayback_=false;menuManaged_=false;menuAutoplayBlocked_=false;pausedByGame_=false;sharedFight_=false;changed();}
 say(defaultMenu_?"Default playlist restored for menus and fights. Imported music is kept.":"Music settings restored. Imported music and playlists are kept.");}
void Player::endFight(){
 const auto& st=s();Slot& fight=lib_.mutableState().fight;Slot& menu=lib_.mutableState().menu;
 const bool carry=sharedFight_&&mediaPlaying()&&!st.stopAfterMatch&&fightEnabled();
 inFight_=false;pausedByGame_=false;
 if(carry){menu.current=fight.current;menu.cursor=fight.cursor;menu.position=fight.position;lib_.setContext(false);sharedFight_=false;menuResume_=false;return;}
 sharedFight_=false;pause(true);lib_.setContext(false);
 returnResume_=menuResume_&&!st.stopAfterMatch;menuResume_=false;returnTimer_=.06;}
void Player::gameEvent(const std::string& event){
 const auto& st=s();
 if(event=="start"){
  returnTimer_=-1;
  if(!inFight_){
   inFight_=true;pausedByGame_=false;Slot& menu=lib_.mutableState().menu;Slot& fight=lib_.mutableState().fight;
   const bool playingNow=mediaPlaying()&&!lib_.fightContext();
   menuResume_=!lib_.fightContext()&&(menuManaged_||playingNow);
   sharedFight_=fightEnabled()&&playingNow&&menu.activePlaylist==fight.activePlaylist&&media_&&media_->id==menu.current&&!builtIn(menu.current);
   menuManaged_=false;
   if(sharedFight_){fight.current=menu.current;fight.cursor=menu.cursor;fight.position=menu.position;fight.queue=menu.queue;lib_.setContext(true);}
   else if(!lib_.fightContext()){pause(true);lib_.setContext(true);}
  }else if(!lib_.fightContext()){pause(true);lib_.setContext(true);}
  if(!fightEnabled()){pause(true);return;}
  if(!s().continueBetweenMatches){Slot& slot=lib_.mutableState().fight;slot.current.clear();slot.cursor=-1;slot.position=0;slot.history.clear();if(media_)dispose(media_);sharedFight_=false;}
  if(pausedByGame_)return;
  play(true);return;}
 if(event=="pause"){
  if(inFight_&&st.pauseWithGame&&mediaPlaying()){pausedByGame_=true;pause(true);}
  else if(!inFight_&&!defaultMenuChoice()&&st.enabled&&st.pauseWithGame){pausedByGame_=mediaPlaying();pause(true);}
  return;}
 if(event=="resume"){if(pausedByGame_){pausedByGame_=false;if(!inFight_||fightEnabled())play(true);}return;}
 if(event=="finish"){if(inFight_&&st.stopAfterMatch)stop();return;}
 if(event=="reset"){if(!inFight_){if(defaultMenuChoice())syncMenu();return;}endFight();}}
}
