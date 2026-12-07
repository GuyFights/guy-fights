// What the C++ game draws around the Guys, ported from Rendering/PreparationRenderer.cpp, AddedRenderer.cpp,
// CombatNumbers.cpp and the passes of Renderer.cpp: weapons and effects, the added Guys' cars and weather, the aim arrow,
// particles, damage numbers, shadows and lighting. Each piece becomes a command in arena coordinates for the viewer.
// "behind" is drawn under the Guys, "front" over them.
#pragma once
#include "Gameplay/Simulation.hpp"
#include "Guys/PreparationLayout.hpp"
#include "Guys/ReferenceLayout.hpp"
#include "Guys/BoxingLayout.hpp"
#include "Physics/ActorMasks.hpp"
#include "UI/AbilityHud.hpp"
#include "Gameplay/AimArrow.hpp"
#include "Rendering/AimArrowGeometry.hpp"
#include "Rendering/PercentHealth.hpp"
#include "Guys/DealerLayout.hpp"
#include "Guys/SpecialLayout.hpp"
#include "Guys/EncounterLayout.hpp"
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include "Sprites.hpp"
#include <godot_cpp/variant/packed_vector2_array.hpp>
namespace gfdisplays {
using godot::Array;using godot::Color;using godot::Dictionary;
inline godot::Vector2 at(gf::Vec2 p){return godot::Vector2(float(p.x),float(p.y));}
inline Color rgba(int r,int g,int b,double a=255){return Color(float(r)/255.f,float(g)/255.f,float(b)/255.f,float(std::clamp(a,0.0,255.0)/255.0));}
struct List {
 Array behind,front;
 // file, the point the anchor sits on, size (height 0: from the picture's shape), anchor as a share of the size.
 static Dictionary sprite(const char* file,gf::Vec2 p,double width,double height,double angle=0,double ax=.5,double ay=.5,bool flip=false,bool flipY=false,double alpha=1){
  Dictionary d;d["k"]="sprite";d["file"]=gfsprites::textOf(file?file:"");d["at"]=at(p);d["size"]=godot::Vector2(float(width),float(height));d["anchor"]=godot::Vector2(float(ax),float(ay));d["angle"]=angle*180/gf::prep::pi;d["flip"]=flip;d["flip_y"]=flipY;d["alpha"]=std::clamp(alpha,0.0,1.0);return d;}
 static Dictionary line(gf::Vec2 a,gf::Vec2 b,Color color){Dictionary d;d["k"]="line";d["a"]=at(a);d["b"]=at(b);d["color"]=color;return d;}
 static Dictionary poly(std::initializer_list<gf::Vec2> points,Color color){Dictionary d;d["k"]="poly";godot::PackedVector2Array out;for(const auto& p:points)out.push_back(at(p));d["points"]=out;d["color"]=color;return d;}
 static Dictionary circle(gf::Vec2 p,double radius,Color color){Dictionary d;d["k"]="circle";d["at"]=at(p);d["radius"]=radius;d["color"]=color;return d;}
 static Dictionary ring(gf::Vec2 p,double radius,Color color){Dictionary d;d["k"]="ring";d["at"]=at(p);d["radius"]=radius;d["color"]=color;return d;}
 // anchor: 0 left, 0.5 centred; at is the top of the line.
 static Dictionary text(const std::string& words,gf::Vec2 p,double size,Color color,double anchor){Dictionary d;d["k"]="text";d["text"]=gfsprites::textOf(words);d["at"]=at(p);d["size"]=size;d["color"]=color;d["anchor"]=anchor;return d;}
 // Part of a picture: region in its pixels, box in the arena, turned about pivot (from the box's corner).
 static Dictionary part(const char* file,godot::Rect2 region,double x,double y,double width,double height,double pivotX,double pivotY,double angle,bool flip,Color color){
  Dictionary d;d["k"]="part";d["file"]=gfsprites::textOf(file?file:"");d["region"]=region;d["box"]=godot::Rect2(float(x),float(y),float(width),float(height));d["pivot"]=godot::Vector2(float(pivotX),float(pivotY));d["angle"]=angle*180/gf::prep::pi;d["flip"]=flip;d["color"]=color;return d;}
 // Triangles with a color at every corner.
 struct Mesh {godot::PackedVector2Array points;godot::PackedColorArray colors;godot::PackedInt32Array indices;
  int add(gf::Vec2 p,Color c){points.push_back(at(p));colors.push_back(c);return int(points.size())-1;}
  void triangle(int a,int b,int c){indices.push_back(a);indices.push_back(b);indices.push_back(c);}
  void tri(gf::Vec2 a,gf::Vec2 b,gf::Vec2 c,Color color){triangle(add(a,color),add(b,color),add(c,color));}
  void fan(gf::Vec2 centre,double rx,double ry,Color inner,Color outer,int n){const int first=add(centre,inner);for(int i=0;i<=n;++i){const double a=i*6.283185307179586/n;add({centre.x+std::cos(a)*rx,centre.y+std::sin(a)*ry},outer);}for(int i=1;i<=n;++i)triangle(first,first+i,first+i+1);}
  Dictionary command()const{Dictionary d;d["k"]="mesh";d["points"]=points;d["colors"]=colors;d["indices"]=indices;return d;}};
};
// The settings that decide what is drawn.
struct Options {bool shadows{},lighting{},aim{true};double lightingStrength{50},aimOpacity{1};};
inline const char* fx(const std::string& key){return gfsprites::effect(key);}
// RC Car Guy's cars, Weather Guy's events, Mouse Guy's pole and the other pieces of the added Guys (AddedRenderer.cpp).
inline double unit(int a,int b){const double v=std::sin(a*12.9898+b*78.233)*43758.5453;return v-std::floor(v);}
inline void added(const gf::Simulation& w,List& out){
 using namespace gf;constexpr double pi=3.14159265358979323846;
 const double left=w.area.left,top=w.area.top,width=w.area.right-w.area.left,height=w.area.bottom-w.area.top;
 const auto picture=[&](Guy guy,std::size_t frame)->const char*{const auto& c=definition(guy);return frame<c.frames.size()?gfskins::file(guy,frame,c.frames[frame].file):nullptr;};
 // A picture centred on a point, turned by degrees.
 const auto draw=[&](Array& list,const char* file,Vec2 p,double wide,double tall,double degrees,double alpha=1){if(file)list.push_back(List::sprite(file,p,wide,tall,degrees*pi/180,.5,.5,false,false,alpha));};
 for(const auto& car:w.rcCars){const Vec2 p=car.position;const auto& c=definition(Guy::RCCar);const double length=c.value("carLength",56),wide=c.value("carWidth",30);
  draw(out.behind,picture(Guy::RCCar,car.team%2==0?1:2),p,length,wide,car.heading*180/pi,car.orphan?std::clamp(car.linger/.5,0.0,1.0):1.0);
  if(car.honkFlash>0){const double k=1-car.honkFlash/.4;out.behind.push_back(List::ring(p,c.value("honkRadius",260)*k,rgba(255,235,120,200*(1-k))));}}
 for(const auto& s:w.syringes){const Vec2 tip=s.position;const double length=definition(Guy::DrGuy).value("syringeLength",128),angle=std::atan2(s.dir.y,s.dir.x)*180/pi;draw(out.front,picture(Guy::DrGuy,s.filled?1:2),tip-s.dir*(length*(s.wall?.35:.5)),length,length*.28,angle);}
 for(const auto& f:w.fighters)if(f.guy==Guy::DrGuy&&f.alive()&&f.active){bool busy=false;for(const auto& s:w.syringes)if(s.owner==f.id&&!s.done)busy=true;if(busy)continue;const auto shape=actorShape(f);const double length=definition(Guy::DrGuy).value("syringeLength",128)*.55;draw(out.front,picture(Guy::DrGuy,2),f.position+Vec2{-shape.width*.4,shape.height*.1},length,length*.28,90);}
 // A Henchman's punching arm.
 for(const auto& f:w.fighters)if(f.guy==Guy::Henchman&&f.alive()&&f.punchTimer>0){const char* arm=picture(Guy::Henchman,8);if(!arm)continue;const auto shape=actorShape(f);const double angle=f.punchAngle;const bool toLeft=std::cos(angle)<0;
  const Vec2 pivot=f.position+Vec2{(toLeft?-1:1)*shape.width*.12,-shape.height*.10};const double grow=std::clamp((.22-f.punchTimer)/.05,0.0,1.0),length=shape.width*.74*(.5+.5*grow),thick=length*54.0/143;
  out.front.push_back(List::sprite(arm,pivot,length,thick,angle,0,toLeft?1-.639:.639,false,toLeft));}
 // An electric swatter's sparks.
 for(const auto& f:w.fighters)if(f.alive()&&f.shockTimer>0){const auto b=actorBounds(f);const int tick=int(f.shockTimer*40);
  for(int k=0;k<8;++k){double x=b.left+unit(f.id*7+k,tick)*(b.right-b.left),y=b.top+unit(f.id*13+k,tick+31)*(b.bottom-b.top);
   for(int seg=0;seg<5;++seg){const double nx=x+(unit(f.id+k*5+seg,tick+7)-.5)*36,ny=y+(unit(f.id+k*3+seg,tick+13)-.5)*36;Dictionary spark=List::line({x,y},{nx,ny},rgba(110,225,255));spark["add"]=true;spark["width"]=2.0;out.front.push_back(spark);x=nx;y=ny;}}}
 // Time Traveler Guy?'s starburst.
 for(const auto& f:w.fighters){if(f.guy!=Guy::TimeTraveler||f.special.burst<=0||(!f.alive()&&!f.special.visitor))continue;const auto body=actorShape(f);const Vec2 c=f.position;const double life=std::clamp(f.special.burst/.5,0.0,1.0),r0=body.height*(.55+.35*(1-life)),turn=w.elapsed*1.6;const int spikes=14;
  List::Mesh mesh;mesh.add(c,Color(.9f,.97f,1.f,float(.85*life)));for(int i=0;i<spikes*2;++i){const double a=turn+i*pi/spikes,rr=(i%2?.55:1.0)*r0;mesh.add({c.x+std::cos(a)*rr,c.y+std::sin(a)*rr},i%2?Color(.55f,.82f,1.f,float(.55*life)):Color(.35f,.7f,1.f,0));}for(int i=0;i<spikes*2;++i)mesh.triangle(0,1+i,1+(i+1)%(spikes*2));out.front.push_back(mesh.command());}
 for(const auto& e:w.weatherEvents){const double t=e.age-e.announce;if(t<0||t>e.duration+.5)continue;
  if(e.kind==0){for(int i=0;i<26;++i)out.front.push_back(List::circle({left+unit(i,e.owner+1)*width,top+std::fmod(t*520+unit(i,7)*height,height)},4.5,rgba(225,232,240,235)));}
  else if(e.kind==1){for(int i=0;i<22;++i)out.front.push_back(List::circle({left+std::fmod(t*420+unit(i,3)*width,width),top+unit(i,5)*height+std::sin(t*3+i)*18},3.2,i%2?rgba(120,170,70,235):rgba(170,120,60,235)));}
  else if(e.kind==3){const double fade=std::clamp(std::min(t,e.duration-t)/.4,0.0,1.0);List::Mesh mesh;const Color wash=rgba(255,236,205,96*fade);mesh.tri({left,top},{left+width,top},{left+width,top+height},wash);mesh.tri({left,top},{left+width,top+height},{left,top+height},wash);
   for(int i=0;i<9;++i){const double a0=pi*(.12+.76*i/9.0),a1=a0+pi*.76/9.0*.45;mesh.tri({left+width*.5,top-60},{left+width*.5+std::cos(a0)*width*2,top-60+std::sin(a0)*height*2.4},{left+width*.5+std::cos(a1)*width*2,top-60+std::sin(a1)*height*2.4},Color(1.f,.93f,.62f,float(.13*fade)));}out.front.push_back(mesh.command());}
  else if(e.kind==2){
   if(t<.2){List::Mesh mesh;const Color white=rgba(255,255,255,255*(1-t/.2));mesh.tri({left,top},{left+width,top},{left+width,top+height},white);mesh.tri({left,top},{left+width,top+height},{left,top+height},white);out.front.push_back(mesh.command());}
   else if(e.strikeTarget>=0&&e.strikeTarget<int(w.fighters.size())){const auto& victim=w.fighters[std::size_t(e.strikeTarget)];const Vec2 from{victim.position.x+60,top},to=victim.position;Vec2 last=from;for(int i=1;i<=8;++i){const double k=i/8.0;Vec2 next=from+(to-from)*k;if(i<8)next.x+=(unit(i,e.owner)-.5)*50;Dictionary bolt=List::line(last,next,rgba(210,225,255,255*std::clamp(1-(t-.2)/.3,0.0,1.0)));bolt["width"]=3.0;out.front.push_back(bolt);last=next;}}}}
 // The Guy in Charge's cane and rockets.
 for(const auto& f:w.fighters){if(f.guy!=Guy::GuyInCharge||!f.alive()||f.special.vanish>0||f.added.phase!=0||f.added.progress<=0)continue;const Vec2 d=f.added.point;const double distance=std::max(1.0,length(d)),angle=std::atan2(d.y,d.x)*180/pi;draw(out.front,picture(Guy::GuyInCharge,2),f.position+d*.5,distance,distance*.53,angle,std::clamp(f.added.progress/.25,0.0,1.0));}
 for(const auto& r:w.rockets){const Vec2 p=r.position;const double fadeK=r.exploded?std::clamp(1-r.fade/definition(Guy::GuyInCharge).value("trailSeconds",1.2),0.0,1.0):1.0;
  Dictionary trail=List::line(r.origin,p,rgba(170,170,175,150*fadeK));trail["width"]=5.0;out.front.push_back(trail);
  if(!r.exploded)draw(out.front,picture(Guy::GuyInCharge,3),p,78,13,std::atan2(r.velocity.y,r.velocity.x)*180/pi);
  else if(r.fade<.4){const double k=r.fade/.4,radius=definition(Guy::GuyInCharge).value("blastRadius",100)*(.35+.65*k);out.front.push_back(List::circle(p,radius,rgba(255,140,30,200*(1-k))));out.front.push_back(List::circle(p,radius*.6,rgba(255,230,120,230*(1-k))));}}
 // Mouse Guy's pole, cursor and right-click menu.
 for(const auto& f:w.fighters){if(f.guy!=Guy::Mouse||!f.alive())continue;const auto& a=f.added;
  if(a.menuTimer>0)draw(out.behind,picture(Guy::Mouse,4),a.menu+Vec2{75.5,100},151,200,0);
  if(length(a.point)<1)continue;const Vec2 from=f.position;const double k=std::clamp(a.progress,0.0,1.0),S=std::max(1.0,length(a.point)),angle=std::atan2(a.point.y,a.point.x)*180/pi;const Vec2 along=a.point*(1/S);const Vec2 tip=from+along*(S*(.45+.55*k));
  draw(out.front,picture(Guy::Mouse,1),tip-along*(S*.5),S,7,angle);
  const int phase=a.phase;const double glow=phase==2?1.0:phase==3?std::clamp(a.progress,0.0,1.0):0.0;
  if(phase==2)draw(out.front,picture(Guy::Mouse,3),tip-along*44,88,65,angle);else draw(out.front,picture(Guy::Mouse,2),tip-along*41,83,53,angle);
  if(glow>0){out.front.push_back(List::circle(tip,30,rgba(255,240,120,55*glow)));out.front.push_back(List::circle(tip,19,rgba(255,245,170,110*glow)));out.front.push_back(List::circle(tip,9,rgba(255,255,230,210*glow)));}}
}
// The aim arrow: an outline toward where the shot goes, filling as the attack gets ready.
inline void aimArrows(const gf::Simulation& w,List& out,double op){
 using namespace gf;using namespace gf::aimarrow;
 const auto color=[](Rgb c,double a){return Color(float(c.r/255),float(c.g/255),float(c.b/255),float(std::clamp(a,0.0,1.0)));};
 for(const auto& f:w.fighters){const auto view=aim::view(w,f,&w.lastInputFrame());if(!view.shown)continue;const bool ready=view.ready>=1-1e-9;
  const auto body=actorShape(f);const Vec2 pos=f.position+collisionOffset(f);const Vec2 dir=view.direction;const Shape shape=shapeFor(body.height);const Vec2 base=pos+dir*(body.height*.30);
  const auto fill=[&](const Polygon& local,Color c){if(local.size()<3)return;List::Mesh mesh;for(auto p:local)mesh.add(toWorld(base,dir,p),c);for(int i=1;i+1<int(local.size());++i)mesh.triangle(0,i,i+1);out.behind.push_back(mesh.command());};
  const auto lines=[&](const Polygon& local,Color c,double thick){for(std::size_t i=0;i<local.size();++i){Dictionary d=List::line(toWorld(base,dir,local[i]),toWorld(base,dir,local[(i+1)%local.size()]),c);d["width"]=thick;out.behind.push_back(d);}};
  const auto whole=outline(shape);fill(whole,color({10,20,35},.30*op));
  for(const auto& piece:fillPieces(shape,ready?1.0:view.ready))fill(piece,color(ready?readyColor:fillingColor,(ready?.90:.82)*op));
  if(hatched(view.ready))for(const auto& stripe:hatch(shape,view.ready,9*std::clamp(body.height/162.4,.5,2.0)))fill(stripe,color(hatchColor,.85*op));
  const Rgb rim=view.players>1?playerColors[std::size_t(std::clamp(view.player,1,4)-1)]:outlineColor;lines(whole,color(rim,.80*op),1.5);
  if(view.players>1){const Rgb mark=playerColors[std::size_t(std::clamp(view.player,1,4)-1)];const double r=9*std::clamp(body.height/162.4,.5,2.0);const auto disc=[&](double radius,double cx,int n){Polygon p;for(int i=0;i<n;++i){const double a=i*6.283185307179586/n;p.push_back({cx+std::cos(a)*radius,std::sin(a)*radius});}return p;};
   fill(disc(r,-r*.2,20),color({20,20,28},.85*std::max(op,.5)));fill(disc(r-1.6,-r*.2,20),color(mark,.95*std::max(op,.5)));const int n=std::clamp(view.player,1,4);for(int k=0;k<n;++k)fill(disc(r*.2,-r*.2+(k-(n-1)/2.0)*r*.42,8),color({20,20,28},.95*std::max(op,.5)));}}
}
inline List collect(const gf::Simulation& w,const gf::Bindings& bindings,const Options& options){
 using namespace gf;List out;const double areaWidth=w.area.right-w.area.left,areaHeight=w.area.bottom-w.area.top;
 const auto particles=[&](bool rear){if(!w.visualEffects.settings.particles)return;for(const auto& p:w.visualEffects.particles)if(p.rear==rear){const auto c=p.color;(rear?out.behind:out.front).push_back(List::circle(p.position,fx::radius(p),rgba(int(c>>16&255),int(c>>8&255),int(c&255),fx::opacity(p)*255)));}};
 if(options.shadows){List::Mesh mesh;for(const auto& f:w.fighters){if(!f.alive()||f.entering)continue;const auto body=actorShape(f);mesh.fan({f.position.x+5,f.position.y+body.height*.42+8},body.width*.9*.5,body.height*.13,Color(0,0,0,.3f),Color(0,0,0,0),32);}if(!mesh.points.is_empty())out.behind.push_back(mesh.command());}
 particles(true);
 static const char* colors[]={"green","red","yellow","blue","orange"};
 int keyboards=0;for(const auto& f:w.fighters)if(f.guyType==GuyType::Player&&f.player.device==Device::Keyboard)++keyboards;
 for(const auto& f:w.fighters){if(!f.alive()||!isPreparation(f.guy))continue;const auto& r=f.preparation;const auto b=preparationBody(f);const double h=b.bottom-b.top,bw=b.right-b.left;const Vec2 center{(b.left+b.right)/2,(b.top+b.bottom)/2};
  if(f.guy==Guy::Camera&&r.cameraAction){const double heading=f.facing>0?0:prep::pi;
   const double vision=std::clamp((r.cameraAge-.16)/2.0,0.0,1.0);const Color color=r.flash?Color(1,1,.88f,.7f):Color(193/255.f,7/255.f,38/255.f,float(.31+.69*vision));
   for(int i=0;i<32;++i){const double a=heading-r.half+2*r.half*i/32,z=heading-r.half+2*r.half*(i+1)/32;
    out.behind.push_back(List::poly({r.lens,{r.lens.x+std::cos(a)*h*3.2,r.lens.y+std::sin(a)*h*3.2},{r.lens.x+std::cos(z)*h*3.2,r.lens.y+std::sin(z)*h*3.2}},color));}
   if(!r.flash){const Vec2 dot{b.left+bw*.08+6,b.bottom+11};out.behind.push_back(List::circle(dot,6,rgba(215,10,10)));out.behind.push_back(List::text("REC",{dot.x+9,dot.y-9},15,rgba(215,10,10),0));}}
  if(f.guy==Guy::Guitar){const double width=w.area.right-w.area.left,height=w.area.bottom-w.area.top;const Vec2 origin{w.area.left,w.area.top};const double age=r.notes.age;
   const auto lanePoint=[&](int lane){prep::ActiveNote n{};n.lane=lane;n.travel=2;return prep::notePosition(n,2,width,height).hit+origin;};
   for(int lane=0;lane<5;++lane){prep::ActiveNote n{};n.lane=lane;n.travel=2;n.spawnAt=0;const auto top=prep::notePosition(n,0,width,height),hit=prep::notePosition(n,2,width,height);out.behind.push_back(List::line(top.point+origin,hit.hit+origin,rgba(235,235,235,200)));}
   for(int lane=0;lane<5;++lane)out.behind.push_back(List::sprite(fx(std::string("guitar_receptor_")+colors[lane]),lanePoint(lane),width*.16,0));
   for(const auto& n:r.notes.notes){if(n.tail<=0||n.result==prep::NoteResult::Miss)continue;
    const double first=n.result==prep::NoteResult::Hit?std::max(n.hitAt,age):n.hitAt,last=n.hitAt+n.tail;if(n.result==prep::NoteResult::Hit&&n.sustain!=prep::Sustain::Holding)continue;
    for(double t=last;t>=first-1e-9;t-=.07){prep::ActiveNote v=n;v.hitAt=t;v.spawnAt=t-n.travel;const auto p=prep::notePosition(v,age,width,height);if(p.progress<=0)continue;out.behind.push_back(List::sprite(fx(std::string("guitar_note_")+colors[n.lane]),p.point+origin,width*.13*p.scale,0));}}
   for(const auto& n:r.notes.notes)if(n.result==prep::NoteResult::Travel){const auto p=prep::notePosition(n,age,width,height);out.behind.push_back(List::sprite(fx(std::string("guitar_note_")+colors[n.lane]),p.point+origin,width*.13*p.scale,0));}
   // which button presses which lane, on the receptors
   if(f.guyType==GuyType::Player){PlayerConfig shown=f.player;shown.sharedKeyboard=keyboards>1;std::array<GuitarLaneIcon,5> icons;
    if(guitarLaneIcons(shown,bindings,icons))for(int lane=0;lane<5;++lane){const auto& icon=icons[std::size_t(lane)];if(icon.text=="-")continue;const Vec2 p=lanePoint(lane);
     if(icon.kind==2&&icon.button>=0){static const char* family[3]={"xbox","nintendo","playstation"};static const char* part[8]={"a","b","x","y","lb","rb","lt","rt"};
      out.behind.push_back(List::sprite(fx(std::string("pad_")+family[std::clamp(icon.family,0,2)]+"_"+part[icon.button]),p,icon.button<4?30:34,0));}
     else{Dictionary key;key["k"]="key";key["at"]=at(p);key["text"]=gfsprites::textOf(icon.text);key["mouse"]=icon.kind==1;out.behind.push_back(key);}}}
   {static const int puff[5][3]={{40,220,60},{235,40,40},{250,220,40},{50,110,255},{255,140,30}};std::array<double,5> glow{};
    for(const auto& n:r.notes.notes){if(n.result!=prep::NoteResult::Hit)continue;double g=0;if(n.sustain==prep::Sustain::Holding&&age<n.hitAt+n.tail)g=1;else if(age-n.completedAt>=0&&age-n.completedAt<.25)g=1-(age-n.completedAt)/.25;glow[std::size_t(n.lane)]=std::max(glow[std::size_t(n.lane)],g);}
    for(int lane=0;lane<5;++lane){const double g=glow[std::size_t(lane)];if(g<=0)continue;const Vec2 p=lanePoint(lane);
     out.behind.push_back(List::circle(p,width*.07*(1.5-g*.5),rgba(puff[lane][0],puff[lane][1],puff[lane][2],110*g)));
     out.behind.push_back(List::sprite(fx("guitar_flame"),{p.x,p.y+width*.02},width*.075,0,0,.5,.95,false,false,g));}}
   for(const auto& [victim,pull]:w.guitarPulls){if(pull.owner!=f.id||victim<0||victim>=int(w.fighters.size()))continue;const auto& t=w.fighters[std::size_t(victim)];if(!t.alive())continue;out.behind.push_back(List::ring(t.position,actorShape(t).height*.75,rgba(250,250,250,210)));}}
  if(f.guy==Guy::Knight||f.guy==Guy::Pirate){const bool axe=f.guy==Guy::Knight;const bool victory=w.phase==Phase::Finished&&w.winner==f.team;
   if(!victory&&(!axe||(r.swinging&&r.swingAge<=.26))){const double length=h*(axe?1.12:1);const Vec2 pivot=center+Vec2{(axe?.18*f.facing:-.34*(r.autoTurnCutlass?-f.facing:1))*bw,(axe?.05:.18)*h};
    out.front.push_back(List::sprite(fx(axe?"knight_axe_visible":"pirate_cutlass"),pivot,axe?length:length*.557,axe?length*128/262:length,r.angle+(axe?.4:1.97),axe?.1:.78,axe?.8:.9));}
   if(!axe&&!victory&&!r.disableFlintlock)out.front.push_back(List::sprite(fx("pirate_pistol"),center+Vec2{bw*.34-r.recoil*h*.1,h*.18},h*.8,h*.8*57/133,0,.12,.5));}
  if(f.guy==Guy::Fireworks&&r.fireArmed)out.front.push_back(List::text("ARMED",{f.position.x-22,b.top-20},11,rgba(17,17,17),0));
 }
 for(const auto& f:w.fighters){if(!f.alive()||!isReference(f.guy))continue;const auto& r=f.reference;const auto shape=actorShape(f);const auto center=f.position+collisionOffset(f);
  if(f.guy==Guy::Blacksmith&&(r.phase==ReferencePhase::Armed||r.phase==ReferencePhase::Swing)){const double swing=r.phase==ReferencePhase::Swing?std::clamp(r.phaseAge/.28,0.0,1.0):0;const auto held=referenceLayout::sword(center,shape.width,shape.height,r.facing,swing);out.front.push_back(List::sprite(fx("blacksmith-sword"),held.point,held.width,held.height,held.angle,held.ax,held.ay,held.flip));}
  if(f.guy==Guy::Megaphone&&r.drop>0){const auto held=referenceLayout::horn(center,shape.width,shape.height,r.drop);out.front.push_back(List::sprite(fx("megaphone-horn"),held.point,held.width,held.height,held.angle,held.ax,held.ay,false,false,held.opacity));}}
 // Detective Guy's tape, laid along its line.
 for(const auto& f:w.fighters){if(!f.alive()||!isReference(f.guy))continue;const auto& r=f.reference;
  if(f.guy==Guy::Detective&&r.tapeActive){const Vec2 end=r.tapeSetup?f.position:r.tapeB;Dictionary tape;tape["k"]="tape";tape["file"]=gfsprites::textOf(fx("detective-tape"));tape["a"]=at(r.tapeA);tape["b"]=at(end);tape["width"]=r.tapeWidth;out.front.push_back(tape);}}
 for(const auto& f:w.fighters){const auto& n=f.next;const auto& e=f.encounter;
  if(f.alive()&&f.guy==Guy::Sentient){const double scale=162.4/163,angle=e.aim-std::atan2(-17.0,138.0);out.behind.push_back(List::sprite(fx("sentient-guy-arm"),f.position+Vec2{0,162.4*.23},144*scale,72*scale,angle,4.0/144,48.0/72));}
  if(f.alive()&&f.guy==Guy::Blind&&n.pending){const double progress=std::clamp(n.age/.22,0.0,1.0),side=std::cos(n.angle)>=0?1:-1,pose=progress<.14?-1.02-.12*std::pow(progress/.14,2)*(3-2*progress/.14):progress<.70?-1.14+2.04*(1-std::pow(1-(progress-.14)/.56,3)):.90-.24*std::pow((progress-.70)/.30,2)*(3-2*(progress-.70)/.30);
   out.front.push_back(List::sprite(fx("blind-cane"),f.position+Vec2{side*.06*162.4,(.19-.035*std::sin(progress*prep::pi))*162.4},162.4*1.12,162.4*1.12*11/199,n.angle+pose*side,0,.5));out.front.push_back(List::sprite(fx("blind-alert"),f.position+Vec2{0,-115},162.4*.34*20/74,162.4*.34));}
  if(e.blast){const auto body=actorShape(f);const double size=encounterLayout::blastSize(body.width,body.height,w.area);out.behind.push_back(List::sprite(fx("scorch"),e.blastPoint,size*.42,size*.42,0,.5,.5,false,false,.85*std::clamp((e.blastAge/.9-.45)/.55,0.0,1.0)));
   if(e.blastAge<.9){const double progress=e.blastAge/.9,scale=progress<.35?.3+.7*progress/.35:1+.15*(progress-.35)/.65;out.front.push_back(List::sprite(fx("explosion"),e.blastPoint,size*scale,size*scale,0,.5,.5,false,false,progress<.35?1:(1-progress)/.65));}}
  // Exploding Guy's fuse, in its own digits.
  if(f.alive()&&f.guy==Guy::Exploding){char value[32];std::snprintf(value,sizeof value,"%.2f",e.bombSpent?0.0:e.bombArmed?std::max(0.0,e.remaining):10.0);const auto p=f.position;const double x=p.x-47.5,y=p.y+actorShape(f).height/2;
   List::Mesh frame;frame.tri({x,y},{x+95,y},{x+95,y+27},rgba(136,136,136));frame.tri({x,y},{x+95,y+27},{x,y+27},rgba(136,136,136));frame.tri({x+1,y+1},{x+94,y+1},{x+94,y+26},rgba(18,0,0));frame.tri({x+1,y+1},{x+94,y+26},{x+1,y+26},rgba(18,0,0));out.front.push_back(frame.command());
   const std::string label=value;const bool hurry=e.bombArmed&&e.remaining<2;for(std::size_t i=0;i<label.size();++i){const int glyph=label[i]=='.'?10:label[i]-'0';out.front.push_back(List::part(fx("fuse-digits"),godot::Rect2(float(glyph*24),0,24,32),p.x-label.size()*6+i*12-2,y-1,24,32,0,0,0,false,rgba(255,hurry?176:51,hurry?64:51)));}}
  if(f.alive()&&e.flash>0){const double reach=f.guy==Guy::Sentient?std::hypot(138.0,-17.0)*162.4/163:162.4*.75;const Vec2 pivot=f.position+Vec2{0,162.4*(f.guy==Guy::Sentient?.23:.2)};out.front.push_back(List::sprite(fx("flash"),pivot+Vec2{std::cos(e.aim),std::sin(e.aim)}*reach,162.4*.22,162.4*.22*40/57));}}
 for(const auto& f:w.fighters){if(!f.alive())continue;const auto& r=f.special;
  if(r.vanish>0&&w.visualEffects.settings.particles){const auto body=actorShape(f);const auto puff=specialLayout::puff(f.position,body.width,body.height,.5-r.vanish);out.front.push_back(List::sprite(fx("magician-smoke"),puff.point,puff.size,puff.size,0,.5,.5,false,false,puff.opacity));}
  if(f.guy==Guy::Boxing&&r.flurry&&r.pose>0&&r.dodge<=0){const auto& c=definition(f.guy);const auto& frame=c.frames[std::min<std::size_t>(std::size_t(std::max(0,f.pose)),c.frames.size()-1)];const auto body=actorShape(f);
   const int order[]={1,2,0};for(int i:order){const auto arm=boxingLayout::model(f.position,body.width,body.height,frame.left,frame.top,frame.width,frame.height,f.facing,r.aim,f.animationTime,i);const auto material=boxingLayout::raster(arm);
    if(i&&!w.visualEffects.settings.particles)continue;
    out.behind.push_back(List::sprite(fx(i?"boxing-arm-trail-blur":"boxing-arm-main-blur"),arm.point,material.width,material.height,arm.rotation,material.ax,material.ay,false,arm.flipY,arm.opacity));}}
  // Dealer Guy's hand, discards and the name of what they made.
  if(f.guy==Guy::Dealer){const auto shape=actorShape(f);const Vec2 centre=f.position;
   const auto card=[&](gf::Card c,Vec2 p,double size,double flip,bool back,double opacity){if(size<=0||opacity<=0)return;const int index=back?56:std::clamp(c.suit,0,3)*14+std::clamp(c.rank,1,14)-1;const double scale=size/40,width=56*scale*std::abs(flip),height=56*scale;
    out.front.push_back(List::part(fx("dealer-cards-atlas"),godot::Rect2(float(index%8*168),float(index/8*168),168,168),p.x-width/2,p.y-28*scale,width,height,width/2,height/2,0,flip<0,Color(1,1,1,float(std::clamp(opacity,0.0,1.0)))));};
   if(r.handActive){const auto flip=dealerLayout::flip(r.handAge);for(int i=0;i<r.spawned;++i){if(r.handRevealed&&r.score.damage[i]<=0)continue;const auto position=dealerLayout::position(centre,shape.width,shape.height,w.area,i,r.handAge);card(r.cards[i],position.point,position.radius*2,flip.scale,flip.back,1);}}
   for(const auto& d:r.discards)card(d.card,dealerLayout::discard(d.point,d.radius,d.age,d.duration),d.radius*2,1,false,std::max(0.0,1-d.age/d.duration));
   if(r.noticeActive){const auto position=dealerLayout::position(centre,shape.width,shape.height,w.area,2,1e10);Dictionary notice;notice["k"]="notice";notice["text"]=gfsprites::textOf(std::string(r.noticeName)+"! (x"+std::to_string(r.noticeMultiplier)+")");notice["size"]=20*position.scale;notice["x"]=position.point.x;notice["y"]=position.point.y+position.radius+5*position.scale;notice["area"]=godot::Rect2(float(w.area.left),float(w.area.top),float(areaWidth),float(areaHeight));notice["alpha"]=std::clamp((r.noticeDuration-r.noticeAge)/.3,0.0,1.0);out.front.push_back(notice);}}}
 for(const auto& e:w.referenceEffects)if(e.kind==ReferenceEffectKind::CoolCatch&&e.owner>=0&&e.owner<int(w.fighters.size())){const auto& owner=w.fighters[std::size_t(e.owner)];const double t=e.age<.16?std::clamp(e.age/.16,0.0,1.0):std::clamp((.48-e.age)/.32,0.0,1.0),scale=e.age<.16?1-std::pow(1-t,3):t*t*(3-2*t);if(scale>0)out.behind.push_back(List::sprite(fx("cool-catch"),owner.position,e.amount*scale,e.amount*201/280*scale));}
 for(const auto& e:w.nextEffects){const double height=std::max(96.0,e.point.y-w.area.top+162.4*.24);out.front.push_back(List::sprite(fx("priest-lightning"),{e.point.x,w.area.top+height/2},height*67/495,height));}
 for(const auto& e:w.referenceEffects){
  if(e.kind==ReferenceEffectKind::Wave){const double radius=std::max(1.0,1300*e.scale*e.age);out.front.push_back(List::ring(e.point,radius,rgba(255,255,255,207*std::pow(std::max(0.0,1-e.age/e.duration),1.5))));}
  else if(e.kind==ReferenceEffectKind::Muzzle)out.front.push_back(List::sprite(fx("shotgun-muzzle"),e.point,50*e.scale,42*e.scale,e.angle,.5,.5,false,false,std::clamp(1-e.age/e.duration,0.0,1.0)));
  else if(e.kind==ReferenceEffectKind::ForgeNumber&&e.owner>=0&&e.owner<int(w.fighters.size())){const auto& owner=w.fighters[std::size_t(e.owner)];const auto layout=referenceLayout::forgeNumber(owner.position,actorShape(owner).height,e.age,e.duration);Dictionary n;n["k"]="centred";n["text"]=gfsprites::textOf("+"+std::to_string(int(e.amount))+" damage");n["at"]=at(layout.point);n["size"]=layout.fontSize*layout.scale;n["color"]=rgba(41,244,20,255*layout.opacity);out.front.push_back(n);}
  // Bowling Guy's strike names.
  else if(e.kind==ReferenceEffectKind::Announcement&&e.owner>=0&&e.owner<int(w.fighters.size())){const int streak=std::clamp(e.streak,0,10),length=streak==0?7:streak==1?7:streak==2?12:streak==3?12:streak==10?12:11;const double progress=std::clamp(e.age/e.duration,0.0,1.0),scale=std::min(1.0,e.age/.1)*(1+.08*std::sin(progress*prep::pi)),font=std::min(areaHeight*.115,areaWidth/std::max(7.0,length*.66));
   Dictionary n;n["k"]="banner";n["file"]=gfsprites::textOf(fx("bowling-"+std::to_string(streak)));n["at"]=at({(w.area.left+w.area.right)/2,w.area.top+areaHeight*(.22+w.fighters[std::size_t(e.owner)].team*.055)-12*progress});n["factor"]=font/200*scale;n["alpha"]=std::clamp((1-progress)/.22,0.0,1.0);out.front.push_back(n);}}
 for(const auto& e:w.effects){if(e.owner<0||e.owner>=int(w.fighters.size()))continue;const auto& owner=w.fighters[std::size_t(e.owner)];const auto b=preparationBody(owner);const double h=b.bottom-b.top;
  if(e.kind==PreparationEffectKind::Fuse){out.front.push_back(List::sprite(fx("fireworks_rocket"),e.point,h*.13,h*.35,e.angle+prep::pi*1.5));out.front.push_back(List::circle(e.point-Vec2{std::cos(e.angle),std::sin(e.angle)}*(h*.18),1.5+std::sin(e.age*35),rgba(255,246,154)));}
  if(e.kind==PreparationEffectKind::Embedded||e.kind==PreparationEffectKind::Loose)out.front.push_back(List::sprite(fx("cactus_spike"),e.point-Vec2{std::cos(e.angle),std::sin(e.angle)}*(164*.16*.35),164*.12,164*.16,e.angle+128*prep::pi/180));
  if(e.kind==PreparationEffectKind::Stars&&e.target>=0&&e.target<int(w.fighters.size())){const auto& target=w.fighters[std::size_t(e.target)];for(int i=0;i<3;++i)out.front.push_back(List::sprite(fx("camera_stun_star"),target.position+Vec2{(i-1)*65.0,-93-std::sin(e.age*12+i)*6},162.4*.15,162.4*.13));}
  if(e.kind==PreparationEffectKind::Burst){static const int palette[5][3]={{66,230,40},{238,41,44},{255,233,40},{50,131,255},{255,152,40}};const double t=1-e.age/e.duration;for(int i=0;i<30;++i)for(int j=1;j<=6;++j){const double angle=i*prep::tau/30,d=e.radius*std::clamp(e.age/.6,0.0,1.0)*j/6;const auto* c=palette[i%5];out.front.push_back(List::circle(e.point+Vec2{std::cos(angle)*d,std::sin(angle)*d+d*d/(e.radius*8)},std::max(1.0,3*t),rgba(c[0],c[1],c[2],255*t*.8*j/6)));}}
  if(e.kind==PreparationEffectKind::Trail||e.kind==PreparationEffectKind::Smoke){const double t=1-e.age/e.duration;const bool smoke=e.kind==PreparationEffectKind::Smoke;out.front.push_back(List::circle(e.point,smoke?8+22*(1-t):4,smoke?rgba(221,221,221,255*t*.5):rgba(255,226,146,255*t*.5)));}}
 added(w,out);
 if(options.aim&&options.aimOpacity>.001)aimArrows(w,out,std::clamp(options.aimOpacity,0.0,1.0));
 particles(false);
 // Lighting: darker edges, a soft glow around every Guy and over lava and healing zones.
 if(options.lighting){const double ww=areaWidth,hh=areaHeight;const double opacity=options.lightingStrength/100*.48,cx=w.area.left+ww*.5,cy=w.area.top+hh*.45,r0=std::min(ww,hh)*.1,r1=std::max(ww,hh)*.75;List::Mesh mesh;const int rings=24,n=48;
  const auto ringAt=[&](double radius,int i){const double a=i*6.283185307179586/n;return Vec2{cx+std::cos(a)*radius,cy+std::sin(a)*radius};};
  const auto band=[&](double ra,double rb,double ca,double cb){for(int i=0;i<n;++i){const Color a(0,0,0,float(ca)),b(0,0,0,float(cb));const int p0=mesh.add(ringAt(ra,i),a),p1=mesh.add(ringAt(rb,i),b),p2=mesh.add(ringAt(rb,i+1),b),p3=mesh.add(ringAt(ra,i+1),a);mesh.triangle(p0,p1,p2);mesh.triangle(p0,p2,p3);}};
  for(int k=0;k<rings;++k)band(r0+(r1-r0)*k/rings,r0+(r1-r0)*(k+1)/rings,opacity*k/rings,opacity*(k+1)/rings);
  const double corner=std::hypot(ww,hh)/2;if(corner>r1)band(r1,corner*1.6,opacity,opacity);
  for(const auto& z:w.terrainSetup.zones){if(z.type!=terrain::Type::Lava&&z.type!=terrain::Type::Healing)continue;const auto b=terrain::bounds(z,w.area);const double r=std::max(b.right-b.left,b.bottom-b.top);const Color in=z.type==terrain::Type::Lava?Color(1.f,.56f,.16f,.23f):Color(.47f,.94f,.61f,.19f);mesh.fan({(b.left+b.right)/2,(b.top+b.bottom)/2},r,r,in,Color(in.r,in.g,in.b,0),40);}
  for(const auto& f:w.fighters){if(!f.alive())continue;const auto body=actorShape(f);const double r=std::max(body.width,body.height)*1.1;mesh.fan({f.position.x,f.position.y-body.height*.1},r,r,Color(1,1,.9f,float(options.lightingStrength/100*.1)),Color(1,1,.9f,0),40);}
  out.front.push_back(mesh.command());}
 // Damage and healing numbers.
 for(const auto& item:w.combatIndicators){Dictionary n;n["k"]="number";n["text"]=gfsprites::textOf(std::string(item.healing||item.percent?"+":"-")+percentHealthText(item.amount));n["x"]=item.point.x;n["y"]=item.point.y;n["age"]=item.age;n["healing"]=item.healing;n["area"]=godot::Rect2(float(w.area.left),float(w.area.top),float(areaWidth),float(areaHeight));out.front.push_back(n);}
 return out;}
}
