// Proof that the simulation has not changed (Session 119): plays many fights with fixed seeds and prints one hash per group and one for
// everything. Two builds with the same rules print the same lines. Usage: guy_hash_sweep [report.txt]
#include "Gameplay/Simulation.hpp"
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
using namespace gf;
namespace {
std::uint64_t mix(std::uint64_t h,std::uint64_t v){return (h^v)*1099511628211ull;}
std::uint64_t play(const std::vector<Guy>& guys,std::uint64_t seed,bool balanced,Mode mode,double seconds){
 Simulation w;w.packUnlocked=true;w.cactusUnlocked=true;w.balanced=balanced;w.mode=mode;w.setup=guys;w.setupSpeeds.clear();w.reset(seed);w.start();
 std::uint64_t h=1469598103934665603ull;constexpr double step=1.0/120;const int ticks=int(seconds*120);
 for(int t=0;t<ticks;++t){InputFrame in{};w.tick(step,in);if(t%120==0)h=mix(h,w.stateHash());w.soundEvents.clear();}
 return mix(h,w.stateHash());}
}
int main(int argc,char** argv){
 std::vector<int> pool;for(std::size_t i=0;i<roster.size();++i)if(roster[i].available&&!roster[i].summon)pool.push_back(int(i));
 std::ostringstream out;std::uint64_t all=1469598103934665603ull;const int n=int(pool.size());
 for(int balanced=0;balanced<2;++balanced)for(int i=0;i<n;++i){
  std::uint64_t group=1469598103934665603ull;
  for(int k:{1,7,19})group=mix(group,play({Guy(pool[i]),Guy(pool[(i+k)%n])},std::uint64_t(1000+i*31+k),balanced!=0,Mode::Simulation,45));
  std::vector<Guy> eight;for(int k=0;k<8;++k)eight.push_back(Guy(pool[(i+k*5)%n]));group=mix(group,play(eight,std::uint64_t(5000+i),balanced!=0,Mode::Simulation,30));
  group=mix(group,play({Guy(pool[i]),Guy(pool[(i+3)%n])},std::uint64_t(9000+i),balanced!=0,Mode::Game,20));
  out<<(balanced?"balanced ":"classic  ")<<roster[std::size_t(pool[i])].name<<" "<<group<<"\n";all=mix(all,group);}
 out<<"all "<<all<<"\n";
 if(argc>1){std::ofstream file(argv[1],std::ios::binary);file<<out.str();}
 std::cout<<"fights "<<n*2*5<<" guys "<<n<<" hash "<<all<<"\n";return 0;}
