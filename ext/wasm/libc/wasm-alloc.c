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
** This file implements malloc(), free(), realloc() and calloc() for
** the non-Emscripten WASM build.
**
** The heap is one contiguous region which starts at __heap_base and
** grows via memory.grow.  It is carved into chunks.  Each chunk starts
** with a two-word header:
**
**    prevSize: the size of the previous chunk, valid only when the
**              previous chunk is free.  When the previous chunk is in
**              use, this word belongs to that chunk's payload.
**    head:     this chunk's size, OR'd with the CINUSE flag if this
**              chunk is in use and the PINUSE flag if the previous
**              chunk is in use.
**
** Free chunks also hold free-list links in the first two payload
** words.  Two free chunks are never adjacent: free() merges a chunk
** with its free neighbours.  The last chunk, the "top" chunk, is never
** in a bin.  Requests which no bin can satisfy are split off the top
** chunk, which grows as needed.
**
** Bins: chunks smaller than SMALL_MAX bytes are kept in bins holding
** exactly one size each.  Larger chunks are kept in bins which each
** span a power of two.  A bitmap records which bins are non-empty.
**
** Chunk sizes and payload addresses are multiples of ALIGN, which is
** 8 in 32-bit builds and 16 in 64-bit builds.
**
** The heap grows through WASM_ALLOC_SBRK(), which has the semantics of
** sbrk().  It defaults to wasmSbrk(), which uses memory.grow.  Defining
** WASM_ALLOC_SBRK to another function makes it possible to compile and
** test this file natively.
*/
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct Chunk Chunk;
struct Chunk {
  size_t prevSize;     /* Size of the previous chunk, if it is free */
  size_t head;         /* Size of this chunk | CINUSE | PINUSE */
  Chunk *pNext;        /* Next chunk in the bin.  Free chunks only. */
  Chunk *pPrev;        /* Previous chunk in the bin.  Free chunks only. */
};

#define SZ         sizeof(size_t)
#define ALIGN      (2*SZ)
#define MINCHUNK   sizeof(Chunk)
#define CINUSE     ((size_t)1)
#define PINUSE     ((size_t)2)
#define FLAGS      (CINUSE|PINUSE)
#define N_SMALL    128                  /* Number of exact-size bins */
#define SMALL_MAX  (N_SMALL*ALIGN)      /* Smallest "large" chunk */
#define N_BIN      (N_SMALL + 64)
#define MAX_REQUEST (((size_t)-1)/2)

#define chunkSize(p)  ((p)->head & ~FLAGS)
#define chunkAt(p,n)  ((Chunk*)((char*)(p) + (n)))
#define chunkToMem(p) ((void*)((char*)(p) + 2*SZ))
#define memToChunk(m) ((Chunk*)((char*)(m) - 2*SZ))

static struct {
  Chunk *pTop;                  /* The top chunk, or NULL before init */
  size_t szTop;                 /* Size of the top chunk */
  Chunk *aBin[N_BIN];           /* Free lists */
  unsigned int aMap[N_BIN/32];  /* Bit i is set if aBin[i] is non-empty */
} mem;

#ifndef WASM_ALLOC_SBRK
extern unsigned char __heap_base;
static uintptr_t wasmBrk = 0;

/*
** Extend the heap by n bytes, growing the WASM memory as needed, and
** return the old break.  Return (void*)-1 if memory cannot grow.
*/
static void *wasmSbrk(size_t n){
  uintptr_t old, end, have;
  if( wasmBrk==0 ) wasmBrk = (uintptr_t)&__heap_base;
  old = wasmBrk;
  end = old + n;
  if( end<old ) return (void*)-1;
  have = (uintptr_t)__builtin_wasm_memory_size(0) * 65536;
  if( end>have ){
    size_t nPage = (end - have + 65535)/65536;
    if( __builtin_wasm_memory_grow(0, nPage)==(size_t)-1 ) return (void*)-1;
  }
  wasmBrk = end;
  return (void*)old;
}
# define WASM_ALLOC_SBRK wasmSbrk
#endif

