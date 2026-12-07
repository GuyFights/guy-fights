#include <tuple>
#include "Gameplay/Simulation.hpp"
#include "Physics/ActorMasks.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
// Movement planner and fire decision of the Computer Guy Type (aiWaypoint, aiRouteScore, aiPlanMovement,
// updateAiMovement, aiShotOpportunity, advanceAiFireDecision, aiAimPoint).
namespace gf {
namespace {
constexpr double pi=3.141592653589793,inf=std::numeric_limits<double>::infinity();
struct Box {double left,right,top,bottom;};
double boxW(const Fighter& f){return f.bodyWidth>0?f.bodyWidth:126.4;}
double boxH(const Fighter& f){return f.bodyHeight>0?f.bodyHeight:162.4;}
double health(const Fighter& f){return f.maxHp>0?std::clamp(f.hp/f.maxHp,0.0,1.0):1;}
bool clear(Vec2 a,Vec2 b,const std::vector<Box>& walls){const double dx=b.x-a.x,dy=b.y-a.y;
 for(const auto& w:walls){double first=0,last=1;
  if(std::abs(dx)<1e-9){if(a.x<=w.left||a.x>=w.right)continue;}else{const double p=(w.left-a.x)/dx,q=(w.right-a.x)/dx;first=std::max(first,std::min(p,q));last=std::min(last,std::max(p,q));}
  if(std::abs(dy)<1e-9){if(a.y<=w.top||a.y>=w.bottom)continue;}else{const double p=(w.top-a.y)/dy,q=(w.bottom-a.y)/dy;first=std::max(first,std::min(p,q));last=std::min(last,std::max(p,q));}
  if(first<last-1e-6&&last>1e-6&&first<1-1e-6)return false;}
 return true;}
double fraction(Vec2 a,Vec2 b,const Bounds& z){double low=0,high=1;
 for(const auto& [start,delta,min,max]:{std::tuple{a.x,b.x-a.x,z.left,z.right},std::tuple{a.y,b.y-a.y,z.top,z.bottom}}){if(std::abs(delta)<1e-9){if(start<min||start>max)return 0;}else{const double p=(min-start)/delta,q=(max-start)/delta;low=std::max(low,std::min(p,q));high=std::min(high,std::max(p,q));if(low>=high)return 0;}}
 return std::max(0.0,high-low);}
struct Zone {Bounds b;terrain::Type type;double strength;};
struct Geometry {std::vector<Zone> zones;std::vector<Box> walls;std::uint64_t key{};};
Geometry geometry(const Simulation& w,const Fighter& s){Geometry g;std::uint64_t key=1469598103934665603ULL;auto mix=[&](double v){key=(key^std::uint64_t(std::llround(v*1000)))*1099511628211ULL;};
 mix(w.area.right-w.area.left);mix(w.area.bottom-w.area.top);mix(boxW(s));mix(boxH(s));
 for(const auto& z:w.terrainSetup.zones){const auto b=terrain::bounds(z,w.area);g.zones.push_back({b,z.type,z.strength});mix(b.left);mix(b.top);mix(b.right);mix(b.bottom);mix(double(int(z.type)));if(g.zones.size()>=64)break;}
 for(const auto& z:g.zones)if(z.type==terrain::Type::Wall)g.walls.push_back({z.b.left-boxW(s)/2-5,z.b.right+boxW(s)/2+5,z.b.top-boxH(s)/2-5,z.b.bottom+boxH(s)/2+5});
 g.key=key;return g;}
double segmentCost(const Fighter& s,Vec2 a,Vec2 b,const Geometry& g){double weight=1;
 for(const auto& z:g.zones){const double portion=fraction(a,b,z.b);if(!portion)continue;
  if(z.type==terrain::Type::Lava||z.type==terrain::Type::Poison)weight+=portion*(z.type==terrain::Type::Lava?8:5)*z.strength*(1+(1-health(s)));
  else if(z.type==terrain::Type::Mud)weight+=portion*std::min(12.0,5*z.strength);else if(z.type==terrain::Type::River)weight+=portion*z.strength*.8;}
 return length(b-a)*weight;}
struct Threat {Vec2 point,velocity;double radius,urgency;};
}
// aiWaypoint: direct when clear and cheap, otherwise a cached visibility-graph route around walls and hazards.
static Vec2 waypoint(const Simulation& w,Fighter& s,const AiGoal& goal,const Geometry& g){auto& brain=s.ai;const Vec2 c=s.position;const double direct=length(goal.point-c);
 if(clear(c,goal.point,g.walls)&&segmentCost(s,c,goal.point,g)<=direct*1.18){brain.path.clear();return goal.point;}
 const bool moved=!brain.pathGoal||length(goal.point-*brain.pathGoal)>std::max(45.0,boxW(s)*.4);
 if(brain.path.empty()&&brain.pathFallback&&brain.pathKey==g.key&&!moved&&brain.age<brain.pathRetryAt)return *brain.pathFallback;
 if(!brain.path.empty()&&brain.pathKey==g.key&&!moved){while(brain.path.size()>1&&length(brain.path.front()-c)<20)brain.path.erase(brain.path.begin());if(!brain.path.empty()&&clear(c,brain.path.front(),g.walls))return brain.path.front();}
 std::vector<Vec2> nodes{c,goal.point};auto inside=[&](Vec2 p){return p.x>=w.area.left+boxW(s)/2+3&&p.x<=w.area.right-boxW(s)/2-3&&p.y>=w.area.top+boxH(s)/2+3&&p.y<=w.area.bottom-boxH(s)/2-3;};
 auto add=[&](Vec2 p){if(inside(p)&&!std::any_of(g.walls.begin(),g.walls.end(),[&](const Box& b){return p.x>b.left&&p.x<b.right&&p.y>b.top&&p.y<b.bottom;})&&std::none_of(nodes.begin(),nodes.end(),[&](Vec2 n){return length(n-p)<2;}))nodes.push_back(p);};
 for(const auto& b:g.walls)for(double x:{b.left-2,b.right+2})for(double y:{b.top-2,b.bottom+2})add({x,y});
 std::vector<const Zone*> hazards;for(const auto& z:g.zones)if(z.type==terrain::Type::Lava||z.type==terrain::Type::Poison||z.type==terrain::Type::Mud)hazards.push_back(&z);
 std::stable_sort(hazards.begin(),hazards.end(),[&](auto a,auto b){const double da=length(Vec2{(a->b.left+a->b.right)/2,(a->b.top+a->b.bottom)/2}-c),db=length(Vec2{(b->b.left+b->b.right)/2,(b->b.top+b->b.bottom)/2}-c);if(da!=db)return da<db;return std::tie(a->b.left,a->b.top,a->b.right,a->b.bottom)<std::tie(b->b.left,b->b.top,b->b.right,b->b.bottom);});   /* Session 123: ties by position */if(hazards.size()>6)hazards.resize(6);
 for(const auto* z:hazards)for(double x:{z->b.left-12,z->b.right+12})for(double y:{z->b.top-12,z->b.bottom+12})add({x,y});
 std::vector<double> costs(nodes.size(),inf);std::vector<int> parents(nodes.size(),-1);std::vector<bool> closed(nodes.size());costs[0]=0;
 for(std::size_t count=0;count<nodes.size();++count){int index=-1;double score=inf;for(std::size_t i=0;i<nodes.size();++i){const double estimate=costs[i]+length(nodes[i]-goal.point);if(!closed[i]&&estimate<score){index=int(i);score=estimate;}}
  if(index<0||index==1)break;closed[std::size_t(index)]=true;const auto from=nodes[std::size_t(index)];
  for(std::size_t i=1;i<nodes.size();++i)if(!closed[i]&&int(i)!=index){if(!clear(from,nodes[i],g.walls))continue;const double next=costs[std::size_t(index)]+segmentCost(s,from,nodes[i],g);if(next<costs[i]){costs[i]=next;parents[i]=index;}}}
 brain.path.clear();brain.pathGoal=goal.point;brain.pathKey=g.key;
 if(std::isfinite(costs[1])){for(int i=1;i>0&&parents[std::size_t(i)]>=0;i=parents[std::size_t(i)])brain.path.insert(brain.path.begin(),nodes[std::size_t(i)]);return brain.path.empty()?goal.point:brain.path.front();}
 std::optional<Vec2> best;double score=inf;for(std::size_t i=2;i<nodes.size();++i){const double value=segmentCost(s,c,nodes[i],g)+length(nodes[i]-goal.point);if(value<score&&clear(c,nodes[i],g.walls)){best=nodes[i];score=value;}}
 brain.pathFallback=best?*best:Vec2{std::clamp(c.x+brain.side*(goal.point.y-c.y),w.area.left+boxW(s)/2+8,w.area.right-boxW(s)/2-8),std::clamp(c.y-brain.side*(goal.point.x-c.x),w.area.top+boxH(s)/2+8,w.area.bottom-boxH(s)/2-8)};brain.pathRetryAt=brain.age+.8;return *brain.pathFallback;}
// aiThreats: projectiles on a collision course within the planning horizon.
static std::vector<Threat> threats(const Simulation& w,const Fighter& s,const AiLevel& cfg){std::vector<Threat> out;const double horizon=cfg.horizon/s.timeScale;const Vec2 sv=s.velocity*s.timeScale;
 for(const auto& b:w.projectiles){if(b.team==s.team||b.stuck||b.hitTargets.contains(s.id)||!std::isfinite(b.position.x))continue;const Vec2 v=b.velocity*w.ownerScale(b.owner);const Vec2 r=b.position-s.position,rv=v-sv;const double v2=dot(rv,rv),time=v2?-dot(r,rv)/v2:0;
  const double radius=b.radius*(b.traffic&&b.renderHeight>0?std::max(1.0,b.renderWidth/b.renderHeight):1),clearance=dm::hypot(boxW(s),boxH(s))/2+radius+24;
  if(time<0||time>horizon*1.2||length(r+rv*time)>clearance)continue;out.push_back({b.position,v,radius,time});}
 std::stable_sort(out.begin(),out.end(),[](const Threat& a,const Threat& b){return std::tie(a.urgency,a.point.x,a.point.y,a.velocity.x,a.velocity.y,a.radius)<std::tie(b.urgency,b.point.x,b.point.y,b.velocity.x,b.velocity.y,b.radius);});if(int(out.size())>cfg.threats)out.resize(std::size_t(cfg.threats));return out;}
// aiRouteScore: cost of one candidate heading over the planning horizon.
double Simulation::aiRouteScore(const Fighter& s,const Fighter& target,const AiGoal& goal,Vec2 candidate,const AiLevel& cfg,const void* threatList,const std::vector<const Fighter*>& neighbors,const void* geo)const{
 const auto& list=*static_cast<const std::vector<Threat>*>(threatList);const auto& g=*static_cast<const Geometry*>(geo);const double speed=s.speed*s.timeScale,horizon=cfg.horizon/s.timeScale;const Vec2 v=candidate*speed,c=s.position;
 const double before=length(goal.point-c),unit=std::max(50.0,s.speed*cfg.horizon),halfX=boxW(s)/2,halfY=boxH(s)/2;double cost=0;
 for(double part:{.3,.65,1.0}){const double time=horizon*part;const Vec2 p=c+v*time;const double gap=std::min({p.x-area.left-halfX,area.right-halfX-p.x,p.y-area.top-halfY,area.bottom-halfY-p.y});
  if(gap<3)cost+=30+std::max(0.0,-gap)*2;if(!clear(c,p,g.walls))cost+=80;cost+=(length(p-goal.point)-before)/unit*2;cost+=aiCombatRisk(s,target,p,time);
  for(const auto& z:g.zones)if(p.x>=z.b.left&&p.x<z.b.right&&p.y>=z.b.top&&p.y<z.b.bottom){if(z.type==terrain::Type::Lava||z.type==terrain::Type::Poison)cost+=(z.type==terrain::Type::Lava?9:6)*z.strength;else if(z.type==terrain::Type::Mud||z.type==terrain::Type::River)cost+=(z.type==terrain::Type::Mud?1.4:.3)*z.strength;}
  for(const auto* n:neighbors){if(n->id==target.id&&goal.kind=="melee")continue;const Vec2 np=n->position+n->velocity*n->timeScale*(time*.5);const double separation=(std::min(boxW(s),boxH(s))+std::min(boxW(*n),boxH(*n)))*.42,distance=length(p-np);if(distance<separation)cost+=(1-distance/std::max(1.0,separation))*(n->team==s.team?3:2.5);}}
 for(const auto& b:list){const Vec2 r=b.point-c,rv=b.velocity-v;const double v2=dot(rv,rv),time=v2?std::clamp(-dot(r,rv)/v2,0.0,horizon):0;const Vec2 m=r+rv*time;const double miss=dm::hypot(m.x/(boxW(s)/2+b.radius+8),m.y/(boxH(s)/2+b.radius+8));if(miss<1.35)cost+=(1.35-miss)*(1-time/(horizon*1.5))*cfg.dodgeWeight;}
 if(!list.empty()){const double reachable=cfg.reaction/s.timeScale;for(const auto& b:list){const Vec2 p=c+s.velocity*s.timeScale*reachable,r=b.point+b.velocity*reachable-p;if(dm::hypot(r.x/(boxW(s)/2+b.radius+8),r.y/(boxH(s)/2+b.radius+8))<1.25&&length(candidate)<.75)cost+=cfg.dodgeWeight*.65;}}
 const double current=length(s.velocity*s.timeScale),pace=length(candidate);if(current>speed*.2&&pace>0)cost+=(1-dot(candidate,s.velocity*s.timeScale)/(pace*current))*.48;if(!pace&&before>24)cost+=.9;return cost;}
Vec2 Simulation::aiPlanMovement(Fighter& s){auto& brain=s.ai;const auto& cfg=aiLevels[s.aiLevel];const auto g=geometry(*this,s);const Fighter* target=aiTarget(s);if(!target)return {};
 if(brain.age>=brain.tacticUntil){brain.tacticUntil=brain.age+1.2+aiRandom_.unit()*1.4;if(aiRandom_.unit()<.25)brain.side*=-1;}
 const auto combat=aiCombatGoal(s,*target);const Vec2 way=waypoint(*this,s,combat,g);const Vec2 d=way-s.position;const double distance=length(d);const bool detouring=way.x!=combat.point.x||way.y!=combat.point.y;
 AiGoal goal=combat;goal.point=way;const double pace=std::min(detouring?1:combat.pace,std::max(detouring?.025:.22,distance/std::max(1.0,s.speed*cfg.horizon*1.15)));const double angle=dm::atan2(d.y,d.x);
 std::vector<Vec2> candidates;for(int i=0;i<16;++i){const double a=angle+(i%2?1:-1)*std::ceil(i/2.0)*pi/8;candidates.push_back({dm::cos(a)*pace,dm::sin(a)*pace});}
 if(distance<70)candidates.push_back({dm::cos(angle)*.3,dm::sin(angle)*.3});if(!detouring)candidates.push_back({});
 const auto list=threats(*this,s,cfg);if(!list.empty()){for(int i=0;i<16;++i){const double a=i*pi/8;candidates.push_back({dm::cos(a),dm::sin(a)});}brain.evading=true;}else brain.evading=false;
 std::vector<const Fighter*> neighbors;for(const auto& n:fighters)if(n.id!=s.id&&n.alive()&&!n.entering)neighbors.push_back(&n);std::stable_sort(neighbors.begin(),neighbors.end(),[&](auto a,auto b){const double da=dot(a->position-s.position,a->position-s.position),db=dot(b->position-s.position,b->position-s.position);return da!=db?da<db:a->id<b->id;});if(neighbors.size()>10)neighbors.resize(10);
 Vec2 best=candidates.front();double score=inf;for(const auto& candidate:candidates){const double value=aiRouteScore(s,*target,goal,candidate,cfg,&list,neighbors,&g);if(value<score-1e-8){score=value;best=candidate;}}
 brain.goal=goal;return best;}
// updateAiMovement: turn and accelerate toward the planned heading; never into a wall or out of the Area.
void Simulation::aiMovement(Fighter& s,double dt){auto& brain=s.ai;const auto& cfg=aiLevels[s.aiLevel];const double speed=s.speed,elapsed=dt*s.timeScale;
 if(!brain.started){brain.started=true;brain.next=(s.id%8)*.015;brain.side=(s.id+s.team)%2?1:-1;brain.last=s.position;}
 brain.age+=elapsed;brain.next-=elapsed;brain.progressTime+=elapsed;brain.travel+=length(s.position-brain.last);brain.last=s.position;
 if(brain.progressTime>1){if(brain.travel<std::max(6.0,s.speed*.08)&&length(brain.direction)>.2){brain.side*=-1;brain.path.clear();brain.tacticUntil=0;brain.next=0;}brain.travel=0;brain.progressTime=0;}
 if(brain.next<=0){brain.direction=aiPlanMovement(s);brain.next=cfg.reaction*(.95+(s.id%5)*.025);}
 const double pace=length(brain.direction),current_length=length(s.velocity),current=current_length>1?dm::atan2(s.velocity.y,s.velocity.x):dm::atan2(brain.direction.y,brain.direction.x);
 double desired=pace?dm::atan2(brain.direction.y,brain.direction.x):current;if(definition(s.guy).drunk)desired+=dm::sin(brain.age*2.5+s.id)*.12;
 const double difference=dm::atan2(dm::sin(desired-current),dm::cos(desired-current)),angle=current+std::clamp(difference,-cfg.turn*elapsed,cfg.turn*elapsed);
 const double magnitude=current_length+(speed*pace-current_length)*(1-dm::exp(-cfg.accel*elapsed));Vec2 v{dm::cos(angle)*magnitude,dm::sin(angle)*magnitude};
 const auto g=geometry(*this,s);const double look=std::max(dt,.06/s.timeScale)*s.timeScale;const Vec2 c=s.position;
 const double minX=std::min(c.x,area.left+boxW(s)/2+2),maxX=std::max(c.x,area.right-boxW(s)/2-2),minY=std::min(c.y,area.top+boxH(s)/2+2),maxY=std::max(c.y,area.bottom-boxH(s)/2-2);
 auto safe=[&](Vec2 p){return p.x>=minX&&p.x<=maxX&&p.y>=minY&&p.y<=maxY&&clear(c,p,g.walls);};
 if(!safe(c+v*look)){const bool xs=safe({c.x+v.x*look,c.y}),ys=safe({c.x,c.y+v.y*look});if(xs&&!ys)v.y=0;else if(ys&&!xs)v.x=0;else if(xs&&ys){const Vec2 goal=brain.goal?brain.goal->point:c;if(length(goal-Vec2{c.x+v.x*look,c.y})<length(goal-Vec2{c.x,c.y+v.y*look}))v.y=0;else v.x=0;}else v={};brain.next=std::min(brain.next,.05);}
 s.velocity=v;}
// aiShotOpportunity: whether the chosen target can be hit now, and how confident the shot is.
std::pair<bool,double> Simulation::aiShotOpportunity(const Fighter& s,const Fighter* target,const AiLevel& cfg)const{
 if(!target||!target->targetable()||target->team==s.team)return {false,0};const auto own=aiProfile(s);if(own.area)return {true,.85};
 if(own.melee||!own.ranged){if(!own.melee)return {true,0};const auto a=actorBounds(s),b=actorBounds(*target);const double gap=dm::hypot(std::max({0.0,b.left-a.right,a.left-b.right}),std::max({0.0,b.top-a.bottom,a.top-b.bottom})),range=s.guy==Guy::Ghost?0:own.reach;
  if(s.guy==Guy::Football){const auto g=geometry(*this,s);const auto& c=definition(s.guy);if(length(target->position-s.position)>c.value("rushSpeed",1100)*s.speed/250*c.value("rushSeconds",.65)+std::max(boxW(s),boxH(s))||!clear(s.position,target->position,g.walls))return {false,0};return {true,1};}
  if(gap>range+s.speed*cfg.fireReaction+2)return {false,0};return {true,target->guy==Guy::Tennis&&defensiveCounterplayEnabled()&&target->parryCooldown<=0?.5:1};}
 if(s.guy==Guy::GuywithNoName&&std::abs(target->position.y-s.position.y)>boxH(*target)*.45)return {false,0};
 const auto& c=definition(s.guy);const Vec2 origin{s.position.x+(c.origin.x-.5)*boxW(s),s.position.y+(c.origin.y-.5)*boxH(s)};const double radius=std::max(2.0,c.size)*boxH(s)/162.4/2;
 std::vector<Box> walls;for(const auto& z:terrainSetup.zones)if(z.type==terrain::Type::Shield||(s.guy==Guy::TrafficConductor&&z.type==terrain::Type::Wall)){const auto b=terrain::bounds(z,area);walls.push_back({b.left-radius,b.right+radius,b.top-radius,b.bottom+radius});}
 const Vec2 aim{target->position.x,s.guy==Guy::GuywithNoName?origin.y:target->position.y};if(s.guy!=Guy::TrafficConductor&&!clear(origin,aim,walls))return {false,0};
 if(s.guy==Guy::Chef&&std::count_if(projectiles.begin(),projectiles.end(),[&](const Projectile& p){return p.owner==s.id&&p.knife;})>=2)return {true,0};
 if(s.guy==Guy::BadassCool&&std::any_of(projectiles.begin(),projectiles.end(),[&](const Projectile& p){return p.owner==s.id&&p.boomerang;}))return {true,0};
 const Vec2 d=target->position-origin;const double distance=std::max(1e-9,length(d)),speed=aiProjectileSpeed(s),sideways=std::abs(target->velocity.x*target->timeScale*d.y-target->velocity.y*target->timeScale*d.x)/distance;
 const double flight=s.guy==Guy::TrafficConductor?.25:distance/speed,width=std::max(8.0,std::min(boxW(*target),boxH(*target))+radius*2),uncertainty=sideways*flight*(1-cfg.lead)+distance*cfg.error*.5;
 double score=std::clamp(width/(width+uncertainty),0.0,1.0);if(target->sleepRemaining>0||length(target->velocity*target->timeScale)<20)score=std::min(1.0,score+.15);if(target->guy==Guy::Tennis&&target->parryCooldown<=0)score*=.42;return {true,score};}
// advanceAiFireDecision: perceive, assess, wait for confidence, then pull the trigger after a short human delay.
void Simulation::aiFireDecision(Fighter& s,double dt){if(!aiActive(s)||s.entering||s.sleepRemaining>0||s.special.vanish>0||dt<=0)return;const auto own=aiProfile(s);if(s.guy==Guy::PingPong||(!own.melee&&!own.ranged&&!own.area))return;
 const auto& cfg=aiLevels[s.aiLevel];auto& fire=s.ai.fire;const double elapsed=dt*s.timeScale;fire.age+=elapsed;fire.assess-=elapsed;fire.perceive-=elapsed;const Fighter* target=aiTarget(s);
 if(fire.target!=(target?target->id:-1)){fire.target=target?target->id:-1;fire.seen=fire.waiting=0;fire.trigger.reset();fire.ready=false;fire.assess=fire.perceive=0;}
 if(!target){fire.visible=fire.ready=false;fire.seen=0;fire.trigger.reset();return;}
 if(fire.perceive<=0){fire.perceived=target->position;fire.perceivedVelocity=target->velocity*target->timeScale;fire.aimBias=(aiRandom_.unit()*2-1)*cfg.error;fire.perceive=cfg.reaction*.8;}
 if(fire.assess<=0){const auto [visible,score]=aiShotOpportunity(s,target,cfg);fire.visible=visible;fire.score=score;fire.assess=cfg.fireCheck;}
 if(!fire.visible){fire.seen=fire.waiting=0;fire.ready=false;fire.trigger.reset();return;}fire.seen+=elapsed;
 if(s.guy==Guy::Football&&s.encounter.phase!=0){fire.ready=false;fire.trigger.reset();return;}
 if(fire.seen<cfg.fireReaction||own.cooldown>elapsed+1e-9||s.burstRemaining>0){fire.ready=false;fire.trigger.reset();return;}
 fire.waiting+=elapsed;if(fire.score<cfg.fireConfidence&&fire.waiting<cfg.probeAfter||fire.score<=0){fire.ready=false;fire.trigger.reset();return;}
 if(!fire.trigger)fire.trigger=cfg.fireDelayMin+aiRandom_.unit()*(cfg.fireDelayMax-cfg.fireDelayMin);fire.trigger=std::max(0.0,*fire.trigger-elapsed);fire.ready=*fire.trigger<=1e-9;}
bool Simulation::aiFireReady(Fighter& s){if(!aiActive(s))return true;auto& fire=s.ai.fire;if(!fire.ready||fire.target<0||fire.target>=int(fighters.size()))return false;const auto& target=fighters[std::size_t(fire.target)];if(!target.targetable()||target.team==s.team)return false;
 const auto [visible,score]=aiShotOpportunity(s,&target,aiLevels[s.aiLevel]);if(!visible){fire.ready=false;fire.seen=0;fire.trigger.reset();return false;}return score>0;}
void Simulation::aiConsumeFire(Fighter& s){if(!aiActive(s))return;auto& fire=s.ai.fire;fire.ready=false;fire.trigger.reset();fire.waiting=0;}
// aiAimPoint: lead the perceived target by the projectile flight time, with the level's aim error.
Vec2 Simulation::aiAimPoint(const Fighter& s,const Fighter& target,Vec2 origin)const{const auto& fire=s.ai.fire;const bool perceived=fire.target==target.id&&fire.age>0;const Vec2 p=perceived?fire.perceived:target.position,v=perceived?fire.perceivedVelocity:target.velocity*target.timeScale;
 if(s.guy==Guy::GuywithNoName)return {p.x,origin.y};const auto& cfg=aiLevels[s.aiLevel];const double velocity=aiProjectileSpeed(s);const Vec2 r=p-origin;const double a=dot(v,v)-velocity*velocity,b=2*dot(r,v),c=dot(r,r);double flight=std::sqrt(c)/std::max(1.0,velocity);
 if(std::abs(a)>1e-6){const double disc=b*b-4*a*c;if(disc>=0){const double t1=(-b-std::sqrt(disc))/(2*a),t2=(-b+std::sqrt(disc))/(2*a);if(t1>0||t2>0)flight=std::min(t1>0?t1:inf,t2>0?t2:inf);}}else if(std::abs(b)>1e-6&&-c/b>0)flight=-c/b;
 const double lead=std::min(.9/s.timeScale,flight)*cfg.lead;const Vec2 q{std::clamp(p.x+v.x*lead,area.left+boxW(target)/2,area.right-boxW(target)/2),std::clamp(p.y+v.y*lead,area.top+boxH(target)/2,area.bottom-boxH(target)/2)};
 const double angle=dm::atan2(q.y-origin.y,q.x-origin.x)+(perceived?fire.aimBias:dm::sin(s.ai.age*1.8+s.id*2.3)*cfg.error),distance=length(q-origin);return origin+Vec2{dm::cos(angle)*distance,dm::sin(angle)*distance};}
}
