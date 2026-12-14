/*
** 2026-12-14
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
** This app lists the imports of one or more WASM files, one per line,
** in the form:
**
**    KIND MODULE NAME
**
** where KIND is one of: func, table, memory, global, tag.  If more than
** one file is given, each line is prefixed with the file's name and a
** colon.
**
** Its purpose is to let the build verify which host-provided functions
** a given sqlite3.wasm depends on, independently of the toolchain which
** produced it.
**
** It understands only as much of the WASM binary format as is needed
** to read the import section.  It exits with a non-zero code if a file
** cannot be read or appears to be malformed.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char u8;
typedef unsigned long long u64;

/*
** State for reading a WASM file which has been loaded into memory.
*/
typedef struct WasmReader WasmReader;
struct WasmReader {
  const char *zFile;   /* Name of the file, for error reporting */
  const u8 *a;         /* File content */
  size_t n;            /* Number of bytes in a[] */
  size_t i;            /* Current read position in a[] */
  int rc;              /* Non-zero after an error */
};

/*
** Report a format error and put p into the error state.
*/
static void wrErr(WasmReader *p, const char *zMsg){
  if( 0==p->rc ){
    fprintf(stderr, "%s: %s at offset %lu\n", p->zFile, zMsg,
            (unsigned long)p->i);
    p->rc = 1;
  }
}

/*
** Read and return one byte, or 0 on error.
*/
static u8 wrByte(WasmReader *p){
  if( p->rc ) return 0;
  if( p->i>=p->n ){
    wrErr(p, "unexpected end of file");
    return 0;
  }
  return p->a[p->i++];
}

/*
** Read and return an unsigned LEB128 value of up to 64 bits.
*/
static u64 wrLeb(WasmReader *p){
  u64 v = 0;
  int shift = 0;
  u8 b;
  do{
    b = wrByte(p);
    if( shift<64 ) v |= ((u64)(b & 0x7f)) << shift;
    shift += 7;
    if( shift>70 ){
      wrErr(p, "LEB128 value too long");
      return 0;
    }
  }while( (b & 0x80) && 0==p->rc );
  return v;
}

/*
** Read a length-prefixed name.  Set *pz to point to its first byte
** within p->a[] and return its length.
*/
static int wrName(WasmReader *p, const u8 **pz){
  u64 n = wrLeb(p);
  *pz = 0;
  if( p->rc ) return 0;
  if( n > p->n - p->i ){
    wrErr(p, "name extends past end of file");
    return 0;
  }
  *pz = p->a + p->i;
  p->i += (size_t)n;
  return (int)n;
}

/*
** Skip over a limits record, as used by table and memory imports.
*/
static void wrLimits(WasmReader *p){
  u8 flags = wrByte(p);
  wrLeb(p);
  if( flags & 0x01 ) wrLeb(p);
  if( flags & 0x08 ) wrLeb(p);  /* Custom page size proposal */
}

/*
** Print the imports of the file which p refers to.  If zPrefix is not
** NULL, prefix each line with it.  Return non-zero on error.
*/
static int listImports(WasmReader *p, const char *zPrefix){
  static const char *azKind[] = {"func", "table", "memory", "global", "tag"};
  if( p->n<8 || memcmp(p->a, "\0asm", 4)!=0 ){
    wrErr(p, "not a WASM file");
    return p->rc;
  }
  p->i = 8;
  while( p->i<p->n && 0==p->rc ){
    u8 id = wrByte(p);
    u64 sz = wrLeb(p);
    size_t iEnd;
    if( p->rc ) break;
    if( sz > p->n - p->i ){
      wrErr(p, "section extends past end of file");
      break;
    }
    iEnd = p->i + (size_t)sz;
    if( 2==id ){
      u64 nImport = wrLeb(p);
      u64 k;
      for(k=0; k<nImport && 0==p->rc; k++){
        const u8 *zMod, *zName;
        int nMod = wrName(p, &zMod);
        int nName = wrName(p, &zName);
        u8 kind = wrByte(p);
        switch( kind ){
          case 0: wrLeb(p); break;                         /* func */
          case 1: wrByte(p); wrLimits(p); break;           /* table */
          case 2: wrLimits(p); break;                      /* memory */
          case 3: wrByte(p); wrByte(p); break;             /* global */
          case 4: wrByte(p); wrLeb(p); break;              /* tag */
          default: wrErr(p, "unknown import kind"); break;
        }
        if( p->rc ) break;
        if( zPrefix ) printf("%s: ", zPrefix);
        printf("%s %.*s %.*s\n", azKind[kind], nMod, (const char*)zMod,
               nName, (const char*)zName);
      }
      if( 0==p->rc && p->i!=iEnd ) wrErr(p, "malformed import section");
      break;
    }
    p->i = iEnd;
  }
  return p->rc;
}

/*
** Read the whole of file zFile into memory.  Return a pointer to the
** content, which the caller must free(), and set *pn to its size.
** Return NULL on error.
*/
static u8 *readFile(const char *zFile, size_t *pn){
  FILE *f = fopen(zFile, "rb");
  u8 *a = 0;
  long n;
  if( 0==f ){
    fprintf(stderr, "%s: cannot open\n", zFile);
    return 0;
  }
  if( fseek(f, 0, SEEK_END)==0 && (n = ftell(f))>=0
   && fseek(f, 0, SEEK_SET)==0 ){
    a = malloc(n>0 ? (size_t)n : 1);
    if( a && fread(a, 1, (size_t)n, f)!=(size_t)n ){
      free(a);
      a = 0;
    }
    *pn = (size_t)n;
  }
  if( 0==a ) fprintf(stderr, "%s: cannot read\n", zFile);
  fclose(f);
  return a;
}

int main(int argc, char **argv){
  int i;
  int rc = 0;
  if( argc<2 ){
    fprintf(stderr, "Usage: %s FILE.wasm...\n", argv[0]);
    return 1;
  }
  for(i=1; i<argc; i++){
    WasmReader r;
    memset(&r, 0, sizeof(r));
    r.zFile = argv[i];
    r.a = readFile(argv[i], &r.n);
    if( 0==r.a ){
      rc = 1;
      continue;
    }
    if( listImports(&r, argc>2 ? argv[i] : 0) ) rc = 1;
    free((void*)r.a);
  }
  return rc;
}
