/*
** 2026-12-16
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
** This file tests wasm-alloc.c in native, as opposed to WASM, builds.
** It is compiled in one of two ways, both of which are normally done
** by test-alloc.sh:
**
** 1) With -DTEST_ALLOC_MAIN, it is a standalone program which makes
**    random calls into the allocator and verifies the results.  Its
**    optional argument is the number of iterations.
**
** 2) Without that flag, it is linked in to the testfixture program,
**    where it installs wasm-alloc.c as SQLite's memory allocator, via
**    SQLITE_CONFIG_MALLOC, before main() runs.  The test suite then
**    exercises the allocator.  Tcl, and the few tests which install an
**    allocator of their own, do not use it.
**
** The testfixture build honors these environment variables:
**
**    TEST_ALLOC_CHECK=N   Verify the whole heap on every Nth call into
**                         the allocator.  Small values are very slow.
**    TEST_ALLOC_REPORT=1  On exit, report the number of allocations and
**                         the peak heap size to stderr.
**
** Both builds abort if they find that the heap is corrupt.
**
** Native builds are normally 64-bit, whereas the canonical WASM build
** is 32-bit.  The two differ in their header sizes and alignment but
** otherwise run the same code.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/mman.h>
#ifndef MAP_ANONYMOUS
# define MAP_ANONYMOUS MAP_ANON
#endif
#ifndef MAP_NORESERVE
# define MAP_NORESERVE 0
#endif

/*
** The heap is a large mmap()'d region, the pages of which the OS
** provides only when they are first used.
*/
static struct {
  unsigned char *a;       /* Start of the heap */
  size_t sz;              /* Size of a[] */
  size_t brk;             /* Number of bytes of a[] handed out */
} arena;

/* A stand-in for sbrk(). */
static void *testSbrk(size_t n){
  void *p;
  if( n>arena.sz - arena.brk ) return (void*)-1;
  p = arena.a + arena.brk;
  arena.brk += n;
  return p;
}

#define WASM_ALLOC_SBRK testSbrk
#define malloc  testMalloc
#define free    testFree
#define realloc testRealloc
#define calloc  testCalloc
#include "wasm-alloc.c"
#undef malloc
#undef free
#undef realloc
#undef calloc

/* Reserve sz bytes of address space for the heap. */
static void arenaInit(size_t sz){
  void *p = mmap(0, sz, PROT_READ|PROT_WRITE,
                 MAP_PRIVATE|MAP_ANONYMOUS|MAP_NORESERVE, -1, 0);
  if( p==MAP_FAILED ){
    perror("test-alloc: mmap");
    abort();
  }
  arena.a = (unsigned char*)p;
  arena.sz = sz;
}

static void checkFailed(const char *zExpr, int iLine){
  fprintf(stderr, "test-alloc.c:%d: check failed: %s\n", iLine, zExpr);
  abort();
}
#define CHECK(X) if( !(X) ) checkFailed(#X, __LINE__)

