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
** This file is a minimal C runtime for building sqlite3.wasm without
** Emscripten.  It provides only what the library needs.  Functions
** which need the host (the time, entropy, and the transcendental math
** functions) are imported from the JS module "env", which the JS
** loader in api/loader-body.pp.js provides.
**
** The memory allocator is in wasm-alloc.c.  Test programs such as
** speedtest1, and the fiddle application, also need wasm-stdio.c.
**
** This file must be compiled with the bulk-memory feature enabled, so
** that memcpy(), memmove() and memset() become memory.copy and
** memory.fill instructions.
*/
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <sys/time.h>
#include <unistd.h>
#include <ctype.h>

#define WASM_IMPORT(NAME) \
  __attribute__((import_module("env"), import_name(#NAME)))

/* Host functions. */
WASM_IMPORT(wasm_now_ms)    double wasm_now_ms(void);
WASM_IMPORT(wasm_localtime) void wasm_localtime(double, struct tm*);
WASM_IMPORT(wasm_entropy)   int wasm_entropy(void*, size_t);
WASM_IMPORT(wasm_write)     void wasm_write(int, const void*, size_t);

/*
** The transcendental math functions forward to the JS Math object.
** They are defined here, rather than declared as imports in <math.h>,
** because the compiler may turn calls to them into library calls
** which lose any import attributes.
*/
#define MATH1(F) WASM_IMPORT(wasm_##F) double wasm_##F(double); \
  double F(double x){ return wasm_##F(x); }
#define MATH2(F) WASM_IMPORT(wasm_##F) double wasm_##F(double,double); \
  double F(double x, double y){ return wasm_##F(x, y); }
MATH1(acos)
MATH1(acosh)
MATH1(asin)
MATH1(asinh)
MATH1(atan)
MATH1(atanh)
MATH1(cos)
MATH1(cosh)
MATH1(exp)
MATH1(log)
MATH1(log10)
MATH1(log2)
MATH1(sin)
MATH1(sinh)
MATH1(tan)
MATH1(tanh)
MATH2(atan2)
MATH2(pow)
MATH2(fmod)
#undef MATH1
#undef MATH2

/* Math functions which map onto WASM instructions. */
double sqrt(double x){ return __builtin_sqrt(x); }
double fabs(double x){ return __builtin_fabs(x); }
double floor(double x){ return __builtin_floor(x); }
double ceil(double x){ return __builtin_ceil(x); }
double trunc(double x){ return __builtin_trunc(x); }

/* Memory functions. */
void *memcpy(void *pDest, const void *pSrc, size_t n){
  return __builtin_memmove(pDest, pSrc, n);
}
void *memmove(void *pDest, const void *pSrc, size_t n){
  return __builtin_memmove(pDest, pSrc, n);
}
void *memset(void *pDest, int c, size_t n){
  return __builtin_memset(pDest, c, n);
}
int memcmp(const void *pA, const void *pB, size_t n){
  const unsigned char *a = pA;
  const unsigned char *b = pB;
  for(; n>0; n--, a++, b++){
    if( *a!=*b ) return *a - *b;
  }
  return 0;
}
void *memchr(const void *p, int c, size_t n){
  const unsigned char *a = p;
  for(; n>0; n--, a++){
    if( *a==(unsigned char)c ) return (void*)a;
  }
  return 0;
}

/* String functions. */
size_t strlen(const char *z){
  const char *zEnd = z;
  while( *zEnd ) zEnd++;
  return (size_t)(zEnd - z);
}
int strcmp(const char *zA, const char *zB){
  while( *zA && *zA==*zB ){
    zA++;
    zB++;
  }
  return (unsigned char)*zA - (unsigned char)*zB;
}
int strncmp(const char *zA, const char *zB, size_t n){
  for(; n>0; n--, zA++, zB++){
    if( *zA!=*zB || *zA==0 ){
      return (unsigned char)*zA - (unsigned char)*zB;
    }
  }
  return 0;
}
char *strchr(const char *z, int c){
  for(;; z++){
    if( *z==(char)c ) return (char*)z;
    if( *z==0 ) return 0;
  }
}
char *strrchr(const char *z, int c){
  const char *zLast = 0;
  for(;; z++){
    if( *z==(char)c ) zLast = z;
    if( *z==0 ) return (char*)zLast;
  }
}
size_t strspn(const char *z, const char *zSet){
  size_t n = 0;
  while( z[n] && strchr(zSet, z[n]) ) n++;
  return n;
}
size_t strcspn(const char *z, const char *zSet){
  size_t n = 0;
  while( z[n] && !strchr(zSet, z[n]) ) n++;
  return n;
}
char *strstr(const char *z, const char *zFind){
  size_t n = strlen(zFind);
  for(; *z; z++){
    if( strncmp(z, zFind, n)==0 ) return (char*)z;
  }
  return n==0 ? (char*)z : 0;
}

char *strdup(const char *z){
  size_t n = strlen(z) + 1;
  char *zNew = malloc(n);
  if( zNew ) memcpy(zNew, z, n);
  return zNew;
}

/* Character classes, for the "C" locale only. */
int isdigit(int c){ return c>='0' && c<='9'; }
int isspace(int c){ return c==' ' || (c>='\t' && c<='\r'); }
int isalpha(int c){ return (c>='a' && c<='z') || (c>='A' && c<='Z'); }
int isalnum(int c){ return isalpha(c) || isdigit(c); }
int isprint(int c){ return c>=0x20 && c<0x7f; }
int tolower(int c){ return c>='A' && c<='Z' ? c + ('a'-'A') : c; }

/*
** Convert the leading part of z to a long long, as strtoll() does.
** On overflow the result saturates, but errno is not set.  A base
** of 0 accepts a "0x" or "0" prefix.
*/
long long strtoll(const char *z, char **pzEnd, int base){
  const char *zStart = z;
  unsigned long long v = 0;
  unsigned long long mx;
  int bNeg = 0;
  int bAny = 0;
  int bOver = 0;
  while( isspace(*z) ) z++;
  if( *z=='-' ){
    bNeg = 1;
    z++;
  }else if( *z=='+' ){
    z++;
  }
  if( (base==0 || base==16) && z[0]=='0' && (z[1]=='x' || z[1]=='X') ){
    z += 2;
    base = 16;
  }else if( base==0 ){
    base = z[0]=='0' ? 8 : 10;
  }
  mx = bNeg ? 0x8000000000000000ULL : 0x7fffffffffffffffULL;
  for(;; z++){
    int d;
    if( *z>='0' && *z<='9' ){
      d = *z - '0';
    }else if( *z>='a' && *z<='z' ){
      d = *z - 'a' + 10;
    }else if( *z>='A' && *z<='Z' ){
      d = *z - 'A' + 10;
    }else{
      break;
    }
    if( d>=base ) break;
    bAny = 1;
    if( v > (mx - (unsigned)d)/(unsigned)base ){
      bOver = 1;
    }else{
      v = v*base + d;
    }
  }
  if( pzEnd ) *pzEnd = (char*)(bAny ? z : zStart);
  if( bOver ) v = mx;
  return bNeg ? (long long)(0 - v) : (long long)v;
}
int atoi(const char *z){
  return (int)strtoll(z, 0, 10);
}
/*
** Unlike the standard strtol(), this truncates values which do not fit
** in a long, rather than saturating them.
*/
long strtol(const char *z, char **pzEnd, int base){
  return (long)strtoll(z, pzEnd, base);
}

/*
** qsort() is implemented as a heapsort, so it needs neither recursion
** nor extra memory.  Only FTS3/4 uses it.
*/
static void qsortSwap(char *a, char *b, size_t sz){
  for(; sz>0; sz--, a++, b++){
    char t = *a;
    *a = *b;
    *b = t;
  }
}
void qsort(
  void *p,                                  /* Array to sort */
  size_t n,                                 /* Number of elements in p */
  size_t sz,                                /* Size of each element */
  int (*xCmp)(const void*, const void*)     /* Comparison function */
){
  char *a = (char*)p;
  size_t iStart = n/2;    /* Elements before this are not yet in the heap */
  size_t iEnd = n;        /* Elements at or after this are fully sorted */
  while( iEnd>1 ){
    size_t i, iChild;
    if( iStart>0 ){
      iStart--;
    }else{
      iEnd--;
      qsortSwap(a, &a[iEnd*sz], sz);
    }
    /* Move element iStart down to its proper place in the heap. */
    for(i=iStart; (iChild = i*2 + 1)<iEnd; i=iChild){
      if( iChild+1<iEnd && xCmp(&a[iChild*sz], &a[(iChild+1)*sz])<0 ){
        iChild++;
      }
      if( xCmp(&a[i*sz], &a[iChild*sz])>=0 ) break;
      qsortSwap(&a[i*sz], &a[iChild*sz], sz);
    }
  }
}

/* Time. */
time_t time(time_t *pT){
  time_t t = (time_t)(wasm_now_ms() / 1000.0);
  if( pT ) *pT = t;
  return t;
}
int gettimeofday(struct timeval *pTv, void *pTz){
  double ms = wasm_now_ms();
  (void)pTz;
  pTv->tv_sec = (time_t)(ms / 1000.0);
  pTv->tv_usec = (long)((ms - (double)pTv->tv_sec*1000.0) * 1000.0);
  return 0;
}
struct tm *localtime(const time_t *pT){
  static struct tm sTm;
  wasm_localtime((double)*pT, &sTm);
  return &sTm;
}

/* Entropy. */
int getentropy(void *p, size_t n){
  return wasm_entropy(p, n);
}

/*
** Return the low 128 bits of a*b.  Clang generates calls to this
** function, which normally lives in its compiler-rt library, for
** 128-bit multiplication.  It does so even for code which does not use
** 128-bit types if the optimizer recognizes that code as the long form
** of such a multiplication, as in sqlite3Multiply128().
**
** The body of this function is also such a long form, so it must not be
** optimized.  Otherwise the compiler may replace it with a call to
** itself.
*/
__attribute__((optnone))
__int128 __multi3(__int128 a, __int128 b){
  typedef unsigned long long u64;
  u64 aLo = (u64)a;
  u64 bLo = (u64)b;
  u64 a0 = aLo & 0xffffffff;
  u64 a1 = aLo >> 32;
  u64 b0 = bLo & 0xffffffff;
  u64 b1 = bLo >> 32;
  u64 a0b0 = a0 * b0;
  u64 a0b1 = a0 * b1;
  u64 a1b0 = a1 * b0;
  u64 t = (a0b0 >> 32) + (a0b1 & 0xffffffff) + (a1b0 & 0xffffffff);
  u64 lo = (a0b0 & 0xffffffff) | (t << 32);
  u64 hi = a1*b1 + (a0b1 >> 32) + (a1b0 >> 32) + (t >> 32);
  hi += aLo*(u64)(b >> 64) + (u64)(a >> 64)*bLo;
  return (__int128)(((unsigned __int128)hi << 64) | lo);
}

/* There is nothing to clean up, so abort() just traps. */
void abort(void){
  __builtin_trap();
}

/*
** Called by assert() from <assert.h> when an assertion fails.  Write
** a message to stderr and trap.
*/
void wasm_assert_fail(const char *zExpr, const char *zFile, int iLine){
  char zLine[24];
  int i = sizeof(zLine);
  zLine[--i] = '\n';
  do{
    zLine[--i] = '0' + iLine%10;
    iLine /= 10;
  }while( iLine>0 && i>0 );
  wasm_write(2, "Assertion failed: ", 18);
  wasm_write(2, zExpr, strlen(zExpr));
  wasm_write(2, " at ", 4);
  wasm_write(2, zFile, strlen(zFile));
  wasm_write(2, ":", 1);
  wasm_write(2, &zLine[i], sizeof(zLine) - i);
  __builtin_trap();
}
