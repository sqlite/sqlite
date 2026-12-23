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
** A minimal <string.h> for the non-Emscripten WASM build.
*/
#ifndef WASM_LIBC_STRING_H
#define WASM_LIBC_STRING_H
#include <stddef.h>
void *memcpy(void*, const void*, size_t);
void *memmove(void*, const void*, size_t);
void *memset(void*, int, size_t);
int memcmp(const void*, const void*, size_t);
void *memchr(const void*, int, size_t);
size_t strlen(const char*);
int strcmp(const char*, const char*);
int strncmp(const char*, const char*, size_t);
char *strchr(const char*, int);
char *strrchr(const char*, int);
size_t strspn(const char*, const char*);
size_t strcspn(const char*, const char*);
char *strstr(const char*, const char*);
char *strdup(const char*);
#endif /* WASM_LIBC_STRING_H */
