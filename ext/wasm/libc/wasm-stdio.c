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
** This file implements the parts of <stdio.h>, plus exit(), which test
** programs such as speedtest1, and the fiddle application, need in the
** non-Emscripten WASM build.
** The library uses them only when built with SQLITE_DEBUG.
**
** Only stdout and stderr exist.  Output goes to the JS function
** wasm_write(fd,p,n), which buffers it and emits complete lines via
** Module.print() and Module.printErr().  A call with n==0 asks it to
** emit any partial line.  There is no filesystem, so fopen() always
** fails.  Formatting is done by sqlite3_vmprintf(), so only its
** conversions are supported.
**
** This file must be compiled with -fno-builtin.  Without that, the
** compiler may turn the fwrite() call in fputc() into a call to
** fputc(), resulting in an infinite loop.
*/
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include "sqlite3.h" /* see vmprintf() */

#define WASM_IMPORT(NAME) \
  __attribute__((import_module("env"), import_name(#NAME)))
WASM_IMPORT(wasm_write) void wasm_write(int, const void*, size_t);
WASM_IMPORT(wasm_exit)  void wasm_exit(int);

struct FILE {
  int fd;            /* 1 for stdout or 2 for stderr */
};
static FILE sStdout = {1};
static FILE sStderr = {2};
FILE *stdout = &sStdout;
FILE *stderr = &sStderr;

size_t fwrite(const void *p, size_t sz, size_t n, FILE *pFile){
  if( pFile && sz*n>0 ) wasm_write(pFile->fd, p, sz*n);
  return n;
}

/*
** The compiler may turn calls to printf() and fprintf() into calls
** to the following four functions.
*/
int fputs(const char *z, FILE *pFile){
  fwrite(z, 1, strlen(z), pFile);
  return 0;
}
int fputc(int c, FILE *pFile){
  unsigned char x = (unsigned char)c;
  fwrite(&x, 1, 1, pFile);
  return x;
}
int puts(const char *z){
  fputs(z, stdout);
  fputc('\n', stdout);
  return 0;
}
int putchar(int c){
  return fputc(c, stdout);
}

/*
** Beware: NOT libc-conformant. Supports only sqlite3's various
** formatting options and PRIi64 and friend are (often) not correct
** for sqlite.
*/
int vfprintf(FILE *pFile, const char *zFmt, va_list ap){
  char *z = sqlite3_vmprintf(zFmt, ap);
  int n;
  if( z==0 ) return -1;
  n = (int)strlen(z);
  fwrite(z, 1, (size_t)n, pFile);
  sqlite3_free(z);
  return n;
}
int fprintf(FILE *pFile, const char *zFmt, ...){
  va_list ap;
  int rc;
  va_start(ap, zFmt);
  rc = vfprintf(pFile, zFmt, ap);
  va_end(ap);
  return rc;
}
int printf(const char *zFmt, ...){
  va_list ap;
  int rc;
  va_start(ap, zFmt);
  rc = vfprintf(stdout, zFmt, ap);
  va_end(ap);
  return rc;
}

int fflush(FILE *pFile){
  if( pFile ){
    wasm_write(pFile->fd, 0, 0);
  }else{
    wasm_write(1, 0, 0);
    wasm_write(2, 0, 0);
  }
  return 0;
}
FILE *fopen(const char *zName, const char *zMode){
  (void)zName;
  (void)zMode;
  return 0;
}
int fclose(FILE *pFile){
  (void)pFile;
  return 0;
}

/*
** There is no input, so the functions which read or seek always report
** EOF or an error.
*/
FILE *stdin = 0;
size_t fread(void *p, size_t sz, size_t n, FILE *pFile){
  (void)p;
  (void)sz;
  (void)n;
  (void)pFile;
  return 0;
}
char *fgets(char *z, int n, FILE *pFile){
  (void)z;
  (void)n;
  (void)pFile;
  return 0;
}
int fgetc(FILE *pFile){
  (void)pFile;
  return EOF;
}
int fseek(FILE *pFile, long iOfst, int eWhence){
  (void)pFile;
  (void)iOfst;
  (void)eWhence;
  return -1;
}
long ftell(FILE *pFile){
  (void)pFile;
  return -1;
}
void rewind(FILE *pFile){
  (void)pFile;
}
int unlink(const char *zName){
  (void)zName;
  return -1;
}

void exit(int rc){
  fflush(0);
  wasm_exit(rc);
  __builtin_trap();
}
