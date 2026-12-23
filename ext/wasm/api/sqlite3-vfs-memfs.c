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
** This file implements the "memfs" VFS, the default VFS of the
** JS/WASM builds which are compiled with SQLITE_OS_OTHER.  It is
** #include'd by sqlite3-wasm.c and is not intended to be compiled on
** its own.
**
** The memfs VFS keeps all files in memory, in a single flat
** namespace.  A named file persists, independently of whether any
** handle has it open, until it is deleted via xDelete() or the WASM
** module is unloaded.  This gives it the semantics which applications
** have long had from the "unix" VFS family when backed by Emscripten's
** in-memory filesystem, without requiring a POSIX filesystem layer.
** For compatibility with such applications, the memfs VFS is also
** registered under the names of those VFSes ("unix", "unix-none",
** etc.).
**
** Limitations:
**
**   - Locking is implemented in-process.  Different connections in a
**     single thread can see each other's locks but there is no
**     locking across threads or Workers, each of which has its own
**     separate set of files.
**
**   - There are no shared-memory methods, so WAL mode requires
**     "PRAGMA locking_mode=EXCLUSIVE".
**
**   - There are no directories.  Names are made absolute and
**     normalized, as Emscripten's filesystem did: "a.db", "/a.db",
**     "./a.db" and "/x/../a.db" all name the same file.  Beyond that,
**     a name is simply a string, so "/x/a.db" can be created without
**     first creating "/x".
**
**   - xSleep() does not sleep.
*/
#if SQLITE_OS_OTHER
#include <unistd.h>      /* getentropy() */
#include <sys/time.h>    /* gettimeofday() */

/*
** The content of one file.  Named files are in the list headed by
** memfsList.pFirst until they are deleted.  An object is freed
** once it is neither in that list nor referenced by an open handle.
*/
typedef struct MemfsFile MemfsFile;
struct MemfsFile {
  char *zName;              /* Name of the file, or NULL if anonymous */
  unsigned char *aData;     /* Content of the file */
  sqlite3_int64 sz;         /* Size of the file in bytes */
  sqlite3_int64 szAlloc;    /* Space allocated for aData[] */
  int nRef;                 /* Number of open handles on this file */
  int nRdLock;              /* Number of handles with SHARED or higher */
  int nWrLock;              /* Number of handles with RESERVED or higher */
  int bLinked;              /* True while in the memfsList list */
  MemfsFile *pNext;         /* Next file in memfsList */
};

/*
** An open handle to a MemfsFile.
*/
typedef struct MemfsHandle MemfsHandle;
struct MemfsHandle {
  sqlite3_file base;        /* Base class.  Must be first. */
  MemfsFile *pFile;         /* The file this handle refers to */
  sqlite3_vfs *pVfs;        /* The VFS which opened this file */
  int eLock;                /* The lock this handle holds */
  int bReadOnly;            /* True if opened with SQLITE_OPEN_READONLY */
  int bDeleteOnClose;       /* True for SQLITE_OPEN_DELETEONCLOSE */
};

/*
** The list of named files.  Access to it is guarded by the
** SQLITE_MUTEX_STATIC_VFS2 mutex.
*/
static struct {
  MemfsFile *pFirst;
} memfsList = {0};

static void memfsEnter(void){
  sqlite3_mutex_enter(sqlite3MutexAlloc(SQLITE_MUTEX_STATIC_VFS2));
}
static void memfsLeave(void){
  sqlite3_mutex_leave(sqlite3MutexAlloc(SQLITE_MUTEX_STATIC_VFS2));
}

/*
** Return the named file with the given name, or NULL if there is no
** such file.  The caller must hold the mutex.
*/
static MemfsFile *memfsFind(const char *zName){
  MemfsFile *p;
  for(p=memfsList.pFirst; p; p=p->pNext){
    if( 0==strcmp(p->zName, zName) ) return p;
  }
  return 0;
}