/*
** Return the chunk size needed to satisfy a request for n bytes.  An
** in-use chunk may use the prevSize word of the next chunk, so the
** overhead is one word.
*/
static size_t requestToSize(size_t n){
  size_t sz = (n + SZ + ALIGN - 1) & ~(ALIGN - 1);
  return sz<MINCHUNK ? MINCHUNK : sz;
}

/* Return the index of the bin for a chunk of sz bytes. */
static int binIndex(size_t sz){
  int i;
  if( sz<SMALL_MAX ) return (int)(sz/ALIGN);
  i = N_SMALL + (int)(8*sizeof(size_t)) - 1 - __builtin_clzl(sz/SMALL_MAX);
  return i<N_BIN ? i : N_BIN-1;
}

/* Add free chunk p to its bin. */
static void binInsert(Chunk *p){
  int i = binIndex(chunkSize(p));
  p->pPrev = 0;
  p->pNext = mem.aBin[i];
  if( p->pNext ) p->pNext->pPrev = p;
  mem.aBin[i] = p;
  mem.aMap[i/32] |= 1u<<(i%32);
}

/* Remove free chunk p from its bin. */
static void binRemove(Chunk *p){
  if( p->pPrev ){
    p->pPrev->pNext = p->pNext;
  }else{
    int i = binIndex(chunkSize(p));
    mem.aBin[i] = p->pNext;
    if( p->pNext==0 ) mem.aMap[i/32] &= ~(1u<<(i%32));
  }
  if( p->pNext ) p->pNext->pPrev = p->pPrev;
}

/*
** Return the index of the first non-empty bin with an index of at
** least i, or -1 if there is none.
*/
static int binNext(int i){
  while( i<N_BIN ){
    unsigned int m = mem.aMap[i/32] >> (i%32);
    if( m ) return i + __builtin_ctz(m);
    i = (i/32 + 1)*32;
  }
  return -1;
}

/*
** Mark the first sz bytes of chunk p in use.  If the rest of p is big
** enough to be a chunk of its own, split it off and add it to a bin.
** The caller has already removed p from any bin.  p is not the top
** chunk.
*/
static void useChunk(Chunk *p, size_t sz){
  size_t szP = chunkSize(p);
  if( szP - sz >= MINCHUNK ){
    Chunk *pRest = chunkAt(p, sz);
    p->head = sz | CINUSE | (p->head & PINUSE);
    pRest->head = (szP - sz) | PINUSE;
    chunkAt(pRest, szP - sz)->prevSize = szP - sz;
    binInsert(pRest);
  }else{
    p->head |= CINUSE;
    chunkAt(p, szP)->head |= PINUSE;
  }
}

/*
** Grow the top chunk so that it is at least sz bytes plus MINCHUNK
** bytes.  Return 0 on success or non-zero if memory cannot grow.
*/
static int growTop(size_t sz){
  size_t need, n;
  char *pNew;
  if( mem.pTop==0 ){
    /* Initialize.  Align the start of the heap. */
    uintptr_t x = (uintptr_t)WASM_ALLOC_SBRK(0);
    n = (ALIGN - (x & (ALIGN-1))) & (ALIGN-1);
    if( n && WASM_ALLOC_SBRK(n)==(void*)-1 ) return 1;
    mem.pTop = (Chunk*)(x + n);
    mem.szTop = 0;
  }
  need = sz + MINCHUNK - mem.szTop;
  n = (need + 65535) & ~(size_t)65535;
  if( n<need ) return 1;
  pNew = WASM_ALLOC_SBRK(n);
  if( pNew==(void*)-1 ) return 1;
  /* Only this file calls sbrk(), so the new memory extends the top. */
  mem.szTop += n;
  mem.pTop->head = mem.szTop | PINUSE;
  return 0;
}

