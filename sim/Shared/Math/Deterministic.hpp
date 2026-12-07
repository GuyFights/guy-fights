#pragma once
// The math functions of the simulation (Session 123). The platform's own sin, cos, atan2, pow and so on differ in the last
// digits between Windows, Android and the web, which is enough for the same fight to end differently. Everything that decides
// a fight calls gf::dm instead: one copy of the functions (Shared/Math/musl), compiled without fused multiply-add and without
// fast math on every target. sqrt, abs, floor, ceil, round, min and max are exact everywhere and stay std::.
// Drawing and interface code keeps using std::. The test deterministic_math fails if simulation code calls the platform.
extern "C" {
double gfm_sin(double);double gfm_cos(double);double gfm_tan(double);double gfm_asin(double);double gfm_atan(double);
double gfm_atan2(double,double);double gfm_exp(double);double gfm_expm1(double);double gfm_log(double);double gfm_log2(double);
double gfm_pow(double,double);double gfm_hypot(double,double);double gfm_fmod(double,double);
}
namespace gf::dm {
inline double sin(double x){return gfm_sin(x);}
inline double cos(double x){return gfm_cos(x);}
inline double tan(double x){return gfm_tan(x);}
inline double asin(double x){return gfm_asin(x);}
inline double atan(double x){return gfm_atan(x);}
inline double atan2(double y,double x){return gfm_atan2(y,x);}
inline double exp(double x){return gfm_exp(x);}
inline double expm1(double x){return gfm_expm1(x);}
inline double log(double x){return gfm_log(x);}
inline double log2(double x){return gfm_log2(x);}
inline double pow(double x,double y){return gfm_pow(x,y);}
inline double hypot(double x,double y){return gfm_hypot(x,y);}
inline double fmod(double x,double y){return gfm_fmod(x,y);}
}
