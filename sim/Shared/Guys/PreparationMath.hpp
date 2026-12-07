#pragma once
#include "Physics/StandardMask.hpp"
#include <array>
#include <functional>
#include <vector>
#include <cstddef>
namespace gf::prep {
inline constexpr double pi=3.141592653589793,tau=pi*2;
inline double angleDelta(double from,double to){return dm::atan2(dm::sin(to-from),dm::cos(to-from));}
inline bool circleRect(Vec2 p,double radius,HitRect r){return dm::hypot(std::max({r.left-p.x,0.0,p.x-r.right}),std::max({r.top-p.y,0.0,p.y-r.bottom}))<=radius;}
inline int laneAt(double x,double width){return std::clamp(static_cast<int>(std::floor(5*x/std::max(1.0,width))),0,4);}
inline double focusDamage(double time){return std::round(140+5*std::clamp(time/.9,0.0,1.0));}
inline double exposureDamage(double time){return std::round(28+14*std::clamp(time/.6,0.0,1.0));}
inline double consumeProtection(int& layers,double amount,bool hostile,bool sudden,double maxHp){if(layers>0&&amount>0&&hostile&&!sudden&&amount<maxHp){--layers;return 0;}return amount;}
inline double swingAngle(double progress,int facing=1){const double local=-1.48+2.96*std::clamp(progress,0.0,1.0);return facing>0?local:pi-local;}
inline double aimedSwing(double progress,int facing,double tilt){const double local=swingAngle(progress)+tilt;return facing>0?local:pi-local;}
inline bool sweptWeapon(Vec2 origin,double from,double to,double length,HitRect r,double padding){const int count=std::min(24,std::max(1,static_cast<int>(std::ceil(std::abs(to-from)/.06))));r={r.left-padding,r.top-padding,r.right+padding,r.bottom+padding};for(int i=0;i<=count;++i){const double angle=from+(to-from)*i/count;Vec2 axis{dm::cos(angle),dm::sin(angle)};if(segmentRect(origin+axis*(length*.55),axis*(length*.45),r)<=1)return true;}return false;}
inline bool horizontalCone(Vec2 point,int facing,double half,double range,HitRect r){if(!(range>0&&half>0))return false;const double u0=facing>0?r.left-point.x:point.x-r.right,u1=facing>0?r.right-point.x:point.x-r.left,v0=r.top-point.y,v1=r.bottom-point.y,near=v0>0?v0:v1<0?-v1:0;if(u1<0||u0>range||near>range)return false;return std::max({0.0,u0,near/dm::tan(half)})<=std::min(u1,std::sqrt(std::max(0.0,range*range-near*near)))+1e-9;}
inline Vec2 attraction(Vec2 previous,Vec2 from,Vec2 to,double bodyLength,double dt){const auto delta=to-from;const double distance=length(delta),speed=std::min(bodyLength*4.5,distance*12),blend=1-dm::exp(-18*dt);const auto desired=distance>1e-6?delta*(speed/distance):Vec2{};return previous+(desired-previous)*blend;}
struct ChartNote {double time;int lane;double duration;};
struct Chart {const char* id;double duration,travel;std::vector<ChartNote> notes;};
enum class NoteResult {Travel,Hit,Miss};enum class Sustain {None,Holding,Released,Complete};
struct ActiveNote {std::size_t id;int lane;double tail,spawnAt,hitAt,travel,completedAt{};NoteResult result{NoteResult::Travel};Sustain sustain{Sustain::None};};
// perLane (Session 111): a button hits only the notes of its own lane and a held note needs its own lane held; without it one press hits the nearest note of any lane.
struct RhythmControl {bool manual{},pressed{},held{};double window{.12};bool perLane{};std::array<bool,5> lanePressed{},laneHeld{};};
class NoteScheduler {
 const Chart* chart_{};static const Chart& empty(){static const Chart c{"empty",1,2,{}};return c;}
 public:double age{},travel{2};std::size_t next{};std::vector<ActiveNote> notes;
 explicit NoteScheduler(const Chart* chart=nullptr):chart_(chart){travel=this->chart().travel;}
 const Chart& chart()const{return chart_?*chart_:empty();}
 void seek(double position){age=position;notes.clear();const auto& c=chart();next=c.notes.empty()?0:static_cast<std::size_t>(std::floor(position/c.duration))*c.notes.size();while(!c.notes.empty()&&std::floor(double(next)/c.notes.size())*c.duration+c.notes[next%c.notes.size()].time<=position+1e-9)++next;}
 template<class Activate>void advanceTo(double position,Activate activate,RhythmControl control={}){if(!std::isfinite(position)||position<0)return;if(position<age-1e-7){seek(position);return;}const bool jumped=position-age>.5;age=position;const auto& c=chart();if(c.notes.empty())return;const auto cycle=static_cast<std::size_t>(std::floor(age/c.duration));const auto minimum=(cycle>0?cycle-1:0)*c.notes.size();if(next<minimum)next=minimum;
 for(int guard=0;guard<512;++guard){const auto& note=c.notes[next%c.notes.size()];const double hitAt=std::floor(double(next)/c.notes.size())*c.duration+note.time,spawn=hitAt-travel;if(spawn>age+1e-9)break;notes.push_back({next++,note.lane,note.duration,spawn,hitAt,travel});}
 if(control.manual&&control.perLane){
  for(int lane=0;lane<5;++lane){if(!control.lanePressed[std::size_t(lane)])continue;const ActiveNote* candidate=nullptr;for(const auto& n:notes)if(n.lane==lane&&n.result==NoteResult::Travel&&std::abs(n.hitAt-age)<=control.window+1e-9&&(!candidate||std::abs(n.hitAt-age)<std::abs(candidate->hitAt-age)))candidate=&n;
   if(candidate){const std::size_t id=candidate->id;for(auto& n:notes)if(n.id==id){activate(n);n.result=NoteResult::Hit;n.completedAt=age;if(n.tail>0)n.sustain=Sustain::Holding;}}}
  for(auto& n:notes){if(n.result==NoteResult::Travel&&age>n.hitAt+control.window+1e-9){n.result=NoteResult::Miss;n.completedAt=age;}if(n.sustain==Sustain::Holding){if(!control.laneHeld[std::size_t(n.lane)]&&age<n.hitAt+n.tail)n.sustain=Sustain::Released;else if(age>=n.hitAt+n.tail)n.sustain=Sustain::Complete;}}}
 else if(control.manual){if(control.pressed){const ActiveNote* candidate=nullptr;for(const auto& n:notes)if(n.result==NoteResult::Travel&&std::abs(n.hitAt-age)<=control.window+1e-9){if(!candidate||std::abs(n.hitAt-age)<std::abs(candidate->hitAt-age)||(std::abs(n.hitAt-age)==std::abs(candidate->hitAt-age)&&n.hitAt<candidate->hitAt))candidate=&n;}if(candidate){const double hitAt=candidate->hitAt;for(auto& n:notes)if(n.result==NoteResult::Travel&&std::abs(n.hitAt-hitAt)<.001){activate(n);n.result=NoteResult::Hit;n.completedAt=age;if(n.tail>0)n.sustain=Sustain::Holding;}}}
 for(auto& n:notes){if(n.result==NoteResult::Travel&&age>n.hitAt+control.window+1e-9){n.result=NoteResult::Miss;n.completedAt=age;}if(n.sustain==Sustain::Holding){if(!control.held&&age<n.hitAt+n.tail)n.sustain=Sustain::Released;else if(age>=n.hitAt+n.tail)n.sustain=Sustain::Complete;}}}
 else for(auto& n:notes)if(n.result==NoteResult::Travel&&n.hitAt<=age+1e-9){n.result=jumped&&n.hitAt<age-.1?NoteResult::Miss:activate(n)?NoteResult::Hit:NoteResult::Miss;n.completedAt=n.hitAt;}
 std::erase_if(notes,[&](const auto& n){return age>=n.hitAt+std::max(.3,n.tail);});if(notes.size()>128)notes.erase(notes.begin(),notes.end()-128);}
};
struct NotePosition {Vec2 point,hit;double scale,progress;};
inline NotePosition notePosition(const ActiveNote& note,double age,double width,double height){const double spacing=width*.184,bottom=height-width*.16*61/113/2-1,top=std::max(height*.08,bottom-spacing*3.125),progress=std::clamp((age-note.spawnAt)/note.travel,0.0,1.0),depth=progress*progress,scale=.36+.64*depth;return {{width*.5+(note.lane-2)*spacing*scale,top+(bottom-top)*depth},{width*.5+(note.lane-2)*spacing,bottom},scale,progress};}
}
