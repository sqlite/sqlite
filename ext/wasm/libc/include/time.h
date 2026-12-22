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
** A minimal <time.h> for the non-Emscripten WASM build.
*/
#ifndef WASM_LIBC_TIME_H
#define WASM_LIBC_TIME_H
typedef long long time_t;
struct tm {
  int tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year;
  int tm_wday, tm_yday, tm_isdst;
};
struct tm *localtime(const time_t*);
time_t time(time_t*);
#endif /* WASM_LIBC_TIME_H */
