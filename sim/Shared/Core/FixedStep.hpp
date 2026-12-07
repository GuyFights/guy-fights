#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace gf {
class FixedStep {
 double accumulator_{};
 public: static constexpr double step=1.0/120.0;
 template<class F> int advance(double elapsed,F tick){
  if(!std::isfinite(elapsed)||elapsed<0)return 0;
  accumulator_+=std::min(elapsed,0.25);int count=0;
  while(accumulator_+1e-12>=step){tick(step);accumulator_-=step;++count;}
  return count;
 }
 double alpha()const{return std::clamp(accumulator_/step,0.0,1.0);}
 void reset(){accumulator_=0;}
};
class Random {
 std::uint64_t state_;
 public:explicit Random(std::uint64_t seed):state_(seed?seed:1){}
 std::uint32_t next(){state_=state_*6364136223846793005ULL+1442695040888963407ULL;return static_cast<std::uint32_t>(state_>>32);}
 std::uint64_t state()const{return state_;}
 double unit(){return next()/4294967296.0;}
};
}
