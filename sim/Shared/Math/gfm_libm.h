/* What the bundled math sources (musl, see musl/COPYRIGHT) need from musl's internal libm.h, written so that every compiler
   and processor does the same arithmetic: no fused multiply-add, no platform intrinsics, round-to-nearest. Compiled as C. */
#ifndef GFM_LIBM_H
#define GFM_LIBM_H
#include <stdint.h>
#include <float.h>
#include <math.h>
#if defined(__FAST_MATH__)
#error The simulation's math must not be compiled with fast math.
#endif
#if defined(FLT_EVAL_METHOD) && FLT_EVAL_METHOD != 0
#error The simulation's math needs double arithmetic evaluated as double.
#endif
#if defined(__clang__)
#pragma STDC FP_CONTRACT OFF
#elif defined(_MSC_VER)
#pragma fp_contract(off)
#pragma warning(disable : 4018 4101 4116 4146 4244 4305 4389 4701 4703 4723 4756)
#endif
#define hidden
#define WANT_ROUNDING 1
#define WANT_SNAN 0
#define issignaling_inline(x) 0
#define TOINT_INTRINSICS 0
#define predict_true(x) (x)
#define predict_false(x) (x)
static inline double eval_as_double(double x) { double y = x; return y; }
static inline double fp_barrier(double x) { volatile double y = x; return y; }
static inline void fp_force_eval(double x) { volatile double y; y = x; (void)y; }
#define FORCE_EVAL(x) fp_force_eval((double)(x))
#define asuint64(f) ((union{double _f; uint64_t _i;}){f})._i
#define asdouble(i) ((union{uint64_t _i; double _f;}){i})._f
#define EXTRACT_WORDS(hi,lo,d) do { uint64_t u_ = asuint64(d); (hi) = u_ >> 32; (lo) = (uint32_t)u_; } while (0)
#define GET_HIGH_WORD(hi,d) do { (hi) = asuint64(d) >> 32; } while (0)
#define GET_LOW_WORD(lo,d) do { (lo) = (uint32_t)asuint64(d); } while (0)
#define INSERT_WORDS(d,hi,lo) do { (d) = asdouble(((uint64_t)(hi) << 32) | (uint32_t)(lo)); } while (0)
#define SET_HIGH_WORD(d,hi) INSERT_WORDS(d, hi, (uint32_t)asuint64(d))
#define SET_LOW_WORD(d,lo) INSERT_WORDS(d, asuint64(d) >> 32, lo)
double gfm_sin(double); double gfm_cos(double); double gfm_tan(double); double gfm_asin(double); double gfm_atan(double);
double gfm_atan2(double, double); double gfm_exp(double); double gfm_expm1(double); double gfm_log(double); double gfm_log2(double);
double gfm_pow(double, double); double gfm_hypot(double, double); double gfm_fmod(double, double); double gfm_scalbn(double, int);
int gfm_i_rem_pio2_large(double*, double*, int, int, int);
int gfm_i_rem_pio2(double, double*);
double gfm_i_sin(double, double, int); double gfm_i_cos(double, double); double gfm_i_tan(double, double, int);
double gfm_i_math_xflow(uint32_t, double); double gfm_i_math_uflow(uint32_t); double gfm_i_math_oflow(uint32_t);
double gfm_i_math_divzero(uint32_t); double gfm_i_math_invalid(double);
#endif
