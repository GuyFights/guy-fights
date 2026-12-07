#pragma once
#include <cmath>
#include <string>
// 0.7.1 formatTime(): fractions show under one minute (or always), minutes only when enabled and at least 60 s remain.
namespace gf {
struct TimerAppearance {bool showMilliseconds{true},alwaysMilliseconds{},showMinutes{},millisecondsDot{true};};
inline std::string formatTimer(double seconds,const TimerAppearance& a){
 const double remaining=std::isfinite(seconds)?std::max(0.0,seconds):0;const bool fractions=a.showMilliseconds&&(a.alwaysMilliseconds||remaining<60);
 const long long hundredths=std::max(0LL,static_cast<long long>(std::ceil(remaining*100-0.000000001)));const long long whole=fractions?hundredths/100:static_cast<long long>(std::ceil(remaining));
 const bool minutes=a.showMinutes&&remaining>=60;auto two=[](long long v){std::string s=std::to_string(v);return s.size()<2?"0"+s:s;};
 std::string text=minutes?std::to_string(whole/60)+":"+two(whole%60):two(whole);if(fractions)text+=(a.millisecondsDot?".":":")+two(hundredths%100);return text;}
}
