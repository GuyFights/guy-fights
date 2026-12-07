#include "Achievements/Achievements.hpp"
#include "Achievements/LineupFacts.hpp"
#include "Achievements/PlayStats.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
// Achievements against game.js (0.7.1).
using namespace gf::achievements;
int main(){int checks=0;auto check=[&](bool ok,const std::string& message){++checks;if(!ok)throw std::runtime_error(message);};
 try{
 check(definitions.size()==9&&definitions[8].id=="groovy"&&!definitions[8].secret&&definitions[0].name=="Ready to Rumble","nine built-in achievements (Session 085: Groovy added); a Guy pack may add one");
 Progress p;check(visibleCount(p)==9&&unlockedCount(p)==0,"the secret one is hidden until unlocked, Groovy shows its hint");
 event(p,Event::MatchStart,10);check(p.unlocked.count("first-fight")&&p.matchesStarted==1&&!p.unlocked.count("team-captain"),"the first match unlocks Ready to Rumble");
 MatchFacts duel;duel.duel=true;duel.boxingBoxing=true;event(p,Event::MatchStart,11,duel);check(p.unlocked.count("boxing-match")&&!p.unlocked.count("clear-loser"),"a Boxing Guy mirror unlocks Boxing Match");
 MatchFacts classic;classic.boxingGravityClassic=true;event(p,Event::MatchStart,12,classic);check(p.unlocked.count("clear-loser"),"Boxing against Gravity in Classic unlocks Clear Loser");
 MatchFacts teams;teams.teams=true;event(p,Event::MatchStart,13,teams);check(p.unlocked.count("team-captain"),"a team match unlocks Team Captain");
 event(p,Event::MatchFinish,14,{},false);check(!p.unlocked.count("first-win")&&p.matchesFinished==1,"a match without a winner does not count as a win");
 event(p,Event::MatchFinish,15,{},true);check(p.unlocked.count("first-win")&&p.wins==1,"a win unlocks Winner Winner");
 for(int i=0;i<8;++i)event(p,Event::MatchFinish,20+i);check(p.matchesFinished==10&&p.unlocked.count("veteran"),"ten finished matches unlock Regular Fighter");
 check(progressOf(p,"veteran")==std::pair<int,int>(10,10)&&progressOf(p,"sudden")==std::pair<int,int>(0,1),"progress values for the cards");
 event(p,Event::Zone,30);event(p,Event::Sudden,31);check(p.unlocked.count("arena-architect")&&p.unlocked.count("sudden"),"zone and Sudden Death");
 addPackAchievement("pack-guys","Pack Guys","Unlock the pack's Guys.");check(definitions.size()==10&&definitions[9].secret&&definitions[9].id=="pack-guys","a Guy pack adds its secret achievement");addPackAchievement("other","Other","");check(definitions.size()==10,"and only one");
 check(visibleCount(p)==9,"still nine visible");event(p,Event::PackGuys,32);check(p.unlocked.count("pack-guys")&&visibleCount(p)==10&&unlockedCount(p)==9,"the pack's achievement appears once unlocked");event(p,Event::Groovy,33);check(p.unlocked.count("groovy")&&unlockedCount(p)==10&&progressOf(p,"groovy")==std::pair<int,int>(1,1),"the Groovy event unlocks Groovy");
 p.unlocked["retired-one"]=1;evaluate(p,40);check(p.unlocked.count("retired-one")&&visibleCount(p)==10&&unlockedCount(p)==10,"unknown ids are kept but not shown (a Guy pack's achievement while the pack is away)");p.unlocked.erase("retired-one");
 std::stringstream s;write(s,p);const auto back=read(s);check(back&&*back==p,"the text record round trips");
 for(const std::string& bad:{std::string("Achievements1 -1 0 0 0000000000 0"),std::string("Achievements2 0 0 0 0000000000 0"),std::string("Achievements1 0 0 0 00000 0"),std::string("Achievements1 0 0 0 0000000000 1 first-win"),std::string("Achievements1 0 0 0 00000000x0 0"),std::string("Achievements1 0 0 0 0000000000 1 a nan")}){std::stringstream in(bad);check(!read(in),"a bad record is rejected: "+bad);}
 {std::stringstream old("Achievements1 3 2 1 0000000000 1 first-fight 5");const auto legacy=read(old);check(legacy&&!legacy->groovy&&legacy->matchesStarted==3,"a record from before Groovy (ten flags) still reads");}
 // ---- The facts of a lineup come from the match that is played
 {gf::TeamMatchSetup m;m.teamCount=2;m.counts={1,1,1,1};m.slots={};m.slots[0][0]=gf::Guy::Boxing;m.slots[1][0]=gf::Guy::Gravity;
  auto f=lineupFacts(m,false);check(f.duel&&f.boxingGravityClassic&&!f.teams&&!f.boxingBoxing,"Boxing against Gravity in Classic");
  check(!lineupFacts(m,true).boxingGravityClassic,"not under Balanced rules");
  m.slots[1][0]=gf::Guy::Boxing;check(lineupFacts(m,false).boxingBoxing,"a Boxing Guy mirror");
  m.counts[0]=2;m.slots[0][1]=gf::Guy::Chef;f=lineupFacts(m,false);check(f.teams&&!f.duel,"two Guys on a side");}
  // ---- Play statistics (Session 086)
 {gf::stats::Stats st;gf::stats::begin(st,true,"Boxing Guy",1000);gf::stats::begin(st,false,"",2000);gf::stats::begin(st,true,"Chef Guy",3000);gf::stats::begin(st,true,"Boxing Guy",4000);
  check(st.started==4&&st.fights==3&&st.simulations==1&&st.since==1000&&st.guys.at("Boxing Guy")==2&&gf::stats::favourite(st).first=="Boxing Guy","fights are counted as started, with a player or as a Simulation, and the first player's Guy is remembered");
  gf::stats::finish(st,true,0,0,60);gf::stats::finish(st,true,0,0,30);gf::stats::finish(st,true,0,1,90);gf::stats::finish(st,true,1,-1,10);gf::stats::finish(st,false,-1,0,20);
  check(st.finished==5&&st.won==2&&st.lost==1&&st.drawn==1&&st.played()==4&&std::abs(st.winRate()-50.0)<1e-9,"results are counted for the first player's team: won, lost and drawn, and Simulations never count");
  check(st.bestStreak==2&&st.streak==0&&st.longest==90&&std::abs(st.seconds-210)<1e-9&&std::abs(st.average()-42)<1e-9,"win streaks, the longest fight and the time are tracked");
  std::stringstream out;gf::stats::write(out,st);const auto back=gf::stats::read(out);check(back&&*back==st,"the stats record round trips, with Guy names that have spaces");
  for(const std::string& bad:{std::string("Stats2 0 0 0 0 0 0 0 0 0 0 0 0 0 0"),std::string("Stats1 -1 0 0 0 0 0 0 0 0 0 0 0 0 0"),std::string("Stats1 0 0 0 0 0 0 0 0 0 0 0 0 0 1 5 3 ab")}){std::stringstream in(bad);check(!gf::stats::read(in),"a bad stats record is rejected: "+bad);}}
 std::cout<<checks<<" achievement checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<'\n';return 1;}}
