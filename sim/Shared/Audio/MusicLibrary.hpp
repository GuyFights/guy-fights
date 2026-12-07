#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>
// Music library model: tracks, playlists, queues, shuffle and repeat for the menu and fight slots
// (a port of music-library.js, 0.7.1). Pure logic: no audio and no files. Tracks refer to local files by path;
// audio never enters game saves.
namespace gf::music {
inline constexpr const char* fightPlaylistId="fight-music";
inline constexpr const char* defaultMenuId="builtin-default-menu";
inline constexpr const char* defaultPlaylistId="builtin-default";
enum class Repeat {Off,Playlist,One};
enum class FightMode {Stop,Playlist};
struct Track {std::string id,name,title,artist,album,type,path;double size{},lastModified{},duration{},added{};};
struct Playlist {std::string id,name;std::vector<std::string> tracks;};
struct Settings {bool enabled{},muted{},shuffle{},autoBattle{true},pauseWithGame{true},stopAfterMatch{},continueBetweenMatches{true};double volume{1},fade{.2},crossfade{};Repeat repeat{Repeat::Off};FightMode fightMode{FightMode::Playlist};
 bool operator==(const Settings&)const=default;};
struct Slot {std::string activePlaylist;std::vector<std::string> queue;std::string current;double position{};int cursor{-1};std::vector<std::string> history,shuffleBag;bool shuffleStarted{};};
struct State {std::vector<Track> tracks;std::vector<Playlist> playlists;Settings settings;int builtinVersion{};Slot menu,fight;};
inline std::string clean(std::string s,std::size_t max=160){std::string out;for(unsigned char c:s)if(c>=32)out+=char(c);while(!out.empty()&&std::isspace(static_cast<unsigned char>(out.back())))out.pop_back();std::size_t i=0;while(i<out.size()&&std::isspace(static_cast<unsigned char>(out[i])))++i;out=out.substr(i);if(out.size()>max)out.resize(max);return out;}
inline double number(double v,double fallback,double lo,double hi){return std::isfinite(v)?std::clamp(v,lo,hi):fallback;}
inline bool unsafeId(const std::string& id){return id=="__proto__"||id=="constructor"||id=="prototype";}
// normalize(): drops invalid or duplicate entries, clamps numbers and guarantees the Fight Music playlist and a valid slot.
inline State normalize(State in){
 State out;std::set<std::string> seen;
 for(auto t:in.tracks){if(out.tracks.size()>=10000)break;t.id=clean(t.id,100);if(t.id.empty()||unsafeId(t.id)||!seen.insert(t.id).second)continue;t.name=clean(t.name);if(t.name.empty())t.name="Untitled";t.title=clean(t.title);if(t.title.empty())t.title=t.name;t.artist=clean(t.artist);t.album=clean(t.album);t.type=clean(t.type,100);t.size=number(t.size,0,0,1099511627776.0);t.lastModified=number(t.lastModified,0,0,1e15);t.duration=number(t.duration,0,0,86400);t.added=number(t.added,0,0,1e15);out.tracks.push_back(std::move(t));}
 std::set<std::string> lists;
 for(auto p:in.playlists){if(out.playlists.size()>=200)break;p.id=clean(p.id,100);if(p.id.empty()||unsafeId(p.id)||!lists.insert(p.id).second)continue;p.name=clean(p.name,80);if(p.name.empty())p.name="Playlist";if(p.id==defaultPlaylistId)p.name="Default Menu Music";else if(p.id==fightPlaylistId)p.name="Fight Music";std::vector<std::string> kept;for(const auto& id:p.tracks)if(seen.contains(id)&&kept.size()<10000)kept.push_back(id);p.tracks=std::move(kept);out.playlists.push_back(std::move(p));}
 if(out.playlists.empty()){Playlist mine{"my-music","My Music",{}};for(const auto& t:out.tracks)mine.tracks.push_back(t.id);out.playlists.push_back(std::move(mine));}
 out.settings=in.settings;out.settings.volume=number(in.settings.volume,1,0,1);out.settings.fade=number(in.settings.fade,.2,0,3);out.settings.crossfade=number(in.settings.crossfade,0,0,8);
 if(!lists.contains(fightPlaylistId)&&std::none_of(out.playlists.begin(),out.playlists.end(),[](const Playlist& p){return p.id==fightPlaylistId;}))out.playlists.push_back({fightPlaylistId,"Fight Music",{}});
 auto slot=[&](Slot raw,const std::string& fallback){Slot s;s.activePlaylist=std::any_of(out.playlists.begin(),out.playlists.end(),[&](const Playlist& p){return p.id==raw.activePlaylist;})?raw.activePlaylist:fallback;for(const auto& id:raw.queue)if(seen.contains(id)&&s.queue.size()<10000)s.queue.push_back(id);s.current=seen.contains(raw.current)?raw.current:"";s.position=number(raw.position,0,0,86400);s.cursor=int(std::floor(number(raw.cursor,-1,-1,10000)));return s;};
 out.menu=slot(in.menu,out.playlists.front().id);out.fight=slot(in.fight,fightPlaylistId);out.builtinVersion=in.builtinVersion==1?1:0;return out;}
// The built-in "Default Menu Music" playlist with the credited menu track; a fresh library starts on it.
inline State withDefaultMenu(State input,const Track& metadata){
 State state=normalize(std::move(input));const bool empty=state.tracks.empty()&&state.menu.current.empty()&&state.menu.queue.empty()&&std::all_of(state.playlists.begin(),state.playlists.end(),[](const Playlist& p){return (p.id=="my-music"||p.id==fightPlaylistId)&&p.tracks.empty();});
 Track track=metadata;track.id=defaultMenuId;State holder;holder.tracks={track};track=normalize(holder).tracks.front();
 std::erase_if(state.tracks,[](const Track& t){return t.id==defaultMenuId;});state.tracks.push_back(track);
 if(!state.builtinVersion){if(std::none_of(state.playlists.begin(),state.playlists.end(),[](const Playlist& p){return p.id==defaultPlaylistId;}))state.playlists.insert(state.playlists.begin(),{defaultPlaylistId,"Default Menu Music",{defaultMenuId}});if(empty){state.menu.activePlaylist=defaultPlaylistId;state.menu.current=defaultMenuId;state.menu.cursor=0;state.settings.repeat=Repeat::Playlist;}}
 state.builtinVersion=1;return state;}
// 1.0.0: the game ships without a default menu track. A library saved by an older version may still list it, so it is
// taken out (with its playlist); every slot that pointed at it falls back to the first playlist and plays nothing.
inline State withoutDefaultMenu(State input){
 std::erase_if(input.tracks,[](const Track& t){return t.id==defaultMenuId;});
 std::erase_if(input.playlists,[](const Playlist& p){return p.id==defaultPlaylistId;});
 for(auto& p:input.playlists)std::erase(p.tracks,std::string(defaultMenuId));
 for(Slot* s:{&input.menu,&input.fight}){if(s->current==defaultMenuId)s->current.clear();std::erase(s->queue,std::string(defaultMenuId));if(s->activePlaylist==defaultPlaylistId)s->activePlaylist.clear();}
 return normalize(std::move(input));}
// A new launch starts the music over: every slot keeps its playlist, queue and track, but plays from the start with no history or shuffle order.
inline State freshLaunch(State state){
 for(Slot* s:{&state.menu,&state.fight}){s->position=0;s->history.clear();s->shuffleBag.clear();s->shuffleStarted=false;}
 return state;}
class Library {
 State state_;bool playingFight_{},viewFight_{};std::function<double()> random_;int serial_{};
 Slot& playing(){return playingFight_?state_.fight:state_.menu;}const Slot& playing()const{return playingFight_?state_.fight:state_.menu;}
 Slot& view(){return viewFight_?state_.fight:state_.menu;}const Slot& view()const{return viewFight_?state_.fight:state_.menu;}
 Playlist& listOf(const Slot& s){for(auto& p:state_.playlists)if(p.id==s.activePlaylist)return p;return state_.playlists.front();}
 template<class F> void each(F f){f(state_.menu);f(state_.fight);}
 void resetOrder(){each([](Slot& s){s.shuffleBag.clear();s.shuffleStarted=false;});}
 std::optional<std::string> commit(const std::string& id,bool history=true){if(!find(id))return std::nullopt;auto& p=playing();if(history&&!p.current.empty())p.history.push_back(p.current);if(p.history.size()>500)p.history.erase(p.history.begin(),p.history.end()-500);p.current=id;p.position=0;return id;}
 std::vector<std::string> shuffled(){auto& p=playing();auto a=listOf(p).tracks;for(int i=int(a.size())-1;i>0;--i){const int j=std::min(i,int(std::floor(std::max(0.0,random_())*(i+1))));std::swap(a[std::size_t(i)],a[std::size_t(j)]);}if(a.size()>1&&a[0]==p.current)std::swap(a[0],a[1]);return a;}
 public:
 explicit Library(State state={},std::function<double()> random={}):state_(normalize(std::move(state))),random_(random?std::move(random):std::function<double()>([]{static unsigned s=2463534242u;s^=s<<13;s^=s>>17;s^=s<<5;return double(s)/4294967296.0;})){}
 const State& state()const{return state_;}State& mutableState(){return state_;}
 const Track* find(const std::string& id)const{for(const auto& t:state_.tracks)if(t.id==id)return &t;return nullptr;}
 const Playlist& active()const{for(const auto& p:state_.playlists)if(p.id==view().activePlaylist)return p;return state_.playlists.front();}
 bool fightContext()const{return playingFight_;}bool fightView()const{return viewFight_;}
 Slot& playingSlotMutable(){return playing();}const Slot& playingSlot()const{return playing();}const Slot& viewSlot()const{return view();}
 void setContext(bool fight){playingFight_=viewFight_=fight;}void setView(bool fight){viewFight_=fight;}
 void replace(State s){state_=normalize(std::move(s));playingFight_=viewFight_=false;}
 // Adds a track (an existing file with the same name, size and date only updates its details) to the active playlist.
 const Track* addTrack(Track track){for(auto& old:state_.tracks)if(old.name==track.name&&old.size==track.size&&old.lastModified==track.lastModified){track.id=old.id;State h;h.tracks={track};old=normalize(h).tracks.front();return &old;}
  if(track.id.empty())track.id="music-"+std::to_string(++serial_)+"-"+std::to_string(state_.tracks.size());State h;h.tracks={track};const auto n=normalize(h);if(n.tracks.empty())return nullptr;state_.tracks.push_back(n.tracks.front());listOf(view()).tracks.push_back(n.tracks.front().id);resetOrder();return &state_.tracks.back();}
 void removeTrack(const std::string& id){std::erase_if(state_.tracks,[&](const Track& t){return t.id==id;});for(auto& p:state_.playlists)std::erase(p.tracks,id);each([&](Slot& s){std::erase(s.queue,id);std::erase(s.history,id);if(s.current==id){s.current.clear();s.position=0;}});resetOrder();}
 const Playlist* createPlaylist(const std::string& name,std::vector<std::string> tracks={}){Playlist p;p.id="playlist-"+std::to_string(++serial_)+"-"+std::to_string(state_.playlists.size());p.name=clean(name,80);if(p.name.empty())p.name="Playlist";for(const auto& t:tracks)if(find(t))p.tracks.push_back(t);state_.playlists.push_back(std::move(p));return &state_.playlists.back();}
 void renamePlaylist(const std::string& id,const std::string& name){for(auto& p:state_.playlists)if(p.id==id){const auto n=clean(name,80);if(!n.empty())p.name=n;}}
 const Playlist* duplicatePlaylist(const std::string& id){for(const auto& p:state_.playlists)if(p.id==id){const auto copy=p;return createPlaylist(copy.name+" copy",copy.tracks);}return nullptr;}
 void deletePlaylist(const std::string& id){std::erase_if(state_.playlists,[&](const Playlist& p){return p.id==id;});if(state_.playlists.empty())createPlaylist("My Music");each([&](Slot& s){if(s.activePlaylist==id||std::none_of(state_.playlists.begin(),state_.playlists.end(),[&](const Playlist& p){return p.id==s.activePlaylist;})){s.activePlaylist=state_.playlists.front().id;s.cursor=-1;}});resetOrder();}
 void selectPlaylist(const std::string& id){if(std::none_of(state_.playlists.begin(),state_.playlists.end(),[&](const Playlist& p){return p.id==id;}))return;auto& v=view();v.activePlaylist=id;v.cursor=-1;resetOrder();}
 void addToPlaylist(const std::string& track,std::string list={}){if(list.empty())list=view().activePlaylist;for(auto& p:state_.playlists)if(p.id==list&&find(track)){p.tracks.push_back(track);resetOrder();}}
 void removeFromPlaylist(int index,std::string list={}){if(list.empty())list=view().activePlaylist;for(auto& p:state_.playlists)if(p.id==list&&index>=0&&index<int(p.tracks.size())){p.tracks.erase(p.tracks.begin()+index);each([&](Slot& s){if(s.activePlaylist==list){if(index<=s.cursor)--s.cursor;s.cursor=std::min(s.cursor,int(p.tracks.size())-1);}});resetOrder();}}
 void reorder(const std::string& list,int index,int direction){const bool queue=list=="queue";auto& array=queue?view().queue:listOf(view()).tracks;const int to=index+direction;if(index<0||to<0||index>=int(array.size())||to>=int(array.size()))return;std::swap(array[std::size_t(index)],array[std::size_t(to)]);if(!queue){const auto name=view().activePlaylist;each([&](Slot& s){if(s.activePlaylist!=name)return;if(s.cursor==index)s.cursor=to;else if(s.cursor==to)s.cursor=index;});resetOrder();}}
 void enqueue(const std::string& track,bool next=false){if(!find(track))return;auto& q=view().queue;if(next)q.insert(q.begin(),track);else q.push_back(track);}
 void removeQueued(int index){auto& q=view().queue;if(index>=0&&index<int(q.size()))q.erase(q.begin()+index);}void clearQueue(){view().queue.clear();}
 std::optional<std::string> select(const std::string& id){auto& p=playing();const auto& tracks=listOf(p).tracks;const auto at=std::find(tracks.begin(),tracks.end(),id);if(at!=tracks.end())p.cursor=int(at-tracks.begin());resetOrder();return commit(id);}
 std::optional<std::string> next(bool ended=false){auto& p=playing();
  if(ended&&state_.settings.repeat==Repeat::One&&!p.current.empty())return commit(p.current,false);
  if(!p.queue.empty()){const auto id=p.queue.front();p.queue.erase(p.queue.begin());return commit(id);}
  const auto list=listOf(p).tracks;if(list.empty())return std::nullopt;
  if(state_.settings.shuffle){if(!p.shuffleStarted){p.shuffleBag=shuffled();std::erase(p.shuffleBag,p.current);p.shuffleStarted=true;}if(p.shuffleBag.empty()){if(state_.settings.repeat!=Repeat::Playlist)return std::nullopt;p.shuffleBag=shuffled();}const auto id=p.shuffleBag.front();p.shuffleBag.erase(p.shuffleBag.begin());return commit(id);}
  int index=p.cursor+1;if(index>=int(list.size())){if(state_.settings.repeat!=Repeat::Playlist)return std::nullopt;index=0;}p.cursor=index;return commit(list[std::size_t(index)]);}
 std::optional<std::string> previous(){auto& p=playing();if(!p.history.empty()){const auto id=p.history.back();p.history.pop_back();const auto& tracks=listOf(p).tracks;const auto at=std::find(tracks.begin(),tracks.end(),id);if(at!=tracks.end())p.cursor=int(at-tracks.begin());return commit(id,false);}
  const auto list=listOf(p).tracks;if(list.empty())return std::nullopt;p.cursor=std::max(0,p.cursor-1);return commit(list[std::size_t(p.cursor)],false);}
 // Individual settings go through normalize(), so values are always clamped. Returns false for an unknown key.
 bool setting(const std::string& key,double value){auto s=state_.settings;const bool before=s.shuffle;
  if(key=="enabled")s.enabled=value!=0;else if(key=="muted")s.muted=value!=0;else if(key=="shuffle")s.shuffle=value!=0;else if(key=="autoBattle")s.autoBattle=value!=0;else if(key=="pauseWithGame")s.pauseWithGame=value!=0;else if(key=="stopAfterMatch")s.stopAfterMatch=value!=0;else if(key=="continueBetweenMatches")s.continueBetweenMatches=value!=0;
  else if(key=="volume")s.volume=value;else if(key=="fade")s.fade=value;else if(key=="crossfade")s.crossfade=value;else if(key=="repeat"){if(value<0||value>2)return false;s.repeat=static_cast<Repeat>(int(value));}else if(key=="fightMode"){if(value<0||value>1)return false;s.fightMode=static_cast<FightMode>(int(value));}else return false;
  State h;h.settings=s;state_.settings=normalize(h).settings;if(before!=state_.settings.shuffle)resetOrder();return true;}
 // Restores the Default playlist for menus and fights; imported songs and personal playlists are kept ("Reset music to Default playlists").
 void resetToDefault(){if(!find(defaultMenuId))return;if(std::none_of(state_.playlists.begin(),state_.playlists.end(),[](const Playlist& p){return p.id==defaultPlaylistId;}))state_.playlists.insert(state_.playlists.begin(),{defaultPlaylistId,"Default Menu Music",{defaultMenuId}});for(auto& p:state_.playlists)if(p.id==defaultPlaylistId)p.tracks={defaultMenuId};
  state_.settings.repeat=Repeat::Playlist;each([](Slot& s){s.activePlaylist=defaultPlaylistId;s.current.clear();s.position=0;s.cursor=-1;s.queue.clear();});resetOrder();}
};
// Text persistence (metadata and file paths only). Strict: any malformed or unknown line rejects the whole file.
inline std::string escape(const std::string& s){std::string o;for(char c:s){if(c=='\\')o+="\\\\";else if(c=='\t')o+="\\t";else if(c=='\n')o+="\\n";else if(c=='\r')o+="\\r";else o+=c;}return o;}
inline std::optional<std::string> unescape(const std::string& s){std::string o;for(std::size_t i=0;i<s.size();++i){if(s[i]!='\\'){o+=s[i];continue;}if(++i>=s.size())return std::nullopt;if(s[i]=='\\')o+='\\';else if(s[i]=='t')o+='\t';else if(s[i]=='n')o+='\n';else if(s[i]=='r')o+='\r';else return std::nullopt;}return o;}
inline std::vector<std::string> split(const std::string& line){std::vector<std::string> out;std::string cur;for(char c:line){if(c=='\t'){out.push_back(cur);cur.clear();}else cur+=c;}out.push_back(cur);return out;}
inline std::string serialize(const State& s){std::ostringstream o;o.precision(17);o<<"GuyFightsMusic\t1\n"<<"builtin\t"<<s.builtinVersion<<'\n';
 const auto& g=s.settings;o<<"settings\t"<<g.enabled<<'\t'<<g.muted<<'\t'<<g.shuffle<<'\t'<<g.autoBattle<<'\t'<<g.pauseWithGame<<'\t'<<g.stopAfterMatch<<'\t'<<g.continueBetweenMatches<<'\t'<<g.volume<<'\t'<<g.fade<<'\t'<<g.crossfade<<'\t'<<int(g.repeat)<<'\t'<<int(g.fightMode)<<'\n';
 for(const auto& t:s.tracks)o<<"track\t"<<escape(t.id)<<'\t'<<escape(t.name)<<'\t'<<escape(t.title)<<'\t'<<escape(t.artist)<<'\t'<<escape(t.album)<<'\t'<<escape(t.type)<<'\t'<<escape(t.path)<<'\t'<<t.size<<'\t'<<t.lastModified<<'\t'<<t.duration<<'\t'<<t.added<<'\n';
 for(const auto& p:s.playlists){o<<"playlist\t"<<escape(p.id)<<'\t'<<escape(p.name);for(const auto& id:p.tracks)o<<'\t'<<escape(id);o<<'\n';}
 for(int fight=0;fight<2;++fight){const auto& sl=fight?s.fight:s.menu;o<<"slot\t"<<(fight?"fight":"menu")<<'\t'<<escape(sl.activePlaylist)<<'\t'<<escape(sl.current)<<'\t'<<sl.position<<'\t'<<sl.cursor;for(const auto& id:sl.queue)o<<'\t'<<escape(id);o<<'\n';}
 return o.str();}
inline std::optional<State> parse(const std::string& content){
 std::istringstream in(content);std::string line;if(!std::getline(in,line)||line!="GuyFightsMusic\t1")return std::nullopt;State s;bool slots[2]{};
 auto num=[](const std::string& v,double& out){try{std::size_t n=0;out=std::stod(v,&n);return n==v.size()&&std::isfinite(out);}catch(...){return false;}};
 auto str=[](const std::string& v)->std::optional<std::string>{return unescape(v);};
 while(std::getline(in,line)){if(line.empty())continue;auto f=split(line);const auto& k=f[0];
  if(k=="builtin"){double v{};if(f.size()!=2||!num(f[1],v))return std::nullopt;s.builtinVersion=int(v);}
  else if(k=="settings"){if(f.size()!=13)return std::nullopt;double v[12]{};for(int i=0;i<12;++i)if(!num(f[std::size_t(i+1)],v[i]))return std::nullopt;auto& g=s.settings;g.enabled=v[0]!=0;g.muted=v[1]!=0;g.shuffle=v[2]!=0;g.autoBattle=v[3]!=0;g.pauseWithGame=v[4]!=0;g.stopAfterMatch=v[5]!=0;g.continueBetweenMatches=v[6]!=0;g.volume=v[7];g.fade=v[8];g.crossfade=v[9];if(v[10]<0||v[10]>2||v[11]<0||v[11]>1)return std::nullopt;g.repeat=static_cast<Repeat>(int(v[10]));g.fightMode=static_cast<FightMode>(int(v[11]));}
  else if(k=="track"){if(f.size()!=12)return std::nullopt;Track t;std::string* fields[]={&t.id,&t.name,&t.title,&t.artist,&t.album,&t.type,&t.path};for(int i=0;i<7;++i){const auto v=str(f[std::size_t(i+1)]);if(!v)return std::nullopt;*fields[i]=*v;}double* nums[]={&t.size,&t.lastModified,&t.duration,&t.added};for(int i=0;i<4;++i)if(!num(f[std::size_t(i+8)],*nums[i]))return std::nullopt;s.tracks.push_back(std::move(t));}
  else if(k=="playlist"){if(f.size()<3)return std::nullopt;Playlist p;const auto id=str(f[1]),name=str(f[2]);if(!id||!name)return std::nullopt;p.id=*id;p.name=*name;for(std::size_t i=3;i<f.size();++i){const auto t=str(f[i]);if(!t)return std::nullopt;p.tracks.push_back(*t);}s.playlists.push_back(std::move(p));}
  else if(k=="slot"){if(f.size()<6||(f[1]!="menu"&&f[1]!="fight"))return std::nullopt;Slot sl;const auto a=str(f[2]),c=str(f[3]);double pos{},cur{};if(!a||!c||!num(f[4],pos)||!num(f[5],cur))return std::nullopt;sl.activePlaylist=*a;sl.current=*c;sl.position=pos;sl.cursor=int(cur);for(std::size_t i=6;i<f.size();++i){const auto t=str(f[i]);if(!t)return std::nullopt;sl.queue.push_back(*t);}const bool fight=f[1]=="fight";if(slots[fight])return std::nullopt;slots[fight]=true;(fight?s.fight:s.menu)=std::move(sl);}
  else return std::nullopt;}
 return normalize(std::move(s));}
}
