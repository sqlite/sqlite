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
** A minimal <stdio.h> for the non-Emscripten WASM build, implemented
** by wasm-stdio.c.  The library uses these only when built with
** SQLITE_DEBUG.  Test programs such as speedtest1 also use them.
*/
#ifndef WASM_LIBC_STDIO_H
#define WASM_LIBC_STDIO_H
#include <stddef.h>
#include <stdarg.h>
typedef struct FILE FILE;
extern FILE *stderr;
extern FILE *stdout;
int fprintf(FILE*, const char*, ...);
int printf(const char*, ...);
int vfprintf(FILE*, const char*, va_list);
size_t fwrite(const void*, size_t, size_t, FILE*);
int fflush(FILE*);
int fputs(const char*, FILE*);
int fputc(int, FILE*);
int puts(const char*);
int putchar(int);
FILE *fopen(const char*, const char*);
int fclose(FILE*);
#endif /* WASM_LIBC_STDIO_H */
