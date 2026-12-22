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
** A minimal <stdlib.h> for the non-Emscripten WASM build.
*/
#ifndef WASM_LIBC_STDLIB_H
#define WASM_LIBC_STDLIB_H
#include <stddef.h>
void *malloc(size_t);
void free(void*);
void *realloc(void*, size_t);
void *calloc(size_t, size_t);
long long strtoll(const char*, char**, int);
int atoi(const char*);
void abort(void) __attribute__((noreturn));
void exit(int) __attribute__((noreturn));
#endif /* WASM_LIBC_STDLIB_H */
