/*
** When unixClose() finds that no other connection in the process holds
** a lock on the database file, it must close the file descriptor before
** any other connection can take a lock.  Otherwise the close() silently
** releases the POSIX lock of that other connection.
**
** A wrapper around the mutex methods pauses the closing thread just after
** unixClose() releases the inode mutex.  While it is paused, a second
** thread starts a read transaction on another connection.  Then a separate
** process tries to get an EXCLUSIVE lock, which must fail with SQLITE_BUSY.
** C is needed for the threads, the mutex wrapper and the second process.
** Unix only.
**
** This test case arises out of bug report 2026-12-08T21:10:50Z
** sqlite.org/bugs/info/1dcccbb50650a496 - "Data loss with unixClose"
**
** THE RACE
**
** Before the fix, unixClose() did the following:
**
**   1.  Take pInode->pLockMutex.
**   2.  Check pInode->nLock and, if it is 0, decide to really close the
**       file descriptor.
**   3.  Release pLockMutex.
**   4.  Only then call close(), inside closeUnixFile().
**
** But unixLock() on another connection to the same file needs only
** pLockMutex, not unixBigLock.  So between steps 3 and 4, another thread
** can take a SHARED lock.  POSIX locks belong to the process, not to the
** file descriptor, so the close() drops that lock in the kernel, while
** SQLite still believes that the other connection holds it.  Another
** process can then write to the database during a read transaction in
** this process.  In WAL mode, the last connection of another process can
** checkpoint and delete the -wal and -shm files while this process is
** still using them, which can lead to a corrupt database.
**
** With mmap_size>0, closeUnixFile() calls munmap() before close(), inside
** the gap.  That widens the gap from almost nothing to a fraction of a
** millisecond, which is why the problem was first seen after mmap was
** enabled.  According to the bug report, the race dates from 3.25.0,
** when unixLock() stopped using unixBigLock.
**
** THE FIX
**
** If nLock is 0, unixClose() now closes the file descriptor inside the
** same pLockMutex section as the check, just as posixUnlock() already
** does with closePendingFds().  It then sets pFile->h to -1, so that
** closeUnixFile() does not close it again.
**
** WHY THIS TEST IS IN C
**
** The race needs two threads.  A single-threaded version, in which a
** replacement close() system call runs SQL on a second connection, would
** deadlock once the fix is in, because pLockMutex is not recursive.
**
** Without the fix, the other process gets its EXCLUSIVE lock and this
** test fails.  With the fix, it gets SQLITE_BUSY and the test passes.
*/
#include <stdio.h>
#include "sqlite3.h"
#if !defined(_WIN32)
# include <pthread.h>
# include <unistd.h>
# include <sys/wait.h>

static sqlite3_mutex_methods real;  /* The default mutex methods */
static sqlite3_mutex *pBigLock;     /* The unix VFS global mutex */
static pthread_t closer;            /* The thread that closes dbA */
static int eArmed = 0;              /* 1: closing; 2: holding pBigLock */
static int ePhase = 0;              /* 1: reader may start; 2: it is done */
static sqlite3 *dbB;                /* The reader connection */

static int getPhase(void){
  return __atomic_load_n(&ePhase, __ATOMIC_SEQ_CST);
}
static void setPhase(int e){
  __atomic_store_n(&ePhase, e, __ATOMIC_SEQ_CST);
}

static sqlite3_mutex *hookAlloc(int id){
  sqlite3_mutex *p = real.xMutexAlloc(id);
  if( id==SQLITE_MUTEX_STATIC_VFS1 ) pBigLock = p;
  return p;
}
static void hookEnter(sqlite3_mutex *p){
  real.xMutexEnter(p);
  if( eArmed==1 && p==pBigLock && pthread_equal(pthread_self(), closer) ){
    eArmed = 2;
  }
}
static void hookLeave(sqlite3_mutex *p){
  int i;
  real.xMutexLeave(p);
  if( eArmed==2 && p!=pBigLock && pthread_equal(pthread_self(), closer) ){
    /* The inode mutex was just released.  Wait for the reader. */
    eArmed = 0;
    setPhase(1);
    for(i=0; i<2000 && getPhase()!=2; i++) usleep(1000);
  }
}