/*
** Create a new file with the given name, which may be NULL for an
** anonymous file.  A named file is added to memfsList.  Return
** NULL on OOM.  The caller must hold the mutex.
*/
static MemfsFile *memfsCreate(const char *zName){
  MemfsFile *p = sqlite3_malloc64(sizeof(*p));
  if( 0==p ) return 0;
  memset(p, 0, sizeof(*p));
  if( zName ){
    p->zName = sqlite3_mprintf("%s", zName);
    if( 0==p->zName ){
      sqlite3_free(p);
      return 0;
    }
    p->bLinked = 1;
    p->pNext = memfsList.pFirst;
    memfsList.pFirst = p;
  }
  return p;
}

/*
** Free p if it is neither in memfsList nor open.  The caller must
** hold the mutex.
*/
static void memfsFreeIfUnused(MemfsFile *p){
  if( 0==p->nRef && 0==p->bLinked ){
    sqlite3_free(p->aData);
    sqlite3_free(p->zName);
    sqlite3_free(p);
  }
}

/*
** Remove p from memfsList.  It is freed once its last handle is
** closed.  The caller must hold the mutex.
*/
static void memfsUnlink(MemfsFile *p){
  MemfsFile **pp;
  for(pp=&memfsList.pFirst; *pp; pp=&(*pp)->pNext){
    if( *pp==p ){
      *pp = p->pNext;
      break;
    }
  }
  p->pNext = 0;
  p->bLinked = 0;
  memfsFreeIfUnused(p);
}

/*
** Ensure that p->aData[] can hold at least n bytes, zeroing any space
** between p->sz and n.  Return SQLITE_OK or SQLITE_IOERR_NOMEM.
*/
static int memfsReserve(MemfsFile *p, sqlite3_int64 n){
  if( n>p->szAlloc ){
    sqlite3_int64 nNew = p->szAlloc ? p->szAlloc*2 : 8192;
    unsigned char *aNew;
    while( nNew<n ) nNew *= 2;
    aNew = sqlite3_realloc64(p->aData, nNew);
    if( 0==aNew ){
      aNew = sqlite3_realloc64(p->aData, n);
      if( 0==aNew ) return SQLITE_IOERR_NOMEM;
      nNew = n;
    }
    p->aData = aNew;
    p->szAlloc = nNew;
  }
  if( n>p->sz ) memset(p->aData + p->sz, 0, n - p->sz);
  return SQLITE_OK;
}

/*
** The longest name xFullPathname() produces.  SQLite appends suffixes
** such as "-journal" to such names before passing them to xOpen(), so
** buffers for normalizing names get MEMFS_MXSUFFIX more bytes.
*/
#define MEMFS_MXPATHNAME 512
#define MEMFS_MXSUFFIX   64

/*
** Write the normalized form of zName into zOut, which is nOut bytes
** in size.  The normalized form starts with "/", has no empty, "."
** or ".." components, and has no trailing "/".  A ".." at the top
** level is dropped.  Return SQLITE_OK, or SQLITE_CANTOPEN if zOut is
** too small.
**
** zOut never needs more than strlen(zName)+2 bytes.  While it is
** being built, each component in zOut is followed by a "/".
*/
static int memfsPathname(const char *zName, int nOut, char *zOut){
  int i = 0;
  int j = 0;
  if( (sqlite3_int64)strlen(zName) + 2 > nOut ) return SQLITE_CANTOPEN;
  zOut[j++] = '/';
  while( zName[i] ){
    int n;
    while( zName[i]=='/' ) i++;
    for(n=0; zName[i+n] && zName[i+n]!='/'; n++){}
    if( n==1 && zName[i]=='.' ){
      /* Drop "." components. */
    }else if( n==2 && zName[i]=='.' && zName[i+1]=='.' ){
      /* Drop the previous component, if there is one. */
      if( j>1 ){
        j--;
        while( zOut[j-1]!='/' ) j--;
      }
    }else if( n>0 ){
      memcpy(&zOut[j], &zName[i], n);
      j += n;
      zOut[j++] = '/';
    }
    i += n;
  }
  if( j>1 ) j--;
  zOut[j] = 0;
  return SQLITE_OK;
}

