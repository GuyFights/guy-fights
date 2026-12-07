#include "Gameplay/FightSetup.hpp"
#include "Gameplay/Simulation.hpp"
#include <algorithm>
#include <iostream>
#include <memory>
#include <set>
#include <stdexcept>
// The Fight setup without any screens: joining and leaving, Player and Computer slots, teams, the match it builds, remembered choices.
using namespace gf;
int main(){
 int checks=0;
 try{
  auto check=[&](bool value,const std::string& text){++checks;if(!value)throw std::runtime_error(text);};
  const fight::Device keyboardOne{1,0,false,true},keyboardTwo{1,0,true,false},padZero{4,0,false,false},padOne{4,1,false,false},touch{5,0,false,false},mouse{2,0,false,false};
  // ---- Joining and leaving ---------------------------------------------------------------------------------------------------------
  {fight::Setup s;check(s.participants()==0&&!s.ready()&&!s.problems().empty(),"a new setup has nobody");
   check(s.join(keyboardOne)==0&&s.join(keyboardTwo)==1&&s.join(padZero)==2&&s.join(touch)==3,"four devices take the four slots in order");
   check(s.join(padOne)==-1,"a fifth device finds no free slot");check(s.join(keyboardOne)==-1,"a device cannot join twice");check(s.participants()==4,"four are playing");
   check(s.slotOf(keyboardTwo)==1&&s.slotOf(mouse)==-1,"slot lookup by device");
   check(s.leave(1)&&s.slots[1].kind==fight::Kind::Open&&s.participants()==3,"a player can leave");check(!s.leave(1)&&!s.leave(9)&&!s.leave(-1),"leaving an open or invalid slot does nothing");
   check(s.join(padOne)==1,"the next device takes the opened slot");check(s.leaveDevice(padOne)&&!s.leaveDevice(padOne),"leave by device");
   check(s.setComputer(1,true)&&s.slots[1].kind==fight::Kind::Computer&&s.participants()==4,"a slot can be a Computer");check(s.join(mouse)==-1,"a Computer slot is not free for joining");
   check(s.setComputer(1,false)&&s.slots[1].kind==fight::Kind::Open,"a Computer slot can be removed");check(!s.setComputer(1,false)&&!s.setComputer(7,true),"removing nothing does nothing");
   check(s.setComputer(0,true)&&s.slotOf(keyboardOne)==-1,"turning a player's slot into a Computer removes the player");
   check(fight::Device{1,0,false,true}.label()!=fight::Device{1,0,true,false}.label()&&padZero.label()=="Controller 1"&&touch.label()=="Touch"&&mouse.label()=="Mouse","devices are labelled for the screen");}
  // ---- Why a setup cannot start -------------------------------------------------------------------------------------------------------
  {fight::Setup s;s.join(keyboardOne);check(!s.guySelectProblem().empty()&&s.problems().size()==1,"one Guy is not a fight");s.setComputer(1,true);check(s.guySelectProblem().empty()&&s.ready(),"a player and a Computer make a fight");
   for(const auto& p:s.problems())check(!p.empty(),"messages are not empty");
   s.teams=fight::Teams::TwoVsTwo;check(!s.ready()&&s.problems().front().find("4 Guys")!=std::string::npos,"2 vs 2 with two Guys explains itself");
   s.setComputer(2,true);s.setComputer(3,true);check(s.ready(),"2 vs 2 with four Guys is fine");
   s.teams=fight::Teams::Custom;for(auto& slot:s.slots)slot.team=1;check(!s.ready()&&s.problems().front().find("2 different teams")!=std::string::npos,"one team alone is not a fight");s.slots[0].team=2;check(s.ready(),"two teams are enough");}
  // ---- Teams ------------------------------------------------------------------------------------------------------------------------------
  {fight::Setup s;s.join(keyboardOne);s.setComputer(1,true);s.setComputer(3,true);const auto ffa=s.teamOf();check(ffa==std::vector<int>({0,1,-1,2}),"free-for-all: everyone alone, open slots skipped");
   s.setComputer(2,true);s.teams=fight::Teams::TwoVsTwo;check(s.teamOf()==std::vector<int>({0,0,1,1}),"2 vs 2: the first two against the last two");
   s.teams=fight::Teams::Custom;s.slots[0].team=3;s.slots[1].team=0;s.slots[2].team=3;s.slots[3].team=0;check(s.teamOf()==std::vector<int>({3,0,3,0}),"custom: the chosen colors");}
  // ---- The match it builds -----------------------------------------------------------------------------------------------------------------
  {for(const auto* l:{&layout::classic(),layout::builtIn("pillar-hall"),layout::builtIn("plus-arena"),layout::builtIn("diamond-ring")}){const int capacity=layout::capacity(*l);
    for(int players=2;players<=std::min(4,capacity);++players)for(auto mode:{fight::Teams::FreeForAll,fight::Teams::TwoVsTwo,fight::Teams::Custom}){
     fight::Setup s;s.teams=mode;const fight::Device devices[]={keyboardOne,keyboardTwo,padZero,touch};for(int i=0;i<players;++i){if(i%2==0)s.join(devices[i]);else s.setComputer(i,true);}
     if(mode==fight::Teams::Custom){for(int i=0;i<4;++i)s.slots[std::size_t(i)].team=i%2;}
     if(mode==fight::Teams::TwoVsTwo&&players!=4){TeamMatchSetup base;std::string why;check(!s.build(base,l,&why)&&!why.empty(),"2 vs 2 with "+std::to_string(players)+" cannot be built, and says why");continue;}
     TeamMatchSetup base;std::string why;check(s.build(base,l,&why),"build "+l->id+" with "+std::to_string(players)+": "+why);check(base.valid()&&base.participation==Participation::Relay,"the built match is valid and follows Who fights (One at a time by default, Session 090)");
     {const auto expect=s.outerFor(l);check(base.outerWidth==expect.first&&base.outerHeight==expect.second&&(l->classic||base.areaScale==(layout::redrawn(*l)?1.0:1.5)),"the area fits the layout at its default size (Small for the redrawn presets, Session 113; the Classic Box at Original)");}
     int members=0;for(int t=0;t<base.teamCount;++t)members+=base.counts[std::size_t(t)];check(members>=players&&base.teamCount>=2,"every participant is placed on a team");
     Simulation w;check(w.configureTeams(base,41),"the simulation accepts the built match on "+l->id);check(int(w.fighters.size())==players,"one fighter for each participant");
     int controlled=0;for(const auto& f:w.fighters){if(f.guyType==GuyType::Player)++controlled;check(f.guyType==GuyType::Player||f.guyType==GuyType::Computer,"a Computer Guy is a Computer");}
     check(controlled==(players+1)/2,"players are Players");
     w.start();for(int t=0;t<600;++t)w.tick(1.0/120);check(w.phase==Phase::Running||w.phase==Phase::Finished,"the match runs");}}
   // Session 107: Edit on the Guy select screen, kept per slot, built into the match, saved and loaded; Auto Aim by device.
   {fight::Setup s;s.join(keyboardOne);s.join(mouse);s.join(padZero);s.join(touch);for(int i=0;i<4;++i)s.setGuy(i,Guy::Throw);TeamMatchSetup base;check(s.build(base,nullptr),"four players build");
    auto aim=[&](int i){return base.stats[std::size_t(TeamMatchSetup::sourceIndex(i,0))].autoAim;};
    check(!aim(0)&&aim(1)&&aim(2)&&!aim(3),"Auto Aim starts on for Mouse and Controller and off for Keyboard and Touch");}
   {fight::Setup s;s.join(keyboardOne);s.setComputer(1,true);s.setGuy(0,Guy::Throw);s.setGuy(1,Guy::Drunk);check(!s.slots[0].edited()&&!s.slots[1].edited(),"a fresh slot is not edited");
    s.slots[0].edit.hp=300;s.slots[0].edit.damage=77;s.slots[0].edit.speed=2;s.slots[0].edit.sizePercent=150;s.slots[0].edit.cooldownDisabled=true;check(s.slots[0].edited(),"a changed slot is edited");
    TeamMatchSetup base;check(s.build(base,nullptr),"an edited match builds");const auto& a=base.stats[std::size_t(TeamMatchSetup::sourceIndex(0,0))];const auto& b=base.stats[std::size_t(TeamMatchSetup::sourceIndex(1,0))];
    check(a.hp&&*a.hp==300&&a.damage&&*a.damage==77&&a.speed&&*a.speed==2&&a.sizePercent==150&&a.cooldownDisabled&&statsEdited(a),"the edits reach the Guy's stats");check(!b.hp&&!statsEdited(b),"the other Guy is untouched");
    const auto back=fight::Setup::fromJson(s.toJson());check(back.slots[0].edit.hp&&*back.slots[0].edit.hp==300&&*back.slots[0].edit.damage==77&&*back.slots[0].edit.speed==2&&back.slots[0].edit.sizePercent==150&&back.slots[0].edit.cooldownDisabled&&!back.slots[1].edited(),"the edits are saved and loaded");
    s.setGuy(0,Guy::Throw);check(s.slots[0].edited(),"choosing the same Guy again keeps the edits");s.setGuy(0,Guy::Chef);check(!s.slots[0].edited(),"choosing another Guy starts without the old edits");
    s.slots[1].edit.hp=1;s.setComputer(1,false);check(!s.slots[1].edited(),"removing a slot drops its edits");}
   {const std::string guy=std::to_string(int(Guy::Throw));const auto bad=fight::Setup::fromJson("{\"format\":\"guy-fights.fight-setup\",\"formatVersion\":1,\"slots\":[{\"kind\":2,\"guy\":"+guy+",\"team\":0,\"difficulty\":2,\"edit\":{\"hp\":-5}},{\"kind\":2,\"guy\":"+guy+",\"team\":1,\"difficulty\":2,\"edit\":{\"hp\":250,\"size\":120}}]}");
    check(bad.slots[0].guy&&!bad.slots[0].edited(),"a broken edit is dropped, never half applied");check(bad.slots[1].edited()&&*bad.slots[1].edit.hp==250&&bad.slots[1].edit.sizePercent==120,"a good edit is read");}
   {fight::Setup s;s.join(keyboardOne);s.join(padZero);s.slots[0].guy=Guy::Chef;s.slots[1].guy=Guy::Boxing;TeamMatchSetup base;check(s.build(base,&layout::classic()),"a duel builds");
    const auto& a=base.stats[std::size_t(TeamMatchSetup::sourceIndex(0,0))];const auto& b=base.stats[std::size_t(TeamMatchSetup::sourceIndex(1,0))];
    check(a.guyType==GuyType::Player&&a.device==1&&a.zxcKeys&&!a.arrowKeys&&b.guyType==GuyType::Player&&b.device==4&&b.controllerIndex==0,"devices carry over to the Guys");
    check(base.slots[0][0]==Guy::Chef&&base.slots[1][0]==Guy::Boxing&&base.teamCount==2,"the picks carry over");check(base.colors[0]&&base.colors[1]&&*base.colors[0]!=*base.colors[1],"teams get different colors");
    check(base.outerWidth==fight::originalOuterWidth&&base.outerHeight==fight::originalOuterHeight&&!base.layout.has_value()==false,"the Classic box opens at its Original size (Session 090); at Small it is still the 600 px box, checked below");}
   {fight::Setup s;s.join(keyboardOne);s.setComputer(1,true);s.slots[1].difficulty=3;TeamMatchSetup base;check(s.build(base,nullptr),"a match with no layout builds");const auto& cpu=base.stats[std::size_t(TeamMatchSetup::sourceIndex(1,0))];
    check(cpu.guyType==GuyType::Computer&&cpu.smartAi&&cpu.difficulty==3,"a Computer Guy is driven by the Fight Computer at its slot's difficulty");check(!base.layout.has_value()&&base.outerWidth==600,"no layout means the plain box");}
   {fight::Setup s;s.join(keyboardOne);s.join(keyboardTwo);s.join(padZero);TeamMatchSetup base;std::string why;check(!s.build(base,layout::builtIn("duel-strip"),&why)&&why.find("room for 2")!=std::string::npos,"a layout that is too small says so: "+why);
    auto broken=*layout::builtIn("pillar-hall");broken.spawns.clear();check(!s.build(base,&broken,&why)&&why.find("problems")!=std::string::npos,"an invalid layout cannot be built");}
   {fight::Setup s;s.join(keyboardOne);s.join(keyboardTwo);TeamMatchSetup base;base.timer.enabled=true;base.timer.duration=33;base.matchSpeed=1.5;base.terrain.zones.push_back(terrain::Zone{});base.spawns[0].position=spawn::Position::TopLeft;check(s.build(base,&layout::classic()),"build on top of existing rules");
    check(base.timer.enabled&&base.timer.duration==33&&base.matchSpeed==1.5,"the existing rules (timer, Match Speed) stay");check(base.terrain.zones.empty()&&base.spawns[0].position==spawn::Position::Usual,"Simulation Area zones and spawn spots do not leak into a Fight");}
   {fight::Setup s;s.join(keyboardOne);s.join(keyboardTwo);s.hpMode=false;TeamMatchSetup base;check(s.build(base,nullptr)&&!base.hpMode,"the Game mode carries over");}}
  // ---- Computer Guys fight, including the one in the very first slot
  {fight::Setup s;s.setComputer(0,true);s.setComputer(1,true);TeamMatchSetup base;check(s.build(base,&layout::classic())&&base.explicitControl,"two Computers build");auto w=std::make_unique<Simulation>();w->mode=Mode::Game;check(w->configureTeams(base,5),"set up");w->start();for(int t=0;t<2400&&w->phase==Phase::Running;++t)w->tick(1.0/120);
   check(w->hits>0,"two Computer Guys fight each other (the first Guy is not left waiting for a player)");for(const auto& f:w->fighters)check(!w->playerControlled(f),"nobody is player-controlled in a match of Computers");}
  // ---- Remembered choices --------------------------------------------------------------------------------------------------------------------
  {fight::Setup s;s.join(keyboardOne);s.setComputer(1,true);s.setComputer(2,true);s.slots[1].guy=Guy::Pirate;s.slots[1].difficulty=4;s.teams=fight::Teams::Custom;s.slots[3].team=2;s.hpMode=false;s.layoutId="plus-arena";
   const auto back=fight::Setup::fromJson(s.toJson());check(back.teams==fight::Teams::Custom&&!back.hpMode&&back.layoutId=="plus-arena"&&back.slots[3].team==2,"the teams, Game mode and layout are remembered");
   check(back.slots[0].kind==fight::Kind::Open&&back.slots[1].kind==fight::Kind::Computer&&back.slots[2].kind==fight::Kind::Computer&&back.slots[1].guy==Guy::Pirate&&back.slots[1].difficulty==4,"Computers and Guy choices are remembered, players are not");}
  {const std::string good=fight::Setup().toJson();for(const std::string& bad:{std::string(),std::string("not json"),std::string("[]"),std::string("{\"format\":\"x\"}"),std::string(20000,'{'),std::string(100000,' ')}){const auto s=fight::Setup::fromJson(bad);check(s.participants()==0&&s.layoutId=="classic"&&s.teams==fight::Teams::FreeForAll,"hostile or empty data gives the defaults");}
   auto text=good;const auto at=text.find("\"teams\": 0");check(at!=std::string::npos,"test text");text.replace(at,10,"\"teams\": 99");check(fight::Setup::fromJson(text).teams==fight::Teams::FreeForAll,"an unknown team mode is ignored");
   check(fight::Setup::fromJson("{\"format\":\"guy-fights.fight-setup\",\"formatVersion\":1,\"slots\":[{\"kind\":2,\"guy\":9999999,\"team\":-5,\"difficulty\":1e9}]}").slots[0].guy.has_value(),"an out-of-range Guy falls back to the default");
   check(fight::Setup::fromJson("{\"format\":\"guy-fights.fight-setup\",\"formatVersion\":1,\"slots\":[{\"kind\":2,\"guy\":4}]}").slots[0].guy!=Guy::Dummy,"the Dummy is never picked from a file");
   check(fight::Setup::fromJson("{\"format\":\"guy-fights.fight-setup\",\"formatVersion\":1,\"layout\":\""+std::string(500,'a')+"\"}").layoutId=="classic","a huge layout name is ignored");}
  // ---- Session 090: Who fights (the next teammate walks in after a defeat), the web build's way, is the default
  {fight::Setup s;check(s.participation==Participation::Relay,"One at a time is the default");for(int i=0;i<4;++i){s.setComputer(i,true);s.setGuy(i,Guy::Drunk);}s.teams=fight::Teams::TwoVsTwo;
   TeamMatchSetup base;std::string why;check(s.build(base,nullptr,&why)&&base.participation==Participation::Relay&&base.counts[0]==2&&base.counts[1]==2,"a 2 vs 2 fight is built one at a time: "+why);
   s.participation=Participation::All;TeamMatchSetup all;check(s.build(all,nullptr,&why)&&all.participation==Participation::All,"Everyone at once is built when it is chosen");
   check(fight::Setup::fromJson(s.toJson()).participation==Participation::All,"the choice is remembered");
   check(fight::Setup::fromJson("{\"format\":\"guy-fights.fight-setup\",\"formatVersion\":1}").participation==Participation::Relay,"a saved setup without the choice gets the default");
   check(fight::Setup::fromJson("{\"format\":\"guy-fights.fight-setup\",\"formatVersion\":1,\"participation\":9}").participation==Participation::Relay,"a bad value is ignored");
   Simulation w;TeamMatchSetup match;s.participation=Participation::Relay;check(s.build(match,nullptr,&why),"relay builds");w.mode=Mode::Game;check(w.configureTeams(match,5),"and the simulation takes it");w.start();int active=0;for(const auto& f:w.fighters)if(f.active)++active;check(active==2,"only the first Guy of each team starts in the area ("+std::to_string(active)+")");
   for(auto& f:w.fighters)if(f.team==0&&f.active)f.hp=0;for(int i=0;i<30;++i)w.tick(1.0/120);int teamZero=0;for(const auto& f:w.fighters)if(f.team==0&&f.alive()&&f.active)++teamZero;check(teamZero==1,"after a defeat the next teammate comes out");}
  // ---- Session 094: the next teammate walks in from either side of the area
  {fight::Setup s;for(int i=0;i<4;++i){s.setComputer(i,true);s.setGuy(i,Guy::Drunk);}s.teams=fight::Teams::TwoVsTwo;TeamMatchSetup match;std::string why;check(s.build(match,nullptr,&why),"a relay fight to watch: "+why);
   int fromLeft=0,fromRight=0,teamOneLeft=0,teamOneRight=0;
   for(int seed=1;seed<=24;++seed){Simulation w;w.mode=Mode::Game;if(!w.configureTeams(match,std::uint64_t(seed)))continue;w.start();for(auto& f:w.fighters)if(f.team==0&&f.active)f.hp=0;w.tick(1.0/120);const double middle=(w.area.left+w.area.right)/2;
    for(const auto& f:w.fighters)if(f.team==0&&f.active&&f.entering){(f.position.x<middle?fromLeft:fromRight)++;}}
   check(fromLeft>=3&&fromRight>=3,"reinforcements come in from both sides, not one team side ("+std::to_string(fromLeft)+" left, "+std::to_string(fromRight)+" right)");(void)teamOneLeft;(void)teamOneRight;}
  // ---- Session 093: % Mode never plays one at a time (there are no knockouts to hand over on), and Normal gets the saved choice back
  {fight::Setup s;for(int i=0;i<4;++i){s.setComputer(i,true);s.setGuy(i,Guy::Drunk);}s.teams=fight::Teams::TwoVsTwo;std::string why;
   s.hpMode=false;check(s.participation==Participation::Relay&&s.effectiveParticipation()==Participation::All&&s.simultaneous()==4,"% Mode counts everyone as in the area at once");
   TeamMatchSetup pct;check(s.build(pct,nullptr,&why)&&!pct.hpMode&&pct.participation==Participation::All,"a % Mode fight is built as Everyone at once: "+why);
   s.hpMode=true;TeamMatchSetup normal;check(s.build(normal,nullptr,&why)&&normal.participation==Participation::Relay,"Normal gets One at a time back");
   TeamMatchSetup menu=normal;menu.hpMode=false;Simulation w;w.mode=Mode::Game;check(w.configureTeams(menu,5),"the Simulation takes a % Mode match");w.start();int active=0;for(const auto& f:w.fighters)if(f.active)++active;check(active==4,"every Guy starts in a % Mode Simulation ("+std::to_string(active)+")");}
  // ---- Session 090: Ricochet, the area sizes (Original, Medium by default) and the room a relay team needs
  {fight::Setup s;for(int i=0;i<2;++i){s.setComputer(i,true);s.setGuy(i,Guy::Drunk);}s.slots[0].difficulty=0;SlotStats r;fight::applyComputerDriver(r,s.slots[0]);check(r.guyType==GuyType::Basic&&!r.smartAi&&!r.stationary,"difficulty 0 is Ricochet: a Basic Guy that bounces around, as in the Simulation");
   fight::applyComputerDriver(r,s.slots[1]);check(r.guyType==GuyType::Computer&&r.smartAi,"Easy to Expert are still the Fight Computer");check(fight::difficultyName(0)=="Ricochet"&&fight::difficultyName(2)==ai::level(2).name,"Ricochet has its name");
   check(fight::Setup::fromJson(s.toJson()).slots[0].difficulty==0,"Ricochet is remembered with the setup");
   const auto& classic=*layout::builtIn("classic");const auto& pillar=*layout::builtIn("pillar-hall");TeamMatchSetup a,b;std::string why;
   check(!s.areaSize&&s.sizeFor(&classic)==fight::AreaSize::Original&&s.sizeFor(&pillar)==fight::AreaSize::Small,"nothing chosen: Original for the Classic Box, Small for a redrawn preset");
   check(s.build(a,&classic,&why)&&a.outerWidth==fight::originalOuterWidth&&a.outerHeight==fight::originalOuterHeight&&a.areaScale==1.0,"the Classic Box builds at its Original size: "+why);check(s.build(b,&pillar,&why)&&b.areaScale==1.0&&b.layout->width==pillar.width,"a preset builds at Small: "+why);{auto mine=pillar;mine.source=layout::Source::Player;TeamMatchSetup e;check(s.sizeFor(&mine)==fight::AreaSize::Medium&&s.build(e,&mine,&why)&&e.areaScale==1.5,"a player's own layout still builds at Medium: "+why);}
   s.areaSize=fight::AreaSize::Original;check(s.sizeFor(&pillar)==fight::AreaSize::Small,"Original only applies to the Classic Box");
   s.areaSize=fight::AreaSize::Small;TeamMatchSetup c;check(s.build(c,&classic,&why)&&c.outerWidth==600&&c.outerHeight==600,"the Classic Box at Small is the 600 x 600 box it always was");s.areaSize=fight::AreaSize::Medium;TeamMatchSetup d;check(s.build(d,&classic,&why)&&d.outerWidth==int(std::lround(12*layout::tilePixels*1.5))+42,"and at Medium 1.5 times");
   check(fight::Setup::fromJson(s.toJson()).areaSize==fight::AreaSize::Medium&&!fight::Setup::fromJson("{\"format\":\"guy-fights.fight-setup\",\"formatVersion\":1,\"areaSize\":3}").areaSize,"the size is remembered once chosen, and the old key is ignored so the new defaults apply");
   // A relay team needs room for one Guy, not the whole team.
   fight::Setup t;for(int i=0;i<4;++i){t.setComputer(i,true);t.setGuy(i,Guy::Drunk);}t.teams=fight::Teams::TwoVsTwo;const auto& strip=*layout::builtIn("duel-strip");TeamMatchSetup e;
   check(t.simultaneous()==2&&layout::capacity(strip)==2&&t.build(e,&strip,&why),"2 vs 2, one at a time: two Guys start, so a two-start layout is fine: "+why);
   t.participation=Participation::All;TeamMatchSetup f;check(t.simultaneous()==4&&!t.build(f,&strip,&why)&&why.find("room for 2")!=std::string::npos,"everyone at once still needs room for all four");
   fight::Setup ffa;for(int i=0;i<3;++i){ffa.setComputer(i,true);ffa.setGuy(i,Guy::Drunk);}check(ffa.simultaneous()==3,"free-for-all: every Guy is a team of one, so all of them start");}
  std::cout<<checks<<" fight setup checks passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<"Fight setup check "<<checks<<": "<<e.what()<<'\n';return 1;}
}
