#include "Gameplay/Simulation.hpp"
#include "Physics/ActorMasks.hpp"
#include "AI/Movement.hpp"
#include <algorithm>
#include <cmath>
// Controllers for RC Car Guy, Weather Guy, Mouse Guy and Jackhammer Guy (see Docs/Specs). The Guy in Charge and Dr. Guy are hidden stubs and do nothing.
namespace gf {
namespace {
constexpr double pi=3.14159265358979323846;
// The enemy closest to a point, or null.
Fighter* nearestEnemy(std::vector<Fighter>& fighters,int team,Vec2 from){Fighter* best=nullptr;double bestDistance=1e30;for(auto& t:fighters)if(t.targetable()&&t.team!=team){const double d=length(t.position-from);if(d<bestDistance){bestDistance=d;best=&t;}}return best;}
double wrapAngle(double a){while(a>pi)a-=2*pi;while(a<-pi)a+=2*pi;return a;}
// Whether the segment a-b touches a body rectangle (grown by pad), sampled every few pixels.
bool segmentTouches(Vec2 a,Vec2 b,const HitRect& r,double pad){const double n=std::max(1.0,length(b-a));const int steps=std::max(1,int(n/10));for(int i=0;i<=steps;++i){const Vec2 p=a+(b-a)*(double(i)/steps);if(p.x>=r.left-pad&&p.x<=r.right+pad&&p.y>=r.top-pad&&p.y<=r.bottom+pad)return true;}return false;}
}
// ---- Per fighter -------------------------------------------------------------------------------------------------------------
void Simulation::addedStep(Fighter& f,double dt,const InputFrame& input){
 auto& a=f.added;const auto& c=definition(f.guy);a.age+=dt;
 switch(f.guy){
  case Guy::Jackhammer:{
   // Jackhammer Guy (she): a drill below her body. She dives at a Guy below her, the drill goes into the ground at the floor and pushes her back out a little faster,
   // and the drill pins a Guy against a wall (never in the middle of the area). Her hard hat blocks every attack from above (see Simulation::damage).
   for(auto& [id,left]:a.repeat)left=std::max(0.0,left-dt);
   const auto body=actorBounds(f);const double w=body.right-body.left,h=body.bottom-body.top,hold=c.value("hitInterval",.12)*2,base=f.speed;
   const double reachPx=h*c.value("drillReach",.2);
   if(a.phase==1){f.velocity={};f.position.y=a.floor-reachPx-(body.bottom-f.position.y);a.timer-=dt;
    if(a.timer<=0){a.phase=0;const double launch=f.speed*c.value("launchFactor",1.2);const double hx=std::clamp(a.saved.x/std::max(1.0,length(a.saved))*.5,-.5,.5);f.velocity=Vec2{hx,-std::sqrt(1-hx*hx)}*launch;a.cooldown=.3;}
    break;}
   a.cooldown=std::max(0.0,a.cooldown-dt);
   const double floorY=floorBelow(body,body.bottom-reachPx);if(a.cooldown<=0&&body.bottom+reachPx>=floorY-1.5){a.floor=floorY;a.phase=1;a.timer=c.value("drillInSeconds",.25);a.saved=f.velocity;f.velocity={};break;}
   // A Guy straight below her: speed up and go straight down (never at an angle).
   Fighter* below=nullptr;double bestDy=1e30;for(auto& t:fighters){if(!t.targetable()||t.team==f.team)continue;const auto b=actorBounds(t);const double dx=t.position.x-f.position.x,dy=t.position.y-f.position.y;if(dy<h*.25||std::abs(dx)>w*.2+(b.right-b.left)*.4)continue;if(dy<bestDy){bestDy=dy;below=&t;}}
   if(below){f.velocity={0,std::max(f.velocity.y,base*c.value("diveFactor",1.5))};}
   const double zoneLeft=body.left+w*c.value("drillInset",.3),zoneRight=body.right-w*c.value("drillInset",.3),zoneTop=body.bottom-h*c.value("drillTop",.25),zoneBottom=body.bottom+reachPx;
   bool creeping=false;
   for(auto& t:fighters){if(!t.targetable()||t.team==f.team)continue;const auto b=actorBounds(t);if(b.right<zoneLeft||b.left>zoneRight||b.bottom<zoneTop||b.top>zoneBottom)continue;const bool atWall=b.bottom>=area.bottom-8||b.top<=area.top+8||b.left<=area.left+8||b.right>=area.right-8||touchesLayoutWall(b,8);if(atWall&&t.sleepRemaining>1e-9&&t.guy!=Guy::Jackhammer&&f.velocity.y>=0)creeping=true;   /* a Guy she holds under the drill */
    double& left=a.repeat[t.id];if(left>1e-9)continue;
    if(melee(f,t,c.value("hitDamage",50))){left=c.value("hitInterval",.12);t.whiteFlash=c.value("flashSeconds",.16);if(f.velocity.y>0&&t.guy!=Guy::Jackhammer&&atWall){sleep(t.id,hold);creeping=true;}}}
   /* Session 111 (vol 62, Chef Guy 8.5 to 10.5 s): while the drill works on a Guy the dive is over: she sinks slowly onto him (about 56 units a second, 0.22 of her speed) and stays put sideways until he is gone */
   if(creeping)f.velocity={0,base*c.value("pinCreep",.22)};
   break;}
  case Guy::DrGuy:{
   // Session 101, from the series: he has ONE syringe. He throws it (it is empty), it stabs the first Guy it meets (125, and fills with green liquid) and stays where it landed;
   // he can throw again only after he has picked it up again, a short moment after the pickup (which heals him 125 if it is full).
   if(!a.started){a.started=true;a.cooldown=c.value("firstThrow",1.0);}
   bool out=false;for(const auto& s:syringes)if(s.owner==f.id&&!s.done){out=true;break;}
   if(out)a.cooldown=std::max(a.cooldown,c.value("retrieveDelay",.8));else a.cooldown-=dt;
   if(!out&&a.cooldown<=0){if(Fighter* t=nearestEnemy(fighters,f.team,f.position)){Vec2 d=t->position-f.position;const double n=std::max(1.0,length(d));d=d*(1/n);Syringe s;s.owner=f.id;s.team=f.team;s.position=s.previous=f.position+d*40.0;s.dir=d;s.velocity=d*c.value("syringeSpeed",700);syringes.push_back(s);f.facing=d.x>=0?1:-1;a.cooldown=c.value("retrieveDelay",.8);}else a.cooldown=.1;}
   break;}
  case Guy::RCCar:{
   // The car is made when the fight starts and again if it is ever missing while the owner lives.
   if(!a.started||std::none_of(rcCars.begin(),rcCars.end(),[&](const RcCar& car){return car.owner==f.id&&!car.orphan;})){a.started=true;RcCar car;car.owner=f.id;car.team=f.team;car.position=car.previous=f.position;car.heading=f.facing>0?0:pi;car.arm=c.value("carArm",.25);rcCars.push_back(car);}
   break;}
  case Guy::Weather:{
   if(!a.started){a.started=true;a.cooldown=c.value("firstEvent",1.75);}
   a.cooldown-=dt;
   {bool up=false;for(const auto& e:weatherEvents)if(e.owner==f.id&&e.age<e.announce+e.duration+.5)up=true;f.pose=up?1:0;}   /* umbrella up (series pose) while weather is on the way */
   if(a.cooldown<=0){WeatherEvent e;e.owner=f.id;e.kind=std::min(3,int(rng_.unit()*4));e.style=std::min(2,int(rng_.unit()*3));e.announce=c.value("announce",2.0);
    e.duration=e.kind==int(WeatherKind::Hail)?c.value("hailDuration",2.75):e.kind==int(WeatherKind::Wind)?c.value("windDuration",2.5):e.kind==int(WeatherKind::Heat)?c.value("heatDuration",3):.5;
    weatherEvents.push_back(e);a.cooldown=c.value("minGap",5)+rng_.unit()*(c.value("maxGap",8)-c.value("minGap",5));}
   break;}
  case Guy::Mouse:{
   // A spear (Session 069, kept; Session 111 footage agrees: a long pole held in both hands that always points at the enemy, the cursor at its tip): one fixed length (1.2 Guy lengths), thrust (phase 1),
   // hold (phase 2: the hand clicks), pull back (phase 3). Every enemy the spear passes through takes 65, once per stab. Now and then a click opens a right-click menu (vol 57, 47 and 53 s): a picture only.
   // Session 111, how he MOVES (vol 64 and 57, tracked frame by frame against the arena frame, see Docs/Specs/MouseGuy.md): he goes for his target at his normal speed while the spear is ready, keeps going
   // through the thrust (the lunge), and moves straight back from the target for the hold and the pull back (the recoil, about 0.45 s); about one click a second. Only the natural (Ricochet) movement is steered:
   // a Guy that is steered by a player, by an AI level or that is told to stand still moves as it always did.
   const bool attack=attackWanted(f,input);const double thrust=std::max(.05,c.value("thrustSeconds",.25)),hold=c.value("spearHold",.12),back=std::max(.05,c.value("retractSeconds",.3)),spear=c.value("spearLength",1.2)*actorShape(f).height;
   const bool steerable=!playerControlled(f)&&!f.stationary&&!aiActive(f)&&!smartActive(f)&&f.speed>1;const double sp=f.speed;
   const auto along=[&](double factor){const double n=length(a.point);return n<1e-6?Vec2{}:a.point*(sp*factor/n);};
   f.cooldown=std::max(0.0,f.cooldown-dt);a.menuTimer=std::max(0.0,a.menuTimer-dt);
   if(a.phase==0){if(auto* t=nearestEnemy(fighters,f.team,f.position)){const Vec2 d=t->position-f.position;const double dist=length(d);if(dist>1e-6){a.point=d*(spear/dist);   /* the pole points at the nearest enemy all the time */
     const bool inReach=segmentTouches(f.position,f.position+a.point,actorBounds(*t),6)&&wallClear(f.position,t->position);
     if(f.cooldown<=1e-9&&attack&&inReach){a.phase=1;a.progress=0;a.target=t->id;a.repeat.clear();f.facing=d.x>=0?1:-1;}
     else if(steerable&&wallClear(f.position,t->position)){if(!inReach)f.velocity=along(c.value("approachFactor",1));else if(f.cooldown>1e-9)f.velocity={};}}}}   /* he turns round as soon as the pull back is over, so the next click is about a second after the last */
   else if(a.phase==1){a.progress=std::min(1.0,a.progress+dt/thrust);const Vec2 tip=f.position+a.point*a.progress;if(steerable)f.velocity=along(c.value("lungeFactor",1.15));
    for(auto& t:fighters){if(!t.targetable()||t.team==f.team||a.repeat.count(t.id))continue;if(segmentTouches(f.position,tip,actorBounds(t),6)&&wallClear(f.position,t.position)){a.repeat[t.id]=1;if(melee(f,t,c.value("clickDamage",65)))t.whiteFlash=c.value("flashSeconds",.16);}}
    if(a.progress>=1-1e-9){a.phase=2;a.timer=hold;f.cooldown=std::max(0.0,c.value("interval",1)-thrust);
     ++a.clicks;const int every=std::max(1,int(c.value("menuEvery",4)));if(a.clicks%every==0&&a.menuTimer<=0){a.menuTimer=c.value("menuSeconds",1.8);a.menu=f.position+a.point;}}}
   else if(a.phase==2){a.timer-=dt;if(steerable)f.velocity=along(-c.value("retreatFactor",1));if(a.timer<=0)a.phase=3;}
   else{a.progress=std::max(0.0,a.progress-dt/back);if(steerable)f.velocity=along(-c.value("retreatFactor",1));if(a.progress<=0){a.phase=0;a.target=-1;}}
   break;}
  case Guy::GuyInCharge:{
   // Session 101, from the series. Phase 0: on the field with his cane (135). Phase 3: walks out through the left side. Phase 1: away (invisible) while three Henchmen walk in from the sides and fight;
   // he is away until they are all gone or about 10 s have passed. Phase 4: walks back in from the left side with the launcher. Phase 2: a volley of rockets (112 each).
   if(!a.started){a.started=true;a.phase=0;a.timer=c.value("firstAway",4.3);}
   a.cooldown=std::max(0.0,a.cooldown-dt);a.progress=std::max(0.0,a.progress-dt);
   if(a.phase==0){f.pose=0;
    if(a.cooldown<=1e-9){if(Fighter* t=nearestEnemy(fighters,f.team,f.position)){const auto b=actorBounds(*t);const double reach=c.value("caneReach",170);const Vec2 d=t->position-f.position;const double dist=std::max(1.0,length(d));
     if(segmentTouches(f.position,f.position+d*(reach/dist),b,6)&&wallClear(f.position,t->position)&&melee(f,*t,c.value("caneDamage",135))){a.cooldown=c.value("caneInterval",.7);a.progress=.25;a.point=d*(reach/dist);f.facing=d.x>=0?1:-1;}}}
    a.timer-=dt;if(a.timer<=0){a.phase=3;f.walk=1;f.walkDir=-1;f.velocity={};}}
   else if(a.phase==3){f.pose=0;if(f.walk==0){a.phase=1;a.timer=c.value("awaySeconds",10.0);a.target=0;f.special.vanish=1;f.velocity={};}}
   else if(a.phase==1){f.special.vanish=1;f.velocity={};a.timer-=dt;
    const double away=c.value("awaySeconds",10.0)-a.timer;
    if(a.target==0&&away>=c.value("henchmanDelay",2.0)){a.target=1;for(int i=0;i<int(c.value("henchmen",3));++i)raiseHenchman(f,i);}
    int living=0;for(const auto& h:fighters)if(h.guy==Guy::Henchman&&h.summoner==f.id&&h.alive())++living;
    if(a.timer<=0||(a.target==1&&living==0&&away>=c.value("henchmanDelay",2.0)+c.value("returnPause",.3))){
     for(auto& h:fighters)if(h.guy==Guy::Henchman&&h.summoner==f.id&&h.alive()){h.walk=1;h.walkDir=h.position.x<(area.left+area.right)/2?-1:1;}   /* the Henchmen that are left walk out through the nearest side */
     a.phase=4;a.target=0;f.special.vanish=0;const auto shape=actorShape(f);f.position=f.previous={area.left-shape.width/2,(area.top+area.bottom)/2};f.velocity={};f.facing=1;f.pose=1;f.walk=2;f.walkDir=1;}}
   else if(a.phase==4){f.pose=1;if(f.walk==0){a.phase=2;a.target=0;a.timer=c.value("firstRocket",.4);}}
   else{f.velocity={};f.pose=1;a.timer-=dt;
    if(a.timer<=0){if(a.target<int(c.value("rockets",4))){if(Fighter* t=nearestEnemy(fighters,f.team,f.position)){Vec2 d=t->position-f.position;const double n=std::max(1.0,length(d));d=d*(1/n);Rocket r;r.owner=f.id;r.team=f.team;r.origin=r.position=r.previous=f.position+d*50.0;r.velocity=d*c.value("rocketSpeed",1100);rockets.push_back(r);f.facing=d.x>=0?1:-1;}++a.target;a.timer=c.value("rocketInterval",.8);}
     else{a.phase=0;a.timer=c.value("normalSeconds",5.5);f.pose=0;}}}
   break;}
  default:break;}
}
// One of The Guy in Charge's Henchmen (100 HP, 50 on contact) walks in from outside a side of the arena.
bool Simulation::raiseHenchman(Fighter& owner,int index){
 const auto& c=definition(Guy::GuyInCharge);const auto shape=actorShape(owner);const double width=shape.width,height=shape.height,hx=width/2,hy=height/2;
 int count=0,slots=0;for(const auto& f:fighters)if(f.guy==Guy::Henchman&&f.summoner>=0){++slots;if(f.alive()&&f.summoner==owner.id)++count;}if(count>=6)return false;
 const int side=(index+int(rng_.unit()*2))%2;const double along=.15+rng_.unit()*.7;Vec2 spawn{side==0?area.left-hx:area.right+hx,area.top+hy+along*(area.bottom-area.top-height)};   /* Session 101: they start outside a side of the area and walk in */
 Fighter* unit=nullptr;for(auto& f:fighters)if(f.guy==Guy::Henchman&&f.summoner>=0&&!f.alive()){unit=&f;break;}
 if(!unit){if(slots>=24||fighters.size()>=96)return false;fighters.emplace_back();unit=&fighters.back();}
 const int id=static_cast<int>(unit-fighters.data());*unit=Fighter{};unit->id=id;unit->guy=Guy::Henchman;unit->team=owner.team;unit->summoner=owner.id;unit->hp=unit->maxHp=c.value("henchmanHp",100);unit->attackDamage=c.value("henchmanDamage",65);unit->bodyWidth=width;unit->bodyHeight=height;
 unit->speed=320*movementScale;unit->position=unit->previous=spawn;unit->velocity={};unit->walk=2;unit->walkDir=side==0?1:-1;unit->facing=unit->walkDir;for(auto& p:projectiles){p.hitTargets.erase(id);p.wallContacts.erase(id);}return true;}
// After the match is decided: weather stops, a living owner's car is removed, and a car whose owner was just eliminated finishes its linger and goes.
void Simulation::addedFinished(double dt){
 weatherEvents.clear();syringes.clear();rockets.clear();
 std::erase_if(rcCars,[&](const RcCar& car){return car.owner<0||car.owner>=int(fighters.size())||fighters[std::size_t(car.owner)].guy!=Guy::RCCar;});
 for(auto& car:rcCars){const bool ownerDown=car.owner<0||car.owner>=int(fighters.size())||fighters[std::size_t(car.owner)].hp<=0;if(!car.orphan&&ownerDown){car.orphan=true;car.linger=definition(Guy::RCCar).value("carLinger",0);}if(car.orphan)car.linger-=dt;}
 std::erase_if(rcCars,[](const RcCar& car){return !car.orphan||car.linger<=0;});
}
// ---- Once per tick -----------------------------------------------------------------------------------------------------------
void Simulation::addedWorld(double dt){
 for(auto& f:fighters)f.whiteFlash=std::max(0.0,f.whiteFlash-dt);   // the white flash of a Guy hit by Mouse Guy or Jackhammer Guy (series: a white silhouette)
 // Switching: anything a fighter slot owns that no longer matches the Guy now in the slot goes at once (relay swap, a changed pick, a replaced Guy).
 for(auto& f:fighters){const int now=int(f.guy);if(f.added.guy!=now){if(f.added.guy>=0&&isAdded(Guy(f.added.guy)))f.cooldown=0;if(f.added.guy==int(Guy::GuyInCharge))f.special.vanish=0;f.walk=0;f.walkDir=0;f.added={};f.added.guy=now;}}
 std::erase_if(rcCars,[&](const RcCar& car){if(car.owner<0||car.owner>=int(fighters.size()))return true;const auto& o=fighters[std::size_t(car.owner)];return o.guy!=Guy::RCCar||(!car.orphan&&o.hp>0&&!o.active);});
 std::erase_if(syringes,[&](const Syringe& s){if(s.owner<0||s.owner>=int(fighters.size()))return true;const auto& o=fighters[std::size_t(s.owner)];return o.guy!=Guy::DrGuy||o.hp<=0||!o.active;});
 std::erase_if(rockets,[&](const Rocket& r){return r.owner<0||r.owner>=int(fighters.size())||fighters[std::size_t(r.owner)].guy!=Guy::GuyInCharge;});
 for(auto& f:fighters)if(f.guy==Guy::Henchman&&f.summoner>=0&&f.alive()){const bool gone=f.summoner>=int(fighters.size())||fighters[std::size_t(f.summoner)].guy!=Guy::GuyInCharge||fighters[std::size_t(f.summoner)].hp<=0;f.summonAge+=dt;if(gone){f.hp=0;f.velocity={};}}
 for(auto& f:fighters)if(f.added.guy!=int(f.guy)&&f.added.guy==int(Guy::GuyInCharge))f.special.vanish=0;
 std::erase_if(weatherEvents,[&](const WeatherEvent& e){return e.owner<0||e.owner>=int(fighters.size())||fighters[std::size_t(e.owner)].guy!=Guy::Weather;});

 // RC cars: they drive like real ones (forwards, backwards, turning while moving), ram for 30 to 120 depending on speed and honk for 35.
 for(auto& car:rcCars){
  car.previous=car.position;car.age+=dt;car.arm=std::max(0.0,car.arm-dt);car.honkFlash=std::max(0.0,car.honkFlash-dt);car.honkCool=std::max(0.0,car.honkCool-dt);car.escape=std::max(0.0,car.escape-dt);for(auto& [id,left]:car.repeat)left=std::max(0.0,left-dt);
  Fighter* owner=car.owner>=0&&car.owner<int(fighters.size())?&fighters[std::size_t(car.owner)]:nullptr;const auto& c=definition(Guy::RCCar);
  if(!car.orphan&&(!owner||!owner->alive())){car.orphan=true;car.linger=c.value("carLinger",0);}
  if(car.orphan)car.linger-=dt;
  const double scale=owner?owner->timeScale:1,top=c.value("topSpeed",400),reverse=c.value("reverseSpeed",160),half=c.value("carLength",56)/2;
  double throttle=0,steer=0;
  if(Fighter* target=nearestEnemy(fighters,car.team,car.position)){const Vec2 to=target->position-car.position;const double distance=length(to),want=dm::atan2(to.y,to.x),diff=wrapAngle(want-car.heading),rear=wrapAngle(want-car.heading-pi);
   if(car.escape>0){throttle=car.escapeDir;steer=car.escapeDir<0?-std::clamp(diff*3,-1.0,1.0):std::clamp(diff*3,-1.0,1.0);}
   else if(std::abs(diff)>1.75&&distance<240){throttle=-1;steer=-std::clamp(rear*3,-1.0,1.0);}
   else{throttle=1;steer=std::clamp(diff*3,-1.0,1.0);}
   if(owner&&!car.orphan&&car.arm<=1e-9&&car.honkCool<=1e-9&&distance<=c.value("honkRadius",260)){car.honkCool=c.value("honkInterval",3.0);car.honkFlash=.4;for(auto& t:fighters)if(t.targetable()&&t.team!=car.team&&length(t.position-car.position)<=c.value("honkRadius",260))melee(*owner,t,c.value("honkDamage",35));}}
  const double goal=throttle>0?top:throttle<0?-reverse:0,rate=(throttle*car.speed<0||throttle==0)?c.value("brake",700):c.value("accel",320);
  car.speed+=std::clamp(goal-car.speed,-rate*dt*scale,rate*dt*scale);
  if(std::abs(car.speed)>15)car.heading=wrapAngle(car.heading+steer*c.value("turnRate",2.8)*std::clamp(car.speed/top,-1.0,1.0)*dt*scale);
  const Vec2 beforeMove=car.position;car.position=car.position+Vec2{dm::cos(car.heading),dm::sin(car.heading)}*(car.speed*dt*scale);
  bool wall=false;for(const auto& zone:terrainSetup.zones)if(zone.block){auto box=terrain::bounds(zone,area);box.left-=half;box.right+=half;box.top-=half;box.bottom+=half;if(car.position.x>box.left&&car.position.x<box.right&&car.position.y>box.top&&car.position.y<box.bottom){car.position=beforeMove;wall=true;}}
  if(car.position.x<area.left+half){car.position.x=area.left+half;wall=true;}else if(car.position.x>area.right-half){car.position.x=area.right-half;wall=true;}
  if(car.position.y<area.top+half){car.position.y=area.top+half;wall=true;}else if(car.position.y>area.bottom-half){car.position.y=area.bottom-half;wall=true;}
  if(wall&&std::abs(car.speed)>20){car.escapeDir=car.speed>0?-1:1;car.escape=.5;car.speed=0;}
  // A ram: the car's circle touching an enemy body while moving; the harder it drives the more it hurts.
  if(owner&&!car.orphan&&car.arm<=1e-9&&std::abs(car.speed)>=15)for(auto& t:fighters){if(!t.targetable()||t.team==car.team)continue;const auto b=actorBounds(t);
   const double gap=dm::hypot(std::max({0.0,b.left-car.position.x,car.position.x-b.right}),std::max({0.0,b.top-car.position.y,car.position.y-b.bottom}));
   double& left=car.repeat[t.id];if(gap<=half*.6&&left<=1e-9){const double k=std::clamp(std::abs(car.speed)/top,0.0,1.0);if(melee(*owner,t,c.value("ramMin",30)+(c.value("ramMax",120)-c.value("ramMin",30))*k)){left=c.value("ramInterval",.5);car.speed*=c.value("ramBounce",.35);}}}
 }
 std::erase_if(rcCars,[&](const RcCar& car){return car.orphan&&car.linger<=0;});
// Dr. Guy's syringes (Session 101): one per Dr. Guy. It flies, stabs the first enemy it meets (125, the syringe fills with green liquid) and stays where it landed. A full syringe lying in a Guy hits that Guy
 // for 65 every 2 s; Dr. Guy picks it up by touching it (a full one heals him 125) and may then throw again.
 for(auto& s:syringes){
  s.previous=s.position;s.age+=dt;Fighter& owner=fighters[std::size_t(s.owner)];const auto& c=definition(Guy::DrGuy);const double length_=c.value("syringeLength",128);
  if(s.wall){const Vec2 tail=s.position-s.dir*(length_*.65);if(owner.targetable()&&segmentTouches(tail,s.position,actorBounds(owner),0)){if(s.filled)heal(owner.id,c.value("healAmount",125));s.done=true;continue;}
   if(s.filled){s.timer-=dt;if(s.timer<=0){bool hitSomeone=false;for(auto& t:fighters)if(t.targetable()&&t.team!=s.team&&segmentTouches(tail,s.position,actorBounds(t),0)){melee(owner,t,c.value("stuckDamage",65));hitSomeone=true;}s.timer=hitSomeone?c.value("stuckInterval",2.0):0;}}
   continue;}
  const Vec2 flight=s.velocity*(dt*owner.timeScale);const double wallTime=blockTime(s.position,flight,0);s.position=s.position+flight*std::min(1.0,wallTime);const Vec2 tail=s.position-s.dir*length_;
  for(auto& t:fighters){if(!t.targetable()||t.team==s.team)continue;if(segmentTouches(tail,s.position,actorBounds(t),0)){s.hit.push_back(t.id);melee(owner,t,c.value("syringeDamage",125));s.filled=true;s.wall=true;s.velocity={};s.timer=c.value("stuckInterval",2.0);break;}}
  if(!s.wall&&(wallTime<1||s.position.x<=area.left||s.position.x>=area.right||s.position.y<=area.top||s.position.y>=area.bottom)){s.position.x=std::clamp(s.position.x,area.left,area.right);s.position.y=std::clamp(s.position.y,area.top,area.bottom);s.wall=true;s.velocity={};}
 }
 std::erase_if(syringes,[](const Syringe& s){return s.done;});
 // The Guy in Charge's rockets: they fly at the enemy, explode on contact or at a wall, and leave a smoke trail.
 for(auto& r:rockets){
  r.previous=r.position;r.age+=dt;Fighter& owner=fighters[std::size_t(r.owner)];const auto& c=definition(Guy::GuyInCharge);
  if(r.exploded){r.fade+=dt;if(r.fade>=c.value("trailSeconds",1.2))r.done=true;continue;}
  const Vec2 flight=r.velocity*(dt*owner.timeScale);const double wallTime=blockTime(r.position,flight,0);r.position=r.position+flight*std::min(1.0,wallTime);bool boom=wallTime<1||r.position.x<=area.left||r.position.x>=area.right||r.position.y<=area.top||r.position.y>=area.bottom;
  if(!boom)for(auto& t:fighters){if(!t.targetable()||t.team==r.team)continue;const auto b=actorBounds(t);if(r.position.x>=b.left&&r.position.x<=b.right&&r.position.y>=b.top&&r.position.y<=b.bottom){boom=true;break;}}
  if(r.age>4)boom=true;
  if(boom){r.exploded=true;r.velocity={};const double radius=c.value("blastRadius",100);for(auto& t:fighters){if(!t.targetable()||t.team==r.team)continue;const auto b=actorBounds(t);const double gap=dm::hypot(std::max({0.0,b.left-r.position.x,r.position.x-b.right}),std::max({0.0,b.top-r.position.y,r.position.y-b.bottom}));if(gap<=radius)melee(owner,t,c.value("rocketDamage",112));}}
 }
 std::erase_if(rockets,[](const Rocket& r){return r.done;});
 // Weather events.
 for(auto& e:weatherEvents){
  e.age+=dt*ownerScale(e.owner);if(e.age<e.announce||e.owner<0||e.owner>=int(fighters.size()))continue;
  auto& owner=fighters[std::size_t(e.owner)];const auto& c=definition(Guy::Weather);const double t=e.age-e.announce;
  auto hitEnemies=[&](double amount){skyAttack_=true;for(auto& target:fighters)if(target.targetable()&&target.team!=owner.team)melee(owner,target,amount);skyAttack_=false;};
  switch(static_cast<WeatherKind>(e.kind)){
   case WeatherKind::Hail:e.tick+=dt;while(e.tick>=c.value("hailTick",.18)&&t<=e.duration){e.tick-=c.value("hailTick",.18);hitEnemies(c.value("hailDamage",30));}break;
   case WeatherKind::Heat:e.tick+=dt;while(e.tick>=c.value("heatTick",.2)&&t<=e.duration){e.tick-=c.value("heatTick",.2);hitEnemies(c.value("heatDamage",25));}break;
   case WeatherKind::Wind:{const int pulses=std::max(1,int(c.value("windPulses",2)));while(e.pulses<pulses&&t>=e.duration*(e.pulses+.5)/pulses){++e.pulses;hitEnemies(c.value("windDamage",65));}break;}
   /* lightning may strike any Guy, Weather Guy included: friendly damage */ case WeatherKind::Lightning:if(e.pulses==0&&t>=.2){e.pulses=1;std::vector<int> candidates;for(const auto& target:fighters)if(target.targetable())candidates.push_back(target.id);
     if(!candidates.empty()){e.strikeTarget=candidates[std::min(candidates.size()-1,std::size_t(rng_.unit()*double(candidates.size())))];skyAttack_=true;damage(e.strikeTarget,c.value("lightningDamage",300),owner.team,true,owner.id);skyAttack_=false;}}break;}
 }
 std::erase_if(weatherEvents,[](const WeatherEvent& e){return e.age>=e.announce+e.duration+.5;});
}
}