/*
** Verify every invariant described in wasm-alloc.c, for every chunk
** and every bin.
*/
static void heapCheck(void){
  Chunk *p;
  size_t nFree = 0;       /* Number of free chunks in the heap */
  size_t nInBins = 0;     /* Number of chunks in all bins */
  int prevFree = 0;       /* True if the previous chunk is free */
  int i;
  if( mem.pTop==0 ) return;
  p = (Chunk*)(((uintptr_t)arena.a + ALIGN - 1) & ~(uintptr_t)(ALIGN - 1));
  while( p!=mem.pTop ){
    size_t sz = chunkSize(p);
    CHECK( sz>=MINCHUNK && sz%ALIGN==0 );
    CHECK( sz<(size_t)(arena.a + arena.brk - (unsigned char*)p) );
    CHECK( !!(p->head & PINUSE) == !prevFree );
    if( (p->head & CINUSE)==0 ){
      CHECK( !prevFree );
      CHECK( chunkAt(p, sz)->prevSize==sz );
      nFree++;
    }
    prevFree = (p->head & CINUSE)==0;
    p = chunkAt(p, sz);
  }
  CHECK( !prevFree );
  CHECK( mem.szTop>=MINCHUNK && chunkSize(mem.pTop)==mem.szTop );
  CHECK( (unsigned char*)mem.pTop + mem.szTop == arena.a + arena.brk );
  for(i=0; i<N_BIN; i++){
    Chunk *pPrev = 0;
    CHECK( !!mem.aBin[i] == !!(mem.aMap[i/32] & (1u<<(i%32))) );
    for(p=mem.aBin[i]; p; pPrev=p, p=p->pNext){
      CHECK( p->pPrev==pPrev && (p->head & CINUSE)==0 );
      CHECK( binIndex(chunkSize(p))==i );
      nInBins++;
    }
  }
  CHECK( nFree==nInBins );
}

#ifdef TEST_ALLOC_MAIN
/************************ Standalone stress test ************************/
#define N_SLOT 4000
static struct Slot {
  unsigned char *p;       /* Memory from the allocator, or NULL */
  size_t n;               /* Size of p[] */
  unsigned char c;        /* Every byte of p[] has this value */
} aSlot[N_SLOT];

/* Return a pseudorandom number.  The sequence is always the same. */
static uint64_t rnd(void){
  static uint64_t x = 88172645463325252ull;
  x ^= x<<13;
  x ^= x>>7;
  x ^= x<<17;
  return x;
}

/* Return a random allocation size.  Most of them are small. */
static size_t rndSize(void){
  switch( rnd()%10 ){
    case 0:          return rnd()%200000;
    case 1: case 2:  return rnd()%4096;
    default:         return rnd()%300;
  }
}

/* Fill slot p with a new random byte. */
static void slotFill(struct Slot *p){
  p->c = (unsigned char)rnd();
  memset(p->p, p->c, p->n);
}

/* Verify the alignment and the first n bytes of slot p. */
static void slotCheck(struct Slot *p, size_t n){
  size_t i;
  CHECK( ((uintptr_t)p->p % ALIGN)==0 );
  for(i=0; i<n; i++) CHECK( p->p[i]==p->c );
}

int main(int argc, char **argv){
  long nIter = argc>1 ? atol(argv[1]) : 2000000;
  long iter;
  int i;
  void *p;

  /* Misalign the start of the heap. */
  arenaInit((size_t)512<<20);
  arena.a += 4;
  arena.sz -= 4;

  for(iter=0; iter<nIter; iter++){
    struct Slot *pSlot = &aSlot[rnd()%N_SLOT];
    if( pSlot->p==0 ){
      pSlot->n = rndSize();
      if( rnd()%5==0 ){
        pSlot->p = testCalloc(1, pSlot->n);
        CHECK( pSlot->p!=0 );
        pSlot->c = 0;
        slotCheck(pSlot, pSlot->n);
      }else{
        pSlot->p = testMalloc(pSlot->n);
        CHECK( pSlot->p!=0 );
      }
      slotFill(pSlot);
    }else{
      slotCheck(pSlot, pSlot->n);
      if( rnd()%3==0 ){
        size_t n = rndSize();
        pSlot->p = testRealloc(pSlot->p, n);
        CHECK( pSlot->p!=0 );
        slotCheck(pSlot, n<pSlot->n ? n : pSlot->n);
        pSlot->n = n;
        slotFill(pSlot);
      }else{
        testFree(pSlot->p);
        pSlot->p = 0;
      }
    }
    if( iter%20000==0 ) heapCheck();
  }

  /* Requests which cannot be satisfied must fail and change nothing. */
  CHECK( testMalloc((size_t)-1)==0 );
  CHECK( testMalloc(arena.sz)==0 );
  CHECK( testCalloc((size_t)-1/2, 4)==0 );
  p = testMalloc(100);
  CHECK( p!=0 );
  CHECK( testRealloc(p, arena.sz)==0 );
  testFree(p);
  heapCheck();

  /* Once everything is freed, only the top chunk may remain. */
  for(i=0; i<N_SLOT; i++){
    if( aSlot[i].p ) slotCheck(&aSlot[i], aSlot[i].n);
    testFree(aSlot[i].p);
  }
  heapCheck();
  for(i=0; i<N_BIN; i++) CHECK( mem.aBin[i]==0 );
  printf("test-alloc: OK: %ld iterations, %d-bit, peak heap size %lu KB\n",
         nIter, (int)(8*SZ), (unsigned long)(arena.brk/1024));
  return 0;
}