/****************************************************************
** sqlite3_io_methods for the memfs VFS.
*/
static int memfsClose(sqlite3_file *pFile){
  MemfsHandle *pH = (MemfsHandle*)pFile;
  MemfsFile *p = pH->pFile;
  memfsEnter();
  if( pH->eLock>SQLITE_LOCK_SHARED ) p->nWrLock--;
  if( pH->eLock>SQLITE_LOCK_NONE ) p->nRdLock--;
  p->nRef--;
  if( pH->bDeleteOnClose && p->bLinked ){
    memfsUnlink(p);
  }else{
    memfsFreeIfUnused(p);
  }
  memfsLeave();
  pH->pFile = 0;
  return SQLITE_OK;
}

static int memfsRead(
  sqlite3_file *pFile,
  void *pBuf,
  int iAmt,
  sqlite3_int64 iOfst
){
  MemfsFile *p = ((MemfsHandle*)pFile)->pFile;
  if( iOfst+iAmt > p->sz ){
    int nCopy = iOfst<p->sz ? (int)(p->sz - iOfst) : 0;
    memset(pBuf, 0, iAmt);
    if( nCopy>0 ) memcpy(pBuf, p->aData + iOfst, nCopy);
    return SQLITE_IOERR_SHORT_READ;
  }
  memcpy(pBuf, p->aData + iOfst, iAmt);
  return SQLITE_OK;
}

static int memfsWrite(
  sqlite3_file *pFile,
  const void *pBuf,
  int iAmt,
  sqlite3_int64 iOfst
){
  MemfsHandle *pH = (MemfsHandle*)pFile;
  MemfsFile *p = pH->pFile;
  if( pH->bReadOnly ) return SQLITE_READONLY;
  if( iOfst+iAmt > p->sz ){
    int rc = memfsReserve(p, iOfst+iAmt);
    if( rc ) return rc;
    p->sz = iOfst+iAmt;
  }
  memcpy(p->aData + iOfst, pBuf, iAmt);
  return SQLITE_OK;
}

static int memfsTruncate(sqlite3_file *pFile, sqlite3_int64 size){
  MemfsHandle *pH = (MemfsHandle*)pFile;
  MemfsFile *p = pH->pFile;
  if( pH->bReadOnly ) return SQLITE_READONLY;
  if( size>p->sz ){
    int rc = memfsReserve(p, size);
    if( rc ) return rc;
  }
  p->sz = size;
  return SQLITE_OK;
}

static int memfsSync(sqlite3_file *pFile, int flags){
  (void)pFile;
  (void)flags;
  return SQLITE_OK;
}

static int memfsFileSize(sqlite3_file *pFile, sqlite3_int64 *pSize){
  *pSize = ((MemfsHandle*)pFile)->pFile->sz;
  return SQLITE_OK;
}

/*
** The locking logic is the same as that of the memdb VFS.
*/
static int memfsLock(sqlite3_file *pFile, int eLock){
  MemfsHandle *pH = (MemfsHandle*)pFile;
  MemfsFile *p = pH->pFile;
  int rc = SQLITE_OK;
  if( eLock<=pH->eLock ) return SQLITE_OK;
  memfsEnter();
  assert( p->nWrLock==0 || p->nWrLock==1 );
  assert( pH->eLock<=SQLITE_LOCK_SHARED || p->nWrLock==1 );
  assert( pH->eLock==SQLITE_LOCK_NONE || p->nRdLock>=1 );
  switch( eLock ){
    case SQLITE_LOCK_SHARED: {
      assert( pH->eLock==SQLITE_LOCK_NONE );
      if( p->nWrLock>0 ){
        rc = SQLITE_BUSY;
      }else{
        p->nRdLock++;
      }
      break;
    }
    case SQLITE_LOCK_RESERVED:
    case SQLITE_LOCK_PENDING: {
      assert( pH->eLock>=SQLITE_LOCK_SHARED );
      if( pH->eLock==SQLITE_LOCK_SHARED ){
        if( p->nWrLock>0 ){
          rc = SQLITE_BUSY;
        }else{
          p->nWrLock = 1;
        }
      }
      break;
    }
    default: {
      assert( eLock==SQLITE_LOCK_EXCLUSIVE );
      assert( pH->eLock>=SQLITE_LOCK_SHARED );
      if( p->nRdLock>1 ){
        rc = SQLITE_BUSY;
      }else if( pH->eLock==SQLITE_LOCK_SHARED ){
        p->nWrLock = 1;
      }
      break;
    }
  }
  if( rc==SQLITE_OK ) pH->eLock = eLock;
  memfsLeave();
  return rc;
}

