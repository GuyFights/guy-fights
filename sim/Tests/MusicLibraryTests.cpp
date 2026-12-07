#include "Audio/MusicLibrary.hpp"
#include <iostream>
#include <set>
#include <stdexcept>
// Music library model against music-library.js (0.7.1).
using namespace gf::music;
namespace {
Track track(const std::string& id,double size=1){Track t;t.id=id;t.name=id+".ogg";t.title=id;t.size=size;t.lastModified=size;t.duration=60;t.path="C:/music/"+id+".ogg";return t;}
Library library(int count,std::function<double()> random={}){State s;for(int i=0;i<count;++i)s.tracks.push_back(track("t"+std::to_string(i),i+1));Playlist p{"my-music","My Music",{}};for(const auto& t:s.tracks)p.tracks.push_back(t.id);s.playlists={p};return Library(s,random);}
}
int main(){int checks=0;auto check=[&](bool ok,const std::string& message){++checks;if(!ok)throw std::runtime_error(message);};
 try{
 // normalize
 {State s;s.tracks={track("a"),track("a"),track("__proto__"),track("")};Track odd=track("b");odd.title="";odd.size=-5;odd.duration=1e9;odd.name="  x\x01y  ";s.tracks.push_back(odd);s.settings.volume=9;s.settings.fade=-1;s.settings.crossfade=100;
  const auto n=normalize(s);check(n.tracks.size()==2&&n.tracks[0].id=="a"&&n.tracks[1].id=="b","duplicate, unsafe and empty ids are dropped");check(n.tracks[1].size==0&&n.tracks[1].duration==86400&&n.tracks[1].name=="xy"&&n.tracks[1].title=="xy","numbers clamp and text is cleaned");check(n.settings.volume==1&&n.settings.fade==0&&n.settings.crossfade==8,"settings clamp");
  check(n.playlists.size()==2&&n.playlists[0].id=="my-music"&&n.playlists[0].tracks.size()==2&&n.playlists[1].id==fightPlaylistId&&n.playlists[1].name=="Fight Music","a library always has My Music and Fight Music");check(n.fight.activePlaylist==fightPlaylistId&&n.menu.activePlaylist=="my-music","slots fall back to their playlists");}
 // default menu track
 {Track builtin;builtin.name="Default Track";builtin.title="Default Track";builtin.artist="Composer";builtin.duration=250;const auto s=withDefaultMenu({},builtin);check(s.builtinVersion==1&&s.playlists.front().id==defaultPlaylistId&&s.menu.activePlaylist==defaultPlaylistId&&s.menu.current==defaultMenuId&&s.settings.repeat==Repeat::Playlist,"a fresh library starts on the Default playlist with the default track");
  {State saved;saved.tracks.push_back(track("a"));saved.tracks.push_back(track("b"));saved.menu.current="a";saved.menu.position=123;saved.menu.history={"b"};saved.menu.shuffleBag={"b"};saved.menu.shuffleStarted=true;saved.fight.current="b";saved.fight.position=45;
   const auto fresh=freshLaunch(normalize(saved));check(fresh.menu.current=="a"&&fresh.fight.current=="b"&&fresh.menu.position==0&&fresh.fight.position==0&&fresh.menu.history.empty()&&fresh.menu.shuffleBag.empty()&&!fresh.menu.shuffleStarted,"a new launch plays the same track again from the start with no old history or shuffle order");
   check(fresh.tracks.size()==saved.tracks.size()&&fresh.settings==saved.settings,"a new launch keeps the library and the music settings");}
  State used;used.tracks.push_back(track("mine"));const auto kept=withDefaultMenu(used,builtin);check(kept.menu.activePlaylist!=defaultPlaylistId&&kept.menu.current.empty()&&kept.playlists.front().id==defaultPlaylistId,"a library with songs keeps its playlist but gains Default");}
 // sequencing
 {auto l=library(3);l.setContext(false);check(l.next()==std::optional<std::string>("t0")&&l.next()=="t1"&&l.next()=="t2","tracks play in order");check(!l.next(),"the end stops when Repeat is Off");check(l.previous()==std::optional<std::string>("t1")&&l.previous()=="t0","Previous walks the history back");
  l.setting("repeat",1);check(l.next()=="t1","history then forward again");l.next();check(l.next()=="t0","Repeat Playlist wraps to the start");
  l.setting("repeat",2);check(l.next(true)==l.playingSlot().current&&l.playingSlot().current=="t0","Repeat One replays when a track ends");check(l.next(false)=="t1","Next still advances under Repeat One");}
 // queue comes first
 {auto l=library(3);l.enqueue("t2");l.enqueue("t1",true);check(l.next()=="t1"&&l.next()=="t2"&&l.next()=="t0","the queue plays first (play next goes to the front), then the playlist");check(!l.viewSlot().queue.size(),"queued items are consumed");l.enqueue("nope");check(l.viewSlot().queue.empty(),"unknown tracks cannot be queued");l.enqueue("t0");l.enqueue("t1");l.reorder("queue",0,1);check(l.viewSlot().queue[0]=="t1","queue reorder");l.removeQueued(0);check(l.viewSlot().queue.size()==1,"remove a queued track");l.clearQueue();check(l.viewSlot().queue.empty(),"queue edits");}
 // shuffle: every track once per cycle
 {double seq[]={.9,.1,.5,.3,.7,.2,.6,.4,.8,.05};int at=0;auto l=library(5,[&]{return seq[at++%10];});l.setting("shuffle",1);std::set<std::string> seen;std::string last;for(int i=0;i<5;++i){const auto id=*l.next();check(seen.insert(id).second,"shuffle never repeats within a cycle: "+id);last=id;}check(!l.next(),"the shuffle ends after one cycle when Repeat is Off");
  l.setting("repeat",1);const auto first=*l.next();check(first!=last,"a new shuffle cycle does not start with the track that just played");}
 // select and cursor
 {auto l=library(4);l.select("t2");check(l.playingSlot().current=="t2"&&l.playingSlot().cursor==2&&l.next()=="t3","select moves the cursor");}
 // library edits
 {auto l=library(3);const auto* added=l.addTrack(track("new",9));check(added&&l.active().tracks.back()=="new"&&l.state().tracks.size()==4,"a new track joins the active playlist");auto again=track("zzz",9);again.name="new.ogg";again.lastModified=9;again.title="Renamed";const auto* same=l.addTrack(again);check(same&&same->id=="new"&&same->title=="Renamed"&&l.state().tracks.size()==4,"importing the same file twice only refreshes it");
  l.enqueue("t1");l.select("t1");l.removeTrack("t1");check(!l.find("t1")&&l.playingSlot().current.empty()&&l.viewSlot().queue.empty()&&std::count(l.active().tracks.begin(),l.active().tracks.end(),"t1")==0,"removing a track cleans playlists, queue and current");
  const auto* list=l.createPlaylist("Mix",{"t0","ghost","t2"});check(list&&list->tracks.size()==2,"a playlist keeps only real tracks");const auto id=list->id;l.renamePlaylist(id,"  Better Mix ");check(l.state().playlists.back().name=="Better Mix","rename trims");const auto* copy=l.duplicatePlaylist(id);check(copy&&copy->name=="Better Mix copy"&&copy->tracks==l.state().playlists[l.state().playlists.size()-2].tracks,"duplicate");
  l.selectPlaylist(id);check(l.viewSlot().activePlaylist==id&&l.viewSlot().cursor==-1,"select playlist");l.addToPlaylist("new");check(l.active().tracks.back()=="new","add to playlist");l.reorder(id,0,1);check(l.active().tracks[1]=="t0","reorder a playlist");l.removeFromPlaylist(0);check(l.active().tracks.front()=="t0","remove from a playlist");
  l.deletePlaylist(id);check(l.viewSlot().activePlaylist!=id&&l.state().playlists.size()>=2,"deleting the active playlist falls back");}
 // a library can never lose its last playlist
 {auto l=library(1);for(const auto& p:std::vector<Playlist>(l.state().playlists))l.deletePlaylist(p.id);check(!l.state().playlists.empty(),"there is always a playlist");}
 // menu and fight slots are independent
 {auto l=library(3);l.setView(true);check(l.viewSlot().activePlaylist==fightPlaylistId,"fight view uses Fight Music");l.addTrack(track("f1",50));check(l.active().id==fightPlaylistId&&l.active().tracks==std::vector<std::string>{"f1"},"a track added in the fight view joins the fight playlist");l.enqueue("t0");check(l.state().menu.queue.empty()&&l.state().fight.queue.size()==1,"queues are separate");
  l.setView(false);l.setContext(true);check(l.next()=="t0"&&l.next()=="f1"&&l.playingSlot().current=="f1"&&l.state().menu.current.empty(),"the fight queue plays first, then the fight playlist, and the menu slot is left alone");}
 // settings
 {auto l=library(2);check(l.setting("volume",5)&&l.state().settings.volume==1&&l.setting("fade",9)&&l.state().settings.fade==3&&l.setting("crossfade",-2)&&l.state().settings.crossfade==0,"settings clamp through normalize");check(!l.setting("repeat",7)&&!l.setting("nonsense",1)&&!l.setting("fightMode",3),"invalid settings are refused");check(l.setting("fightMode",0)&&l.state().settings.fightMode==FightMode::Stop,"fight mode");}
 // reset to Default keeps songs and personal playlists
 {Track builtin;builtin.name="Default Track";builtin.title="Default Track";auto l=Library(withDefaultMenu({},builtin));l.addTrack(track("mine",3));l.createPlaylist("Mine",{"mine"});l.selectPlaylist(l.state().playlists.back().id);l.setting("repeat",0);l.resetToDefault();check(l.state().menu.activePlaylist==defaultPlaylistId&&l.state().fight.activePlaylist==defaultPlaylistId&&l.find("mine")&&l.state().playlists.size()>=3&&l.state().settings.repeat==Repeat::Playlist,"Reset to Default keeps imported songs and playlists");}
 // persistence
 {Track builtin;builtin.name="Default Track";builtin.title="Default Track";auto l=Library(withDefaultMenu({},builtin));auto odd=track("odd");odd.title="Back \\ slash 日本語";odd.path="C:/Mu\tsik\n/日本語 song.ogg";l.addTrack(odd);l.enqueue("odd");l.setting("shuffle",1);l.setting("volume",.4);
  const auto text=serialize(l.state());const auto back=parse(text);check(back&&back->tracks.size()==l.state().tracks.size()&&back->tracks.back().title=="Back \\ slash 日本語"&&back->tracks.back().path=="C:/Mu\tsik\n/日本語 song.ogg"&&back->settings==l.state().settings&&back->menu.queue==l.state().menu.queue&&back->menu.activePlaylist==l.state().menu.activePlaylist,"library round trip");
  check(!parse("garbage")&&!parse("GuyFightsMusic\t1\nunknown\tline\n")&&!parse("GuyFightsMusic\t1\nsettings\t1\t2\n")&&!parse("GuyFightsMusic\t1\nslot\tmenu\ta\tb\t1\t0\nslot\tmenu\ta\tb\t1\t0\n")&&!parse("GuyFightsMusic\t1\ntrack\ta\\q\tb\tc\td\te\tf\tg\t1\t2\t3\t4\n"),"malformed files are rejected whole");}
 // 1.0.0 ships no default track: a library saved with it (0.7.1, C++ 1.0.0) loads with the track and its playlist gone
 {Track builtin;builtin.title="Default Track";auto old=withDefaultMenu({},builtin);old.tracks.push_back(track("mine"));old.playlists.front().tracks.push_back("mine");old.fight.current=defaultMenuId;old.fight.queue={defaultMenuId,"mine"};
  const auto s=withoutDefaultMenu(old);check(!Library(s).find(defaultMenuId)&&std::none_of(s.playlists.begin(),s.playlists.end(),[](const Playlist& p){return p.id==defaultPlaylistId||std::find(p.tracks.begin(),p.tracks.end(),std::string(defaultMenuId))!=p.tracks.end();}),"the missing default track and its playlist are dropped");
  check(s.menu.current.empty()&&s.fight.current.empty()&&s.fight.queue==std::vector<std::string>{"mine"}&&Library(s).find("mine")&&s.menu.activePlaylist==s.playlists.front().id,"slots that pointed at the missing track play nothing, other songs stay");
  check(withoutDefaultMenu(State{}).tracks.empty(),"an empty library stays empty");}
 std::cout<<checks<<" music library checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<'\n';return 1;}}
