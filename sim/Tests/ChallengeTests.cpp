#include "Challenges/Challenges.hpp"
#include "Gameplay/Simulation.hpp"
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
using namespace gf;using namespace gf::challenge;int main(){int checks=0;auto check=[&](bool ok,const std::string& message){++checks;if(!ok)throw std::runtime_error(message);};
 std::set<std::string_view> ids;for(const auto& d:catalog()){check(ids.insert(d.id).second,"unique id");check(!d.objectives.empty()&&!d.changes.empty()&&!d.description.empty(),"objectives, changes and description");check(find(d.id)==&d,"lookup");}
 check(ids.size()==12,"twelve Challenges");check(!find("missing"),"unknown id");
 int unlocking=0;for(const auto& d:catalog())if(d.unlocks){++unlocking;check(d.id=="a-thorny-situation"&&*d.unlocks==Guy::SuspiciousCactus,"only A Thorny Situation unlocks Suspicious Cactus");}check(unlocking==1,"one unlock");
 check(find("a-thorny-situation")->left==Guy::Boxing&&find("an-honorable-duel")->left==Guy::Pirate,"0.7.1 player Guys");check(find("the-grand-finale")->left==Guy::Fireworks&&find("the-last-firework")->left==Guy::Fireworks,"Fireworks Guy is the player Guy");
 for(const auto& d:catalog()){const auto s=setup(d);check(composable(d)&&s.has_value(),std::string(d.id)+" composable");if(d.rule==Rule::Waves){check(s->counts[1]==6&&s->participation==Participation::All,"three groups of two Henchmen");for(int i=0;i<6;++i)check(s->slots[1][i]==Guy::Henchman,"Henchman slots");Simulation w;check(w.configureTeams(*s)==false,"Henchmen are Challenge-only outside a session");continue;}
  check(s&&s->valid(),std::string(d.id)+" setup valid");check(s->slots[0][0]==d.left&&s->slots[1][0]==d.right&&s->teamCount==2&&s->participation==Participation::All&&s->hpMode&&s->terrain.zones.empty(),std::string(d.id)+" composition");
  check(s->timer.enabled==(d.limit>0)&&(!s->timer.enabled||s->timer.duration==d.limit&&s->timer.action==TimeoutAction::End),std::string(d.id)+" timer");
  Simulation w;w.cactusUnlocked=true;check(w.configureTeams(*s),std::string(d.id)+" accepted");check(w.fighters.size()==2&&w.fighters[0].guy==d.left&&w.fighters[1].guy==*d.right&&w.fighters[0].team==0&&w.fighters[1].team==1,std::string(d.id)+" fighters");check(!w.balanced,"Classic values");
  if(d.limit>0)check(w.timer.remaining==d.limit,std::string(d.id)+" timer duration");
  const double heroHp=d.rule==Rule::OneTake?900:d.rule==Rule::Gloves?300:d.rule==Rule::Treasure?500:d.rule==Rule::Family?500:1000;   // unchanged since 0.7.1check(w.fighters[0].maxHp==heroHp,std::string(d.id)+" player HP");
  // Session 113: five Challenges have a retuned Normal opponent (Docs/CHALLENGE_BALANCE.md); the others are as in 0.7.1.
  const double foeHp=d.tuning(Tier::Normal).foeHp.value_or(definition(*d.right).hp);   // Session 132: every Normal opponent was searched again with the bot harness
  check(w.fighters[1].maxHp==foeHp,std::string(d.id)+" opponent HP");}
 {const auto s=*setup(*find("abusive-relationship"));check(*s.stats[TeamMatchSetup::sourceIndex(0,0)].damage==200,"Woman Guy deals 200");const auto f=*setup(*find("family-traditions"));check(f.stats[TeamMatchSetup::sourceIndex(1,0)].sizePercent==150,"Business Guy 150%");}
 for(double t:{0.0,2.9,3.0,7.99,8.0,10.9,11.0,16.5,24.2,27.1})check(pulse(t,8,3)==(t>=8&&std::fmod(t,8)<3),"stage light pulse");check(!pulse(3,10,3)&&pulse(10,10,3)&&pulse(12.9,10,3)&&!pulse(13,10,3),"volume pulse");
 check(stress(0)==1&&stress(11.99)==1&&stress(12)==1.25&&stress(60)==2.25&&stress(72)==2.5&&stress(500)==2.5,"armor stress ramp");
 Progress p;const auto& thorny=*find("a-thorny-situation");check(!p.cactusUnlocked(),"Cactus locked before completion");check(!p.finish(thorny,false,{30,100,300},1),"loss records nothing");check(!p.done(thorny.id),"no record after a loss");
 check(p.finish(thorny,true,{30,200,300},10),"first win");check(p.cactusUnlocked(),"completion unlocks Cactus");check(!p.finish(thorny,true,{20,100,400},20),"later wins are not first");
 const auto& r=p.completed.find(thorny.id)->second;check(r.wins==2&&r.bestTime==20&&r.leastDamageTaken==100&&r.mostDamageDealt==400&&r.lastRun.elapsed==20&&r.completedAt==20,"record values");check(r.times.size()==2&&r.times[0].elapsed==20&&r.times[1].elapsed==30,"times sorted");
 for(int i=0;i<30;++i)p.finish(thorny,true,{double(40+i),0,0},double(100+i));check(p.completed.find(thorny.id)->second.times.size()==20&&p.completed.find(thorny.id)->second.times.front().elapsed==20,"twenty fastest times kept");
 check(find("the-wrong-treasure")->tuning().treasure==TreasureRule{5,100,3}&&find("last-line-of-defense")->tuning().waves==WaveRule{3,2,300,500}&&find("the-blacksmiths-challenge")->tuning().stress==StressRule{9,.25,3.25}&&find("battle-of-the-bands")->tuning().volume==VolumeRule{10,3,1.45}&&find("lights-camera-action")->tuning().lights==LightsRule{8,3,1.35,1.5}&&!find("the-grand-finale")->tuning().blasts&&find("a-thorny-situation")->tuning().gloveInterval==.7,"Normal rule values (0.7.1, and the retuned three)");
 std::cout<<checks<<" challenge checks passed\n";}