static int memfsUnlock(sqlite3_file *pFile, int eLock){
  MemfsHandle *pH = (MemfsHandle*)pFile;
  MemfsFile *p = pH->pFile;
  if( eLock>=pH->eLock ) return SQLITE_OK;
  memfsEnter();
  assert( eLock==SQLITE_LOCK_SHARED || eLock==SQLITE_LOCK_NONE );
  if( pH->eLock>SQLITE_LOCK_SHARED ) p->nWrLock--;
  if( eLock==SQLITE_LOCK_NONE ) p->nRdLock--;
  pH->eLock = eLock;
  memfsLeave();
  return SQLITE_OK;
}

static int memfsCheckReservedLock(sqlite3_file *pFile, int *pResOut){
  MemfsFile *p = ((MemfsHandle*)pFile)->pFile;
  memfsEnter();
  *pResOut = p->nWrLock>0;
  memfsLeave();
  return SQLITE_OK;
}

static int memfsFileControl(sqlite3_file *pFile, int op, void *pArg){
  if( op==SQLITE_FCNTL_VFSNAME ){
    MemfsHandle *pH = (MemfsHandle*)pFile;
    *(char**)pArg = sqlite3_mprintf("%s", pH->pVfs->zName);
    return SQLITE_OK;
  }
  return SQLITE_NOTFOUND;
}

static int memfsSectorSize(sqlite3_file *pFile){
  (void)pFile;
  return 512;
}

static int memfsDeviceCharacteristics(sqlite3_file *pFile){
  (void)pFile;
  return SQLITE_IOCAP_POWERSAFE_OVERWRITE
    | SQLITE_IOCAP_SAFE_APPEND
    | SQLITE_IOCAP_SEQUENTIAL;
}

static const sqlite3_io_methods memfsIoMethods = {
  1,                               /* iVersion */
  memfsClose,                      /* xClose */
  memfsRead,                       /* xRead */
  memfsWrite,                      /* xWrite */
  memfsTruncate,                   /* xTruncate */
  memfsSync,                       /* xSync */
  memfsFileSize,                   /* xFileSize */
  memfsLock,                       /* xLock */
  memfsUnlock,                     /* xUnlock */
  memfsCheckReservedLock,          /* xCheckReservedLock */
  memfsFileControl,                /* xFileControl */
  memfsSectorSize,                 /* xSectorSize */
  memfsDeviceCharacteristics,      /* xDeviceCharacteristics */
  0,                               /* xShmMap */
  0,                               /* xShmLock */
  0,                               /* xShmBarrier */
  0,                               /* xShmUnmap */
  0,                               /* xFetch */
  0                                /* xUnfetch */
};