static void *readerThread(void *pArg){
  while( getPhase()!=1 ) usleep(100);
  sqlite3_exec(dbB, "BEGIN; SELECT count(*) FROM t1;", 0, 0, 0);
  setPhase(2);
  return pArg;
}
#endif /* !defined(_WIN32) */

int main(void){
#if !defined(_WIN32)
  const char *zDb = "unix-closerace1.db";
  sqlite3 *dbA;
  sqlite3_mutex_methods hook;
  pthread_t reader;
  int toChild[2], fromChild[2];
  int rc = SQLITE_OK;
  char c = 'x';
  pid_t pid;
  int nErr = 0;

  if( !sqlite3_threadsafe() ) return 0;
  unlink(zDb);
  if( pipe(toChild) || pipe(fromChild) ) return 1;

  /* The other process is forked before this one uses SQLite. */
  pid = fork();
  if( pid<0 ) return 1;
  if( pid==0 ){
    sqlite3 *db;
    close(toChild[1]);
    close(fromChild[0]);
    if( read(toChild[0], &c, 1)!=1 ) _exit(1);
    sqlite3_initialize();
    sqlite3_open(zDb, &db);
    rc = sqlite3_exec(db, "BEGIN EXCLUSIVE; COMMIT;", 0, 0, 0);
    sqlite3_close(db);
    if( write(fromChild[1], &rc, sizeof(rc))!=sizeof(rc) ) _exit(1);
    _exit(0);
  }

  /* Close the unused pipe ends, so that a failed child cannot cause a hang. */
  close(toChild[0]);
  close(fromChild[1]);

  /* Install the mutex wrapper. */
  sqlite3_initialize();
  sqlite3_shutdown();
  if( sqlite3_config(SQLITE_CONFIG_GETMUTEX, &real)!=SQLITE_OK ) return 1;
  hook = real;
  hook.xMutexAlloc = hookAlloc;
  hook.xMutexEnter = hookEnter;
  hook.xMutexLeave = hookLeave;
  if( sqlite3_config(SQLITE_CONFIG_MUTEX, &hook)!=SQLITE_OK ) return 1;
  if( sqlite3_initialize()!=SQLITE_OK ) return 1;

  if( sqlite3_open(zDb, &dbA)!=SQLITE_OK
   || sqlite3_exec(dbA, "PRAGMA journal_mode=DELETE; CREATE TABLE t1(x);",
                   0, 0, 0)!=SQLITE_OK
   || sqlite3_open(zDb, &dbB)!=SQLITE_OK
  ){
    printf("setup failed\n");
    return 1;
  }

  /* Close dbA while the reader starts a transaction on dbB. */
  closer = pthread_self();
  if( pthread_create(&reader, 0, readerThread, 0) ) return 1;
  eArmed = 1;
  sqlite3_close(dbA);
  eArmed = 0;
  setPhase(1);
  pthread_join(reader, 0);
  if( sqlite3_txn_state(dbB, "main")!=SQLITE_TXN_READ ){
    printf("reader is not in a read transaction\n");
    nErr++;
  }

  /* The other process must not be able to get an EXCLUSIVE lock. */
  if( write(toChild[1], &c, 1)!=1 ) return 1;
  if( read(fromChild[0], &rc, sizeof(rc))!=sizeof(rc) ){
    printf("no reply from the other process\n");
    return 1;
  }
  waitpid(pid, 0, 0);
  if( rc!=SQLITE_BUSY ){
    printf("other process got rc=%d instead of SQLITE_BUSY\n", rc);
    nErr++;
  }
  sqlite3_close(dbB);
  unlink(zDb);
  return nErr ? 1 : 0;
#else
  return 0;
#endif
}
