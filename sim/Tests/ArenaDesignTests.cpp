#include "Areas/ArenaChecks.hpp"
#include "Challenges/Challenges.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
// The arena rules (Docs/ARENA_DESIGN.md) for every proposed preset, at every size, and for the twelve proposed Challenge layouts.
// `--dump <folder>` also writes the layouts as files for the preview sheet (Tools/ArenaPreview.py). `--current` reports how the
// layouts the game uses today do against the same rules (information only, never a failure).
using namespace gf;
namespace {
void write(const std::filesystem::path& folder,const std::string& name,const layout::Layout& l){std::ofstream(folder/(name+".json"),std::ios::binary)<<layout::toJson(l);}
// A design that checks today's layout against the same rules (its symmetry is the proposal's).
void report(const arena::Design& d,const layout::Layout& l){const auto problems=arena::inspect(l,d);std::cout<<d.id<<": "<<(problems.empty()?"passes":std::to_string(problems.size())+" problem(s)")<<'\n';for(const auto& p:problems)std::cout<<"   - "<<p<<'\n';}
}
int main(int argc,char** argv){
 int checks=0,failed=0;
 try{
  auto check=[&](bool value,const std::string& text){++checks;if(!value){++failed;std::cerr<<"FAILED: "<<text<<'\n';}};
  const std::string option=argc>1?argv[1]:"";
  if(option=="--current"){
   for(const auto& d:arena::presets())if(const auto* l=layout::builtIn(d.id)){auto now=d;now.symmetry=arena::Symmetry::None;report(now,*l);}
   for(const auto& d:arena::challenges())if(const auto* l=layout::forChallenge(d.id)){auto now=d;now.symmetry=arena::Symmetry::None;now.directStart=d.id=="an-honorable-duel";report(now,*l);}
   return 0;}
  std::filesystem::path folder;if(option=="--dump"&&argc>2){folder=argv[2];std::filesystem::create_directories(folder);}
  auto run=[&](const arena::Design& design,double factor,const std::string& label){
   auto d=design;d.directStart=d.id=="an-honorable-duel";const auto l=arena::generate(d,factor);
   const auto problems=arena::inspect(l,d);std::string all;for(const auto& p:problems)all+="\n   - "+p;
   check(problems.empty(),d.id+" "+label+" ("+std::to_string(l.width)+"x"+std::to_string(l.height)+")"+all);
   check(l==arena::generate(d,factor),d.id+" "+label+" is generated the same way every time");
   const auto loaded=layout::fromJson(layout::toJson(l));check(loaded.ok(),d.id+" "+label+" saves and loads as an Area file");
   if(!folder.empty()&&!label.starts_with("slider"))write(folder,d.id+"-"+label,l);};
  // The names and purpose notes for the preview sheet.
  if(!folder.empty()){std::ofstream notes(folder/"notes.tsv",std::ios::binary);auto line=[&](const char* group,const arena::Design& d){notes<<group<<'\t'<<d.id<<'\t'<<d.name<<'\t'<<d.archetype<<'\t'<<arena::symmetryName(d.symmetry)<<'\t'<<d.purpose<<'\n';};
   for(const auto& d:arena::presets())line("preset",d);for(const auto& d:arena::challenges())line("challenge",d);}
  // Presets: the seven reworked Areas keep their ids, so saved fight setups still find them.
  check(arena::presets().size()+1==layout::builtIns().size(),"every built-in Area except Classic Box has a design");
  for(const auto& d:arena::presets()){
   check(layout::builtIn(d.id)!=nullptr&&layout::builtIn(d.id)->name==d.name,"the preset keeps its id and name: "+d.id);
   check(layout::builtIn(d.id)&&layout::capacity(arena::generate(d))>=layout::capacity(*layout::builtIn(d.id)),"the preset keeps its player capacity: "+d.id);
   run(d,1.0,"small");run(d,1.5,"medium");run(d,2.0,"large");
   // The Advanced slider, 0.5 to 3, in steps of 0.05: every grid it can produce follows the rules.
   for(int step=10;step<=60;++step){const double asked=step*.05;run(d,asked,"slider "+std::to_string(asked));
    check(std::abs(arena::gridFactor(d,asked)*arena::worldScale(d,asked)-asked)<1e-9,"grid factor and world scale give the asked size");
    check(arena::generate(d,asked).width<=layout::maxSide&&arena::generate(d,asked).height<=layout::maxSide,"the grid stays within the limit");}}
  // The Challenges.
  check(arena::challenges().size()==challenge::catalog().size(),"a design for every Challenge");
  for(const auto& d:arena::challenges()){
   check(challenge::find(d.id)!=nullptr,"the design belongs to a Challenge: "+d.id);check(!d.purpose.empty(),"a purpose note: "+d.id);
   run(d,1.0,"challenge");const auto l=arena::generate(d);const auto* definition=challenge::find(d.id);if(!definition)continue;
   check(l.spawns.size()>=2&&l.spawns[0].team==0&&l.spawns[1].team==1&&l.spawns[0].x<l.spawns[1].x,"the hero starts left of the foe: "+d.id);
   const auto map=arena::navigation(l,1.0);const double w=l.width*layout::tilePixels,h=l.height*layout::tilePixels;
   auto stands=[&](Vec2 p){return map.bodyClear(p,{p.x+.5,p.y+.5});};
   // Places the Challenge rules put Guys at, whatever the layout (Shared/Gameplay/ChallengeRules.cpp).
   if(definition->rule==challenge::Rule::Waves)for(double y:{.30,.66})check(stands({w*.72,h*y}),"Henchmen arrive on open ground: "+d.id);
   if(definition->rule==challenge::Rule::Honor){const Vec2 hero{w*.4,h*.46};const Vec2 foe{hero.x+arena::bodyWidth*.85,hero.y};check(stands(hero)&&stands(foe),"the duellists start on open ground: "+d.id);}
   if(definition->rule==challenge::Rule::Family)check(d.laneW>=5&&d.laneH>=6,"lanes fit the 150% Business Guy");}
  // The game uses these designs: the shipped files are the designs at their Small size, and the size choice redraws the presets.
  for(const auto& d:arena::presets()){const auto* shipped=layout::builtIn(d.id);if(!shipped)continue;auto want=arena::generate(d);
   check(shipped->tiles==want.tiles&&shipped->zones==want.zones&&shipped->spawns==want.spawns&&shipped->henchSpawns==want.henchSpawns,"the Area file is the design: "+d.id);
   check(layout::redrawn(*shipped),"a built-in preset is redrawn: "+d.id);
   for(double asked:{.5,1.0,1.5,2.0,3.0}){const auto got=layout::sized(*shipped,asked);check(layout::valid(got.layout)&&got.layout.id==d.id&&got.layout.tiles==arena::generate(d,asked).tiles,"the size choice redraws "+d.id);check(got.scale<=arena::worldScale(d,asked)+1e-9,"and never scales the world beyond the size asked for");}
   auto mine=*shipped;mine.source=layout::Source::Player;check(!layout::redrawn(mine)&&layout::sized(mine,1.5).layout==mine,"a player's copy is scaled as drawn: "+d.id);}
  for(const auto& d:arena::challenges()){const auto* shipped=layout::forChallenge(d.id);if(!shipped){check(false,"a shipped layout: "+d.id);continue;}const auto want=arena::generate(d);check(shipped->tiles==want.tiles&&shipped->zones==want.zones&&shipped->spawns==want.spawns,"the Challenge file is the design: "+d.id);}
  check(!layout::redrawn(layout::classic())&&layout::sized(layout::classic(),2.0).layout==layout::classic(),"the Classic box is unchanged");
  // The checks catch what they are meant to catch.
  {arena::Design d=arena::presets().front();auto l=arena::generate(d);auto broken=[&](const layout::Layout& x){return !arena::inspect(x,d).empty();};check(!broken(l),"the clean arena passes");
   {auto x=l;x.tiles[x.index(8,3)]=layout::Solid;check(broken(x),"a stray tile is caught");}
   {auto x=l;x.tiles[x.index(0,0)]=layout::Solid;x.tiles[x.index(1,0)]=layout::Solid;check(broken(x),"broken symmetry is caught");}
   {auto x=l;for(int y=0;y<x.height;++y)if(y<2||y>3)x.tiles[x.index(8,y)]=x.tiles[x.index(9,y)]=layout::Solid;std::vector<std::string> out;arena::checkLanes(x,4,5,out);check(!out.empty(),"a narrow gap is caught");}
   {auto x=layout::Layout(18,19);x.name="Door";x.spawns={{2,9,0,0},{15,9,1,0}};for(int y=0;y<19;++y)if(y<7||y>11)x.tiles[x.index(8,y)]=x.tiles[x.index(9,y)]=layout::Solid;std::vector<std::string> out;arena::checkRoutes(x,4,5,out);check(!out.empty(),"a single route is caught");}
   {auto x=l;x.spawns[2].x-=2;check(broken(x),"an unfair start is caught");}}
  if(failed){std::cerr<<failed<<" of "<<checks<<" arena design checks failed\n";return 1;}
  std::cout<<checks<<" arena design checks passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<"Arena design check "<<checks<<": "<<e.what()<<'\n';return 1;}
}