/****************************************************************
** sqlite3_vfs methods for the memfs VFS.
*/
static int memfsOpen(
  sqlite3_vfs *pVfs,
  const char *zName,
  sqlite3_file *pFile,
  int flags,
  int *pOutFlags
){
  MemfsHandle *pH = (MemfsHandle*)pFile;
  MemfsFile *p = 0;
  int rc = SQLITE_OK;
  char zFull[MEMFS_MXPATHNAME+MEMFS_MXSUFFIX];
  memset(pH, 0, sizeof(*pH));
  pH->pVfs = pVfs;
  if( zName ){
    /* SQLite passes normalized names but some helpers in
    ** sqlite3-wasm.c call this directly. */
    rc = memfsPathname(zName, sizeof(zFull), zFull);
    if( rc ) return rc;
    zName = zFull;
  }
  memfsEnter();
  if( zName ){
    p = memfsFind(zName);
    if( p ){
      if( (flags & SQLITE_OPEN_EXCLUSIVE) && (flags & SQLITE_OPEN_CREATE) ){
        rc = SQLITE_CANTOPEN;
      }
    }else if( 0==(flags & SQLITE_OPEN_CREATE) ){
      rc = SQLITE_CANTOPEN;
    }else{
      p = memfsCreate(zName);
      if( 0==p ) rc = SQLITE_NOMEM;
    }
  }else{
    p = memfsCreate(0);
    if( 0==p ) rc = SQLITE_NOMEM;
  }
  if( rc==SQLITE_OK ){
    p->nRef++;
    pH->pFile = p;
    pH->bReadOnly = 0!=(flags & SQLITE_OPEN_READONLY);
    pH->bDeleteOnClose = 0!=(flags & SQLITE_OPEN_DELETEONCLOSE);
    pH->base.pMethods = &memfsIoMethods;
    if( pOutFlags ) *pOutFlags = flags;
  }
  memfsLeave();
  return rc;
}

static int memfsDelete(sqlite3_vfs *pVfs, const char *zName, int syncDir){
  MemfsFile *p;
  int rc = SQLITE_OK;
  char zFull[MEMFS_MXPATHNAME+MEMFS_MXSUFFIX];
  (void)pVfs;
  (void)syncDir;
  /* A name too long to normalize cannot name an existing file. */
  if( memfsPathname(zName, sizeof(zFull), zFull) ){
    return SQLITE_IOERR_DELETE_NOENT;
  }
  memfsEnter();
  p = memfsFind(zFull);
  if( p ){
    memfsUnlink(p);
  }else{
    rc = SQLITE_IOERR_DELETE_NOENT;
  }
  memfsLeave();
  return rc;
}

/*
** As in the unix VFS, an empty file does not "exist" for the purposes
** of SQLITE_ACCESS_EXISTS.
*/
static int memfsAccess(
  sqlite3_vfs *pVfs,
  const char *zName,
  int flags,
  int *pResOut
){
  MemfsFile *p;
  char zFull[MEMFS_MXPATHNAME+MEMFS_MXSUFFIX];
  (void)pVfs;
  if( memfsPathname(zName, sizeof(zFull), zFull) ){
    *pResOut = 0;
    return SQLITE_OK;
  }
  memfsEnter();
  p = memfsFind(zFull);
  if( flags==SQLITE_ACCESS_EXISTS ){
    *pResOut = p && p->sz>0;
  }else{
    *pResOut = p!=0;
  }
  memfsLeave();
  return SQLITE_OK;
}

static int memfsFullPathname(
  sqlite3_vfs *pVfs,
  const char *zName,
  int nOut,
  char *zOut
){
  (void)pVfs;
  return memfsPathname(zName, nOut, zOut);
}

static int memfsRandomness(sqlite3_vfs *pVfs, int nByte, char *zOut){
  int i;
  (void)pVfs;
  for(i=0; i<nByte; i+=256){
    int n = nByte-i < 256 ? nByte-i : 256;
    if( getentropy(zOut+i, (size_t)n) ){
      memset(zOut+i, 0, nByte-i);
      break;
    }
  }
  return nByte;
}

static int memfsSleep(sqlite3_vfs *pVfs, int nMicro){
  (void)pVfs;
  (void)nMicro;
  return 0;
}

static int memfsCurrentTimeInt64(sqlite3_vfs *pVfs, sqlite3_int64 *pOut){
  static const sqlite3_int64 unixEpoch = 24405875*(sqlite3_int64)8640000;
  struct timeval sNow;
  (void)pVfs;
  (void)gettimeofday(&sNow, 0);
  *pOut = unixEpoch + 1000*(sqlite3_int64)sNow.tv_sec + sNow.tv_usec/1000;
  return SQLITE_OK;
}

