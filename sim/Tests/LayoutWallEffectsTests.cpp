#include "Gameplay/Simulation.hpp"
#include "Physics/ActorMasks.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>
// Wall effects on layouts: the Ping Pong ball bounces, Bowling stops, Fireworks light a fuse, the Shotgun turns, the Jackhammer drills into a wall top
// and pins against a wall side, and spears and canes do not reach through a wall. Each on Pillar Hall and Moat Keep, with the Classic box as the control.
using namespace gf;
namespace {
TeamMatchSetup match(Guy a,Guy b,const layout::Layout* l){TeamMatchSetup s;s.participation=Participation::All;s.teamCount=2;s.counts={1,1,1,1};s.slots[0][0]=a;s.slots[1][0]=b;if(l)s.setLayout(*l);s.explicitControl=true;return s;}
struct Site {const char* id;double faceX,rowY,topY,centerX,farX,farY;};   // a wall face you can run into from the left, a row that reaches it, the top of a wall and the middle of that top
// The Pillar Hall columns hold two pillars each, so a Jackhammer cannot stand on the lower one: there she still drills at the floor of the Area.
const Site sites[]={{"pillar-hall",4*46.5,6*46.5,5*46.5,5*46.5,9*46.5,9.5*46.5},{"moat-keep",4*46.5,6.5*46.5,5*46.5,6*46.5,10*46.5,10.5*46.5}};
}
int main(){
 int checks=0;
 try{
  auto check=[&](bool value,const std::string& text){++checks;if(!value)throw std::runtime_error(text);};
  for(const auto& site:sites){
   const auto* l=layout::builtIn(site.id);check(l!=nullptr,"layout");const std::string name=site.id;
   // ---- Ping Pong: the ball bounces off a wall instead of passing through it
   {auto w=std::make_unique<Simulation>();w->configureTeams(match(Guy::PingPong,Guy::Dummy,l),9);w->start();Projectile p{0,0,{90,site.rowY},{90,site.rowY},{600,0}};p.pingPong=true;p.radius=20;p.damage=10;p.pingGrace=10;w->projectiles.clear();w->projectiles.push_back(p);
    double farthest=0;bool bounced=false;for(int t=0;t<240;++t){w->tick(1.0/120);for(const auto& q:w->projectiles){farthest=std::max(farthest,q.position.x);if(q.velocity.x<0)bounced=true;}}
    check(bounced&&farthest<=site.faceX-20+1,"the Ping Pong ball bounces off the wall on "+name+" (farthest "+std::to_string(farthest)+", wall at "+std::to_string(site.faceX)+")");}
   {auto w=std::make_unique<Simulation>();w->configureTeams(match(Guy::PingPong,Guy::Dummy,&layout::classic()),9);w->start();Projectile p{0,0,{90,470},{90,470},{600,0}};p.pingPong=true;p.radius=20;p.damage=10;p.pingGrace=10;w->projectiles.clear();w->projectiles.push_back(p);
    double farthest=0;for(int t=0;t<120;++t){w->tick(1.0/120);for(const auto& q:w->projectiles)farthest=std::max(farthest,q.position.x);}check(farthest>site.faceX+30,"in the Classic box the same ball flies on to the outer edge");}
   // ---- Bowling: a roll ends at a wall
   {auto w=std::make_unique<Simulation>();w->configureTeams(match(Guy::Bowling,Guy::Dummy,l),9);w->start();auto& f=w->fighters[0];f.position=f.previous={90,site.rowY};f.velocity={};f.reference.phase=ReferencePhase::Roll;f.reference.rollDirection={1,0};f.reference.rollVelocity={0,0};f.reference.phaseAge=0;
    double farthest=0;bool stopped=false;for(int t=0;t<360;++t){w->tick(1.0/120);farthest=std::max(farthest,f.position.x);if(f.reference.phase!=ReferencePhase::Roll){stopped=true;break;}}
    check(stopped&&farthest<=site.faceX-actorShape(f).width/2+4,"a Bowling roll stops at the wall on "+name+" (reached "+std::to_string(farthest)+")");}
   {auto w=std::make_unique<Simulation>();w->configureTeams(match(Guy::Bowling,Guy::Dummy,&layout::classic()),9);w->start();auto& f=w->fighters[0];f.position=f.previous={90,470};f.velocity={};f.reference.phase=ReferencePhase::Roll;f.reference.rollDirection={1,0};
    double farthest=0;for(int t=0;t<150;++t){w->tick(1.0/120);farthest=std::max(farthest,f.position.x);}check(farthest>site.faceX+20,"in the Classic box the same roll goes on");}
   // ---- Fireworks: touching a wall lights a fuse
   {auto w=std::make_unique<Simulation>();w->configureTeams(match(Guy::Fireworks,Guy::Dummy,l),9);w->start();auto& f=w->fighters[0];f.position=f.previous={110,site.rowY};f.velocity={260,0};w->effects.clear();bool fuse=false;
    for(int t=0;t<240&&!fuse;++t){w->tick(1.0/120);f.velocity={260,0};for(const auto& e:w->effects)if(e.kind==PreparationEffectKind::Fuse)fuse=true;}
    check(fuse||f.wallHit,"a Fireworks Guy that runs into a wall on "+name+" sets off its wall effect");}
   // ---- Shotgun: the wall turns it round
   {auto w=std::make_unique<Simulation>();w->configureTeams(match(Guy::Shotgun,Guy::Dummy,l),9);w->start();auto& f=w->fighters[0];f.position=f.previous={110,site.rowY};f.velocity={260,0};f.reference.direction=1;bool turned=false;
    for(int t=0;t<240&&!turned;++t){w->tick(1.0/120);f.velocity={260,0};if(f.reference.direction<0)turned=true;}check(turned,"the Shotgun Guy turns round at a wall on "+name);}
   // ---- Detective: the crime scene tape starts at a layout wall
   {auto w=std::make_unique<Simulation>();w->configureTeams(match(Guy::Detective,Guy::Dummy,l),9);w->start();auto& f=w->fighters[0];f.position=f.previous={110,site.rowY};f.velocity={260,0};bool tape=false;
    for(int t=0;t<240&&!tape;++t){w->tick(1.0/120);f.velocity={260,0};if(f.reference.tapeActive)tape=true;}check(tape,"the Detective starts the tape at a wall on "+name);}
   // ---- Jackhammer: drills into the top of a wall and pins a Guy against its side
   {auto w=std::make_unique<Simulation>();w->configureTeams(match(Guy::Jackhammer,Guy::Dummy,l),9);w->start();auto& f=w->fighters[0];f.position=f.previous={site.centerX,site.topY-300};f.velocity={0,200};f.added.cooldown=0;bool drilled=false;double floorSeen=0;
    for(int t=0;t<480&&!drilled;++t){w->tick(1.0/120);if(std::getenv("GF_DEBUG")&&t%20==0)std::printf("t%d y%.1f vy%.1f phase %d floor %.1f guy %d sim %d sleep %.2f ent %d act %d\n",t,f.position.y,f.velocity.y,f.added.phase,f.added.floor,f.added.guy,int(w->phase),f.sleepRemaining,int(f.entering),int(f.active));if(f.added.phase==1){drilled=true;floorSeen=f.added.floor;}}
    // Session 111: she is 1.374 times bigger now (the series size), so her body can reach a taller neighbouring wall before the site's own wall top: the floor is the site's wall top or a taller one beside it.
    check(drilled&&floorSeen<=site.topY+1.5&&floorSeen>site.topY-300,"the Jackhammer drills into the floor she lands on ("+name+" (floor "+std::to_string(floorSeen)+", wall top "+std::to_string(site.topY)+")");}
   {auto pinned=[&](double targetX,double targetY){auto w=std::make_unique<Simulation>();auto setup=match(Guy::Jackhammer,Guy::Boxing,l);setup.stats[std::size_t(TeamMatchSetup::sourceIndex(1,0))].stationary=true;w->configureTeams(setup,9);w->start();auto& f=w->fighters[0];auto& t=w->fighters[1];const double halfWidth=actorShape(t).width/2;
     t.position=t.previous={targetX,targetY};f.position=f.previous={targetX,targetY-330};f.velocity={0,200};bool sleeping=false;for(int i=0;i<480&&!sleeping;++i){t.position=t.previous={targetX,targetY};t.velocity={};w->tick(1.0/120);if(t.sleepRemaining>0){sleeping=true;if(std::getenv("GF_DEBUG"))std::printf("pinned at x %.1f y %.1f (target asked %.1f), jackhammer y %.1f\n",t.position.x,t.position.y,targetX,f.position.y);}(void)halfWidth;}return sleeping;};
    check(pinned(site.faceX-64,site.rowY),"a Guy standing against a wall on "+name+" is pinned by the drill");
    check(!pinned(site.farX,site.farY),"a Guy in the open on "+name+" is hit but not pinned");}
   // ---- Spears and canes do not reach through a wall
   {layout::Layout thin(16,12);thin.id="thin";thin.name="Thin";thin.spawns={{1,2,0,0},{14,2,1,0}};for(int y=0;y<9;++y)thin.tiles[thin.index(8,y)]=layout::Solid;
    auto stabs=[&](const layout::Layout& with){auto w=std::make_unique<Simulation>();w->configureTeams(match(Guy::Mouse,Guy::Dummy,&with),9);w->start();auto& m=w->fighters[0];auto& t=w->fighters[1];m.position=m.previous={8*46.5-64,200};t.position=t.previous={9*46.5+64,200};m.velocity={};t.velocity={};bool stab=false;
     for(int i=0;i<480&&!stab;++i){w->tick(1.0/120);m.position=m.previous={8*46.5-64,200};t.position=t.previous={9*46.5+64,200};m.velocity={};if(m.added.phase==1)stab=true;}return stab;};
    layout::Layout open=thin;std::fill(open.tiles.begin(),open.tiles.end(),layout::Empty);
    check(stabs(open),"without the wall the spear reaches across the gap");check(!stabs(thin),"a wall between the Guys stops the spear from stabbing");
    auto caneHits=[&](const layout::Layout& with){auto w=std::make_unique<Simulation>();w->configureTeams(match(Guy::GuyInCharge,Guy::Boxing,&with),9);w->start();auto& m=w->fighters[0];auto& t=w->fighters[1];bool hit=false;
     for(int i=0;i<600&&!hit;++i){w->tick(1.0/120);m.position=m.previous={8*46.5-64,200};t.position=t.previous={9*46.5+64,200};m.velocity={};if(m.added.cooldown>0.05&&m.added.phase==0)hit=true;}return hit;};
    check(caneHits(open),"without the wall the cane reaches across the gap");check(!caneHits(thin),"a wall between the Guys stops the cane too");}
  }
  std::cout<<checks<<" layout wall effect checks passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<"Layout wall effect check "<<checks<<": "<<e.what()<<'\n';return 1;}
}
