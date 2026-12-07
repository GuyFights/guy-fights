#pragma once
#include "Gameplay/Simulation.hpp"
#include "Challenges/Challenges.hpp"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
// The words about a Challenge that depend on its numbers: what a tier changes (always read from the data, so the menu cannot go
// out of date) and the progress line of the fight's objective strip. English only.
namespace gf::challenge {
inline const char* ratingName(int rating){constexpr const char* names[]={"Gentle","Moderate","Tough","Very tough","Brutal"};return names[std::clamp(rating,1,5)-1];}
inline std::string plainNumber(double v){char out[32];if(std::abs(v-std::round(v))<1e-6)std::snprintf(out,sizeof out,"%lld",static_cast<long long>(std::llround(v)));else std::snprintf(out,sizeof out,"%.2f",v);std::string s=out;if(s.find('.')!=std::string::npos){while(s.back()=='0')s.pop_back();if(s.back()=='.')s.pop_back();}return s;}
inline std::string percentOf(double v){return plainNumber(std::round(v*100))+"%";}
// One line for each number that differs from Normal on this tier, with Normal's value in brackets.
inline std::vector<std::string> tierLines(const Definition& d,Tier tier){
 const Tuning &t=d.tuning(tier),&n=d.tuning();std::vector<std::string> out;
 const auto line=[&](const std::string& what,double now,double normal,const std::string& unit=""){if(std::abs(now-normal)>1e-9)out.push_back(what+": "+plainNumber(now)+unit+" (Normal "+plainNumber(normal)+unit+")");};
 const auto share=[&](const std::string& what,double now,double normal){if(std::abs(now-normal)>1e-9)out.push_back(what+": "+percentOf(now)+" (Normal "+percentOf(normal)+")");};
 const double heroHp=memberDefaults(d.left,false).hp;
 line("Your HP",t.heroHp.value_or(heroHp),n.heroHp.value_or(heroHp));
 if(t.heroDamage||n.heroDamage){const double base=memberDefaults(d.left,false).damage;line("Your attack damage",t.heroDamage.value_or(base),n.heroDamage.value_or(base));}
 share("All damage you deal",t.heroPower,n.heroPower);
 if(d.right){const double foeHp=memberDefaults(*d.right,false).hp;line("Opponent HP",t.foeHp.value_or(foeHp),n.foeHp.value_or(foeHp));}
 line("Opponent size",t.foeSize,n.foeSize,"%");share(t.waves?"Henchman damage":"Opponent damage",t.foePower,n.foePower);share(t.waves?"Henchman speed":"Opponent speed",t.foeSpeed,n.foeSpeed);
 if(t.foeAi!=n.foeAi){constexpr const char* names[]={"","Easy","Medium","Hard","Expert"};const auto word=[&](int level){return level<=0?std::string("moves without aiming for you"):"thinks like "+std::string(level==1||level==4?"an ":"a ")+names[level]+" Computer";};out.push_back("The opponent "+word(t.foeAi)+" (on Normal it "+word(n.foeAi)+")");}
 line("Time limit",t.limit,n.limit," s");share("Time between your punches",t.gloveInterval,n.gloveInterval);
 if(t.waves&&n.waves){line("Groups",t.waves->groups,n.waves->groups);line("Henchmen in a group",t.waves->size,n.waves->size);line("Henchman HP",t.waves->hp,n.waves->hp);line("Henchman contact damage",t.waves->damage,n.waves->damage);}
 if(t.treasure&&n.treasure){line("Treasures",t.treasure->claims,n.treasure->claims);line("HP from each treasure",t.treasure->heal,n.treasure->heal);line("Wait for the next treasure",t.treasure->respawn,n.treasure->respawn," s");}
 if(t.blasts&&n.blasts){line("A firework every",t.blasts->interval,n.blasts->interval," s");line("Warning",t.blasts->warning,n.blasts->warning," s");line("Firework damage",t.blasts->damage,n.blasts->damage);}
 if(t.stress&&n.stress){line("Strikes grow every",t.stress->interval,n.stress->interval," s");share("Growth each time",t.stress->step,n.stress->step);share("Strongest strike",t.stress->max,n.stress->max);}
 if(t.volume&&n.volume){line("Volume War every",t.volume->interval,n.volume->interval," s");line("It lasts",t.volume->duration,n.volume->duration," s");share("Damage during it",t.volume->multiplier,n.volume->multiplier);}
 if(t.lights&&n.lights){line("Stage lights every",t.lights->interval,n.lights->interval," s");line("They stay on",t.lights->duration,n.lights->duration," s");share("Camera vision in the lights",t.lights->cone,n.lights->cone);share("Note speed in the lights",t.lights->noteSpeed,n.lights->noteSpeed);}
 return out;}
// The time limit of a tier, as a line of the Challenge card (empty where there is none).
inline std::string limitLine(const Definition& d,Tier tier){const double limit=d.tuning(tier).limit;return limit>0?"Time limit: "+plainNumber(limit)+" seconds.":std::string();}
// What the assist gives, in words.
inline std::string assistText(const Definition& d,Tier tier){return std::string("+")+percentOf(assistHealth-1)+" HP"+(d.tuning(tier).limit>0?", +"+percentOf(assistTime-1)+" time":"");}
inline std::string clockText(double seconds){const int whole=std::max(0,int(std::ceil(seconds-1e-9)));char out[24];std::snprintf(out,sizeof out,"%d:%02d",whole/60,whole%60);return out;}
// Live progress towards the goal, then the time (left where there is a limit, else spent).
inline std::string progressLine(const Simulation& w){
 if(!w.challenge)return {};const Live& c=*w.challenge;const Tuning& t=c.tuning();std::string out;
 const auto add=[&](const std::string& s){if(!out.empty())out+="   |   ";out+=s;};
 if(t.waves){int left=0;for(const auto& f:w.fighters)if(f.team==1&&f.rosterSlot>=0&&f.hp>0)++left;add("Wave "+std::to_string(c.wave+1)+"/"+std::to_string(t.waves->groups));add(std::to_string(left)+" Henchmen left");}
 else for(const auto& f:w.fighters)if(f.team==1&&f.rosterSlot>=0){add("Opponent HP "+plainNumber(std::ceil(std::max(0.0,f.hp)))+"/"+plainNumber(f.maxHp));break;}
 if(t.treasure)add("Treasure "+std::to_string(c.claims)+"/"+std::to_string(t.treasure->claims));
 if(t.blasts)add("Next firework "+std::to_string(std::max(0,int(std::ceil(c.nextBlast-c.time))))+" s");
 const auto pulseText=[&](double interval,double duration,const std::string& on,const std::string& soon){const bool active=pulse(c.time,interval,duration);const double wait=c.time<interval?interval-c.time:interval-std::fmod(c.time,interval);add(active?on:soon+" in "+std::to_string(int(std::ceil(wait)))+" s");};
 if(t.volume)pulseText(t.volume->interval,t.volume->duration,"LOUD: +"+percentOf(t.volume->multiplier-1),"Loud");
 if(t.lights)pulseText(t.lights->interval,t.lights->duration,"Lights ON","Lights");
 if(t.stress)add("Strikes "+percentOf(stress(c.time,*t.stress)));
 double limit=w.teamMatch()&&w.teamMatch()->timer.enabled?w.teamMatch()->timer.duration:0;
 add(limit>0?"Time left "+clockText(limit-c.stats.elapsed):"Time "+clockText(std::floor(c.stats.elapsed)));
 return out;}
}