static int memfsCurrentTime(sqlite3_vfs *pVfs, double *pOut){
  sqlite3_int64 i = 0;
  int rc = memfsCurrentTimeInt64(pVfs, &i);
  *pOut = i/86400000.0;
  return rc;
}

static int memfsGetLastError(sqlite3_vfs *pVfs, int nBuf, char *zBuf){
  (void)pVfs;
  if( nBuf>0 ) zBuf[0] = 0;
  return 0;
}

/*
** The memfs VFS, followed by aliases for the names of the "unix"
** VFS family.  The aliases share the memfs VFS's files.
*/
static sqlite3_vfs aMemfsVfs[] = {
#define MEMFS_VFS(NAME) {                                     \
    2,                             /* iVersion */             \
    sizeof(MemfsHandle),           /* szOsFile */             \
    MEMFS_MXPATHNAME,              /* mxPathname */           \
    0,                             /* pNext */                \
    NAME,                          /* zName */                \
    0,                             /* pAppData */             \
    memfsOpen,                     /* xOpen */                \
    memfsDelete,                   /* xDelete */              \
    memfsAccess,                   /* xAccess */              \
    memfsFullPathname,             /* xFullPathname */        \
    0, 0, 0, 0,                    /* xDlOpen...xDlClose */   \
    memfsRandomness,               /* xRandomness */          \
    memfsSleep,                    /* xSleep */               \
    memfsCurrentTime,              /* xCurrentTime */         \
    memfsGetLastError,             /* xGetLastError */        \
    memfsCurrentTimeInt64,         /* xCurrentTimeInt64 */    \
    0, 0, 0                        /* xSetSystemCall... */    \
  }
  MEMFS_VFS("memfs"),
  MEMFS_VFS("unix"),
  MEMFS_VFS("unix-none"),
  MEMFS_VFS("unix-dotfile"),
  MEMFS_VFS("unix-excl")
#undef MEMFS_VFS
};

/*
** Create or replace the memfs VFS's file named zName, giving it
** the first nData bytes of pData as its content.  If pData is NULL,
** the file is created with nData zero bytes.  Return SQLITE_BUSY if
** the file is open, else SQLITE_OK or SQLITE_NOMEM.
*/
static int memfsCreateFile(
  const char *zName,
  const unsigned char *pData,
  int nData
){
  char zFull[MEMFS_MXPATHNAME+MEMFS_MXSUFFIX];
  MemfsFile *p;
  int rc;
  if( !zName || nData<0 ) return SQLITE_MISUSE;
  rc = memfsPathname(zName, sizeof(zFull), zFull);
  if( rc ) return rc;
  memfsEnter();
  p = memfsFind(zFull);
  if( p ){
    if( p->nRef>0 ){
      rc = SQLITE_BUSY;
    }else{
      p->sz = 0;
    }
  }else{
    p = memfsCreate(zFull);
    if( 0==p ) rc = SQLITE_NOMEM;
  }
  if( rc==SQLITE_OK ){
    rc = memfsReserve(p, nData);
    if( rc==SQLITE_OK ){
      if( pData && nData>0 ) memcpy(p->aData, pData, nData);
      p->sz = nData;
    }else{
      memfsUnlink(p);
      rc = SQLITE_NOMEM;
    }
  }
  memfsLeave();
  return rc;
}

/*
** Register the memfs VFS as the default VFS, plus its aliases
** and the kvvfs.  This is the SQLITE_OS_OTHER replacement for the
** sqlite3_os_init() of os_unix.c.
*/
int sqlite3_os_init(void){
  int i;
  int rc = SQLITE_OK;
  for(i=0; rc==SQLITE_OK && i<(int)ArraySize(aMemfsVfs); i++){
    rc = sqlite3_vfs_register(&aMemfsVfs[i], 0==i);
  }
  if( rc==SQLITE_OK ) rc = sqlite3KvvfsInit();
  return rc;
}

int sqlite3_os_end(void){
  return SQLITE_OK;
}

#endif /* SQLITE_OS_OTHER */
