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
** A minimal <unistd.h> for the non-Emscripten WASM build.
*/
#ifndef WASM_LIBC_UNISTD_H
#define WASM_LIBC_UNISTD_H
#include <stddef.h>
int getentropy(void*, size_t);
int unlink(const char*);
#endif /* WASM_LIBC_UNISTD_H */
