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
** SQLITE_DEBUG.  Test programs such as speedtest1, and fiddle, also use
** them.
*/
#ifndef WASM_LIBC_STDIO_H
#define WASM_LIBC_STDIO_H
#include <stddef.h>
#include <stdarg.h>
#define EOF (-1)
#define SEEK_SET 0
#define SEEK_END 2
#define FILENAME_MAX 512
typedef struct FILE FILE;
extern FILE *stdin;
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
size_t fread(void*, size_t, size_t, FILE*);
char *fgets(char*, int, FILE*);
int fgetc(FILE*);
int fseek(FILE*, long, int);
long ftell(FILE*);
void rewind(FILE*);
#endif /* WASM_LIBC_STDIO_H */
