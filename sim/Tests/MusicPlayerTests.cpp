#include "Audio/MusicPlayer.hpp"
#include <iostream>
#include <map>
#include <stdexcept>
// Music Player controller against music-player.js (0.7.1), with a fake sound backend.
using namespace gf::music;
namespace {
struct FakeVoice final:Voice {double length{},pos{};bool isPaused{true};float volume{-1};std::string name;
 double duration()const override{return length;}double position()const override{return pos;}void seek(double s)override{pos=s;}
 void play()override{isPaused=false;}void pause()override{isPaused=true;}bool paused()const override{return isPaused;}bool ended()const override{return pos>=length;}void setVolume(float v)override{volume=v;}};
// The player frees a voice once it is done with it, so the backend keeps every fake voice itself and hands out one that
// forwards to it: the checks can look at a voice after the player let it go.
struct Forward final:Voice {FakeVoice* f;explicit Forward(FakeVoice* v):f(v){}
 double duration()const override{return f->duration();}double position()const override{return f->position();}void seek(double s)override{f->seek(s);}
 void play()override{f->play();}void pause()override{f->pause();}bool paused()const override{return f->paused();}bool ended()const override{return f->ended();}void setVolume(float v)override{f->setVolume(v);}};
struct FakeBackend final:Backend {std::vector<FakeVoice*> opened;std::vector<std::unique_ptr<FakeVoice>> kept;std::map<std::string,bool> missing;
 std::unique_ptr<Voice> open(const Track& t,std::string& error)override{if(missing[t.id]){error="Choose this local file again to restore playback.";return nullptr;}auto v=std::make_unique<FakeVoice>();v->length=t.duration;v->name=t.id;opened.push_back(v.get());kept.push_back(std::move(v));return std::make_unique<Forward>(opened.back());}};
Track track(const std::string& id,double duration=100){Track t;t.id=id;t.name=id+".ogg";t.title=id;t.size=duration;t.lastModified=duration;t.duration=duration;t.path="C:/m/"+id+".ogg";return t;}
}
int main(){int checks=0;auto check=[&](bool ok,const std::string& message){++checks;if(!ok)throw std::runtime_error(message);};
 try{
 auto make=[&](FakeBackend& be,int tracks,bool menuAllowed=true,bool withDefault=false){State s;if(withDefault){Track p=track(defaultMenuId,250);p.title="Default Track";s=withDefaultMenu({},p);}
  for(int i=0;i<tracks;++i)s.tracks.push_back(track("t"+std::to_string(i),100));Playlist mine{"my-music","My Music",{}};for(int i=0;i<tracks;++i)mine.tracks.push_back("t"+std::to_string(i));
  bool found=false;for(auto& p:s.playlists)if(p.id=="my-music"){p=mine;found=true;}if(!found)s.playlists.push_back(mine);
  Hooks h;h.menuAllowed=[menuAllowed]{return menuAllowed;};return Player(Library(s),be,h,withDefault);};
 // play, next, previous
 {FakeBackend be;auto p=make(be,3);p.play();check(p.playing()&&p.currentTrack()->id=="t0","Play starts the first track");p.update(.3);check(be.opened.back()->volume>.99f,"the fade-in finishes");
  p.next();p.update(.3);check(p.currentTrack()->id=="t1"&&be.opened.size()==2&&be.opened[0]->paused(),"Next replaces the track");
  be.opened.back()->pos=10;p.previous();check(be.opened.back()->pos==0&&p.currentTrack()->id=="t1","Previous after 3 seconds restarts the track");
  p.previous();p.update(.3);check(p.currentTrack()->id=="t0","Previous again goes back");}
 // ending advances, end of playlist stops
 {FakeBackend be;auto p=make(be,2);p.play();p.update(.3);be.opened.back()->pos=100;p.update(.1);check(p.currentTrack()->id=="t1","a finished track starts the next");be.opened.back()->pos=100;p.update(.1);check(!p.playing()&&p.message()=="End of playlist.","the last track ends the playlist");
  p.setSetting("repeat",1);p.play();p.update(.3);check(p.playing(),"Repeat Playlist keeps going");}
 // repeat one
 {FakeBackend be;auto p=make(be,2);p.setSetting("repeat",2);p.play();p.update(.3);be.opened.back()->pos=100;p.update(.1);check(p.currentTrack()->id=="t0"&&be.opened.size()==2,"Repeat One replays the track");}
 // pause fades out then silences
 {FakeBackend be;auto p=make(be,1);p.setSetting("fade",1);p.play();p.update(1.1);p.pause();p.update(.5);check(!be.opened[0]->paused()&&be.opened[0]->volume>.2f&&be.opened[0]->volume<.8f,"pausing fades out");p.update(.6);check(be.opened[0]->paused(),"the fade ends paused");p.play();p.update(1.1);check(p.playing()&&be.opened.size()==1,"resuming reuses the same stream");}
 // crossfade
 {FakeBackend be;auto p=make(be,2);p.setSetting("crossfade",2);p.play();p.update(2.1);be.opened[0]->pos=98.5;p.update(.1);check(be.opened.size()==2&&p.currentTrack()->id=="t1","the next track starts in the last crossfade seconds");p.update(.5);check(!be.opened[0]->paused(),"the two overlap");p.update(2);check(be.opened[0]->paused(),"the old track ends when the crossfade finishes");}
 // volume mix
 {FakeBackend be;State s;s.tracks.push_back(track("t0"));Playlist mine{"my-music","My Music",{"t0"}};s.playlists={mine};double master=.5,music=.5;Hooks h;h.master=[&]{return master;};h.music=[&]{return music;};Player p(Library(s),be,h,false);p.setSetting("volume",.5);p.setSetting("fade",0);p.play();p.update(.1);check(std::abs(be.opened[0]->volume-.125f)<.001f,"master x music x player volume");p.setSetting("muted",1);check(be.opened[0]->volume==0,"mute");}
 // missing file reports and does not crash
 {FakeBackend be;be.missing["t0"]=true;auto p=make(be,2);p.play();check(!p.playing()&&p.message().find("Choose this local file again")==0,"a missing file shows the restore message");}
 // fight events
 {FakeBackend be;State s;for(const char* id:{"m0","f0","f1"})s.tracks.push_back(track(id));s.playlists={{"my-music","My Music",{"m0"}},{fightPlaylistId,"Fight Music",{"f0","f1"}}};s.menu.activePlaylist="my-music";s.fight.activePlaylist=fightPlaylistId;s.settings.enabled=true;Player p(Library(s),be,{},false);
  p.play();p.update(.3);check(p.currentTrack()->id=="m0","menu music plays in menus");p.gameEvent("start");p.update(.3);check(p.inFight()&&p.currentTrack()->id=="f0"&&be.opened[0]->paused(),"a fight swaps to the fight playlist");
  p.gameEvent("pause");check(!p.playing(),"pausing the game pauses the music");p.gameEvent("resume");p.update(.3);check(p.playing(),"resuming plays again");
  p.gameEvent("reset");p.update(.2);check(!p.inFight()&&p.currentTrack()->id=="m0"&&p.playing(),"leaving the fight returns to menu music");}
 // fight mode stop
 {FakeBackend be;auto p=make(be,2);p.setSetting("fightMode",0);p.play();p.update(.3);p.gameEvent("start");check(!p.playing(),"fight mode Stop silences battles");p.gameEvent("reset");p.update(.2);check(p.playing(),"menu music resumes after the fight");}
 // stop after match
 {FakeBackend be;State s;for(const char* id:{"f0","f1"})s.tracks.push_back(track(id));s.playlists={{"my-music","My Music",{}},{fightPlaylistId,"Fight Music",{"f0","f1"}}};s.settings.enabled=true;s.settings.stopAfterMatch=true;Player p(Library(s),be,{},false);p.gameEvent("start");p.update(.3);check(p.playing(),"fight music plays");p.gameEvent("finish");check(!p.playing(),"Stop after a match stops at the result");}
 // default menu music
 {FakeBackend be;auto p=make(be,0,true,true);p.syncMenu();p.update(.3);check(p.playing()&&p.currentTrack()->id==defaultMenuId,"the credited default menu track plays by itself in menus");p.toggle();p.update(.3);check(!p.playing(),"the player can pause it");p.syncMenu();check(!p.playing(),"and it stays paused");}
 {FakeBackend be;auto p=make(be,1,false,true);p.syncMenu();check(!p.playing(),"no default music where menu music is not allowed");}
 // pause the menu music and play it again: one Play holds
 {FakeBackend be;auto p=make(be,0,true,true);p.syncMenu();p.update(.3);p.toggle();p.update(.3);p.toggle();p.update(.3);p.syncMenu();p.update(.3);check(p.playing(),"the first Play after pausing the menu music holds");}
 // guitar reference
 {FakeBackend be;auto p=make(be,1);p.play();p.update(.3);p.referenceChanged(true);check(!p.playing(),"the Guitar reference silences music");p.play();check(!p.playing(),"and blocks playing");p.referenceChanged(false);p.update(.3);check(p.playing(),"music resumes afterward");}
 // remove the playing track
 {FakeBackend be;auto p=make(be,2);p.play();p.update(.3);p.remove("t0");p.update(.1);check(!p.playing()&&!p.library().find("t0"),"removing the playing track stops it");}
 // reset to default
 {FakeBackend be;auto p=make(be,1,true,true);p.library().addTrack(track("mine",50));p.setSetting("shuffle",1);p.resetDefaultPlaylists();p.update(.3);check(p.currentTrack()->id==defaultMenuId&&p.library().find("mine")&&!p.library().state().settings.shuffle&&p.playing(),"Reset to Default keeps songs and plays the default track");}
 std::cout<<checks<<" music player checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<'\n';return 1;}}