void *malloc(size_t n){
  size_t sz;
  int i;
  Chunk *p;
  if( n>MAX_REQUEST ) return 0;
  sz = requestToSize(n);
  i = binIndex(sz);
  if( i>=N_SMALL ){
    /* Look for a fit in the large bin of this size. */
    for(p=mem.aBin[i]; p; p=p->pNext){
      if( chunkSize(p)>=sz ){
        binRemove(p);
        useChunk(p, sz);
        return chunkToMem(p);
      }
    }
    i++;
  }
  /* Every chunk in bin i or above is big enough. */
  i = binNext(i);
  if( i>=0 ){
    p = mem.aBin[i];
    binRemove(p);
    useChunk(p, sz);
    return chunkToMem(p);
  }
  /* Split the request off the top chunk. */
  if( mem.pTop==0 || mem.szTop < sz + MINCHUNK ){
    if( growTop(sz) ) return 0;
  }
  p = mem.pTop;
  mem.pTop = chunkAt(p, sz);
  mem.szTop -= sz;
  mem.pTop->head = mem.szTop | PINUSE;
  p->head = sz | CINUSE | (p->head & PINUSE);
  return chunkToMem(p);
}

void free(void *m){
  Chunk *p, *pNext;
  size_t sz;
  if( m==0 ) return;
  p = memToChunk(m);
  sz = chunkSize(p);
  pNext = chunkAt(p, sz);
  if( (p->head & PINUSE)==0 ){
    /* Merge with the free previous chunk. */
    Chunk *pPrev = (Chunk*)((char*)p - p->prevSize);
    binRemove(pPrev);
    sz += chunkSize(pPrev);
    p = pPrev;
  }
  if( pNext==mem.pTop ){
    mem.pTop = p;
    mem.szTop += sz;
    p->head = mem.szTop | PINUSE;
    return;
  }
  if( (pNext->head & CINUSE)==0 ){
    /* Merge with the free next chunk. */
    binRemove(pNext);
    sz += chunkSize(pNext);
  }
  p->head = sz | PINUSE;
  pNext = chunkAt(p, sz);
  pNext->prevSize = sz;
  pNext->head &= ~PINUSE;
  binInsert(p);
}

void *realloc(void *m, size_t n){
  Chunk *p, *pNext;
  size_t sz, szP;
  void *pNew;
  if( m==0 ) return malloc(n);
  if( n>MAX_REQUEST ) return 0;
  p = memToChunk(m);
  szP = chunkSize(p);
  sz = requestToSize(n);
  pNext = chunkAt(p, szP);
  if( pNext==mem.pTop ){
    /* Grow or shrink into the top chunk, growing it if needed.  The
    ** top chunk is always at least MINCHUNK bytes, so the growTop()
    ** call happens only if sz>szP. */
    if( szP + mem.szTop < sz + MINCHUNK && growTop(sz - szP) ) return 0;
    mem.szTop = szP + mem.szTop - sz;
    mem.pTop = chunkAt(p, sz);
    mem.pTop->head = mem.szTop | PINUSE;
    p->head = sz | CINUSE | (p->head & PINUSE);
    return m;
  }
  if( szP<sz && pNext!=mem.pTop && (pNext->head & CINUSE)==0
   && szP + chunkSize(pNext)>=sz
  ){
    /* Grow into the free next chunk. */
    binRemove(pNext);
    szP += chunkSize(pNext);
    p->head = szP | (p->head & FLAGS);
  }
  if( szP>=sz ){
    if( szP - sz >= MINCHUNK ){
      /* Give back the tail. */
      Chunk *pRest = chunkAt(p, sz);
      p->head = sz | (p->head & FLAGS);
      pRest->head = (szP - sz) | CINUSE | PINUSE;
      free(chunkToMem(pRest));
    }else{
      chunkAt(p, szP)->head |= PINUSE;
    }
    return m;
  }
  pNew = malloc(n);
  if( pNew ){
    memcpy(pNew, m, szP - SZ);
    free(m);
  }
  return pNew;
}

void *calloc(size_t nElem, size_t szElem){
  size_t n = nElem*szElem;
  void *p;
  if( szElem && n/szElem!=nElem ) return 0;
  p = malloc(n);
  if( p ) memset(p, 0, n);
  return p;
}
