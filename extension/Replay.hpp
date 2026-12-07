// The replay (input log) format "GFRP" version 2. The C++/SDL3 game has no replay format of its own, so this one is new.
// Little endian; doubles are stored bit for bit.
//   char[4] "GFRP", u32 2, u32 length, scenario text (see Scenario.hpp), u64 state hash before the first tick, u32 tick count,
//   then for every tick: u8 changed; if changed 1: u8 n, then 1 + n inputs (the shared input, then one per fighter id for fights
//   with independent players), each f64 move.x, move.y, aim.x, aim.y, u16 buttons; always last: u64 state hash after the tick.
// buttons: bit 0 attack, 1 secondary, 2 tertiary, 3 aimed, 4..8 the five Guitar Guy lanes.
#pragma once
#include "Gameplay/Simulation.hpp"
#include <cstdint>
#include <cstring>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
namespace gfreplay {
struct Inputs {gf::InputFrame shared;std::vector<gf::InputFrame> players;};
struct Tick {bool changed{};Inputs inputs;std::uint64_t hash{};};
struct Replay {std::string scenario;std::uint64_t firstHash{};std::vector<Tick> ticks;};
inline std::uint16_t buttons(const gf::InputFrame& f){std::uint16_t b=std::uint16_t(f.attack)|std::uint16_t(f.secondary<<1)|std::uint16_t(f.tertiary<<2)|std::uint16_t(f.aimed<<3);for(int i=0;i<5;++i)b|=std::uint16_t(f.lanes[std::size_t(i)]<<(4+i));return b;}
inline gf::InputFrame frame(double mx,double my,double ax,double ay,int b){gf::InputFrame f;f.movement={mx,my};f.aim={ax,ay};f.attack=b&1;f.secondary=b&2;f.tertiary=b&4;f.aimed=b&8;for(int i=0;i<5;++i)f.lanes[std::size_t(i)]=b&(16<<i);return f;}
template<class T> void put(std::ostream& out,T v){out.write(reinterpret_cast<const char*>(&v),sizeof v);}
template<class T> T get(std::istream& in){T v{};if(!in.read(reinterpret_cast<char*>(&v),sizeof v))throw std::runtime_error("replay is cut short");return v;}
inline void putInput(std::ostream& out,const gf::InputFrame& f){put(out,f.movement.x);put(out,f.movement.y);put(out,f.aim.x);put(out,f.aim.y);put(out,buttons(f));}
inline gf::InputFrame getInput(std::istream& in){const double a=get<double>(in),b=get<double>(in),c=get<double>(in),d=get<double>(in);return frame(a,b,c,d,get<std::uint16_t>(in));}
inline void save(std::ostream& out,const Replay& r){
 out.write("GFRP",4);put<std::uint32_t>(out,2);put<std::uint32_t>(out,std::uint32_t(r.scenario.size()));out.write(r.scenario.data(),std::streamsize(r.scenario.size()));put(out,r.firstHash);put<std::uint32_t>(out,std::uint32_t(r.ticks.size()));
 for(const auto& t:r.ticks){put<std::uint8_t>(out,t.changed);if(t.changed){put<std::uint8_t>(out,std::uint8_t(t.inputs.players.size()));putInput(out,t.inputs.shared);for(const auto& p:t.inputs.players)putInput(out,p);}put(out,t.hash);}}
inline Replay load(std::istream& in){
 char magic[4]{};if(!in.read(magic,4)||std::memcmp(magic,"GFRP",4)!=0||get<std::uint32_t>(in)!=2)throw std::runtime_error("not a version 2 replay");
 Replay r;const auto length=get<std::uint32_t>(in);if(length>4096)throw std::runtime_error("replay scenario is too long");r.scenario.resize(length);if(!in.read(r.scenario.data(),std::streamsize(length)))throw std::runtime_error("replay is cut short");
 r.firstHash=get<std::uint64_t>(in);const auto count=get<std::uint32_t>(in);if(count>2000000)throw std::runtime_error("replay is too long");r.ticks.resize(count);
 for(auto& t:r.ticks){t.changed=get<std::uint8_t>(in)!=0;if(t.changed){const int n=get<std::uint8_t>(in);t.inputs.shared=getInput(in);for(int i=0;i<n;++i)t.inputs.players.push_back(getInput(in));}t.hash=get<std::uint64_t>(in);}
 return r;}
}
