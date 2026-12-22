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
** A minimal <sys/time.h> for the non-Emscripten WASM build.
*/
#ifndef WASM_LIBC_SYS_TIME_H
#define WASM_LIBC_SYS_TIME_H
#include <time.h>
struct timeval {
  time_t tv_sec;
  long tv_usec;
};
int gettimeofday(struct timeval*, void*);
#endif /* WASM_LIBC_SYS_TIME_H */