#else
/************************* Hook for testfixture *************************/
#include <pthread.h>
#include "sqlite3.h"

/* The allocator is not threadsafe, so this mutex serializes it. */
static pthread_mutex_t hookMutex = PTHREAD_MUTEX_INITIALIZER;
static long nHookCheck = 0;     /* Value of TEST_ALLOC_CHECK */
static long nHookCall = 0;      /* Number of calls to hookEnter() */
static long nHookMalloc = 0;    /* Number of calls to hookMalloc() */

static void hookEnter(void){
  pthread_mutex_lock(&hookMutex);
  nHookCall++;
  if( nHookCheck>0 && nHookCall%nHookCheck==0 ) heapCheck();
}
static void hookLeave(void){
  pthread_mutex_unlock(&hookMutex);
}

/*
** These methods work like those of mem1.c in the WASM build: each
** allocation starts with an 8-byte prefix which holds its size.
*/
static void *hookMalloc(int n){
  sqlite3_int64 *p;
  hookEnter();
  nHookMalloc++;
  p = testMalloc((size_t)n + 8);
  hookLeave();
  if( p ){
    p[0] = n;
    p++;
  }
  return (void*)p;
}
static void hookFree(void *pPrior){
  if( pPrior==0 ) return;
  hookEnter();
  testFree((sqlite3_int64*)pPrior - 1);
  hookLeave();
}
static int hookSize(void *pPrior){
  return pPrior ? (int)((sqlite3_int64*)pPrior)[-1] : 0;
}
static void *hookRealloc(void *pPrior, int n){
  sqlite3_int64 *p = (sqlite3_int64*)pPrior - 1;
  hookEnter();
  p = testRealloc(p, (size_t)n + 8);
  hookLeave();
  if( p ){
    p[0] = n;
    p++;
  }
  return (void*)p;
}
static int hookRoundup(int n){
  return (n + 7) & ~7;
}
static int hookInit(void *NotUsed){
  (void)NotUsed;
  return SQLITE_OK;
}
static void hookShutdown(void *NotUsed){
  (void)NotUsed;
}

static void hookReport(void){
  fprintf(stderr, "test-alloc: %ld allocations, peak heap size %lu KB\n",
          nHookMalloc, (unsigned long)(arena.brk/1024));
}

/* Install the allocator.  This runs before main(). */
__attribute__((constructor)) static void hookInstall(void){
  static const sqlite3_mem_methods methods = {
    hookMalloc, hookFree, hookRealloc, hookSize, hookRoundup,
    hookInit, hookShutdown, 0
  };
  const char *z = getenv("TEST_ALLOC_CHECK");
  if( z ) nHookCheck = atol(z);
  if( getenv("TEST_ALLOC_REPORT") ) atexit(hookReport);
  arenaInit((size_t)1 << (sizeof(size_t)>4 ? 34 : 30));
  if( sqlite3_config(SQLITE_CONFIG_MALLOC, &methods)!=SQLITE_OK ){
    fprintf(stderr, "test-alloc: sqlite3_config() failed\n");
    abort();
  }
}
#endif /* TEST_ALLOC_MAIN */
