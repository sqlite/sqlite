/*
** 2026-12-15
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**    May you do good and not evil.
**    May you find forgiveness for yourself and forgive others.
**    May you share freely, never taking more than you give.
**
*************************************************************************
**
** A minimal <math.h> for the non-Emscripten WASM build.
*/
#ifndef WASM_LIBC_MATH_H
#define WASM_LIBC_MATH_H
#define INFINITY   __builtin_inff()
#define NAN        __builtin_nanf("")
#define HUGE_VAL   __builtin_huge_val()
#define signbit(X) __builtin_signbit(X)
#define isnan(X)   __builtin_isnan(X)
#define isinf(X)   __builtin_isinf(X)
double sqrt(double);
double fabs(double);
double floor(double);
double ceil(double);
double trunc(double);
double fmod(double,double);
double acos(double);
double acosh(double);
double asin(double);
double asinh(double);
double atan(double);
double atan2(double,double);
double atanh(double);
double cos(double);
double cosh(double);
double exp(double);
double log(double);
double log10(double);
double log2(double);
double pow(double,double);
double sin(double);
double sinh(double);
double tan(double);
double tanh(double);
#endif /* WASM_LIBC_MATH_H */
