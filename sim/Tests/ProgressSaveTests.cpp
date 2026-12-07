#include "Saves/ProgressSave.hpp"
#include <iostream>
#include <stdexcept>
// Progress saves (progress-save.js): validation limits and the web fields this build reads.
using namespace gf;
int main(){int checks=0;auto check=[&](bool ok,const std::string& message){++checks;if(!ok)throw std::runtime_error(message);};
 auto rejects=[&](const std::string& text,const std::string& needle,const std::string& message){try{saves::validate(text);}catch(const std::exception& e){check(std::string(e.what()).find(needle)!=std::string::npos,message+" (got: "+e.what()+")");return;}check(false,message+" (accepted)");};
 try{
 const std::string web=R"({"format":"guy-fights.progress-save","formatVersion":1,"gameVersion":"0.7.1","exportedAt":1700000000000,"settings":{"schema":1,"version":"0.7.1","build":701,"savedAt":1700000000000,
  "fields":{"themeInput":"simple-dark","graphicsParticles":false,"fpsInput":"144","unknownFutureThing":"x"},"matchSpeed":2.5,"delta":{"egg":true,"guys":true},
  "challenges":{"completed":{"first-win":{"completedAt":1700000000001,"wins":3,"lastRun":{"elapsed":42.5,"damageTaken":100,"damageDealt":900},"bestTime":40,"times":[{"elapsed":40,"completedAt":1699999999999}]},"":{"completedAt":1,"wins":1},"bad":{"completedAt":-5}}}}})";
 auto data=saves::read(saves::validate(web));
 check(data.fields.at("themeInput")=="simple-dark"&&data.fields.at("graphicsParticles")=="false"&&data.fields.at("fpsInput")=="144"&&data.fields.size()==4,"web fields are read");
 check(data.matchSpeed==2.5&&data.packGuys==true&&data.gameBuild==701&&data.gameVersion=="0.7.1","other web values are read");
 check(data.challenges.completed.size()==1&&data.challenges.completed.at("first-win").wins==3&&data.challenges.completed.at("first-win").bestTime==40&&data.challenges.completed.at("first-win").hasLastRun,"Challenge records are read and bad ones dropped");
 {gf::stats::Stats st;st.started=7;st.fights=5;st.simulations=2;st.finished=6;st.won=3;st.lost=2;st.drawn=0;st.bestStreak=2;st.seconds=321.5;st.longest=99;st.since=1700000000000;st.guys["Boxing Guy"]=4;data.stats=st;}
 const auto again=saves::read(saves::validate(saves::write(data,1700000000002,"1.0.0-native")));check(again.stats&&*again.stats==*data.stats,"the play stats travel in the progress save, so they follow the account");check(again.fields==data.fields&&again.challenges.completed.at("first-win").wins==3&&again.matchSpeed==2.5&&again.packGuys==true,"a written save reads back identically");
 rejects("not json","Unsupported","not JSON");rejects("[]","Unsupported","an array");rejects(R"({"format":"x","formatVersion":1,"settings":{"schema":1}})","Unsupported","wrong format");
 rejects(R"({"format":"guy-fights.progress-save","formatVersion":2,"settings":{"schema":1}})","Unsupported","wrong version");rejects(R"({"format":"guy-fights.progress-save","formatVersion":1,"settings":{"schema":2}})","Unsupported","wrong schema");
 rejects(R"({"format":"guy-fights.progress-save","formatVersion":1})","Unsupported","no settings");
 rejects(R"({"format":"guy-fights.progress-save","formatVersion":1,"settings":{"schema":1,"x":{"__proto__":1}}})","Unsafe","proto key");
 rejects(R"({"format":"guy-fights.progress-save","formatVersion":1,"settings":{"schema":1,"x":{"constructor":1}}})","Unsafe","constructor key");
 {std::string deep="1";for(int i=0;i<40;++i)deep="["+deep+"]";rejects(R"({"format":"guy-fights.progress-save","formatVersion":1,"settings":{"schema":1,"x":)"+deep+"}}","too complex","depth limit");}
 {std::string many="[";for(int i=0;i<121000;++i)many+=(i?",0":"0");many+="]";rejects(R"({"format":"guy-fights.progress-save","formatVersion":1,"settings":{"schema":1,"x":)"+many+"}}","too complex","entry limit");}
 rejects(std::string(2097153,' '),"2 MiB","size limit");
 rejects(R"({"format":"guy-fights.progress-save","formatVersion":1,"settings":{"schema":1,"x":1e999}})","Unsupported","non-finite numbers");
 std::cout<<checks<<" progress save checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<'\n';return 1;}}
