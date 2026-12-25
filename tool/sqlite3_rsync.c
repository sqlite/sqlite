/*
** 2024-09-10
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
** This is a utility program that makes a copy of a live SQLite database
** using a bandwidth-efficient protocol, similar to "rsync".
*/
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include "sqlite3.h"

static const char zUsage[] =
  "sqlite3_rsync ORIGIN REPLICA ?OPTIONS?\n"
  "\n"
  "One of ORIGIN or REPLICA is a pathname to a database on the local\n"
  "machine and the other is of the form \"USER@HOST:PATH\" describing\n"
  "a database on a remote machine.  This utility makes REPLICA into a\n"
  "copy of ORIGIN\n"
  "\n"
  "OPTIONS:\n"
  "\n"
  "   -c|--continuous Keep running.  Send changes to REPLICA as they occur\n"
  "   --compress      Ask SSH to compress the connection (passes -C to it)\n"
  "   --exe PATH      Name of the sqlite3_rsync program on the remote side\n"
  "   --help          Show this help screen\n"
  "   -p|--port PORT  Run SSH over TCP port PORT instead of the default 22\n"
  "   --protocol N    Use sync protocol version N.\n"
  "   --ssh PATH      Name of the SSH program used to reach the remote side\n"
  "   -v              Verbose.  Multiple v's for increasing output\n"
  "   --version       Show detailed version information\n"
  "   --wal-only      Do not sync unless both databases are in WAL mode\n"
#ifdef SQLITE_HAS_CODEC
  "\n"
  "ENCRYPTION OPTIONS:\n"
  "\n"
  "   --key KEY       Raw binary encryption key\n"
  "   --hexkey HEX    Encryption key as hexadecimal\n"
  "   --textkey TEXT  Use a hash of TEXT as the encryption key\n"
  "   --alg NAME      Encryption algorithm, if SEE needs one\n"
  "\n"
  "These apply to both databases.  Use --origin-key, --origin-hexkey,\n"
  "--origin-textkey, --origin-alg, --replica-key, --replica-hexkey,\n"
  "--replica-textkey, or --replica-alg to set them for only one.\n"
#endif
;

typedef unsigned char u8;
typedef sqlite3_uint64 u64;

#ifdef SQLITE_HAS_CODEC
/* An encryption key for use with the SQLite Encryption Extension (SEE) */
typedef struct RsyncKey RsyncKey;
struct RsyncKey {
  const char *zPragma;     /* "key", "hexkey", "textkey", or NULL for none */
  const char *zKey;        /* Argument to the zPragma pragma */
  const char *zAlg;        /* SEE algorithm name, or NULL for the default */
};

/* SEE's sqlite3_key_v3() is not declared in the public sqlite3.h */
extern int sqlite3_key_v3(sqlite3*, const char*, const void*, int, const char*);
#endif

/* Context for the run */
typedef struct SQLiteRsync SQLiteRsync;
struct SQLiteRsync {
  const char *zOrigin;     /* Name of the origin */
  const char *zReplica;    /* Name of the replica */
  const char *zErrFile;    /* Append error messages to this file */
  const char *zDebugFile;  /* Append debugging messages to this file */
  FILE *pOut;              /* Transmit to the other side */
  FILE *pIn;               /* Receive from the other side */
  FILE *pLog;              /* Duplicate output here if not NULL */
  FILE *pDebug;            /* Write debug info here if not NULL */
  sqlite3 *db;             /* Database connection */
  int nErr;                /* Number of errors encountered */
  int nWrErr;              /* Number of failed attempts to write on the pipe */
  u8 eVerbose;             /* Bigger for more output.  0 means none. */
  u8 bCommCheck;           /* True to debug the communication protocol */
  u8 isRemote;             /* On the remote side of a connection */
  u8 isReplica;            /* True if running on the replica side */
  u8 iProtocol;            /* Protocol version number */
  u8 wrongEncoding;        /* ATTACH failed due to wrong encoding */
  u8 bWalOnly;             /* Require WAL mode */
  u8 bWatch;               /* Keep running and send changes as they occur */
  u8 bSynced;              /* A whole copy was sent, or committed */
  u8 bFirstCopy;           /* Replica: deadlines during the first copy */
  sqlite3_uint64 nOut;     /* Bytes transmitted */
  sqlite3_uint64 nIn;      /* Bytes received */
  unsigned int nPage;      /* Total number of pages in the database */
  unsigned int szPage;     /* Database page size */
  u64 nHashSent;           /* Hashes sent (replica to origin) */
  unsigned int nRound;     /* Number of hash batches (replica to origin) */
  unsigned int nPageSent;  /* Page contents sent (origin to replica) */
  unsigned int nFault;     /* Testing: fail after sending this many pages */
  unsigned int nWrTimeout; /* Testing: override WATCH_WRITE_TIMEOUT */
  sqlite3_int64 mxWal;     /* Testing: override WATCH_MAX_WAL */
  unsigned int msDelay;    /* Testing: replica waits this long for each page */
  u8 bStall;               /* Testing: replica stops part way into a message */
  u8 bFlood;               /* Testing: replica sends messages without pause */
  u8 bCkptFault;           /* Testing: origin's -c checkpoints fail */
  u8 bStallHash;           /* Testing: replica sends no hashes */
  u8 bStallOrigin;         /* Testing: origin stops in the first copy */
#ifdef SQLITE_HAS_CODEC
  RsyncKey originKey;      /* Encryption key for the origin */
  RsyncKey replicaKey;     /* Encryption key for the replica */
  u8 bSkipReserve;         /* True to omit reserved bytes from page hashes */
  int nSkip;               /* Bytes at the end of each page not to hash */
#endif
};

/* The version number of the protocol.  Sent in the *_BEGIN message
** to verify that both sides speak the same dialect.
*/
#define PROTOCOL_VERSION  3


/* Magic numbers to identify particular messages sent over the wire.
**
** Protocol version 3 adds no new messages.  The difference is that
** a version 3 replica accepts additional ORIGIN_PAGE messages after
** an ORIGIN_TXN and treats them as the start of a new transaction.
** The --continuous option depends on this.
*/
/**** Baseline: protocol version 1 ****/
#define ORIGIN_BEGIN    0x41     /* Initial message */
#define ORIGIN_END      0x42     /* Time to quit */
#define ORIGIN_ERROR    0x43     /* Error message from the remote */
#define ORIGIN_PAGE     0x44     /* New page data */
#define ORIGIN_TXN      0x45     /* Transaction commit */
#define ORIGIN_MSG      0x46     /* Informational message */
/**** Added in protocol version 2 ****/
#define ORIGIN_DETAIL   0x47     /* Request finer-grain hash info */
#define ORIGIN_READY    0x48     /* Ready for next round of hash exchanges */

/**** Baseline: protocol version 1 ****/
#define REPLICA_BEGIN   0x61     /* Welcome message */
#define REPLICA_ERROR   0x62     /* Error.  Report and quit. */
#define REPLICA_END     0x63     /* Replica wants to stop */
#define REPLICA_HASH    0x64     /* One or more pages hashes to report */
#define REPLICA_READY   0x65     /* Read to receive page content */
#define REPLICA_MSG     0x66     /* Informational message */
/**** Added in protocol version 2 ****/
#define REPLICA_CONFIG  0x67     /* Hash exchange configuration */

/****************************************************************************
** Beginning of the popen2() implementation copied from Fossil  *************
****************************************************************************/
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#include <fcntl.h>
/*
** Print a fatal error and quit.
*/
static void win32_fatal_error(const char *zMsg){
  fprintf(stderr, "%s", zMsg);
  exit(1);
}
extern int _open_osfhandle(intptr_t,int);
/* The child process started by the most recent popen2(), for pclose2() */
static HANDLE hChildProcess = 0;
#else
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#endif

/*
** The following macros are used to cast pointers to integers and
** integers to pointers.  The way you do this varies from one compiler
** to the next, so we have developed the following set of #if statements
** to generate appropriate macros for a wide range of compilers.
**
** The correct "ANSI" way to do this is to use the intptr_t type.
** Unfortunately, that typedef is not available on all compilers, or
** if it is available, it requires an #include of specific headers
** that vary from one machine to the next.
**
** This code is copied out of SQLite.
*/
#if defined(__PTRDIFF_TYPE__)  /* This case should work for GCC */
# define INT_TO_PTR(X)  ((void*)(__PTRDIFF_TYPE__)(X))
# define PTR_TO_INT(X)  ((int)(__PTRDIFF_TYPE__)(X))
#elif !defined(__GNUC__)       /* Works for compilers other than LLVM */
# define INT_TO_PTR(X)  ((void*)&((char*)0)[X])
# define PTR_TO_INT(X)  ((int)(((char*)X)-(char*)0))
#elif defined(HAVE_STDINT_H)   /* Use this case if we have ANSI headers */
# define INT_TO_PTR(X)  ((void*)(intptr_t)(X))
# define PTR_TO_INT(X)  ((int)(intptr_t)(X))
#else                          /* Generates a warning - but it always works */
# define INT_TO_PTR(X)  ((void*)(X))
# define PTR_TO_INT(X)  ((int)(X))
#endif

/* Register SQL functions provided by ext/misc/sha1.c */
extern int sqlite3_sha_init(
  sqlite3 *db,
  char **pzErrMsg,
  const sqlite3_api_routines *pApi
);

/*
** fdopen() that panics if it runs out of memory.
*/
static void check_oom(void *p){
  if( p==0 ){
    fprintf(stderr, "out of memory\n");
    exit(1);
  }
}

#ifdef _WIN32
/*
** On windows, create a child process and specify the stdin, stdout,
** and stderr channels for that process to use.
**
** Return the number of errors.
*/
static int win32_create_child_process(
  wchar_t *zCmd,       /* The command that the child process will run */
  HANDLE hIn,          /* Standard input */
  HANDLE hOut,         /* Standard output */
  HANDLE hErr,         /* Standard error */
  DWORD *pChildPid     /* OUT: Child process handle */
){
  STARTUPINFOW si;
  PROCESS_INFORMATION pi;
  BOOL rc;

  memset(&si, 0, sizeof(si));
  si.cb = sizeof(si);
  si.dwFlags = STARTF_USESTDHANDLES;
  SetHandleInformation(hIn, HANDLE_FLAG_INHERIT, TRUE);
  si.hStdInput  = hIn;
  SetHandleInformation(hOut, HANDLE_FLAG_INHERIT, TRUE);
  si.hStdOutput = hOut;
  SetHandleInformation(hErr, HANDLE_FLAG_INHERIT, TRUE);
  si.hStdError  = hErr;
  rc = CreateProcessW(
     NULL,  /* Application Name */
     zCmd,  /* Command-line */
     NULL,  /* Process attributes */
     NULL,  /* Thread attributes */
     TRUE,  /* Inherit Handles */
     0,     /* Create flags  */
     NULL,  /* Environment */
     NULL,  /* Current directory */
     &si,   /* Startup Info */
     &pi    /* Process Info */
  );
  if( rc ){
    /* Keep the process handle, so that pclose2() can get the exit code */
    if( hChildProcess ) CloseHandle( hChildProcess );
    hChildProcess = pi.hProcess;
    CloseHandle( pi.hThread );
    *pChildPid = pi.dwProcessId;
  }else{
    win32_fatal_error("cannot create child process");
  }
  return rc!=0;
}
void *win32_utf8_to_unicode(const char *zUtf8){
  int nByte = MultiByteToWideChar(CP_UTF8, 0, zUtf8, -1, 0, 0);
  wchar_t *zUnicode = malloc( nByte*2 );
  MultiByteToWideChar(CP_UTF8, 0, zUtf8, -1, zUnicode, nByte);
  return zUnicode;
}
#endif

/*
** Create a child process running shell command "zCmd".  *ppOut is
** a FILE that becomes the standard input of the child process.
** (The caller writes to *ppOut in order to send text to the child.)
** *ppIn is stdout from the child process.  (The caller
** reads from *ppIn in order to receive input from the child.)
** Note that *ppIn is an unbuffered file descriptor, not a FILE.
** The process ID of the child is written into *pChildPid.
**
** Return the number of errors.
*/
static int popen2(
  const char *zCmd,      /* Command to run in the child process */
  FILE **ppIn,           /* Read from child using this file descriptor */
  FILE **ppOut,          /* Write to child using this file descriptor */
  int *pChildPid,        /* PID of the child process */
  int bDirect            /* 0: run zCmd as a shell cmd.  1: run directly */
){
#ifdef _WIN32
  HANDLE hStdinRd, hStdinWr, hStdoutRd, hStdoutWr, hStderr;
  SECURITY_ATTRIBUTES saAttr;
  DWORD childPid = 0;
  int fd;

  saAttr.nLength = sizeof(saAttr);
  saAttr.bInheritHandle = TRUE;
  saAttr.lpSecurityDescriptor = NULL;
  hStderr = GetStdHandle(STD_ERROR_HANDLE);
  if( !CreatePipe(&hStdoutRd, &hStdoutWr, &saAttr, 4096) ){
    win32_fatal_error("cannot create pipe for stdout");
  }
  SetHandleInformation( hStdoutRd, HANDLE_FLAG_INHERIT, FALSE);

  if( !CreatePipe(&hStdinRd, &hStdinWr, &saAttr, 4096) ){
    win32_fatal_error("cannot create pipe for stdin");
  }
  SetHandleInformation( hStdinWr, HANDLE_FLAG_INHERIT, FALSE);

  win32_create_child_process(win32_utf8_to_unicode(zCmd),
                             hStdinRd, hStdoutWr, hStderr,&childPid);
  *pChildPid = childPid;
  fd = _open_osfhandle(PTR_TO_INT(hStdoutRd), 0);
  *ppIn = fdopen(fd, "rb");
  check_oom(*ppIn);
  fd = _open_osfhandle(PTR_TO_INT(hStdinWr), 0);
  *ppOut = _fdopen(fd, "wb");
  check_oom(*ppOut);
  CloseHandle(hStdinRd);
  CloseHandle(hStdoutWr);
  return 0;
#else
  int pin[2], pout[2];
  *ppIn = 0;
  *ppOut = 0;
  *pChildPid = 0;

  if( pipe(pin)<0 ){
    return 1;
  }
  if( pipe(pout)<0 ){
    close(pin[0]);
    close(pin[1]);
    return 1;
  }
  *pChildPid = fork();
  if( *pChildPid<0 ){
    close(pin[0]);
    close(pin[1]);
    close(pout[0]);
    close(pout[1]);
    *pChildPid = 0;
    return 1;
  }
  signal(SIGPIPE,SIG_IGN);
  if( *pChildPid==0 ){
    int fd;
    /* This is the child process */
    close(0);
    fd = dup(pout[0]);
    if( fd!=0 ) {
      fprintf(stderr,"popen2() failed to open file descriptor 0");
      exit(1);
    }
    close(pout[0]);
    close(pout[1]);
    close(1);
    fd = dup(pin[1]);
    if( fd!=1 ){
      fprintf(stderr,"popen() failed to open file descriptor 1");
      exit(1);
    }
    close(pin[0]);
    close(pin[1]);
    if( bDirect ){
      execl(zCmd, zCmd, (char*)0);
    }else{
      execl("/bin/sh", "/bin/sh", "-c", zCmd, (char*)0);
    }
    return 1;
  }else{
    /* This is the parent process */
    close(pin[1]);
    *ppIn = fdopen(pin[0], "r");
    check_oom(*ppIn);
    close(pout[0]);
    *ppOut = fdopen(pout[1], "w");
    check_oom(*ppOut);
    return 0;
  }
#endif
}

/*
** Close the connection to a child process previously created using
** popen2().
*/
static int pclose2(FILE *pIn, FILE *pOut, int childPid){
#ifdef _WIN32
  DWORD rc = 0;
  (void)childPid;
  fclose(pIn);
  fclose(pOut);
  if( hChildProcess ){
    WaitForSingleObject(hChildProcess, INFINITE);
    if( !GetExitCodeProcess(hChildProcess, &rc) ) rc = 0;
    CloseHandle(hChildProcess);
    hChildProcess = 0;
  }
  return (int)rc;
#else
  int wp, rc = 0;
  fclose(pIn);
  fclose(pOut);
  do{
    wp = waitpid(childPid, &rc, 0);
  }while( wp<0 && errno==EINTR );
  if( wp<0 ){
    rc = 0/*???*/;
  }else if( WIFEXITED(rc) ){
    rc = WEXITSTATUS(rc);
  }else if( WIFSIGNALED(rc) ){
    rc = WTERMSIG(rc);
  }else{
    rc = 0/*???*/;
  }
  return rc;
#endif
}
/*****************************************************************************
** End of the popen2() implementation copied from Fossil *********************
*****************************************************************************/

/*****************************************************************************
** Beginning of the append_escaped_arg() routine, adapted from the Fossil   **
** subroutine nameed blob_append_escaped_arg()                              **
*****************************************************************************/
/*
** ASCII (for reference):
**    x0  x1  x2  x3  x4  x5  x6  x7  x8  x9  xa  xb  xc  xd  xe  xf
** 0x ^`  ^a  ^b  ^c  ^d  ^e  ^f  ^g  \b  \t  \n  ()  \f  \r  ^n  ^o
** 1x ^p  ^q  ^r  ^s  ^t  ^u  ^v  ^w  ^x  ^y  ^z  ^{  ^|  ^}  ^~  ^
** 2x ()  !   "   #   $   %   &   '   (   )   *   +   ,   -   .   /
** 3x 0   1   2   3   4   5   6   7   8   9   :   ;   <   =   >   ?
** 4x @   A   B   C   D   E   F   G   H   I   J   K   L   M   N   O
** 5x P   Q   R   S   T   U   V   W   X   Y   Z   [   \   ]   ^   _
** 6x `   a   b   c   d   e   f   g   h   i   j   k   l   m   n   o
** 7x p   q   r   s   t   u   v   w   x   y   z   {   |   }   ~   ^_
*/

/*
** Meanings for bytes in a filename:
**
**    0      Ordinary character.  No encoding required
**    1      Needs to be escaped
**    2      Control characters or bytes of a UTF-8 other than the first
**    3      First byte of a 2-byte UTF-8
**    4      First byte of a 3-byte UTF-8
**    5      First byte of a 4-byte UTF-8
*/
static const char aSafeChar[256] = {
/*
** Prohibit:  all control characters, including tab, \r and \n
** Escape:    (space) ! " # $ % & ' ( ) * ; < > ? [ \ ] ^ ` { | }
*/
/*  x0  x1  x2  x3  x4  x5  x6  x7  x8  x9  xa  xb  xc  xd  xe  xf  */
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2, /* 0x */
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2, /* 1x */
     1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  0,  0,  0,  0,  0, /* 2x */
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  1, /* 3x */
     1,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, /* 4x */
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  0, /* 5x */
     1,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0, /* 6x */
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  1, /* 7x */
    /* all bytes 0x80 through 0xbf are unescaped, being secondary
    ** bytes to UTF8 characters.  Bytes 0xc0 through 0xff are the
    ** first byte of a UTF8 character and do get escaped */
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2, /* 8x */
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2, /* 9x */
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2, /* ax */
     2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2,  2, /* bx */
     3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3, /* cx */
     3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3,  3, /* dx */
     4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4, /* ex */
     5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5  /* fx */
};

/*
** Return true if the input contains special characters that need
** to be escaped.  Actually, just to be conservative, this routine
** returns true if there is anything in the string that it suspicious,
** including Unicode characters.  So technically it might return
** a false-positive.  It should not return a false-negative, however.
*/
int need_escape(const char *zIn){
  size_t i;
  unsigned char c;

  /* Look for characters that need to be escaped */
  for(i=0; (c = (unsigned char)zIn[i])!=0; i++){
    if( aSafeChar[c] ) return 1;
  }
  return 0;
}

/*
** Increment this global variable whenever the isFilename==2 hex encoding
** is used.
*/
static int nHexEncode = 0;

/*
** pStr is a shell command under construction.  This routine safely
** appends filename argument zIn.
**
** The argument is escaped if it contains white space or other characters
** that need to be escaped for the shell.
**
** If the isFilename argument is 1 or 2, then the argument is expected
** to be a filename.  isFilename==1 means to use shell-style escaping
** as the argument is going directly to the shell.  isFilename==2 means
** to escape as hexadecimal (using A-P as the hex digits) instead of
** shell escaping.  isFilename==2 argument are interpreted by another
** instance of sqlite3_rsync which knows how to decode them.
**
** For isFilename==1, because shell commands commonly have command-line
** options that begin with "-" and since we do not want an attacker
** to be able to invoke these switches using filenames that begin
** with "-", if zIn begins with "-", prepend an additional "./".
**
** For isFilename==2, if the filename could be mistaken for a hexadecimal
** string (if it is an even number of characters and all characters are
** between A and P) then "./" is prepended so that the receiver
** will know that it is not an encoded filename.
*/
void append_escaped_arg(sqlite3_str *pStr, const char *zIn, int isFilename){
  int n = sqlite3_str_length(pStr);
  char *z = sqlite3_str_value(pStr);
  size_t nIn = strlen(zIn);

  /* Separate from the previous argument by a space */
  if( n>0 && !isspace((unsigned char)z[n-1]) ){
    sqlite3_str_appendchar(pStr, 1, ' ');
  }

  /* Check for characters that need quoting */
  if( !need_escape(zIn) ){
    if( (isFilename>=1 && zIn[0]=='-')
     || (isFilename==2 && (nIn&1)==0 && strspn(zIn,"ABCDEFGHIJKLMNOP")==nIn)
    ){
      sqlite3_str_appendchar(pStr, 1, '.');
      sqlite3_str_appendchar(pStr, 1, '/');
    }
    sqlite3_str_appendall(pStr, zIn);
  }else if( isFilename==2 ){
    /* Encode as hexadecimal using A-P as the hex digits. */
    size_t j;
    for(j=0; j<nIn; j++){
      sqlite3_str_appendchar(pStr, 1, (((zIn[j])>>4)&0xf)+'A');
      sqlite3_str_appendchar(pStr, 1, ((zIn[j])&0xf)+'A');
    }
    nHexEncode++;
  }else{
    /* Use shell escapes */
#if defined(_WIN32)
    /* Quoting strategy for windows:
    ** Put the entire name inside of "...".  Any " characters within
    ** the name get doubled.
    */
    size_t i;
    unsigned char c;
    sqlite3_str_appendchar(pStr, 1, '"');
    if( isFilename && zIn[0]=='-' ){
      sqlite3_str_appendchar(pStr, 1, '.');
      sqlite3_str_appendchar(pStr, 1, '\\');
    }else if( zIn[0]=='/' ){
      sqlite3_str_appendchar(pStr, 1, '.');
    }
    for(i=0; (c = (unsigned char)zIn[i])!=0; i++){
      sqlite3_str_appendchar(pStr, 1, (char)c);
      if( c=='"' ) sqlite3_str_appendchar(pStr, 1, '"');
      if( c=='\\' ) sqlite3_str_appendchar(pStr, 1, '\\');
      if( c=='%' && isFilename ) sqlite3_str_append(pStr, "%cd:~,%", 7);
    }
    sqlite3_str_appendchar(pStr, 1, '"');
#else
    /* Quoting strategy for unix:
    ** Surround the whole argument using '...' and escape internal '
    ** characters as '\''
    */
    sqlite3_str_appendchar(pStr, 1, '\'');
    if( isFilename && zIn[0]=='-' ){
      sqlite3_str_appendchar(pStr, 1, '.');
      sqlite3_str_appendchar(pStr, 1, '/');
    }
    while( zIn[0] ){
      const char *zEsc = strchr(zIn, '\'');
      size_t nn;
      if( zEsc==0 ){
        sqlite3_str_appendall(pStr, zIn);
        break;
      }
      nn = (size_t)(zEsc - zIn);
      if( nn>0 ){
        sqlite3_str_append(pStr, zIn, nn);
      }
      sqlite3_str_append(pStr, "'\\''", 4);
      zIn += nn+1;
    }
    sqlite3_str_appendchar(pStr, 1, '\'');
#endif
  }
}

/* Add an approprate PATH= argument to the SSH command under construction
** in pStr
**
** About This Feature
** ==================
**
** On some ssh servers (Macs in particular are guilty of this) the PATH
** variable in the shell that runs the command that is sent to the remote
** host contains a limited number of read-only system directories:
**
**      /usr/bin:/bin:/usr/sbin:/sbin
**
** The sqlite3_rsync executable cannot be installed into any of those
** directories because they are locked down, and so the "sqlite3_rsync"
** command cannot run.
**
** To work around this, the sqlite3_rsync command is prefixed with a PATH=
** argument, inserted by this function, to augment the PATH with additional
** directories in which the sqlite3_rsync executable can be installed.
**
** But other ssh servers are confused by this initial PATH= argument.
** Some ssh servers have a list of programs that they are allowed to run
** and will fail if the first argument is not on that list, and PATH=....
** is not on that list.
**
** So that sqlite3_rsync can invoke itself on a remote system using ssh
** on a variety of platforms, the following algorithm is used:
**
**   *  First try running the sqlite3_rsync without any PATH= argument.
**      If that works (and it does on a majority of systems) then we are
**      done.
**
**   *  If the first attempt fails, then try again after adding the
**      PATH= prefix argument.  (This function is what adds that
**      argument.)
**
** A consequence of this is that if the remote system is a Mac, the
** "ssh" command always ends up being invoked twice.  If anybody knows a
** way around that problem, please bring it to the attention of the
** developers.
*/
void add_path_argument(sqlite3_str *pStr){
  append_escaped_arg(pStr,
     "PATH=$HOME/bin:/usr/local/bin:/opt/homebrew/bin"
     ":/opt/local/bin:$PATH", 0);
}

/*
** The input is a filename, possibly encoded as hexadecimal using
** characters 'A' through 'P' as the hexadecimal digits (instead of
** the usual '0' through 'F').
**
** Return a copy of that filename, decoded if necessary.
*/
static char *decode_filename(const char *zIn){
  size_t n;
  if( zIn==0 ) return 0;
  n = strlen(zIn);
  if( (n&1)==1 || strspn(zIn,"ABCDEFGHIJKLMNOP")!=n ){
    /* Name is literal.  No decoding required. */
    return sqlite3_mprintf("%s", zIn);
  }else{
    /* Name is hex encoded.  Need to decode it. */
    char *zOut = sqlite3_malloc64(n/2 + 1);
    size_t i;
    if( zOut==0 ){
      fprintf(stderr, "out of memory\n");
      exit(1);
    }
    for(i=0; i<n/2; i++){
      zOut[i] = (zIn[i*2]-'A')*16 + zIn[i*2+1]-'A';
    }
    zOut[i] =  0;
    return zOut;
  }
}

/*****************************************************************************
** End of the append_escaped_arg() routine, adapted from the Fossil         **
*****************************************************************************/

/*****************************************************************************
** The Hash Engine
**
** This is basically SHA3, though with a 160-bit hash, and reducing the
** number of rounds in the KeccakF1600 step function from 24 to 6.
*/
/*
** Macros to determine whether the machine is big or little endian,
** and whether or not that determination is run-time or compile-time.
**
** For best performance, an attempt is made to guess at the byte-order
** using C-preprocessor macros.  If that is unsuccessful, or if
** -DHash_BYTEORDER=0 is set, then byte-order is determined
** at run-time.
*/
#ifndef Hash_BYTEORDER
# if defined(i386)     || defined(__i386__)   || defined(_M_IX86) ||    \
     defined(__x86_64) || defined(__x86_64__) || defined(_M_X64)  ||    \
     defined(_M_AMD64) || defined(_M_ARM)     || defined(__x86)   ||    \
     defined(__arm__)
#   define Hash_BYTEORDER    1234
# elif defined(sparc)    || defined(__ppc__)
#   define Hash_BYTEORDER    4321
# else
#   define Hash_BYTEORDER 0
# endif
#endif

/*
** State structure for a Hash hash in progress
*/
typedef struct HashContext HashContext;
struct HashContext {
  union {
    u64 s[25];                /* Keccak state. 5x5 lines of 64 bits each */
    unsigned char x[1600];    /* ... or 1600 bytes */
  } u;
  unsigned nRate;        /* Bytes of input accepted per Keccak iteration */
  unsigned nLoaded;      /* Input bytes loaded into u.x[] so far this cycle */
  unsigned ixMask;       /* Insert next input into u.x[nLoaded^ixMask]. */
  unsigned iSize;        /* 224, 256, 358, or 512 */
};

/*
** A single step of the Keccak mixing function for a 1600-bit state
*/
static void KeccakF1600Step(HashContext *p){
  int i;
  u64 b0, b1, b2, b3, b4;
  u64 c0, c1, c2, c3, c4;
  u64 d0, d1, d2, d3, d4;
  static const u64 RC[] = {
    0x0000000000000001ULL,  0x0000000000008082ULL,
    0x800000000000808aULL,  0x8000000080008000ULL,
    0x000000000000808bULL,  0x0000000080000001ULL,
    0x8000000080008081ULL,  0x8000000000008009ULL,
    0x000000000000008aULL,  0x0000000000000088ULL,
    0x0000000080008009ULL,  0x000000008000000aULL,
    0x000000008000808bULL,  0x800000000000008bULL,
    0x8000000000008089ULL,  0x8000000000008003ULL,
    0x8000000000008002ULL,  0x8000000000000080ULL,
    0x000000000000800aULL,  0x800000008000000aULL,
    0x8000000080008081ULL,  0x8000000000008080ULL,
    0x0000000080000001ULL,  0x8000000080008008ULL
  };
# define a00 (p->u.s[0])
# define a01 (p->u.s[1])
# define a02 (p->u.s[2])
# define a03 (p->u.s[3])
# define a04 (p->u.s[4])
# define a10 (p->u.s[5])
# define a11 (p->u.s[6])
# define a12 (p->u.s[7])
# define a13 (p->u.s[8])
# define a14 (p->u.s[9])
# define a20 (p->u.s[10])
# define a21 (p->u.s[11])
# define a22 (p->u.s[12])
# define a23 (p->u.s[13])
# define a24 (p->u.s[14])
# define a30 (p->u.s[15])
# define a31 (p->u.s[16])
# define a32 (p->u.s[17])
# define a33 (p->u.s[18])
# define a34 (p->u.s[19])
# define a40 (p->u.s[20])
# define a41 (p->u.s[21])
# define a42 (p->u.s[22])
# define a43 (p->u.s[23])
# define a44 (p->u.s[24])
# define ROL64(a,x) ((a<<x)|(a>>(64-x)))

  /*         v---- Number of rounds.  SHA3 has 24 here. */
  for(i=0; i<6; i++){
    c0 = a00^a10^a20^a30^a40;
    c1 = a01^a11^a21^a31^a41;
    c2 = a02^a12^a22^a32^a42;
    c3 = a03^a13^a23^a33^a43;
    c4 = a04^a14^a24^a34^a44;
    d0 = c4^ROL64(c1, 1);
    d1 = c0^ROL64(c2, 1);
    d2 = c1^ROL64(c3, 1);
    d3 = c2^ROL64(c4, 1);
    d4 = c3^ROL64(c0, 1);

    b0 = (a00^d0);
    b1 = ROL64((a11^d1), 44);
    b2 = ROL64((a22^d2), 43);
    b3 = ROL64((a33^d3), 21);
    b4 = ROL64((a44^d4), 14);
    a00 =   b0 ^((~b1)&  b2 );
    a00 ^= RC[i];
    a11 =   b1 ^((~b2)&  b3 );
    a22 =   b2 ^((~b3)&  b4 );
    a33 =   b3 ^((~b4)&  b0 );
    a44 =   b4 ^((~b0)&  b1 );

    b2 = ROL64((a20^d0), 3);
    b3 = ROL64((a31^d1), 45);
    b4 = ROL64((a42^d2), 61);
    b0 = ROL64((a03^d3), 28);
    b1 = ROL64((a14^d4), 20);
    a20 =   b0 ^((~b1)&  b2 );
    a31 =   b1 ^((~b2)&  b3 );
    a42 =   b2 ^((~b3)&  b4 );
    a03 =   b3 ^((~b4)&  b0 );
    a14 =   b4 ^((~b0)&  b1 );

    b4 = ROL64((a40^d0), 18);
    b0 = ROL64((a01^d1), 1);
    b1 = ROL64((a12^d2), 6);
    b2 = ROL64((a23^d3), 25);
    b3 = ROL64((a34^d4), 8);
    a40 =   b0 ^((~b1)&  b2 );
    a01 =   b1 ^((~b2)&  b3 );
    a12 =   b2 ^((~b3)&  b4 );
    a23 =   b3 ^((~b4)&  b0 );
    a34 =   b4 ^((~b0)&  b1 );

    b1 = ROL64((a10^d0), 36);
    b2 = ROL64((a21^d1), 10);
    b3 = ROL64((a32^d2), 15);
    b4 = ROL64((a43^d3), 56);
    b0 = ROL64((a04^d4), 27);
    a10 =   b0 ^((~b1)&  b2 );
    a21 =   b1 ^((~b2)&  b3 );
    a32 =   b2 ^((~b3)&  b4 );
    a43 =   b3 ^((~b4)&  b0 );
    a04 =   b4 ^((~b0)&  b1 );

    b3 = ROL64((a30^d0), 41);
    b4 = ROL64((a41^d1), 2);
    b0 = ROL64((a02^d2), 62);
    b1 = ROL64((a13^d3), 55);
    b2 = ROL64((a24^d4), 39);
    a30 =   b0 ^((~b1)&  b2 );
    a41 =   b1 ^((~b2)&  b3 );
    a02 =   b2 ^((~b3)&  b4 );
    a13 =   b3 ^((~b4)&  b0 );
    a24 =   b4 ^((~b0)&  b1 );
  }
}

/*
** Initialize a new hash.  iSize determines the size of the hash
** in bits and should be one of 224, 256, 384, or 512.  Or iSize
** can be zero to use the default hash size of 256 bits.
*/
static void HashInit(HashContext *p, int iSize){
  memset(p, 0, sizeof(*p));
  p->iSize = iSize;
  if( iSize>=128 && iSize<=512 ){
    p->nRate = (1600 - ((iSize + 31)&~31)*2)/8;
  }else{
    p->nRate = (1600 - 2*256)/8;
  }
#if Hash_BYTEORDER==1234
  /* Known to be little-endian at compile-time. No-op */
#elif Hash_BYTEORDER==4321
  p->ixMask = 7;  /* Big-endian */
#else
  {
    static unsigned int one = 1;
    if( 1==*(unsigned char*)&one ){
      /* Little endian.  No byte swapping. */
      p->ixMask = 0;
    }else{
      /* Big endian.  Byte swap. */
      p->ixMask = 7;
    }
  }
#endif
}

/*
** Make consecutive calls to the HashUpdate function to add new content
** to the hash
*/
static void HashUpdate(
  HashContext *p,
  const unsigned char *aData,
  unsigned int nData
){
  unsigned int i = 0;
  if( aData==0 ) return;
#if Hash_BYTEORDER==1234
  if( (p->nLoaded % 8)==0 && ((aData - (const unsigned char*)0)&7)==0 ){
    for(; i+7<nData; i+=8){
      p->u.s[p->nLoaded/8] ^= *(u64*)&aData[i];
      p->nLoaded += 8;
      if( p->nLoaded>=p->nRate ){
        KeccakF1600Step(p);
        p->nLoaded = 0;
      }
    }
  }
#endif
  for(; i<nData; i++){
#if Hash_BYTEORDER==1234
    p->u.x[p->nLoaded] ^= aData[i];
#elif Hash_BYTEORDER==4321
    p->u.x[p->nLoaded^0x07] ^= aData[i];
#else
    p->u.x[p->nLoaded^p->ixMask] ^= aData[i];
#endif
    p->nLoaded++;
    if( p->nLoaded==p->nRate ){
      KeccakF1600Step(p);
      p->nLoaded = 0;
    }
  }
}

/*
** After all content has been added, invoke HashFinal() to compute
** the final hash.  The function returns a pointer to the binary
** hash value.
*/
static unsigned char *HashFinal(HashContext *p){
  unsigned int i;
  if( p->nLoaded==p->nRate-1 ){
    const unsigned char c1 = 0x86;
    HashUpdate(p, &c1, 1);
  }else{
    const unsigned char c2 = 0x06;
    const unsigned char c3 = 0x80;
    HashUpdate(p, &c2, 1);
    p->nLoaded = p->nRate - 1;
    HashUpdate(p, &c3, 1);
  }
  for(i=0; i<p->nRate; i++){
    p->u.x[i+p->nRate] = p->u.x[i^p->ixMask];
  }
  return &p->u.x[p->nRate];
}

/*
** Implementation of the hash(X) function.  X is the content of a page.
**
** Return a 160-bit BLOB which is the hash of X.
*/
static void hashFunc(
  sqlite3_context *context,
  int argc,
  sqlite3_value **argv
){
  HashContext cx;
  int eType = sqlite3_value_type(argv[0]);
  int nByte = sqlite3_value_bytes(argv[0]);
  if( eType==SQLITE_NULL ) return;
#ifdef SQLITE_HAS_CODEC
  {
    /* The reserved bytes of an encrypted page hold a random nonce */
    SQLiteRsync *p = (SQLiteRsync*)sqlite3_user_data(context);
    if( nByte>p->nSkip ) nByte -= p->nSkip;
  }
#endif
  HashInit(&cx, 160);
  if( eType==SQLITE_BLOB ){
    HashUpdate(&cx, sqlite3_value_blob(argv[0]), nByte);
  }else{
    HashUpdate(&cx, sqlite3_value_text(argv[0]), nByte);
  }
  sqlite3_result_blob(context, HashFinal(&cx), 160/8, SQLITE_TRANSIENT);
}

/*
** Implementation of the agghash(X) function.
**
** Return a 160-bit BLOB which is the hash of the concatenation
** of all X inputs.
*/
static void agghashStep(
  sqlite3_context *context,
  int argc,
  sqlite3_value **argv
){
  HashContext *pCx;
  int eType = sqlite3_value_type(argv[0]);
  int nByte = sqlite3_value_bytes(argv[0]);
  if( eType==SQLITE_NULL ) return;
  pCx = (HashContext*)sqlite3_aggregate_context(context, sizeof(*pCx));
  if( pCx==0 ) return;
  if( pCx->iSize==0 ) HashInit(pCx, 160);
  if( eType==SQLITE_BLOB ){
    HashUpdate(pCx, sqlite3_value_blob(argv[0]), nByte);
  }else{
    HashUpdate(pCx, sqlite3_value_text(argv[0]), nByte);
  }
}
static void agghashFinal(sqlite3_context *context){
  HashContext *pCx = (HashContext*)sqlite3_aggregate_context(context, 0);
  if( pCx ){
    sqlite3_result_blob(context, HashFinal(pCx), 160/8, SQLITE_TRANSIENT);
  }
}

/* Register the hash functions with the database connection of p */
static int hashRegister(SQLiteRsync *p){
  sqlite3 *db = p->db;
  int rc;
  rc = sqlite3_create_function(db, "hash", 1,
                SQLITE_UTF8 | SQLITE_INNOCUOUS | SQLITE_DETERMINISTIC,
                (void*)p, hashFunc, 0, 0);
  if( rc==SQLITE_OK ){
    rc = sqlite3_create_function(db, "agghash", 1,
                SQLITE_UTF8 | SQLITE_INNOCUOUS | SQLITE_DETERMINISTIC,
                0, 0, agghashStep, agghashFinal);
  }
  return rc;
}

/* End of the hashing logic
*****************************************************************************/

/*
** Return the tail of a file pathname.  The tail is the last component
** of the path.  For example, the tail of "/a/b/c.d" is "c.d".
*/
const char *file_tail(const char *z){
  const char *zTail = z;
  if( !zTail ) return 0;
  while( z[0] ){
    if( z[0]=='/' ) zTail = &z[1];
    z++;
  }
  return zTail;
}

/*
** Append error message text to the error file, if an error file is
** specified.  In any case, increment the error count.
*/
static void logError(SQLiteRsync *p, const char *zFormat, ...){
  if( p->zErrFile ){
    FILE *pErr = fopen(p->zErrFile, "a");
    if( pErr ){
      va_list ap;
      va_start(ap, zFormat);
      vfprintf(pErr, zFormat, ap);
      va_end(ap);
      fclose(pErr);
    }
  }
  p->nErr++;
}

/*
** Append text to the debugging mesage file, if an that file is
** specified.
*/
static void debugMessage(SQLiteRsync *p, const char *zFormat, ...){
  if( p->zDebugFile ){
    if( p->pDebug==0 ){
      p->pDebug = fopen(p->zDebugFile, "wb");
    }
    if( p->pDebug ){
      va_list ap;
      va_start(ap, zFormat);
      vfprintf(p->pDebug, zFormat, ap);
      va_end(ap);
      fflush(p->pDebug);
    }
  }
}


/* Read a single big-endian 32-bit unsigned integer from the input
** stream.  Return 0 on success and 1 if there are any errors.
*/
static int readUint32(SQLiteRsync *p, unsigned int *pU){
  unsigned char buf[4];
  if( fread(buf, sizeof(buf), 1, p->pIn)==1 ){
    *pU = ((unsigned int)buf[0]<<24) | (buf[1]<<16) | (buf[2]<<8) | buf[3];
    p->nIn += 4;
    return 0;
  }else{
    logError(p, "failed to read a 32-bit integer\n");
    *pU = 0;
    return 1;
  }
}

/* Write a single big-endian 32-bit unsigned integer to the output stream.
** Return 0 on success and 1 if there are any errors.
*/
static int writeUint32(SQLiteRsync *p, unsigned int x){
  unsigned char buf[4];
  buf[3] = x & 0xff;
  x >>= 8;
  buf[2] = x & 0xff;
  x >>= 8;
  buf[1] = x & 0xff;
  x >>= 8;
  buf[0] = x;
  if( p->pLog ) fwrite(buf, sizeof(buf), 1, p->pLog);
  if( fwrite(buf, sizeof(buf), 1, p->pOut)!=1 ){
    logError(p, "failed to write 32-bit integer 0x%x\n", x);
    p->nWrErr++;
    return 1;
  }
  p->nOut += 4;
  return 0;
}

/* Read a single byte from the wire.
*/
int readByte(SQLiteRsync *p){
  int c = fgetc(p->pIn);
  if( c!=EOF ) p->nIn++;
  return c;
}

/* Write a single byte into the wire.
*/
void writeByte(SQLiteRsync *p, int c){
  if( p->pLog ) fputc(c, p->pLog);
  fputc(c, p->pOut);
  p->nOut++;
}

/* Read a power of two page size encoded as a single byte.
*/
int readPow2(SQLiteRsync *p){
  int x = readByte(p);
  if( x<0 || x>16 ){
    logError(p, "read invalid page size %d\n", x);
    return 0;
  }
  return 1<<x;
}

/* Write a power-of-two value onto the wire as a single byte.
*/
void writePow2(SQLiteRsync *p, int c){
  int n;
  if( c<0 || (c&(c-1))!=0 ){
    logError(p, "trying to read invalid page size %d\n", c);
  }
  for(n=0; c>1; n++){ c /= 2; }
  writeByte(p, n);
}

/* Read an array of bytes from the wire.
*/
void readBytes(SQLiteRsync *p, int nByte, void *pData){
  if( fread(pData, 1, nByte, p->pIn)==nByte ){
    p->nIn += nByte;
  }else{
    logError(p, "failed to read %d bytes\n", nByte);
  }
}

/* Write an array of bytes onto the wire.
*/
void writeBytes(SQLiteRsync *p, int nByte, const void *pData){
  if( p->pLog ) fwrite(pData, 1, nByte, p->pLog);
  if( fwrite(pData, 1, nByte, p->pOut)==nByte ){
    p->nOut += nByte;
  }else{
    logError(p, "failed to write %d bytes\n", nByte);
    p->nWrErr++;
  }
}

/* Report an error.
**
** If this happens on the remote side, we send back a *_ERROR
** message.  On the local side, the error message goes to stderr.
*/
static void reportError(SQLiteRsync *p, const char *zFormat, ...){
  va_list ap;
  char *zMsg;
  unsigned int nMsg;
  va_start(ap, zFormat);
  zMsg = sqlite3_vmprintf(zFormat, ap);
  va_end(ap);
  nMsg = zMsg ? (unsigned int)strlen(zMsg) : 0;
  if( p->isRemote ){
    if( p->isReplica ){
      putc(REPLICA_ERROR, p->pOut);
    }else{
      putc(ORIGIN_ERROR, p->pOut);
    }
    writeUint32(p, nMsg);
    writeBytes(p, nMsg, zMsg);
    fflush(p->pOut);
  }else{
    fprintf(stderr, "%s\n", zMsg);
  }
  logError(p, "%s\n", zMsg);
  sqlite3_free(zMsg);
}

/* Send an informational message.
**
** If this happens on the remote side, we send back a *_MSG 
** message.  On the local side, the message goes to stdout.
*/
static void infoMsg(SQLiteRsync *p, const char *zFormat, ...){
  va_list ap;
  char *zMsg;
  unsigned int nMsg;
  va_start(ap, zFormat);
  zMsg = sqlite3_vmprintf(zFormat, ap);
  va_end(ap);
  nMsg = zMsg ? (unsigned int)strlen(zMsg) : 0;
  if( p->isRemote ){
    if( p->isReplica ){
      putc(REPLICA_MSG, p->pOut);
    }else{
      putc(ORIGIN_MSG, p->pOut);
    }
    writeUint32(p, nMsg);
    writeBytes(p, nMsg, zMsg);
    fflush(p->pOut);
  }else{
    /* Flushed at once, so that a pipe or log file gets it as it happens */
    printf("%s\n", zMsg);
    fflush(stdout);
  }
  sqlite3_free(zMsg);
}

/* Read and discard nByte bytes from the wire.
*/
static void discardBytes(SQLiteRsync *p, unsigned int nByte){
  char buf[4096];
  while( nByte>0 ){
    unsigned int n = nByte<sizeof(buf) ? nByte : (unsigned int)sizeof(buf);
    size_t got = fread(buf, 1, n, p->pIn);
    p->nIn += got;
    if( got<n ){
      logError(p, "failed to read %u bytes\n", nByte);
      return;
    }
    nByte -= n;
  }
}

/* The longest text of a *_MSG or *_ERROR message that is kept.  Every
** such message that sqlite3_rsync sends is far shorter.  Any excess is
** read and discarded, so that the other side cannot make this side
** allocate an arbitrary amount of memory.
*/
#define MX_MSG_TEXT 65536

/* Receive and report an error message coming from the other side.
** Return the length of the message text.
*/
static unsigned int readAndDisplayMessage(SQLiteRsync *p, int c){
  unsigned int n = 0;
  unsigned int nKeep, nGot, i;
  char *zMsg;
  const char *zPrefix;
  if( c==ORIGIN_ERROR || c==REPLICA_ERROR ){
    zPrefix = "ERROR: ";
  }else{
    zPrefix = "";
  }
  readUint32(p, &n);
  if( n==0 ){
    /* An empty *_MSG is ignored, so that it can serve as a keep-alive */
    if( zPrefix[0] ){
      fprintf(stderr,"ERROR: unknown (possibly out-of-memory)\n");
    }
  }else{
    nKeep = n<=MX_MSG_TEXT ? n : MX_MSG_TEXT;
    zMsg = sqlite3_malloc64( (sqlite3_uint64)nKeep+1 );
    if( zMsg==0 ){
      fprintf(stderr, "ERROR: out-of-memory\n");
      discardBytes(p, n);
      return n;
    }
    memset(zMsg, 0, nKeep+1);
    nGot = (unsigned int)fread(zMsg, 1, nKeep, p->pIn);
    p->nIn += nGot;
    if( nGot<nKeep ){
      logError(p, "failed to read %u bytes\n", nKeep);
    }else if( n>nKeep ){
      discardBytes(p, n-nKeep);
    }
    for(i=0; i<nGot; i++){
      /* Do not pass control characters from the other side to the
      ** terminal, where they might be taken as escape sequences */
      unsigned char x = (unsigned char)zMsg[i];
      if( (x<0x20 && x!='\n' && x!='\t') || x==0x7f ) zMsg[i] = '?';
    }
    fprintf(stderr,"%s%s%s\n", zPrefix, zMsg, n>nKeep ? " (truncated)" : "");
    if( zPrefix[0] ) logError(p, "%s%s\n", zPrefix, zMsg);
    sqlite3_free(zMsg);
  }
  return n;
}

/* Construct a new prepared statement.  Report an error and return NULL
** if anything goes wrong.
*/
static sqlite3_stmt *prepareStmtVA(
  SQLiteRsync *p,
  char *zFormat,
  va_list ap
){
  sqlite3_stmt *pStmt = 0;
  char *zSql;
  char *zToFree = 0;
  int rc;

  if( strchr(zFormat,'%') ){
    zSql = sqlite3_vmprintf(zFormat, ap);
    if( zSql==0 ){
      reportError(p, "out-of-memory");
      return 0;
    }else{
      zToFree = zSql;
    }
  }else{
    zSql = zFormat;
  }
  rc = sqlite3_prepare_v2(p->db, zSql, -1, &pStmt, 0);
  if( rc || pStmt==0 ){
    reportError(p, "unable to prepare SQL [%s]: %s", zSql,
                sqlite3_errmsg(p->db));
    sqlite3_finalize(pStmt);
    pStmt = 0;
  }
  if( zToFree ) sqlite3_free(zToFree);
  return pStmt;
}
static sqlite3_stmt *prepareStmt(
  SQLiteRsync *p,
  char *zFormat,
  ...
){
  sqlite3_stmt *pStmt;
  va_list ap;
  va_start(ap, zFormat);
  pStmt = prepareStmtVA(p, zFormat, ap);
  va_end(ap);
  return pStmt;
}

/* Run a single SQL statement.  Report an error if something goes
** wrong.
**
** As a special case, if the statement starts with "ATTACH" (but not
** "Attach") and if the error message is about an incorrect encoding,
** then do not report the error, but instead set the wrongEncoding flag.
** This is a kludgy work-around to the problem of attaching a database
** with a non-UTF8 encoding to the empty :memory: database that is
** opened on the replica.
*/
static void runSql(SQLiteRsync *p, char *zSql, ...){
  sqlite3_stmt *pStmt;
  va_list ap;

  va_start(ap, zSql);
  pStmt = prepareStmtVA(p, zSql, ap);
  va_end(ap);
  if( pStmt ){
    int rc = sqlite3_step(pStmt);
    if( rc==SQLITE_ROW ) rc = sqlite3_step(pStmt);
    if( rc!=SQLITE_OK && rc!=SQLITE_DONE ){
      const char *zErr = sqlite3_errmsg(p->db);
      if( strncmp(zSql,"ATTACH ", 7)==0
       && strstr(zErr,"must use the same text encoding")!=0
      ){
        p->wrongEncoding = 1;
      }else{
        reportError(p, "SQL statement [%s] failed: %s", zSql,
                    sqlite3_errmsg(p->db));
      }
    }
    sqlite3_finalize(pStmt);
  }
}

#ifdef SQLITE_HAS_CODEC
/* The names of the pragmas that set an encryption key.  The index into
** this array identifies the kind of key in sendKey() and receiveKey().
*/
static const char *const azKeyPragma[] = { "key", "hexkey", "textkey" };

/* Longest key accepted, in bytes, as written on the command-line */
#define MX_KEY_TEXT 4096

/* The hexkey pragma ignores any digits beyond this many */
#define MX_HEXKEY_DIGIT 80

/*
** If z is a command-line option that sets an encryption key, store zVal
** as the key of the databases that the option applies to and return 1.
** Return 0 if z is some other option.  zVal may be NULL, in which case
** nothing is stored.  Exit if zVal is not a valid key.
*/
static int keyOption(SQLiteRsync *p, const char *z, const char *zVal){
  int bOrigin = 1;
  int bReplica = 1;
  int i;
  if( strncmp(z, "-origin-", 8)==0 ){
    bReplica = 0;
    z += 8;
  }else if( strncmp(z, "-replica-", 9)==0 ){
    bOrigin = 0;
    z += 9;
  }else if( z[0]=='-' ){
    z++;
  }
  for(i=0; i<3 && strcmp(z, azKeyPragma[i])!=0; i++){}
  if( i==3 ) return 0;
  if( zVal ){
    RsyncKey key;
    size_t n = strlen(zVal);
    if( n>MX_KEY_TEXT
     || (i==1 && (n>MX_HEXKEY_DIGIT || (n&1)!=0
                  || strspn(zVal, "0123456789abcdefABCDEF")!=n))
    ){
      fprintf(stderr, "invalid %s\n", azKeyPragma[i]);
      exit(1);
    }
    /* An empty key means no encryption */
    key.zPragma = n ? azKeyPragma[i] : 0;
    key.zKey = zVal;
    if( bOrigin ){
      key.zAlg = p->originKey.zAlg;
      p->originKey = key;
    }
    if( bReplica ){
      key.zAlg = p->replicaKey.zAlg;
      p->replicaKey = key;
    }
  }
  return 1;
}

/* Longest SEE algorithm name accepted on the command-line */
#define MX_ALG_NAME 32

/*
** If z is a command-line option that names an encryption algorithm, store
** zVal as the algorithm of the databases that the option applies to and
** return 1.  Return 0 if z is some other option.  zVal may be NULL, in
** which case nothing is stored.  Exit if zVal is not a valid name.
*/
static int algOption(SQLiteRsync *p, const char *z, const char *zVal){
  int bOrigin = 1;
  int bReplica = 1;
  size_t n;
  if( strcmp(z, "-origin-alg")==0 ){
    bReplica = 0;
  }else if( strcmp(z, "-replica-alg")==0 ){
    bOrigin = 0;
  }else if( strcmp(z, "-alg")!=0 ){
    return 0;
  }
  if( zVal ){
    n = strlen(zVal);
    if( n<1 || n>MX_ALG_NAME
     || strspn(zVal, "abcdefghijklmnopqrstuvwxyz0123456789")!=n
    ){
      fprintf(stderr, "invalid alg\n");
      exit(1);
    }
    if( bOrigin ) p->originKey.zAlg = zVal;
    if( bReplica ) p->replicaKey.zAlg = zVal;
  }
  return 1;
}

/*
** Send encryption key pKey to the other side, which must have been started
** with the --key-from-stdin option.  The key goes over the pipe because
** command-line arguments are visible to other users of the remote machine.
** Bypass writeBytes() so that the key does not show up in the --logfile.
*/
static void sendKey(SQLiteRsync *p, const RsyncKey *pKey){
  unsigned int n = (unsigned int)strlen(pKey->zKey);
  unsigned int nAlg = pKey->zAlg ? (unsigned int)strlen(pKey->zAlg) : 0;
  int i;
  for(i=0; i<2 && strcmp(pKey->zPragma, azKeyPragma[i])!=0; i++){}
  putc(i, p->pOut);
  putc((n>>8)&0xff, p->pOut);
  putc(n&0xff, p->pOut);
  fwrite(pKey->zKey, 1, n, p->pOut);
  putc(nAlg, p->pOut);
  if( nAlg ) fwrite(pKey->zAlg, 1, nAlg, p->pOut);
  fflush(p->pOut);
}

/*
** Read a key sent by sendKey() into *pKey.  Return 0 on success or 1 if
** the input is not a valid key.
*/
static int receiveKey(SQLiteRsync *p, RsyncKey *pKey){
  int eType = getc(p->pIn);
  int n1 = getc(p->pIn);
  int n2 = getc(p->pIn);
  int n;
  char *zKey;
  if( eType<0 || eType>2 || n1<0 || n2<0 ) return 1;
  n = (n1<<8) + n2;
  if( n>MX_KEY_TEXT ) return 1;
  zKey = sqlite3_malloc64( n+1 );
  if( zKey==0 ) return 1;
  if( fread(zKey, 1, n, p->pIn)!=(size_t)n ){
    sqlite3_free(zKey);
    return 1;
  }
  zKey[n] = 0;
  pKey->zPragma = azKeyPragma[eType];
  pKey->zKey = zKey;
  n = getc(p->pIn);
  if( n<0 || n>MX_ALG_NAME ){
    sqlite3_free(zKey);
    pKey->zKey = 0;
    return 1;
  }
  if( n==0 ){
    pKey->zAlg = 0;
  }else{
    zKey = sqlite3_malloc64( n+1 );
    if( zKey==0 ){
      sqlite3_free((char*)pKey->zKey);
      pKey->zKey = 0;
      return 1;
    }
    if( fread(zKey, 1, n, p->pIn)!=(size_t)n ){
      sqlite3_free(zKey);
      sqlite3_free((char*)pKey->zKey);
      pKey->zKey = 0;
      return 1;
    }
    zKey[n] = 0;
    if( strspn(zKey, "abcdefghijklmnopqrstuvwxyz0123456789")!=(size_t)n ){
      sqlite3_free(zKey);
      sqlite3_free((char*)pKey->zKey);
      pKey->zKey = 0;
      return 1;
    }
    pKey->zAlg = zKey;
  }
  return 0;
}

/*
** Decode hexadecimal zHex into aOut.  Return the number of bytes written.
** zHex is already known to contain an even number of hex digits.
*/
static int hexToBin(const char *zHex, unsigned char *aOut, int nOut){
  int n = 0;
  while( zHex[0] && zHex[1] && n<nOut ){
    unsigned char hi = (unsigned char)zHex[0];
    unsigned char lo = (unsigned char)zHex[1];
    hi = (unsigned char)(hi<='9' ? hi-'0' : (hi&0xdf)-'A'+10);
    lo = (unsigned char)(lo<='9' ? lo-'0' : (lo&0xdf)-'A'+10);
    aOut[n++] = (unsigned char)((hi<<4) | lo);
    zHex += 2;
  }
  return n;
}

/*
** Set the encryption key on the main database of connection db.  This is
** a no-op if pKey holds no key.  Return 0 on success.  Report an error and
** return 1 if the key is not accepted.  A key that is merely wrong is not
** detected until the database is first read.
**
** The error messages omit the SQL, since it contains the key.
*/
static int setKey(SQLiteRsync *p, sqlite3 *db, const RsyncKey *pKey){
  sqlite3_stmt *pStmt = 0;
  char *zSql;
  int rc;
  if( pKey->zPragma==0 ) return 0;
  if( pKey->zAlg ){
    /* The key pragma cannot name an algorithm, so use the C API here */
    unsigned char aHex[MX_HEXKEY_DIGIT/2];
    const void *pKeyData = pKey->zKey;
    int nKey;
    if( strcmp(pKey->zPragma, "textkey")==0 ){
      nKey = -1;
    }else if( strcmp(pKey->zPragma, "hexkey")==0 ){
      nKey = hexToBin(pKey->zKey, aHex, (int)sizeof(aHex));
      pKeyData = aHex;
    }else{
      nKey = (int)strlen(pKey->zKey);
    }
    rc = sqlite3_key_v3(db, "main", pKeyData, nKey, pKey->zAlg);
    if( rc!=SQLITE_OK ){
      reportError(p, "unable to set the %s encryption key",
                  p->isReplica ? "replica" : "origin");
      return 1;
    }
    return 0;
  }
  zSql = sqlite3_mprintf("PRAGMA main.%s=%Q", pKey->zPragma, pKey->zKey);
  if( zSql==0 ){
    reportError(p, "out-of-memory");
    return 1;
  }
  rc = sqlite3_prepare_v2(db, zSql, -1, &pStmt, 0);
  sqlite3_free(zSql);
  /* The pragma returns a row only if it has loaded the key */
  if( rc==SQLITE_OK ) rc = sqlite3_step(pStmt);
  sqlite3_finalize(pStmt);
  if( rc!=SQLITE_ROW ){
    reportError(p, "unable to set the %s encryption key",
                p->isReplica ? "replica" : "origin");
    return 1;
  }
  return 0;
}

/*
** Append zIn to pStr, encoding bytes that are not safe in a URI.
** If bPath is true then '/' is left unchanged.
*/
static void uriEncode(sqlite3_str *pStr, const char *zIn, int bPath){
  static const char zHex[] = "0123456789ABCDEF";
  for(; zIn[0]; zIn++){
    unsigned char c = (unsigned char)zIn[0];
    if( (c>='A' && c<='Z') || (c>='a' && c<='z') || (c>='0' && c<='9')
     || c=='-' || c=='.' || c=='_' || c=='~' || (bPath && c=='/')
    ){
      sqlite3_str_appendchar(pStr, 1, (char)c);
    }else{
      sqlite3_str_appendchar(pStr, 1, '%');
      sqlite3_str_appendchar(pStr, 1, zHex[c>>4]);
      sqlite3_str_appendchar(pStr, 1, zHex[c&0xf]);
    }
  }
}

/*
** Return the ATTACH name for the replica.  If an algorithm is named,
** this is a URI that also carries the key and algorithm, because an
** attached database inherits the key of the main database but not
** a non-default algorithm.  The result must be freed with sqlite3_free().
*/
static char *replicaAttachName(SQLiteRsync *p){
  sqlite3_str *pStr;
  if( p->replicaKey.zAlg==0 || p->replicaKey.zPragma==0 ){
    return sqlite3_mprintf("%s", p->zReplica);
  }
  pStr = sqlite3_str_new(0);
  sqlite3_str_appendall(pStr, "file:");
  uriEncode(pStr, p->zReplica, 1);
  sqlite3_str_appendf(pStr, "?%s=", p->replicaKey.zPragma);
  uriEncode(pStr, p->replicaKey.zKey, 0);
  sqlite3_str_appendf(pStr, "&alg=%s", p->replicaKey.zAlg);
  return sqlite3_str_finish(pStr);
}

/*
** ATTACH the replica database.  Hide the SQL if it contains the key.
** Set wrongEncoding and return without reporting if the replica uses a
** different text encoding and bKeepEncoding is true.  Use "Attach"
** rather than "ATTACH" when bKeepEncoding is false, matching the
** final encoding retry.
*/
static void attachReplica(SQLiteRsync *p, int bKeepEncoding){
  char *zName = replicaAttachName(p);
  char *zSql;
  sqlite3_stmt *pStmt = 0;
  int rc;
  if( zName==0 ){
    reportError(p, "out-of-memory");
    return;
  }
  zSql = sqlite3_mprintf("%s %Q AS 'replica'",
                         bKeepEncoding ? "ATTACH" : "Attach", zName);
  sqlite3_free(zName);
  if( zSql==0 ){
    reportError(p, "out-of-memory");
    return;
  }
  rc = sqlite3_prepare_v2(p->db, zSql, -1, &pStmt, 0);
  if( rc==SQLITE_OK ) rc = sqlite3_step(pStmt);
  sqlite3_finalize(pStmt);
  if( rc!=SQLITE_OK && rc!=SQLITE_DONE ){
    const char *zErr = sqlite3_errmsg(p->db);
    if( bKeepEncoding && strstr(zErr,"must use the same text encoding")!=0 ){
      p->wrongEncoding = 1;
    }else if( p->replicaKey.zAlg ){
      reportError(p, "cannot attach replica \"%s\": %s", p->zReplica, zErr);
    }else{
      reportError(p, "SQL statement [%s] failed: %s", zSql, zErr);
    }
  }
  sqlite3_free(zSql);
}

/*
** Return the number of bytes reserved at the end of each page of
** database zDb.
*/
static int reservedBytes(SQLiteRsync *p, const char *zDb){
  int n = 0;
  int rc;
  /* The file-control returns the larger of the actual and the requested
  ** size.  Clear the request first, to get the actual size. */
  sqlite3_file_control(p->db, zDb, SQLITE_FCNTL_RESERVE_BYTES, &n);
  n = -1;
  rc = sqlite3_file_control(p->db, zDb, SQLITE_FCNTL_RESERVE_BYTES, &n);
  if( rc!=SQLITE_OK || n<0 ) n = 0;
  return n;
}

/*
** Page 1 of an origin that reserves nReserve bytes at the end of each page
** is about to be written into an encrypted replica.  SEE overwrites the
** reserved bytes of the replica with a nonce.  If the two databases do not
** reserve the same number of bytes then the replica will be unreadable, so
** report an error and return 1.  Return 0 if all is well.
**
** If bNew is true then the replica is new and nothing has been written into
** it yet, in which case its reserved size is increased to match the origin
** if need be.  SEE sets the minimum, so that size cannot be decreased.
*/
static int matchReserve(SQLiteRsync *p, int nReserve, int bNew){
  int nHave = reservedBytes(p, "replica");
  if( bNew && nHave<nReserve ){
    /* The BEGIN has fixed the reserved size, so start over */
    int n = nReserve;
    runSql(p, "ROLLBACK");
    runSql(p, "DETACH replica");
    attachReplica(p, 1);
    runSql(p, "PRAGMA replica.page_size=%u", p->szPage);
    runSql(p, "SELECT * FROM replica.sqlite_schema");
    if( p->nErr ) return 1;
    sqlite3_file_control(p->db, "replica", SQLITE_FCNTL_RESERVE_BYTES, &n);
    runSql(p, "BEGIN IMMEDIATE");
    if( p->nErr ) return 1;
    nHave = reservedBytes(p, "replica");
  }
  if( nHave!=nReserve ){
    reportError(p, "reserved bytes mismatch; origin has %d bytes per page and "
                   "the encrypted replica has %d bytes", nReserve, nHave);
    return 1;
  }
  return 0;
}
#endif /* SQLITE_HAS_CODEC */

/* Run an SQL statement that returns a single unsigned 32-bit integer result
*/
static int runSqlReturnUInt(
  SQLiteRsync *p,
  unsigned int *pRes,
  char *zSql,
  ...
){
  sqlite3_stmt *pStmt;
  int res = 0;
  va_list ap;

  va_start(ap, zSql);
  pStmt = prepareStmtVA(p, zSql, ap);
  va_end(ap);
  if( pStmt==0 ){
    res = 1;
  }else{
    int rc = sqlite3_step(pStmt);
    if( rc==SQLITE_ROW ){
      *pRes = (unsigned int)(sqlite3_column_int64(pStmt, 0)&0xffffffff);
    }else{
      reportError(p, "SQL statement [%s] failed: %s", zSql,
                  sqlite3_errmsg(p->db));
      res = 1;
    }
    sqlite3_finalize(pStmt);
  }
  return res;
}

/* Run an SQL statement that returns a single TEXT value that is no more
** than 99 bytes in length.
*/
static int runSqlReturnText(
  SQLiteRsync *p,
  char *pRes,
  char *zSql,
  ...
){
  sqlite3_stmt *pStmt;
  int res = 0;
  va_list ap;

  va_start(ap, zSql);
  pStmt = prepareStmtVA(p, zSql, ap);
  va_end(ap);
  pRes[0] = 0;
  if( pStmt==0 ){
    res = 1;
  }else{
    int rc = sqlite3_step(pStmt);
    if( rc==SQLITE_ROW ){
      const unsigned char *a = sqlite3_column_text(pStmt, 0);
      int n;
      if( a==0 ){
        pRes[0] = 0;
      }else{
        n = sqlite3_column_bytes(pStmt, 0);
        if( n>99 ) n = 99;
        memcpy(pRes, a, n);
        pRes[n] = 0;
      }
    }else{
      reportError(p, "SQL statement [%s] failed: %s", zSql,
                  sqlite3_errmsg(p->db));
      res = 1;
    }
    sqlite3_finalize(pStmt);
  }
  return res;
}

/* Close the database connection associated with p
*/
static void closeDb(SQLiteRsync *p){
  if( p->db ){
    sqlite3_stmt *pStmt;
    while( (pStmt = sqlite3_next_stmt(p->db, 0))!=0 ){
      sqlite3_finalize(pStmt);
    }
    sqlite3_close(p->db);
    p->db = 0;
  }
}

/*****************************************************************************
** The --continuous Option
**
** With --continuous, the origin does not quit after the replica has been
** brought up to date.  It keeps running, and each time the origin
** database changes, it sends the changed pages to the replica as a new
** transaction.
**
** How It Works
** ============
**
** The origin database must be in WAL mode.  Every change to a WAL mode
** database is first appended to the write-ahead log as a "frame", and
** each frame records the number of the page that it holds new content
** for.  So the pages that differ between two read transactions are the
** pages named by the frames that were appended to the WAL in between.
** No hashes need to be computed or exchanged.
**
** The origin keeps two database connections.  At all times, one of them
** holds a read transaction on the snapshot that the replica currently
** matches.  To bring the replica forward:
**
**   (1)  Start a read transaction on the idle connection.
**
**   (2)  Find the WAL position of the new transaction and compare it
**        against the WAL position of the old one.  The frames in between
**        name the pages that have changed.
**
**   (3)  Send the content of those pages, as seen by the new transaction,
**        to the replica, followed by ORIGIN_TXN.
**
**   (4)  End the old read transaction.  The connection that it was on
**        becomes the idle connection.
**
** The old read transaction is held open until after the new one has
** started so that the frames of interest cannot be overwritten before
** they have been examined.  A checkpoint never copies a frame into the
** database if that frame is newer than some open read transaction, and
** the WAL is not reset until all of its frames have been copied.  Hence,
** if the WAL is reset while the old read transaction is open, then the
** old WAL held no frames newer than that transaction, and every frame in
** the new WAL is of interest.  A WAL reset is detected by a change in
** the salt values.
**
** Between updates, the origin sleeps.  It uses inotify on Linux, or kqueue
** on macOS and the BSDs, to wake up promptly when the WAL file is written.
** Other systems poll.  Windows could add FindFirstChangeNotification() on
** the folder, but NTFS does not report every write to a file held open,
** and the pipe from the replica cannot be waited on, so it would still
** need to poll.
**
** Keeping The WAL From Growing
** ============================
**
** The WAL can only be reset at a moment when all of its frames have been
** checkpointed and no read transaction is using it.  But the read
** transaction held here is nearly always using it, and an automatic
** checkpoint run by a writer as it commits can never copy the frames of
** that very commit, because the origin side of --continuous has not yet seen
** them.  Left alone, the WAL would never be reset.
**
** So when the origin database goes quiet and the WAL is large, this
** program runs a checkpoint of its own.  With no writer active, that
** checkpoint copies every frame.  Then a new read transaction is started
** at once.  A read transaction that starts when the WAL is completely
** checkpointed reads from the database file only and does not prevent
** the next writer from resetting the WAL.
**
** If the origin is written continuously with no quiet moments, the WAL
** does grow for as long as that goes on.
*/
#include <signal.h>
#ifndef _WIN32
# include <poll.h>
#endif
#if defined(__linux__)
# include <sys/inotify.h>
#elif defined(__APPLE__) || defined(__FreeBSD__) || defined(__NetBSD__) \
   || defined(__OpenBSD__) || defined(__DragonFly__)
# include <fcntl.h>
# include <sys/types.h>
# include <sys/event.h>
# include <sys/time.h>
# define WATCH_KQUEUE 1
#endif

/* Run a checkpoint after each transaction sent, and when the origin goes
** quiet, if the WAL holds at least this many frames.  This is the same as
** the default threshold for automatic checkpoints in SQLite.
*/
#ifndef WATCH_CKPT_FRAMES
# define WATCH_CKPT_FRAMES  1000
#endif

/* Stop --continuous if the WAL of the origin is bigger than this many
** bytes and keeps growing.  The WAL can only be reset while no reader is
** using it, and the origin side always holds a read transaction.  It
** ends that transaction whenever the origin is quiet, so the WAL keeps
** growing only if writers never pause.  Stopping lets the WAL be reset.
**
** A single large transaction, such as a VACUUM, can make the WAL bigger
** than this on its own, and so can a WAL left over from before
** --continuous started.  Neither stops --continuous: it stops only once
** the WAL has grown by another quarter of the limit without being reset.
*/
#ifndef WATCH_MAX_WAL
# define WATCH_MAX_WAL  ((sqlite3_int64)4*1024*1024*1024)
#endif

/* Set to true to cause --continuous to stop at the next opportunity.
*/
static volatile int watchStop = 0;

/* Signal handler for SIGINT and SIGTERM while --continuous is running.
*/
static void watchSignal(int sig){
  watchStop = 1;
}

/*
** The number of seconds that either side of --continuous may wait on the
** other before giving up.
**
** The origin side holds read transactions while it sends a transaction,
** and they prevent a WAL reset.  If the replica stops reading, for
** example because the network has gone away without closing the
** connection, the origin side would otherwise wait for ever while the
** WAL of the origin grows.  Instead it exits, and the replica keeps its
** last complete transaction.  The replica has this long, plus this long
** again for each full 4 MiB, to accept the whole transaction, so that a
** replica that reads only a trickle cannot hold the read transactions
** for ever either.  The limit is generous, because the replica might be
** slow to start reading again while it commits a large transaction.
** The origin side also gives up if the replica takes this long to send
** the rest of a message that it has started.
**
** Once the replica holds a complete copy, the origin sends an empty
** ORIGIN_MSG every tenth of this time, and the replica answers each one
** with an empty REPLICA_MSG.  The replica side exits if nothing at all
** arrives from the origin for this long.  The origin side stops if no
** answer arrives for this long, plus the time allowed for the last
** transaction sent, which the replica may still be committing.  So
** neither side waits for ever on a connection that was lost without
** being closed, or on the other side if it hangs.
**
** The first copy has deadlines too, as the origin side holds its read
** transaction throughout.  The origin side waits this long at most for
** each message from the replica, which sends its hashes at least once a
** second.  It has as long to send the pages as for any transaction.  The
** replica side waits this long at most for each message from the origin,
** which sends an empty ORIGIN_MSG every tenth of this time while it
** checks hashes, the first one at once.  The replica does not answer
** these, as it does not yet hold a copy, but the first one tells it to
** start its own deadline: the replica side is not given --continuous,
** so that an older replica can still refuse it with a clear message.
**
** A sync without --continuous has the same first-copy deadlines, when
** both sides speak protocol 3.  A protocol 2 replica (3.55.0 and
** earlier) reports an empty ORIGIN_MSG as an error, so with one there
** are no keep-alives and no deadlines.
**
** A deadline ends the process with a message, as a blocked read or write
** cannot be ended any other way.  On Unix it is alarm() and SIGALRM.  On
** Windows it is a one-shot timer, whose callback runs on a thread of its
** own while the main thread is blocked.
*/
#ifndef WATCH_WRITE_TIMEOUT
# define WATCH_WRITE_TIMEOUT 300
#endif
#define watchAlarmText(Z) (watchAlarmMsg = (Z))
static const char *volatile watchAlarmMsg = "";
#ifdef _WIN32
static HANDLE hWatchTimer = 0;     /* The pending deadline, if any */
static VOID CALLBACK watchAlarm(PVOID pArg, BOOLEAN bFired){
  const char *z = watchAlarmMsg;
  DWORD n;
  (void)pArg;
  (void)bFired;
  WriteFile(GetStdHandle(STD_ERROR_HANDLE), z, (DWORD)strlen(z), &n, 0);
  TerminateProcess(GetCurrentProcess(), 1);
}
/*
** Start a deadline of N seconds, or cancel it if N is 0, as alarm() does.
*/
static void watchDeadline(unsigned int N){
  if( hWatchTimer ){
    DeleteTimerQueueTimer(0, hWatchTimer, 0);
    hWatchTimer = 0;
  }
  if( N ){
    if( N>4000000 ) N = 4000000;   /* About 46 days; the DWORD holds ms */
    if( !CreateTimerQueueTimer(&hWatchTimer, 0, watchAlarm, 0,
                               (DWORD)N*1000, 0, WT_EXECUTEONLYONCE) ){
      hWatchTimer = 0;
    }
  }
}
#else
# define watchDeadline(N) alarm(N)
static void watchAlarm(int sig){
  (void)sig;
  if( write(2, watchAlarmMsg, strlen(watchAlarmMsg)) ){ /* nothing to do */ }
  _exit(1);
}
#endif

/*
** Return the number of seconds for the deadlines described above.
*/
static unsigned int watchTimeout(SQLiteRsync *p){
  return p->nWrTimeout ? p->nWrTimeout : WATCH_WRITE_TIMEOUT;
}

/*
** Return the number of seconds that the replica has to accept a
** transaction of nNew pages: the timeout, plus the timeout again for
** each full 4 MiB.
*/
static unsigned int watchSendTimeout(SQLiteRsync *p, unsigned int nNew){
  sqlite3_int64 n = watchTimeout(p);
  n += n*(((sqlite3_int64)nNew*p->szPage)>>22);
  return n>100000000 ? 100000000 : (unsigned int)n;
}

/*
** On the replica side, once deadlines apply, start (bOn true) or cancel
** (bOn false) the deadline for the next data from the origin.  It is
** cancelled while the replica side is busy with work of its own that
** might take a while, such as hashing or a large COMMIT.
*/
static void replicaDeadline(SQLiteRsync *p, int bOn){
  (void)p;
  (void)bOn;
  if( p->bSynced || p->bFirstCopy ){
    watchDeadline(bOn ? watchTimeout(p) : 0);
  }
}

sqlite3_int64 currentTime(void);

/*
** Ignore Ctrl-C if bIgnore is true, or go back to the default if it is
** false.  A child process that is started while Ctrl-C is being ignored
** also ignores it.
**
** Ctrl-C goes to every process that is attached to the terminal.  With
** --continuous, the replica side must outlive the Ctrl-C so that the origin
** can end the conversation in the usual way.
*/
static void watchIgnoreCtrlC(int bIgnore){
#ifdef _WIN32
  SetConsoleCtrlHandler(0, bIgnore);
#else
  signal(SIGINT, bIgnore ? SIG_IGN : SIG_DFL);
#endif
}

/*
** Find the WAL position of the read transaction that is open on p->db.
** The position consists of the number of WAL frames that are part of
** the snapshot, and the 8 bytes of salt that distinguish this WAL from
** the WAL as it was before the most recent reset.
**
** The information comes from the sqlite3_snapshot object, which is
** a copy of the WAL-index header.  See the WalIndexHdr object in wal.c
** for the layout.
**
** sqlite3_snapshot_get() fails with SQLITE_ERROR if nothing has ever been
** written into the WAL.  That case is reported as position zero with
** an all-zero salt.
**
** Return 0 on success and 1 if there are any errors.
*/
static int walPosition(
  SQLiteRsync *p,          /* The origin side of the sync */
  unsigned int *pnFrame,   /* OUT: Number of WAL frames in the snapshot */
  u8 *aSalt                /* OUT: Write the 8 bytes of salt here */
){
  sqlite3_snapshot *pSnap = 0;
  int rc = sqlite3_snapshot_get(p->db, "main", &pSnap);
  if( rc==SQLITE_OK && pSnap!=0 ){
    memcpy(pnFrame, &pSnap->hidden[16], 4);
    memcpy(aSalt, &pSnap->hidden[32], 8);
    sqlite3_snapshot_free(pSnap);
  }else if( rc==SQLITE_ERROR ){
    *pnFrame = 0;
    memset(aSalt, 0, 8);
  }else{
    reportError(p, "cannot determine the WAL position: %s",
                sqlite3_errmsg(p->db));
    return 1;
  }
  return 0;
}

/*
** Frames iFirst through iLast of the WAL for p->db have been added since
** the replica was last updated.  Insert the page number for each of
** those frames into the newPage table.
**
** Each frame in the WAL has a 24-byte header.  The first 4 bytes of
** the header are the page number, as a big-endian integer.  Bytes 8
** through 15 are a copy of the salt.  If the salt on any frame is
** different from aSalt, then the WAL is not in the state that the
** caller believes it to be in, and so an error is reported.
*/
static void recordWalPages(
  SQLiteRsync *p,          /* The origin side of the sync */
  unsigned int iFirst,     /* First frame of interest.  Frame numbers from 1 */
  unsigned int iLast,      /* Last frame of interest */
  const u8 *aSalt          /* Salt expected on every frame */
){
  sqlite3_file *pWal = 0;
  sqlite3_stmt *pIns;
  unsigned int i;
  u8 a[16];

  if( iFirst>iLast ) return;
  sqlite3_file_control(p->db, "main", SQLITE_FCNTL_JOURNAL_POINTER, &pWal);
  if( pWal==0 || pWal->pMethods==0 ){
    reportError(p, "cannot access the WAL file of the origin");
    return;
  }
  pIns = prepareStmt(p, "INSERT OR IGNORE INTO newPage VALUES(?1)");
  if( pIns==0 ) return;
  for(i=iFirst; i<=iLast; i++){
    sqlite3_int64 iOfst = 32 + (sqlite3_int64)(i-1)*(p->szPage+24);
    int rc = pWal->pMethods->xRead(pWal, a, sizeof(a), iOfst);
    if( rc!=SQLITE_OK ){
      reportError(p, "cannot read frame %u of the WAL: error %d", i, rc);
      break;
    }
    if( memcmp(&a[8], aSalt, 8)!=0 ){
      reportError(p, "frame %u of the WAL has been overwritten", i);
      break;
    }
    sqlite3_bind_int64(pIns, 1,
        ((unsigned int)a[0]<<24) | (a[1]<<16) | (a[2]<<8) | a[3]);
    if( sqlite3_step(pIns)!=SQLITE_DONE ){
      reportError(p, "SQL statement [%s] failed: %s",
                  sqlite3_sql(pIns), sqlite3_errmsg(p->db));
      break;
    }
    sqlite3_reset(pIns);
  }
  sqlite3_finalize(pIns);
}

/*
** Step a statement that reads the content of pages to send to the
** replica.  The --fault-after N option, which is for testing only,
** makes this fail once N pages have been sent, so that the tests can
** check what happens when a page cannot be read.
*/
static int pageStep(SQLiteRsync *p, sqlite3_stmt *pStmt){
  if( p->nFault>0 && p->nPageSent>=p->nFault ){
    reportError(p, "simulated failure after %u pages", p->nPageSent);
    return SQLITE_IOERR;
  }
  return sqlite3_step(pStmt);
}

/*
** Send to the replica the content of every page named in the newPage
** table, as seen by the read transaction that is open on p->db.  Then
** send ORIGIN_TXN so that the replica will commit.  Leave the newPage
** table empty.  The nPage argument is the size of the origin database
** in pages.
**
** The newPage table might name pages that are past the end of the
** database, if the database has since become smaller, due to VACUUM
** for example.  The sqlite_dbpage table has no rows for such pages, so
** the join omits them.  The replica is truncated to nPage pages when it
** processes the ORIGIN_TXN.
**
** If anything goes wrong, ORIGIN_TXN is not sent.  The replica then
** never commits the pages that it has received, and so keeps the
** last complete transaction.
*/
static void sendNewPages(SQLiteRsync *p, unsigned int nPage){
  unsigned int nSent = 0;
  unsigned int nNew = 0;
  sqlite3_stmt *pStmt;
  int rc;

  if( runSqlReturnUInt(p, &nNew, "SELECT count(*) FROM newPage") ) return;
  /* CROSS JOIN keeps newPage as the outer loop.  Otherwise the planner
  ** scans every page number of the database for each transaction. */
  pStmt = prepareStmt(p,
         "SELECT pgno, data"
         "  FROM newPage CROSS JOIN sqlite_dbpage('main') USING(pgno)");
  if( pStmt==0 ) return;
  /* One deadline for the whole transaction, so that a replica that
  ** reads only a trickle cannot keep the read transactions open */
  watchDeadline(watchSendTimeout(p, nNew));
  while( (rc = pageStep(p, pStmt))==SQLITE_ROW
      && p->nErr==0
      && p->nWrErr==0
  ){
    unsigned int pgno = (unsigned int)sqlite3_column_int64(pStmt,0);
    const void *pContent = sqlite3_column_blob(pStmt, 1);
    if( pContent==0 || sqlite3_column_bytes(pStmt,1)!=(int)p->szPage ){
      reportError(p, "page %u of the origin is not %u bytes",
                  pgno, p->szPage);
      break;
    }
    writeByte(p, ORIGIN_PAGE);
    writeUint32(p, pgno);
    writeBytes(p, p->szPage, pContent);
    p->nPageSent++;
    nSent++;
    if( p->zDebugFile ){
      debugMessage(p, "-> ORIGIN_PAGE %u\n", pgno);
    }
  }
  if( rc!=SQLITE_ROW && rc!=SQLITE_DONE && p->nErr==0 ){
    reportError(p, "SQL statement [%s] failed: %s",
                sqlite3_sql(pStmt), sqlite3_errmsg(p->db));
  }
  sqlite3_finalize(pStmt);
  if( nSent && p->nErr==0 && p->nWrErr==0 ){
    writeByte(p, ORIGIN_TXN);
    writeUint32(p, nPage);
    if( p->zDebugFile ){
      debugMessage(p, "-> ORIGIN_TXN %u\n", nPage);
    }
    fflush(p->pOut);
    p->nPage = nPage;
    if( p->eVerbose>=2 ){
      infoMsg(p, "sent %u pages, database is now %u pages", nSent, nPage);
    }
  }
  watchDeadline(0);
  runSql(p, "DELETE FROM newPage");
}

/*
** Return a file descriptor that becomes readable whenever the file zWal
** is written.  Return -1 if that is not possible on this system.
*/
static int watchOpen(const char *zWal){
  int fd = -1;
  if( zWal==0 ) return -1;
#if defined(__linux__)
  fd = inotify_init1(IN_NONBLOCK);
  if( fd>=0 && inotify_add_watch(fd, zWal, IN_MODIFY)<0 ){
    close(fd);
    fd = -1;
  }
#elif defined(WATCH_KQUEUE)
  {
    struct kevent ev;
    int fdWal = open(zWal, O_RDONLY);
    if( fdWal<0 ) return -1;
    fd = kqueue();
    EV_SET(&ev, fdWal, EVFILT_VNODE, EV_ADD|EV_CLEAR, NOTE_WRITE, 0, 0);
    if( fd>=0 && kevent(fd, &ev, 1, 0, 0, 0)<0 ){
      close(fd);
      fd = -1;
    }
    /* Leave fdWal open.  The kqueue stops reporting if it is closed. */
    if( fd<0 ) close(fdWal);
  }
#endif
  return fd;
}

/*
** Wait for up to ms milliseconds for something to happen.  The return
** value is a bitmask:
**
**    0x01    There is input from the replica, or the replica has gone away
**    0x02    The WAL file of the origin has been written
**
** The fdNotify argument is the file descriptor obtained from watchOpen().
** If it is -1, then there is no way to know when the WAL file is written,
** so the wait is cut short in order that the caller will check frequently.
*/
static int watchWait(SQLiteRsync *p, int fdNotify, int ms){
#ifdef _WIN32
  HANDLE hIn = (HANDLE)_get_osfhandle(_fileno(p->pIn));
  DWORD nAvail = 0;
  sqlite3_sleep(ms<100 ? ms : 100);
  if( PeekNamedPipe(hIn, 0, 0, 0, &nAvail, 0) ) return nAvail>0;
  return GetLastError()==ERROR_BROKEN_PIPE;
#else
  struct pollfd a[2];
  int n = 1;
  int res = 0;
  a[0].fd = fileno(p->pIn);
  a[0].events = POLLIN;
  a[0].revents = 0;
  if( fdNotify>=0 ){
    a[1].fd = fdNotify;
    a[1].events = POLLIN;
    a[1].revents = 0;
    n = 2;
  }else if( ms>100 ){
    ms = 100;
  }
  if( poll(a, n, ms)<=0 ) return 0;
  if( a[0].revents ) res |= 0x01;
  if( n==2 && a[1].revents ){
    /* Discard the notification so that the next poll() will wait */
#if defined(WATCH_KQUEUE)
    struct kevent ev;
    struct timespec noWait = {0, 0};
    kevent(fdNotify, 0, 0, &ev, 1, &noWait);
#else
    char buf[1000];
    while( read(fdNotify, buf, sizeof(buf))>0 ){}
#endif
    res |= 0x02;
  }
  return res;
#endif
}

/*
** Run the origin side of --continuous.  This routine is called after the
** replica has been made into a copy of the snapshot seen by the read
** transaction that is open on p->db.  It does not return until an error
** occurs, or the replica goes away, or a signal is received.
*/
static void originWatch(SQLiteRsync *p){
  sqlite3 *dbAlt = 0;           /* The other database connection */
  sqlite3 *dbOld;               /* Connection holding the old transaction */
  unsigned int nFrame = 0;      /* WAL frames in the replica's snapshot */
  unsigned int nNew = 0;        /* WAL frames in the new snapshot */
  unsigned int nPage = 0;       /* Size of the origin database in pages */
  u8 aSalt[8];                  /* WAL salt for the replica's snapshot */
  u8 aNew[8];                   /* WAL salt for the new snapshot */
  int fdNotify;                 /* Readable when the WAL file is written */
  int nQuick = 0;               /* Number of short waits remaining */
  int bCkpt = 1;                /* True if a checkpoint might be useful */
  unsigned int nOver = 0;       /* nFrame when the WAL first passed mxWal */
  int bNoWait = 1;              /* True to skip the next wait */
  sqlite3_int64 mxWal = p->mxWal ? p->mxWal : WATCH_MAX_WAL;
  unsigned int nTimeout = watchTimeout(p);
  sqlite3_int64 msBeat;         /* Milliseconds between keep-alives */
  sqlite3_int64 tmBeat;         /* When the last keep-alive was sent */
  sqlite3_int64 tmAsked = 0;    /* Oldest unanswered keep-alive, or 0 */
  sqlite3_int64 tmDue = 0;      /* The answer is late after this time */
  unsigned int nLast = 0;       /* Pages sent since the last answer */
  int rcCkpt = SQLITE_OK;       /* Failure of the last checkpoint, if any */
  int rc;

  int msWait;                   /* Longest wait between checks */
  msBeat = (nTimeout>=10 ? 100 : 250)*(sqlite3_int64)nTimeout;
  msWait = msBeat>=2000 ? 1000 : (int)(msBeat/2);
  /* Send the first keep-alive at once, without waiting (bNoWait).  Its
  ** answer shows that the replica has committed the first copy, which may
  ** take a while. */
  tmBeat = currentTime() - msBeat;
  nLast = p->nPageSent;
  if( p->nErr || p->nWrErr ) return;
  if( walPosition(p, &nFrame, aSalt) ) return;
  runSql(p, "CREATE TEMP TABLE newPage(pgno INTEGER PRIMARY KEY)");
  rc = sqlite3_open_v2(p->zOrigin, &dbAlt, SQLITE_OPEN_READWRITE, 0);
  if( rc==SQLITE_OK ) sqlite3_busy_timeout(dbAlt, 5000);
  if( rc ){
    reportError(p, "cannot open origin \"%s\": %s",
                p->zOrigin, sqlite3_errmsg(dbAlt));
    sqlite3_close(dbAlt);
    return;
  }
#ifdef SQLITE_HAS_CODEC
  if( setKey(p, dbAlt, &p->originKey) ){
    sqlite3_close(dbAlt);
    return;
  }
#endif
  dbOld = p->db;
  p->db = dbAlt;
  runSql(p, "CREATE TEMP TABLE newPage(pgno INTEGER PRIMARY KEY)");
  p->db = dbOld;
  fdNotify = watchOpen(
                sqlite3_filename_wal(sqlite3_db_filename(p->db,"main")));
  signal(SIGINT, watchSignal);
  signal(SIGTERM, watchSignal);
#ifndef _WIN32
  signal(SIGALRM, watchAlarm);
#endif

  while( p->nErr==0 && p->nWrErr==0 && !watchStop ){
    int w;
    /* Right after the WAL is written, the commit usually becomes visible
    ** within a millisecond, so the first two quick checks are 1 ms apart */
    int ms = nQuick>=4 ? 1 : nQuick ? 10 : msWait;
    w = watchWait(p, fdNotify, bNoWait ? 0 : ms);
    bNoWait = 0;
    if( w & 0x01 ){
      /* Read one message and then carry on, so that a replica that
      ** sends without pause cannot keep the origin from its other work.
      ** Do not wait for ever on a replica that stops part way through
      ** a message, as the read transaction prevents a WAL reset. */
      int c;
      unsigned int n = 1;
      watchAlarmText("the replica took too long to send a message;"
                     " stopping\n");
      watchDeadline(nTimeout);
      c = readByte(p);
      if( c==REPLICA_MSG || c==REPLICA_ERROR ) n = readAndDisplayMessage(p,c);
      watchDeadline(0);
      if( c==EOF ){
        /* A remote replica side's own messages go to /dev/null, so say
        ** at least that the connection has gone */
        reportError(p, "the connection to the replica closed unexpectedly");
      }
      if( c!=REPLICA_MSG ) break;
      /* Any message from the replica shows that it is still there.  An
      ** empty one answers a keep-alive, which the replica does only once
      ** it has committed the first copy. */
      tmAsked = 0;
      nLast = 0;
      if( n==0 ) p->bSynced = 1;
    }
    watchAlarmText("the replica took too long to accept data; stopping\n");
    if( w & 0x02 ){
      /* The new frames might not be visible to readers yet.  Check back
      ** a few times in quick succession. */
      nQuick = 5;
    }else if( nQuick ){
      nQuick--;
    }

    /* Until the replica answers the first keep-alive, which shows that it
    ** has committed the first copy, hold the read transaction of that
    ** copy and send nothing more.  Otherwise an error in a later
    ** transaction could stop -c before it is known whether the replica
    ** holds the first copy. */
    if( p->bSynced ){
      /* Start a new read transaction on the idle connection */
      dbOld = p->db;
      p->db = dbAlt;
      dbAlt = dbOld;
      runSql(p, "BEGIN");

      /* Read something before calling sqlite3_snapshot_get().  A
      ** transaction started by sqlite3_snapshot_get() always prevents a
      ** WAL reset. */
      if( runSqlReturnUInt(p, &nPage, "PRAGMA page_count") ) break;
      if( walPosition(p, &nNew, aNew) ) break;

      if( nNew!=nFrame || memcmp(aNew, aSalt, 8)!=0 ){
        /* Send whatever has changed since the old transaction */
        unsigned int nBefore = p->nPageSent;
        if( memcmp(aNew, aSalt, 8)!=0 ){
          /* The WAL has been reset.  Every frame is new. */
          nFrame = 0;
        }
        recordWalPages(p, nFrame+1, nNew, aNew);
        sendNewPages(p, nPage);
        if( p->nPageSent!=nBefore ){
          /* The replica may commit this before it reads a keep-alive, so
          ** allow as long for the answer as for sending the transaction */
          sqlite3_int64 tmEnd;
          nLast += p->nPageSent - nBefore;
          tmEnd = currentTime()
                + 1000*(sqlite3_int64)watchSendTimeout(p, nLast);
          if( tmAsked && tmEnd>tmDue ) tmDue = tmEnd;
        }
        nFrame = nNew;
        memcpy(aSalt, aNew, 8);
        if( nFrame>=WATCH_CKPT_FRAMES ){
          /* A writer that commits faster than this loop notices it never
          ** leaves a quiet moment, and its own checkpoints cannot pass
          ** the older read transaction.  So checkpoint now, after every
          ** transaction, as a writer would, and start a new read
          ** transaction without waiting, so that a later commit can
          ** reset the WAL.  This checkpoint may be cut short by the
          ** writer's own, so keep the one for a quiet moment too. */
          bNoWait = 1;
        }
        bCkpt = 1;
        nQuick = 5;
      }else if( bCkpt && nQuick==0 && nFrame>=WATCH_CKPT_FRAMES ){
        /* The origin has gone quiet.  Run a checkpoint below, then start
        ** a new read transaction without waiting. */
        bCkpt = 0;
        bNoWait = 1;
      }
      /* Stop if the WAL is over the limit and has grown by more than a
      ** quarter of the limit since it first went over. */
      {
        sqlite3_int64 szFrame = p->szPage + 24;
        if( 32 + nFrame*szFrame <= mxWal ){
          nOver = 0;
        }else if( nOver==0 || nFrame<nOver ){
          nOver = nFrame;
        }else if( (nFrame-nOver)*szFrame > mxWal/4 ){
          reportError(p, "the WAL of the origin has grown past %lld bytes;"
                         " stopping", mxWal);
        }
      }

      /* End the old read transaction, even if nothing has changed, so
      ** that it does not prevent a WAL reset. */
      sqlite3_exec(dbOld, "COMMIT", 0, 0, 0);
    }

    /* Send an empty ORIGIN_MSG now and then, so that the replica knows
    ** that the origin is still there.  The replica answers each one, and
    ** the origin stops if the answer is late, as the replica or the
    ** connection may be gone.  A clock that has gone backwards also sends
    ** one, and restarts the wait for an answer.  So does a checkpoint,
    ** which may take a while. */
    {
      sqlite3_int64 tmNow = currentTime();
      if( tmAsked && tmNow<tmAsked ) tmAsked = 0;
      if( p->nErr==0 && tmAsked && tmNow>tmDue ){
        reportError(p, "the replica stopped answering; stopping");
      }
      if( p->nErr==0
       && (tmNow-tmBeat>=msBeat || tmNow<tmBeat || bNoWait)
      ){
        watchDeadline(nTimeout);
        writeByte(p, ORIGIN_MSG);
        writeUint32(p, 0);
        fflush(p->pOut);
        watchDeadline(0);
        tmBeat = tmNow;
        if( tmAsked==0 ){
          tmAsked = tmNow;
          tmDue = tmNow + 1000*(sqlite3_int64)watchSendTimeout(p, nLast);
        }
      }
      if( bNoWait && p->nErr==0 ){
        /* Any answer waits unread during the checkpoint, so allow that
        ** much longer for it */
        sqlite3_int64 tmEnd;
        if( p->bCkptFault ){
          rc = SQLITE_IOERR;
        }else{
          rc = sqlite3_wal_checkpoint_v2(dbOld, "main",
                                         SQLITE_CHECKPOINT_PASSIVE, 0, 0);
        }
        if( rc==SQLITE_OK || rc==SQLITE_BUSY || rc==SQLITE_LOCKED ){
          /* Busy means another checkpoint is running: no harm */
          rcCkpt = SQLITE_OK;
        }else if( rc!=rcCkpt ){
          /* Say so once for each new failure.  Replication goes on, as
          ** the replica still gets every transaction, and the WAL limit
          ** stops it if the WAL keeps growing. */
          rcCkpt = rc;
          watchDeadline(nTimeout);
          infoMsg(p, "warning: checkpoint of the origin failed: %s;"
                     " its WAL may grow", sqlite3_errstr(rc));
          watchDeadline(0);
        }
        tmEnd = currentTime();
        if( tmAsked && tmEnd>tmNow ) tmDue += tmEnd - tmNow;
      }
    }
  }

  if( fdNotify>=0 ) close(fdNotify);
  sqlite3_close(dbAlt);
}

/* End of the --continuous logic
*****************************************************************************/

/*
** Run the origin-side protocol.
**
** Begin by sending the ORIGIN_BEGIN message with two arguments,
** nPage, and szPage.  Then enter a loop responding to message from
** the replica:
**
**    REPLICA_BEGIN  iProtocol
**
**         An optional message sent by the replica in response to the
**         prior ORIGIN_BEGIN with a counter-proposal for the protocol
**         level.  If seen, try to reduce the protocol level to what is
**         requested and send a new ORGIN_BEGIN.
**
**    REPLICA_ERROR  size  text
**
**         Report an error from the replica and quit
**
**    REPLICA_END
**
**         The replica is terminating.  Stop processing now.
**
**    REPLICA_HASH  hash
**
**         The argument is the 20-byte SHA1 hash for the next page or
**         block of pages.  Hashes appear in sequential order with no gaps,
**         unless there is an intervening REPLICA_CONFIG message.
**
**    REPLICA_CONFIG   pgno   cnt
**
**         Set counters used by REPLICA_HASH.  The next hash will start
**         on page pgno and all subsequent hashes will cover cnt pages
**         each.  Note that for a multi-page hash, the hash value is
**         actually a hash of the individual page hashes.
**
**    REPLICA_READY
**
**         The replica has sent all the hashes that it intends to send.
**         This side (the origin) can now start responding with page
**         content for pages that do not have a matching hash or with
**         ORIGIN_DETAIL messages with requests for more detail.
*/
static void originSide(SQLiteRsync *p){
  int rc = 0;
  int c = 0;
  unsigned int nPage = 0;
  unsigned int iHash = 1;               /* Pgno for next hash to receive */
  unsigned int nHash = 1;               /* Number of pages per hash received */
  unsigned int mxHash = 0;              /* Maximum hash value received */
  unsigned int lockBytePage = 0;
  unsigned int szPg = 0;
  sqlite3_stmt *pCkHash = 0;            /* Verify hash on a single page */
  sqlite3_stmt *pCkHashN = 0;           /* Verify a multi-page hash */
  sqlite3_stmt *pInsHash = 0;           /* Record a bad hash */
  int bTimed = 0;                       /* 1: first copy, 2: after END */
  unsigned int nTimeout = 0;            /* Seconds for -c deadlines */
  sqlite3_int64 msBeat = 0;             /* Milliseconds between keep-alives */
  sqlite3_int64 tmWrote = 0;            /* When a keep-alive was last sent */
  char buf[200];

  p->isReplica = 0;
  if( p->bCommCheck ){
    infoMsg(p, "origin  zOrigin=%Q zReplica=%Q isRemote=%d protocol=%d",
               p->zOrigin, p->zReplica, p->isRemote, p->iProtocol);
    writeByte(p, ORIGIN_END);
    fflush(p->pOut);
  }else{
    /* Open the ORIGIN database. */
    rc = sqlite3_open_v2(p->zOrigin, &p->db, SQLITE_OPEN_READWRITE, 0);
    if( rc ){
      reportError(p, "cannot open origin \"%s\": %s",
                  p->zOrigin, sqlite3_errmsg(p->db));
      closeDb(p);
      return;
    }
#ifdef SQLITE_HAS_CODEC
    if( setKey(p, p->db, &p->originKey) ){
      closeDb(p);
      return;
    }
#endif
    /* Wait out a lock held for a moment by another connection */
    sqlite3_busy_timeout(p->db, 5000);
    hashRegister(p);
    runSql(p, "BEGIN");
    if( p->bWalOnly || p->bWatch ){
      /* If the query fails (for example "database is locked", when
      ** another process holds the origin with locking_mode=EXCLUSIVE),
      ** that error is the one to report, not a wrong journal mode. */
      if( runSqlReturnText(p, buf, "PRAGMA journal_mode")==0
       && sqlite3_stricmp(buf,"wal")!=0
      ){
        reportError(p, "Origin database is not in WAL mode");
      }
    }
    if( p->nErr==0 ){
      runSqlReturnUInt(p, &nPage, "PRAGMA page_count");
    }
    if( p->nErr==0 ){
      runSqlReturnUInt(p, &szPg, "PRAGMA page_size");
    }
#ifdef SQLITE_HAS_CODEC
    /* An encrypted replica has a nonce of its own in the reserved bytes of
    ** each page, so leave those bytes out of the comparison */
    if( p->nErr==0 && (p->bSkipReserve || p->replicaKey.zPragma) ){
      p->nSkip = reservedBytes(p, "main");
    }
#endif
  
    if( p->nErr==0 ){
      /* Send the ORIGIN_BEGIN message */
      writeByte(p, ORIGIN_BEGIN);
      writeByte(p, p->iProtocol);
      writePow2(p, szPg);
      writeUint32(p, nPage);
      fflush(p->pOut);
      if( p->zDebugFile ){
        debugMessage(p, "-> ORIGIN_BEGIN %u %u %u\n", p->iProtocol,szPg,nPage);
      }
      p->nPage = nPage;
      p->szPage = szPg;
      lockBytePage = (1<<30)/szPg + 1;
    }
    if( (p->bWatch || p->iProtocol>=3) && p->nErr==0 ){
      /* Do not wait for ever on a replica that stops during the copy
      ** (with -c, the read transaction also prevents a WAL reset).
      ** A protocol 2 replica knows no keep-alives, so a plain sync with
      ** one has no deadlines, as before. */
      nTimeout = watchTimeout(p);
      msBeat = (nTimeout>=10 ? 100 : 250)*(sqlite3_int64)nTimeout;
      tmWrote = currentTime() - msBeat;   /* The first one at once */
      bTimed = 1;
#ifndef _WIN32
      signal(SIGALRM, watchAlarm);
#endif
      watchAlarmText("the replica took too long to send its hashes;"
                     " stopping\n");
      watchDeadline(nTimeout);
    }
  }
  
  /* Respond to message from the replica */
  while( p->nErr<=p->nWrErr && (c = readByte(p))!=EOF && c!=REPLICA_END ){
    if( bTimed==1 && p->nErr==0 && p->iProtocol>=3
     && (c==REPLICA_HASH || c==REPLICA_CONFIG || c==REPLICA_READY)
     && currentTime()-tmWrote>=msBeat
    ){
      /* While the replica waits for this side to check its hashes, send
      ** it an empty ORIGIN_MSG now and then, so that it does not give up.
      ** The first one, sent once the replica has accepted the protocol
      ** and before any page, tells it to start its own deadlines. */
      writeByte(p, ORIGIN_MSG);
      writeUint32(p, 0);
      fflush(p->pOut);
      tmWrote = currentTime();
      if( p->bStallOrigin ){
        /* Testing only: send nothing more */
        watchDeadline(0);
        while( readByte(p)!=EOF ){}
        break;
      }
    }
    switch( c ){
      case REPLICA_BEGIN: {
        /* This message is only sent if the replica received an origin-protocol
        ** that is larger than what it knows about.  The replica sends back
        ** a counter-proposal of an earlier protocol which the origin can
        ** accept by resending a new ORIGIN_BEGIN. */
        u8 newProtocol = readByte(p);
        if( p->zDebugFile ){
          debugMessage(p, "<- REPLICA_BEGIN %d\n", (int)newProtocol);
        }
        if( p->bWatch && newProtocol<3 ){
          reportError(p, "the replica does not support --continuous");
        }else if( newProtocol < p->iProtocol ){
          p->iProtocol = newProtocol;
          if( newProtocol<3 && bTimed ){
            /* An older replica: no keep-alives and no deadlines */
            watchDeadline(0);
            bTimed = 0;
          }
          writeByte(p, ORIGIN_BEGIN);
          writeByte(p, p->iProtocol);
          writePow2(p, p->szPage);
          writeUint32(p, p->nPage);
          fflush(p->pOut);
          if( p->zDebugFile ){
            debugMessage(p, "-> ORIGIN_BEGIN %d %d %u\n", p->iProtocol,
                         p->szPage, p->nPage);
          }
        }else{
          reportError(p, "Invalid REPLICA_BEGIN reply");
        }
        break;
      }
      case REPLICA_MSG:
      case REPLICA_ERROR: {
        readAndDisplayMessage(p, c);
        break;
      }
      case REPLICA_CONFIG: {
        readUint32(p, &iHash);
        readUint32(p, &nHash);
        if( p->zDebugFile ){
          debugMessage(p, "<- REPLICA_CONFIG %u %u\n", iHash, nHash);
        }
        /* A count of 0 would hash the same page for ever */
        if( iHash==0 || nHash==0 ){
          reportError(p, "invalid REPLICA_CONFIG %u %u", iHash, nHash);
        }
        break;
      }
      case REPLICA_HASH: {
        int bMatch = 0;
        sqlite3_int64 iLast;
        if( pCkHash==0 ){
          runSql(p, "CREATE TEMP TABLE badHash("
                    " pgno INTEGER PRIMARY KEY,"
                    " sz INT)");
          pCkHash = prepareStmt(p,
            "SELECT hash(data)==?3 FROM sqlite_dbpage('main')"
            " WHERE pgno=?1"
          );
          if( pCkHash==0 ) break;
          pInsHash = prepareStmt(p, "INSERT INTO badHash VALUES(?1,?2)");
          if( pInsHash==0 ) break;
        }
        p->nHashSent++;
        readBytes(p, 20, buf);
        if( (sqlite3_int64)iHash + nHash > 0xffffffff ){
          /* Past the largest page number: the counters would wrap */
          reportError(p, "REPLICA_HASH past page %u", iHash);
          break;
        }
        if( nHash>1 ){
          if( pCkHashN==0 ){
            pCkHashN = prepareStmt(p,
              "WITH c(n) AS "
              "  (VALUES(?1) UNION ALL SELECT n+1 FROM c WHERE n<?2)"
              "SELECT agghash(hash(data))==?3"
               " FROM c CROSS JOIN sqlite_dbpage('main') ON pgno=n"
            );
            if( pCkHashN==0 ) break;
          }
          /* Pages past the end of the origin do not change the hash, so
          ** do not count up to a huge nHash sent by a faulty replica */
          iLast = (sqlite3_int64)iHash + nHash - 1;
          if( iLast>p->nPage ) iLast = p->nPage;
          sqlite3_bind_int64(pCkHashN, 1, iHash);
          sqlite3_bind_int64(pCkHashN, 2, iLast);
          sqlite3_bind_blob(pCkHashN, 3, buf, 20, SQLITE_STATIC);
          rc = sqlite3_step(pCkHashN);
          if( rc==SQLITE_ROW ){
            bMatch = sqlite3_column_int(pCkHashN,0);
          }else if( rc==SQLITE_ERROR ){
            reportError(p, "SQL statement [%s] failed: %s",
                        sqlite3_sql(pCkHashN), sqlite3_errmsg(p->db));
          }
          sqlite3_reset(pCkHashN);
        }else{
          sqlite3_bind_int64(pCkHash, 1, iHash);
          sqlite3_bind_blob(pCkHash, 3, buf, 20, SQLITE_STATIC);
          rc = sqlite3_step(pCkHash);
          if( rc==SQLITE_ERROR ){
            reportError(p, "SQL statement [%s] failed: %s",
                        sqlite3_sql(pCkHash), sqlite3_errmsg(p->db));
          }else if( rc==SQLITE_ROW && sqlite3_column_int(pCkHash,0) ){
            bMatch = 1;
          }
          sqlite3_reset(pCkHash);
        }
        if( p->zDebugFile ){
          debugMessage(p, "<- REPLICA_HASH %u %u %s %08x...\n",
              iHash, nHash,
              bMatch ? "match" : "fail",
              *(unsigned int*)buf
          );
        }
        if( !bMatch ){
          sqlite3_bind_int64(pInsHash, 1, iHash);
          sqlite3_bind_int64(pInsHash, 2, nHash);
          rc = sqlite3_step(pInsHash);
          if( rc!=SQLITE_DONE ){
            reportError(p, "SQL statement [%s] failed: %s",
                sqlite3_sql(pInsHash), sqlite3_errmsg(p->db));
          }
          sqlite3_reset(pInsHash);
        }
        if( iHash+nHash>mxHash ) mxHash = iHash+nHash;
        iHash += nHash;
        break;
      }
      case REPLICA_READY: {
        int nMulti = 0;
        sqlite3_stmt *pStmt;
        if( p->zDebugFile ){
          debugMessage(p, "<- REPLICA_READY\n");
        }
        p->nRound++;
        pStmt = prepareStmt(p,"SELECT pgno, sz FROM badHash WHERE sz>1");
        if( pStmt==0 ) break;
        while( sqlite3_step(pStmt)==SQLITE_ROW ){
          unsigned int pgno = (unsigned int)sqlite3_column_int64(pStmt,0);
          unsigned int cnt = (unsigned int)sqlite3_column_int64(pStmt,1);
          writeByte(p, ORIGIN_DETAIL);
          writeUint32(p, pgno);
          writeUint32(p, cnt);
          nMulti++;
          if( p->zDebugFile ){
            debugMessage(p, "-> ORIGIN_DETAIL %u %u\n", pgno, cnt);
          }
        }
        sqlite3_finalize(pStmt);
        if( nMulti ){
          runSql(p, "DELETE FROM badHash WHERE sz>1");
          writeByte(p, ORIGIN_READY);
          if( p->zDebugFile ) debugMessage(p, "-> ORIGIN_READY\n");
        }else{
          sqlite3_finalize(pCkHash);
          sqlite3_finalize(pCkHashN);
          sqlite3_finalize(pInsHash);
          pCkHash = 0;
          pCkHashN = 0;
          pInsHash = 0;
          if( mxHash<=p->nPage ){
            runSql(p, "WITH RECURSIVE c(n) AS"
                      " (VALUES(%d) UNION ALL SELECT n+1 FROM c WHERE n<%d)"
                      " INSERT INTO badHash SELECT n, 1 FROM c",
                      mxHash, p->nPage);
          }
          runSql(p, "DELETE FROM badHash WHERE pgno=%d", lockBytePage);
          if( bTimed ){
            /* As long to send the pages as for any later transaction */
            unsigned int nSend = 0;
            runSqlReturnUInt(p, &nSend, "SELECT count(*) FROM badHash");
            watchAlarmText("the replica took too long to accept data;"
                           " stopping\n");
            watchDeadline(watchSendTimeout(p, nSend));
          }
          pStmt = prepareStmt(p,
                 "SELECT pgno, data"
                 "  FROM badHash JOIN sqlite_dbpage('main') USING(pgno)");
          if( pStmt==0 ) break;
          while( (rc = pageStep(p, pStmt))==SQLITE_ROW
              && p->nErr==0
              && p->nWrErr==0
          ){
            unsigned int pgno = (unsigned int)sqlite3_column_int64(pStmt,0);
            const void *pContent = sqlite3_column_blob(pStmt, 1);
            if( pContent==0 || sqlite3_column_bytes(pStmt,1)!=(int)szPg ){
              reportError(p, "page %u of the origin is not %u bytes",
                          pgno, szPg);
              break;
            }
            writeByte(p, ORIGIN_PAGE);
            writeUint32(p, pgno);
            writeBytes(p, szPg, pContent);
            p->nPageSent++;
            if( p->zDebugFile ){
              debugMessage(p, "-> ORIGIN_PAGE %u\n", pgno);
            }
          }
          if( rc!=SQLITE_ROW && rc!=SQLITE_DONE && p->nErr==0 ){
            reportError(p, "SQL statement [%s] failed: %s",
                        sqlite3_sql(pStmt), sqlite3_errmsg(p->db));
          }
          sqlite3_finalize(pStmt);
          /* After an error, send no ORIGIN_TXN, so that the replica does
          ** not commit an incomplete copy */
          if( p->nErr==0 && p->nWrErr==0 ){
            writeByte(p, ORIGIN_TXN);
            writeUint32(p, nPage);
            if( p->zDebugFile ){
              debugMessage(p, "-> ORIGIN_TXN %u\n", nPage);
            }
            if( p->bWatch ){
              /* The replica is now a copy of the origin.  Keep it that way.
              ** originWatch() sets bSynced once the replica has committed. */
              fflush(p->pOut);
              watchDeadline(0);
              bTimed = 0;
              originWatch(p);
              /* Wait no longer than the timeout for the replica side to
              ** finish, and let a second Ctrl-C or SIGTERM end it at once.
              ** The deadline is cancelled once the replica side has
              ** exited. */
              signal(SIGINT, SIG_DFL);
              signal(SIGTERM, SIG_DFL);
              watchAlarmText("the replica side did not finish; stopping\n");
              watchDeadline(watchTimeout(p));
            }
          }
          writeByte(p, ORIGIN_END);
          if( bTimed ) bTimed = 2;
        }
        fflush(p->pOut);
        break;
      }
      default: {
        reportError(p, "Unknown message 0x%02x %lld bytes into conversation",
                       c, p->nIn);
        break;
      }
    }
    if( bTimed ){
      /* The deadline for the next message */
      if( bTimed==1 ){
        watchAlarmText("the replica took too long to send its hashes;"
                       " stopping\n");
      }else{
        watchAlarmText("the replica side did not finish; stopping\n");
      }
      watchDeadline(nTimeout);
    }
  }
  if( bTimed ) watchDeadline(0);

  if( pCkHash ) sqlite3_finalize(pCkHash);
  if( pCkHashN ) sqlite3_finalize(pCkHashN);
  if( pInsHash ) sqlite3_finalize(pInsHash);
  closeDb(p);
}

/*
** Send a REPLICA_HASH message for each entry in the sendHash table.
** The sendHash table looks like this:
**
**   CREATE TABLE sendHash(
**      fpg INTEGER PRIMARY KEY,   -- Page number of the hash
**      npg INT                    -- Number of pages in this hash
**   );
**
** If iHash is page number for the next page that the origin will
** be expecting, and nHash is the number of pages that the origin will
** be expecting in the hash that follows.  Send a REPLICA_CONFIG message
** if either of these values if not correct.
*/
static void sendHashMessages(
  SQLiteRsync *p,       /* The replica-side of the sync */
  unsigned int iHash,   /* Next page expected by origin */
  unsigned int nHash    /* Next number of pages expected by origin */
){
  sqlite3_stmt *pStmt;
  sqlite3_int64 tmFlush = currentTime();
  pStmt = prepareStmt(p,
    "SELECT if(npg==1,"
    "  (SELECT hash(data) FROM sqlite_dbpage('replica') WHERE pgno=fpg),"
    "  (WITH RECURSIVE c(n) AS"
    "     (SELECT fpg UNION ALL SELECT n+1 FROM c WHERE n<fpg+npg-1)"
    "   SELECT agghash(hash(data))"
    "     FROM c CROSS JOIN sqlite_dbpage('replica') ON pgno=n)) AS hash,"
    "  fpg,"
    "  npg"
    " FROM sendHash ORDER BY fpg"
  );
  while( sqlite3_step(pStmt)==SQLITE_ROW && p->nErr==0 && p->nWrErr==0 ){
    const unsigned char *a = sqlite3_column_blob(pStmt, 0);
    unsigned int pgno = (unsigned int)sqlite3_column_int64(pStmt, 1);
    unsigned int npg = (unsigned int)sqlite3_column_int64(pStmt, 2);
    if( pgno!=iHash || npg!=nHash ){
      writeByte(p, REPLICA_CONFIG);
      writeUint32(p, pgno);
      writeUint32(p, npg);
      if( p->zDebugFile ){
        debugMessage(p, "-> REPLICA_CONFIG %u %u\n", pgno, npg);
      }
    }
    if( a==0 ){
      if( p->zDebugFile ){
        debugMessage(p, "# Oops: No hash for %u %u\n", pgno, npg);
      }
    }else{
      writeByte(p, REPLICA_HASH);
      writeBytes(p, 20, a);
      if( p->zDebugFile ){
        debugMessage(p, "-> REPLICA_HASH %u %u (%08x...)\n",
        pgno, npg, *(unsigned int*)a);
      }
    }
    p->nHashSent++;
    iHash = pgno + npg;
    nHash = npg;
    if( currentTime()-tmFlush>=1000 ){
      /* With -c the origin gives up if nothing arrives for too long */
      fflush(p->pOut);
      tmFlush = currentTime();
    }
  }
  sqlite3_finalize(pStmt);
  runSql(p, "DELETE FROM sendHash");
  writeByte(p, REPLICA_READY);
  fflush(p->pOut);
  p->nRound++;
  if( p->zDebugFile ) debugMessage(p, "-> REPLICA_READY\n");
}

/*
** Make entries in the sendHash table to send hashes for
** npg (mnemonic: Number of PaGes) pages starting with fpg
** (mnemonic: First PaGe).
*/
static void subdivideHashRange(
  SQLiteRsync *p,       /* The replica-side of the sync */
  unsigned int fpg,     /* First page of the range */
  unsigned int npg      /* Number of pages */
){
  unsigned int nChunk;   /* How many pages to request per hash */
  sqlite3_uint64 iEnd;   /* One more than the last page */
  if( npg<=30 ){
    nChunk = 1;
  }else if( npg<=1000 ){
    nChunk = 30;
  }else{
    nChunk = 1000;
  }
  iEnd = fpg;
  iEnd += npg;
  runSql(p,
    "WITH RECURSIVE c(n) AS"
    "  (VALUES(%u) UNION ALL SELECT n+%u FROM c WHERE n<%llu)"
    "REPLACE INTO sendHash(fpg,npg)"
    " SELECT n, min(%llu-n,%u) FROM c",
    fpg, nChunk, iEnd-nChunk, iEnd, nChunk
  );
}

/*
** For testing only (--stall-replica): send the start of a REPLICA_MSG
** and no more, then read and discard everything until the origin side
** goes away.  The origin side waits for the rest of the message.
*/
static void replicaStall(SQLiteRsync *p){
  replicaDeadline(p, 0);
  writeByte(p, REPLICA_MSG);
  writeUint32(p, 100);
  writeBytes(p, 10, "incomplete");
  fflush(p->pOut);
  while( readByte(p)!=EOF ){}
}

#ifndef _WIN32
/*
** For testing only (--flood-replica): send empty REPLICA_MSG messages
** for as long as nothing arrives from the origin.  The input is
** unbuffered with this option, so that poll() sees all of it.
*/
static void replicaFlood(SQLiteRsync *p){
  struct pollfd a[2];
  a[0].fd = fileno(p->pIn);
  a[0].events = POLLIN;
  a[1].fd = fileno(p->pOut);
  a[1].events = POLLOUT;
  while( p->nErr==0 && p->nWrErr==0 ){
    a[0].revents = a[1].revents = 0;
    if( poll(a, 2, -1)<0 ){
      if( errno==EINTR ) continue;
      return;
    }
    if( a[0].revents || (a[1].revents & ~POLLOUT)!=0 ) return;
    writeByte(p, REPLICA_MSG);
    writeUint32(p, 0);
    fflush(p->pOut);
  }
}
#endif

/*
** With --continuous, after a transaction is committed: report an error
** and return 1 if another connection has written the replica since,
** as later pages from the origin were chosen to fit the replica as it
** was then.  iDataVersion is replica.data_version after that COMMIT.  A
** TRUNCATE checkpoint by another connection also changes data_version,
** and is refused too: a needless stop, but never a damaged replica.
*/
static int replicaChanged(SQLiteRsync *p, unsigned int iDataVersion){
  unsigned int iNow = 0;
  if( p->nErr ) return 1;
  runSqlReturnUInt(p, &iNow, "PRAGMA replica.data_version");
  if( p->nErr ) return 1;
  if( iNow!=iDataVersion ){
    reportError(p, "the replica was written by another connection "
                   "and no longer matches the origin");
    return 1;
  }
  return 0;
}

/*
** Run the replica-side protocol.  The protocol is passive in the sense
** that it only response to message from the origin side.
**
**    ORIGIN_BEGIN  idProtocol szPage nPage
**
**         The origin is reporting the protocol version number, the size of
**         each page in the origin database (sent as a single-byte power-of-2),
**         and the number of pages in the origin database.
**         This procedure checks compatibility, and if everything is ok,
**         it starts sending hashes back to the origin using REPLICA_HASH
**         and/or REPLICA_CONFIG message, followed by a single REPLICA_READY.
**         REPLICA_CONFIG is only sent if the protocol is 2 or greater.
**
**    ORIGIN_ERROR  size  text
**
**         Report an error and quit.
**
**    ORIGIN_DETAIL  pgno  cnt
**
**         The origin reports that a multi-page hash starting at pgno and
**         spanning cnt pages failed to match.  The origin is requesting
**         details (more REPLICA_HASH message with a smaller cnt).  The
**         replica must wait on ORIGIN_READY before sending its reply.
**
**    ORIGIN_READY
**
**         After sending one or more ORIGIN_DETAIL messages, the ORIGIN_READY
**         is sent by the origin to indicate that it has finished sending
**         requests for detail and is ready for the replicate to reply
**         with a new round of REPLICA_CONFIG and REPLICA_HASH messages.
**
**    ORIGIN_PAGE  pgno  content
**
**         Once the origin believes it knows exactly which pages need to be
**         updated in the replica, it starts sending those pages using these
**         messages.  These messages will only appear immediately after
**         REPLICA_READY.  The origin never mixes ORIGIN_DETAIL and
**         ORIGIN_PAGE messages in the same batch.
**
**    ORIGIN_TXN   pgno
**
**         Close the update transaction.  The total database size is pgno
**         pages.
**
**    ORIGIN_END
**
**         Expect no more transmissions from the origin.
*/
static void replicaSide(SQLiteRsync *p){
  int c;
  sqlite3_stmt *pIns = 0;
  char eJMode = 0;               /* Journal mode prior to sync */
  unsigned int iDataVersion = 0; /* replica.data_version after last COMMIT */
  unsigned int nReplicaPage = 0; /* Pages in the replica before the sync */
#ifdef SQLITE_HAS_CODEC
  int bNew = 0;                  /* The replica was empty before the sync */
#endif
  char buf[65536];

  p->isReplica = 1;
  if( p->bFlood ) setvbuf(p->pIn, 0, _IONBF, 0);
  if( p->bCommCheck ){
    infoMsg(p, "replica zOrigin=%Q zReplica=%Q isRemote=%d protocol=%d",
               p->zOrigin, p->zReplica, p->isRemote, p->iProtocol);
    writeByte(p, REPLICA_END);
    fflush(p->pOut);
  }
  if( p->iProtocol<=0 ) p->iProtocol = PROTOCOL_VERSION;

  /* Respond to message from the origin.  The origin will initiate the
  ** the conversation with an ORIGIN_BEGIN message.
  */
  while( p->nErr<=p->nWrErr ){
#ifndef _WIN32
    if( p->bFlood && p->bSynced ) replicaFlood(p);
#endif
    replicaDeadline(p, 1);
    c = readByte(p);
    if( c==EOF && p->bWatch && p->bSynced && p->nErr==0 ){
      /* A remote origin side's own messages go to /dev/null, so say at
      ** least that the connection has gone */
      reportError(p, "the connection to the origin closed unexpectedly");
    }
    if( c==EOF || c==ORIGIN_END ) break;
    switch( c ){
      case ORIGIN_MSG:
      case ORIGIN_ERROR: {
        if( readAndDisplayMessage(p, c)!=0 || c!=ORIGIN_MSG || p->nErr ){
          break;
        }
        if( p->bSynced ){
          /* Answer a keep-alive, so that the origin knows that the
          ** replica is still there.  Check first that no other connection
          ** has written the replica, so that a quiet origin does not
          ** leave that unnoticed until its next transaction. */
          if( replicaChanged(p, iDataVersion) ) break;
          writeByte(p, REPLICA_MSG);
          writeUint32(p, 0);
          fflush(p->pOut);
        }else if( p->db && !p->bFirstCopy ){
          /* Only an origin with deadlines of its own sends keep-alives
          ** during the first copy.  From now on, do not wait for ever on
          ** it. */
          watchAlarmText("the origin sent no data for too long; stopping\n");
#ifndef _WIN32
          signal(SIGALRM, watchAlarm);
#endif
          p->bFirstCopy = 1;
        }
        break;
      }
      case ORIGIN_BEGIN: {
        unsigned int nOPage = 0;
        unsigned int nRPage = 0, szRPage = 0;
        unsigned int szOPage = 0;
        int rc = 0;
        u8 iProtocol;

        closeDb(p);
        pIns = 0;
        iProtocol = readByte(p);
        szOPage = readPow2(p);
        readUint32(p, &nOPage);
        if( p->zDebugFile ){
          debugMessage(p, "<- ORIGIN_BEGIN %d %d %u\n", iProtocol, szOPage,
                       nOPage);
        }
        if( p->nErr ) break;
        replicaDeadline(p, 0);
        if( iProtocol>p->iProtocol ){
          /* If the protocol version on the origin side is larger, send back
          ** a REPLICA_BEGIN message with the protocol version number of the
          ** replica side.  This gives the origin an opportunity to resend
          ** a new ORIGIN_BEGIN with a reduced protocol version. */
          writeByte(p, REPLICA_BEGIN);
          writeByte(p, p->iProtocol);
          fflush(p->pOut);
          if( p->zDebugFile ){
            debugMessage(p, "-> REPLICA_BEGIN %u\n", p->iProtocol);
          }
          break;
        }
        p->iProtocol = iProtocol;
        p->nPage = nOPage;
        p->szPage = szOPage;
        rc = sqlite3_open(":memory:", &p->db);
        if( rc ){
          reportError(p, "cannot open in-memory database: %s",
                      sqlite3_errmsg(p->db));
          closeDb(p);
          pIns = 0;
          break;
        }
#ifdef SQLITE_HAS_CODEC
        /* The ATTACH below gives the replica the key of the main database */
        if( setKey(p, p->db, &p->replicaKey) ){
          closeDb(p);
          pIns = 0;
          break;
        }
#endif
        sqlite3_db_config(p->db, SQLITE_DBCONFIG_WRITABLE_SCHEMA, 1, 0);
        /* Wait out a reader of the replica that holds a lock for a moment */
        sqlite3_busy_timeout(p->db, 5000);
#ifdef SQLITE_HAS_CODEC
        attachReplica(p, 1);
#else
        runSql(p, "ATTACH %Q AS 'replica'", p->zReplica);
#endif
        if( p->wrongEncoding ){
          p->wrongEncoding = 0;
          runSql(p, "PRAGMA encoding=utf16le");
#ifdef SQLITE_HAS_CODEC
          attachReplica(p, 1);
#else
          runSql(p, "ATTACH %Q AS 'replica'", p->zReplica);
#endif
          if( p->wrongEncoding ){
            p->wrongEncoding = 0;
            runSql(p, "PRAGMA encoding=utf16be");
#ifdef SQLITE_HAS_CODEC
            attachReplica(p, 0);
#else
            runSql(p, "Attach %Q AS 'replica'", p->zReplica);
#endif
          }
        }
        if( p->nErr ){
          closeDb(p);
          pIns = 0;
          break;
        }
        runSql(p,
          "CREATE TABLE sendHash("
          "  fpg INTEGER PRIMARY KEY,"   /* The page number of hash to send */
          "  npg INT"                    /* Number of pages in this hash */
          ")"
        );
        hashRegister(p);
        if( runSqlReturnUInt(p, &nRPage, "PRAGMA replica.page_count") ){
          break;
        }
#ifdef SQLITE_HAS_CODEC
        bNew = nRPage==0;
#endif
        if( nRPage==0 ){
          runSql(p, "PRAGMA replica.page_size=%u", szOPage);
          runSql(p, "SELECT * FROM replica.sqlite_schema");
        }
        runSql(p, "BEGIN IMMEDIATE");
        runSqlReturnText(p, buf, "PRAGMA replica.journal_mode");
        if( strcmp(buf, "wal")!=0 ){
          if( p->bWalOnly && nRPage>0 ){
            reportError(p, "replica is not in WAL mode");
            break;
          }
          eJMode = 1;      /* Non-WAL mode prior to sync */
        }else{
          eJMode = 2;      /* WAL-mode prior to sync */
        }
        runSqlReturnUInt(p, &nRPage, "PRAGMA replica.page_count");
        runSqlReturnUInt(p, &szRPage, "PRAGMA replica.page_size");
        nReplicaPage = nRPage;
#ifdef SQLITE_HAS_CODEC
        if( p->replicaKey.zPragma ) p->nSkip = reservedBytes(p, "replica");
#endif
        if( szRPage!=szOPage ){
          reportError(p, "page size mismatch; origin is %d bytes and "
                         "replica is %d bytes", szOPage, szRPage);
          break;
        }
        if( p->iProtocol<2 || nRPage<=100 ){
          runSql(p,
            "WITH RECURSIVE c(n) AS"
              "(VALUES(1) UNION ALL SELECT n+1 FROM c WHERE n<%d)"
            "INSERT INTO sendHash(fpg, npg) SELECT n, 1 FROM c",
            nRPage);
        }else{
          runSql(p,"INSERT INTO sendHash VALUES(1,1)");
          subdivideHashRange(p, 2, nRPage-1);
        }
        if( p->bStallHash ){
          /* Testing only: send no hashes, and wait for the origin to go */
          while( readByte(p)!=EOF ){}
          p->nErr++;
          break;
        }
        sendHashMessages(p, 1, 1);
        runSql(p, "PRAGMA writable_schema=ON");
        break;
      }
      case ORIGIN_DETAIL: {
        unsigned int fpg, npg;
        readUint32(p, &fpg);
        readUint32(p, &npg);
        if( p->zDebugFile ){
          debugMessage(p, "<- ORIGIN_DETAIL %u %u\n", fpg, npg);
        }
        if( p->nErr ) break;
        /* The origin only asks about pages that the replica sent hashes
        ** for.  An empty range would never end in subdivideHashRange(). */
        if( npg==0 || fpg==0 || fpg>nReplicaPage ){
          reportError(p, "invalid ORIGIN_DETAIL %u %u for a replica of"
                         " %u pages", fpg, npg, nReplicaPage);
          break;
        }
        if( npg>nReplicaPage-fpg+1 ) npg = nReplicaPage-fpg+1;
        subdivideHashRange(p, fpg, npg);
        break;
      }
      case ORIGIN_READY: {
        if( p->zDebugFile ){
          debugMessage(p, "<- ORIGIN_READY\n");
        }
        replicaDeadline(p, 0);
        sendHashMessages(p, 0, 0);
        break;
      }
      case ORIGIN_TXN: {
        unsigned int nOPage = 0;
        readUint32(p, &nOPage);
        replicaDeadline(p, 0);
        if( p->zDebugFile ){
          debugMessage(p, "<- ORIGIN_TXN %u\n", nOPage);
        }
        if( p->db==0 || sqlite3_get_autocommit(p->db) ){
          reportError(p, "ORIGIN_TXN received outside a transaction");
          break;
        }
        if( pIns==0 ){
          /* Nothing has changed */
          runSql(p, "COMMIT");
        }else if( p->nErr ){
          runSql(p, "ROLLBACK");
        }else{
          if( nOPage<0xffffffff ){
            int rc;
            sqlite3_bind_int64(pIns, 1, nOPage+1);
            sqlite3_bind_null(pIns, 2);
            rc = sqlite3_step(pIns);
            if( rc!=SQLITE_DONE ){
              reportError(p,
                  "SQL statement [%s] failed (pgno=%u, data=NULL): %s",
                  sqlite3_sql(pIns), nOPage, sqlite3_errmsg(p->db));
            }
            sqlite3_reset(pIns);
          }
          p->nPage = nOPage;
          runSql(p, "COMMIT");
        }
        if( p->nErr==0 ){
          runSqlReturnUInt(p, &iDataVersion, "PRAGMA replica.data_version");
          if( !p->bSynced ){
            watchAlarmText("the origin sent no data for too long; stopping\n");
#ifndef _WIN32
            signal(SIGALRM, watchAlarm);
#endif
          }
          p->bSynced = 1;
          if( p->bStall ) replicaStall(p);
        }
        break;
      }
      case ORIGIN_PAGE: {
        unsigned int pgno = 0;
        int rc;
        if( p->msDelay ) sqlite3_sleep((int)p->msDelay);
        readUint32(p, &pgno);
        if( p->zDebugFile ){
          debugMessage(p, "<- ORIGIN_PAGE %u\n", pgno);
        }
        if( p->nErr ) break;
        if( p->db==0 ){
          reportError(p, "ORIGIN_PAGE received before ORIGIN_BEGIN");
          break;
        }
        if( sqlite3_get_autocommit(p->db) ){
          /* A prior ORIGIN_TXN has already committed.  This page is the
          ** start of a new transaction from an origin running --continuous.
          ** Refuse it if another connection has written the replica since
          ** that COMMIT. */
          replicaDeadline(p, 0);
          runSql(p, "BEGIN IMMEDIATE");
          if( replicaChanged(p, iDataVersion) ) break;
          replicaDeadline(p, 1);
        }
        readBytes(p, p->szPage, buf);
        if( p->nErr ) break;
#ifdef SQLITE_HAS_CODEC
        if( pgno==1 && p->replicaKey.zPragma
         && matchReserve(p, (u8)buf[20], bNew && p->nPageSent==0)
        ){
          break;
        }
#endif
        if( pIns==0 ){
          pIns = prepareStmt(p,
            "INSERT INTO sqlite_dbpage(pgno,data,schema)VALUES(?1,?2,'replica')"
          );
          if( pIns==0 ) break;
        }
        if( pgno==1 &&  eJMode==2 && buf[18]==1 ){
          /* Do not switch the replica out of WAL mode if it started in 
          ** WAL mode */
          buf[18] = buf[19] = 2;
        }
        p->nPageSent++;
        sqlite3_bind_int64(pIns, 1, pgno);
        sqlite3_bind_blob(pIns, 2, buf, p->szPage, SQLITE_STATIC);
        rc = sqlite3_step(pIns);
        if( rc!=SQLITE_DONE ){
          reportError(p, "SQL statement [%s] failed (pgno=%u): %s",
                 sqlite3_sql(pIns), pgno, sqlite3_errmsg(p->db));
        }
        sqlite3_reset(pIns);
        break;
      }
      default: {
        reportError(p, "Unknown message 0x%02x %lld bytes into conversation",
                       c, p->nIn);
        break;
      }
    }
  }
  replicaDeadline(p, 0);

  closeDb(p);
}

/*
** The argument might be -vvv...vv with any number of "v"s.  Return
** the number of "v"s.  Return 0 if the argument is not a -vvv...v.
*/
static int numVs(const char *z){
  int n = 0;
  if( z[0]!='-' ) return 0;
  z++;
  if( z[0]=='-' ) z++;
  while( z[0]=='v' ){ n++; z++; }
  if( z[0]==0 ) return n;
  return 0;
}

/*
** Get the argument to an --option.  Throw an error and die if no argument
** is available.
*/
static const char *cmdline_option_value(int argc, const char * const*argv,
                                        int i){
  if( i==argc ){
    fprintf(stderr,"%s: Error: missing argument to %s\n",
            argv[0], argv[argc-1]);
    exit(1);
  }
  return argv[i];
}

/*
** Return the current time in milliseconds since the Julian epoch.
*/
sqlite3_int64 currentTime(void){
  sqlite3_int64 now = 0;
  sqlite3_vfs *pVfs = sqlite3_vfs_find(0);
  if( pVfs && pVfs->iVersion>=2 && pVfs->xCurrentTimeInt64!=0 ){
    pVfs->xCurrentTimeInt64(pVfs, &now);
  }
  return now;
}

/*
** Input string zIn might be in any of these formats:
**
**    (1) PATH
**    (2) HOST:PATH
**    (3) USER@HOST:PATH
**
** For format 1, return NULL.  For formats 2 and 3, return
** a pointer to the ':' character that separates the hostname
** from the path.
**
** Warning: this returns a non-const pointer inside of zIn, and some
** callers require that that pointer be legal for modification despite
** its origin being ostensibly const.
*/
static char *hostSeparator(const char *zIn){
  char *zPath = strchr((char*)zIn, ':');
  if( zPath==0 ) return 0;
#ifdef _WIN32
  if( isalpha(zIn[0]) && zIn[1]==':' && (zIn[2]=='/' || zIn[2]=='\\') ){
    return 0;
  }
#endif
  while( zIn<zPath ){
    if( zIn[0]=='/' ) return 0;
    if( zIn[0]=='\\' ) return 0;
    zIn++;
  }
  return zPath;
}

/* work-around the Microsoft "WorstFit" bug */
#if defined(_WIN32) && !defined(__MINGW32__) && !defined(main)
#define main utf8_main
#endif

/*
** Parse command-line arguments.  Dispatch subroutines to do the
** requested work.
**
** Input formats:
**
**  (1)    sqlite3_rsync  FILENAME1  USER@HOST:FILENAME2
**
**  (2)    sqlite3_rsync  USER@HOST:FILENAME1  FILENAME2
**
**  (3)    sqlite3_rsync --origin FILENAME1 FILENAME2
**
**  (4)    sqlite3_rsync --replica FILENAME2 FILENAME1
**
** The user types (1) or (2).  SSH launches (3) or (4).
**
** If (1) is seen then popen2 is used launch (4) on the remote and
** originSide() is called locally.
**
** If (2) is seen, then popen2() is used to launch (3) on the remote
** and replicaSide() is run locally.
**
** If (3) is seen, call originSide() on stdin and stdout.
**
q** If (4) is seen, call replicaSide() on stdin and stdout.
*/
int main(int argc, char const * const *argv){
  int isOrigin = 0;
  int isReplica = 0;
  int i;
  SQLiteRsync ctx;
  char *zDiv;
  FILE *pIn = 0;
  FILE *pOut = 0;
  int childPid = 0;
  const char *zSsh = "ssh";
  int iPort = 0;
  int bCompress = 0;
  const char *zExe = "sqlite3_rsync";
  char *zCmd = 0;
  int nSshTry = 0;     /* Number of ssh attempts made */
  sqlite3_int64 tmStart;
  sqlite3_int64 tmEnd;
  sqlite3_int64 tmElapse;
  const char *zRemoteErrFile = 0;
  const char *zRemoteDebugFile = 0;
  int nEncoded = 0;
  int bDryRun = 0;     /* Don't actually run popen(), just print the command */
#ifdef SQLITE_HAS_CODEC
  int bReadKey = 0;    /* Read the encryption key from stdin */
#endif

#define cli_opt_val cmdline_option_value(argc, argv, ++i)
  memset(&ctx, 0, sizeof(ctx));
  ctx.iProtocol = PROTOCOL_VERSION;
#ifdef SQLITE_HAS_CODEC
  /* ATTACH of a replica that uses a non-default algorithm needs a URI */
  sqlite3_config(SQLITE_CONFIG_URI, 1);
#endif
  sqlite3_initialize();
  for(i=1; i<argc; i++){
    const char *z = argv[i];
    if( z[0]=='-' && z[1]=='-' && z[2]!=0 ) z++;
    if( strcmp(z,"-origin")==0 ){
      isOrigin = 1;
      continue;
    }
    if( strcmp(z,"-replica")==0 ){
      isReplica = 1;
      continue;
    }
    if( numVs(z) ){
      ctx.eVerbose += numVs(z);
      continue;
    }
    if( strcmp(z, "-protocol")==0 ){
      ctx.iProtocol = atoi(cli_opt_val);
      if( ctx.iProtocol<1 ){
        ctx.iProtocol = 1;
      }else if( ctx.iProtocol>PROTOCOL_VERSION ){
        ctx.iProtocol = PROTOCOL_VERSION;
      }
      continue;
    }
    if( strcmp(z, "-ssh")==0 ){
      zSsh = cli_opt_val;
      continue;
    }
    if( strcmp(z, "-port")==0 || strcmp(z, "-p")==0 ){
      const char *zPort = cli_opt_val;
      iPort = atoi(zPort);
      if( iPort<1 || iPort>65535 ){
        fprintf(stderr, "invalid TCP port number: \"%s\"\n", zPort);
        return 1;
      }
      continue;
    }
    if( strcmp(z, "-exe")==0 ){
      zExe = cli_opt_val;
      if( need_escape(zExe) ){
        fprintf(stderr, "executable name uses special characters: \"%s\"\n",
                zExe);
        return 1;
      }
      continue;
    }
    if( strcmp(z, "-wal-only")==0 ){
      ctx.bWalOnly = 1;
      continue;
    }
    if( strcmp(z, "-compress")==0 ){
      /* No short form: -C is too easily mistaken for -c */
      bCompress = 1;
      continue;
    }
    if( strcmp(z, "-continuous")==0 || strcmp(z, "-c")==0 ){
      ctx.bWatch = 1;
      continue;
    }
    if( strcmp(z, "-fault-after")==0 ){
      /* TESTING OPTION:  --fault-after N
      ** The origin side fails as if a page could not be read, once it
      ** has sent N pages.  Subject to change. */
      int n = atoi(cli_opt_val);
      if( n<1 ){
        fprintf(stderr, "invalid argument to %s\n", argv[i-1]);
        return 1;
      }
      ctx.nFault = (unsigned int)n;
      continue;
    }
    if( strcmp(z, "-write-timeout")==0 ){
      /* TESTING OPTION:  --write-timeout N
      ** With --continuous, use N seconds in place of
      ** WATCH_WRITE_TIMEOUT for the deadlines described there.
      ** Subject to change. */
      int n = atoi(cli_opt_val);
      if( n<1 ){
        fprintf(stderr, "invalid argument to %s\n", argv[i-1]);
        return 1;
      }
      ctx.nWrTimeout = (unsigned int)n;
      continue;
    }
    if( strcmp(z, "-max-wal")==0 ){
      /* TESTING OPTION:  --max-wal N
      ** With --continuous, use N bytes as the WAL limit in place of
      ** WATCH_MAX_WAL.  Subject to change. */
      sqlite3_int64 n = strtoll(cli_opt_val, 0, 10);
      if( n<1 ){
        fprintf(stderr, "invalid argument to %s\n", argv[i-1]);
        return 1;
      }
      ctx.mxWal = n;
      continue;
    }
    if( strcmp(z, "-slow-replica")==0 ){
      /* TESTING OPTION:  --slow-replica N
      ** The replica side waits N milliseconds before it reads each page.
      ** Subject to change. */
      int n = atoi(cli_opt_val);
      if( n<1 ){
        fprintf(stderr, "invalid argument to %s\n", argv[i-1]);
        return 1;
      }
      ctx.msDelay = (unsigned int)n;
      continue;
    }
    if( strcmp(z, "-stall-replica")==0 ){
      /* TESTING OPTION:  --stall-replica
      ** Once the replica holds a complete copy, the replica side sends
      ** the start of a message and no more.  Subject to change. */
      ctx.bStall = 1;
      continue;
    }
    if( strcmp(z, "-flood-replica")==0 ){
      /* TESTING OPTION:  --flood-replica
      ** On Unix, once the replica holds a complete copy, the replica side
      ** sends empty messages whenever nothing arrives from the origin.
      ** Subject to change. */
      ctx.bFlood = 1;
      continue;
    }
    if( strcmp(z, "-fault-checkpoint")==0 ){
      /* TESTING OPTION:  --fault-checkpoint
      ** With --continuous, each checkpoint of the origin fails with
      ** SQLITE_IOERR without being run.  Subject to change. */
      ctx.bCkptFault = 1;
      continue;
    }
    if( strcmp(z, "-stall-hashes")==0 ){
      /* TESTING OPTION:  --stall-hashes
      ** The replica side sends no hashes, and waits for the origin side
      ** to go away.  Subject to change. */
      ctx.bStallHash = 1;
      continue;
    }
    if( strcmp(z, "-stall-origin")==0 ){
      /* TESTING OPTION:  --stall-origin
      ** With --continuous, the origin side sends nothing after its first
      ** keep-alive during the first copy, and waits for the replica side
      ** to go away.  Subject to change. */
      ctx.bStallOrigin = 1;
      continue;
    }
#ifdef SQLITE_HAS_CODEC
    if( keyOption(&ctx, z, 0) ){
      keyOption(&ctx, z, cli_opt_val);
      continue;
    }
    if( algOption(&ctx, z, 0) ){
      algOption(&ctx, z, cli_opt_val);
      continue;
    }
    if( strcmp(z, "-key-from-stdin")==0 ){
      /* Internal use only */
      bReadKey = 1;
      continue;
    }
    if( strcmp(z, "-skip-reserve")==0 ){
      /* Internal use only.  Tells a remote origin that the replica is
      ** encrypted. */
      ctx.bSkipReserve = 1;
      continue;
    }
#endif
    if( strcmp(z, "-encoded-filenames")==0 ){
      /* Internal use only */
      nEncoded = atoi(cli_opt_val);
      if( nEncoded<1 ){
        fprintf(stderr, "invalid argument to %s\n", argv[i-1]);
        return 1;
      }
      continue;
    }
    if( strcmp(z, "-version")==0 ){
      printf("%s\n", sqlite3_sourceid());
      return 0;
    }
    if( strcmp(z, "-help")==0 || strcmp(z, "--help")==0
     || strcmp(z, "-?")==0
    ){
      printf("%s", zUsage);
      return 0;
    }
    if( strcmp(z, "-logfile")==0 ){
      /* DEBUG OPTION:  --logfile FILENAME
      ** Cause all local output traffic to be duplicated in FILENAME */
      const char *zLog = cli_opt_val;
      if( ctx.pLog ) fclose(ctx.pLog);
      ctx.pLog = fopen(zLog, "wb");
      if( ctx.pLog==0 ){
        fprintf(stderr, "cannot open \"%s\" for writing\n", argv[i]);
        return 1;
      }
      continue;
    }
    if( strcmp(z, "-errorfile")==0 ){
      /* DEBUG OPTION:  --errorfile FILENAME
      ** Error messages on the local side are written into FILENAME */
      ctx.zErrFile = cli_opt_val;
      continue;
    }
    if( strcmp(z, "-remote-errorfile")==0 ){
      /* DEBUG OPTION:  --remote-errorfile FILENAME
      ** Error messages on the remote side are written into FILENAME on
      ** the remote side. */
      zRemoteErrFile = cli_opt_val;
      continue;
    }
    if( strcmp(z, "-debugfile")==0 ){
      /* DEBUG OPTION:  --debugfile FILENAME
      ** Debugging messages on the local side are written into FILENAME */
      ctx.zDebugFile = cli_opt_val;
      continue;
    }
    if( strcmp(z, "-remote-debugfile")==0 ){
      /* DEBUG OPTION:  --remote-debugfile FILENAME
      ** Error messages on the remote side are written into FILENAME on
      ** the remote side. */
      zRemoteDebugFile = cli_opt_val;
      continue;
    }
    if( strcmp(z,"-commcheck")==0 ){  /* DEBUG ONLY */
      /* Run a communication check with the remote side.  Do not attempt
      ** to exchange any database connection */
      ctx.bCommCheck = 1;
      continue;
    }
    if( strcmp(z,"-dryrun")==0 || strcmp(z,"-dry-run")==0 ){  /* DEBUG ONLY */
      /* Do not actually do a popen() to the remote size or do any other
      ** work.  Just construct the popen() command and print it, then exit().
      ** Used for security testing of the shell-escape mechanisms. */
      bDryRun = 1;
      continue;
    }
    if( strcmp(z,"-arg-escape-check")==0 ){  /* DEBUG ONLY */
      /* Test the append_escaped_arg() routine by using it to render a
      ** copy of the input command-line, assuming all arguments except
      ** this one are filenames. */
      sqlite3_str *pStr = sqlite3_str_new(0);
      int k;
      for(k=0; k<argc; k++){
        append_escaped_arg(pStr, argv[k], i!=k);
      }
      printf("%s\n", sqlite3_str_value(pStr));

      /* Do it a second time using the hex encoding */
      pStr = sqlite3_str_new(0);
      nHexEncode = 0;
      for(k=0; k<argc; k++){
        append_escaped_arg(pStr, argv[k], (i!=k)*2);
      }
      printf("%s\n", sqlite3_str_value(pStr));
      printf("nHexEncode: %d\n", nHexEncode);
      return 0;
    }
    if( z[0]=='-' ){
      fprintf(stderr,
         "unknown option: \"%s\". Use --help for more detail.\n", z);
      return 1;
    }
    if( ctx.zOrigin==0 ){
      ctx.zOrigin = z;
    }else if( ctx.zReplica==0 ){
      ctx.zReplica = z;
    }else{
      fprintf(stderr, "Unknown argument: \"%s\"\n", z);
      return 1;
    }
  }
  if( ctx.zOrigin==0 ){
    fprintf(stderr, "missing ORIGIN database filename\n");
    return 1;
  }
  if( ctx.zReplica==0 ){
    fprintf(stderr, "missing REPLICA database filename\n");
    return 1;
  }
  if( ctx.bWatch && ctx.iProtocol<3 ){
    /* A replica that accepts protocol 2 might not know that a second
    ** ORIGIN_TXN starts a new transaction */
    fprintf(stderr, "--continuous requires protocol 3 or later\n");
    return 1;
  }
#ifdef SQLITE_HAS_CODEC
  if( (ctx.originKey.zAlg && ctx.originKey.zPragma==0)
   || (ctx.replicaKey.zAlg && ctx.replicaKey.zPragma==0)
  ){
    fprintf(stderr, "--alg requires an encryption key\n");
    return 1;
  }
#endif
  if( isOrigin || isReplica ){
    if( isOrigin && isReplica ){
      fprintf(stderr, "bad option combination\n");
      return 1;
    }
    if( nEncoded ){
      ctx.zOrigin = decode_filename(ctx.zOrigin);
      ctx.zReplica = decode_filename(ctx.zReplica);
      ctx.zErrFile = decode_filename(ctx.zErrFile);
      ctx.zDebugFile = decode_filename(ctx.zDebugFile);
    }
    if( bDryRun ) exit(0);
  }else{
    /* Must be the local side */
    if( nHexEncode ){
      fprintf(stderr,"incorrect use of \"--encoded-filenames\"\n");
      return 1;
    }
  }
  if( isOrigin ){
    ctx.pIn = stdin;
    ctx.pOut = stdout;
    ctx.isRemote = 1;
#ifdef _WIN32
    _setmode(_fileno(ctx.pIn), _O_BINARY);
    _setmode(_fileno(ctx.pOut), _O_BINARY);
#endif
#ifdef SQLITE_HAS_CODEC
    if( bReadKey && receiveKey(&ctx, &ctx.originKey) ){
      ctx.isReplica = 0;
      reportError(&ctx, "unable to read the encryption key");
      return 1;
    }
#endif
    originSide(&ctx);
    return 0;
  }
  if( isReplica ){
    ctx.pIn = stdin;
    ctx.pOut = stdout;
    ctx.isRemote = 1;
#ifdef _WIN32
    _setmode(_fileno(ctx.pIn), _O_BINARY);
    _setmode(_fileno(ctx.pOut), _O_BINARY);
#endif
#ifdef SQLITE_HAS_CODEC
    if( bReadKey && receiveKey(&ctx, &ctx.replicaKey) ){
      ctx.isReplica = 1;
      reportError(&ctx, "unable to read the encryption key");
      return 1;
    }
#endif
    replicaSide(&ctx);
    return 0;
  }
  tmStart = currentTime();
  zDiv = hostSeparator(ctx.zOrigin);
  if( zDiv ){
    int iRetry;
    if( hostSeparator(ctx.zReplica)!=0 ){
      fprintf(stderr,
         "At least one of ORIGIN and REPLICA must be a local database\n"
         "You provided two remote databases.\n");
      return 1;
    }
    *(zDiv++) = 0;
    /* Remote ORIGIN and local REPLICA */
    for(iRetry=0; 1 /*exit-via-break*/; iRetry++){
      sqlite3_str *pStr = sqlite3_str_new(0);
      append_escaped_arg(pStr, zSsh, 1);
      if( iPort>0 ) sqlite3_str_appendf(pStr, " -p %d", iPort);
      if( bCompress ) sqlite3_str_appendf(pStr, " -C");
      sqlite3_str_appendf(pStr, " -e none --");
      append_escaped_arg(pStr, ctx.zOrigin, 1);
      if( iRetry ) add_path_argument(pStr);
      append_escaped_arg(pStr, zExe, 1);
      append_escaped_arg(pStr, "--origin", 0);
      if( ctx.bCommCheck ){
        append_escaped_arg(pStr, "--commcheck", 0);
        if( ctx.eVerbose==0 ) ctx.eVerbose = 1;
      }
      if( zRemoteErrFile ){
        append_escaped_arg(pStr, "--errorfile", 0);
        append_escaped_arg(pStr, zRemoteErrFile, 2);
      }
      if( zRemoteDebugFile ){
        append_escaped_arg(pStr, "--debugfile", 0);
        append_escaped_arg(pStr, zRemoteDebugFile, 2);
      }
      if( ctx.bWalOnly ){
        append_escaped_arg(pStr, "--wal-only", 0);
      }
      if( ctx.bWatch ){
        append_escaped_arg(pStr, "--continuous", 0);
      }
      if( ctx.nFault ){
        sqlite3_str_appendf(pStr, " --fault-after %u", ctx.nFault);
      }
      if( ctx.bCkptFault ){
        append_escaped_arg(pStr, "--fault-checkpoint", 0);
      }
      if( ctx.bStallOrigin ){
        append_escaped_arg(pStr, "--stall-origin", 0);
      }
      if( ctx.nWrTimeout ){
        sqlite3_str_appendf(pStr, " --write-timeout %u", ctx.nWrTimeout);
      }
      if( ctx.mxWal ){
        sqlite3_str_appendf(pStr, " --max-wal %lld", ctx.mxWal);
      }
#ifdef SQLITE_HAS_CODEC
      if( ctx.originKey.zPragma ){
        append_escaped_arg(pStr, "--key-from-stdin", 0);
        /* An origin without a key might not be an SEE build, and so might
        ** not know this option.  All pages are sent in that case. */
        if( ctx.replicaKey.zPragma ){
          append_escaped_arg(pStr, "--skip-reserve", 0);
        }
      }
#endif
      append_escaped_arg(pStr, zDiv, 2);
      append_escaped_arg(pStr, file_tail(ctx.zReplica), 2);
      if( nHexEncode>0 ){
        sqlite3_str_appendf(pStr, " --encoded-filenames %d", nHexEncode);
      }
      if( ctx.eVerbose<2 && iRetry==0 ){
        append_escaped_arg(pStr, "2>/dev/null", 0);
      }
      sqlite3_free(zCmd);  /* From the previous try, if any */
      zCmd = sqlite3_str_finish(pStr);
      if( bDryRun ){
        printf("%s\n", zCmd);
        if( iRetry>=1 ) exit(0);
        continue;
      }
      if( ctx.eVerbose>=2 ){
        /* Flushed, so that it comes before this attempt's errors */
        printf("ssh attempt %d: %s\n", iRetry+1, zCmd);
        fflush(stdout);
      }
      nSshTry = iRetry+1;
      if( popen2(zCmd, &ctx.pIn, &ctx.pOut, &childPid, 0) ){
        if( iRetry>=1 ){
          fprintf(stderr, "Could not start auxiliary process: %s\n", zCmd);
          return 1;
        }
        if( ctx.eVerbose>=2 ){
          printf("ssh FAILED.  Retry with a PATH= argument...\n");
        }
        continue;
      }
#ifdef SQLITE_HAS_CODEC
      if( ctx.originKey.zPragma ) sendKey(&ctx, &ctx.originKey);
#endif
      replicaSide(&ctx);
      /* Try again with PATH= only if nothing at all came back.  If the
      ** other side answered, even with an error, it was found. */
      if( ctx.nHashSent==0 && ctx.nIn==0 && iRetry==0 ){
        pclose2(ctx.pIn, ctx.pOut, childPid);
        continue;
      }
      if( ctx.bWatch && ctx.nIn==0 ){
        /* An origin side built before --continuous existed rejects the
        ** option and sends nothing.  Its own message names no host. */
        fprintf(stderr, "the sqlite3_rsync on the ORIGIN host sent nothing;"
                        " it may be too old for --continuous\n");
      }
      break;
    }
  }else if( (zDiv = hostSeparator(ctx.zReplica))!=0 ){
    /* Local ORIGIN and remote REPLICA */
    int iRetry;
    *(zDiv++) = 0;
    for(iRetry=0; 1 /*exit-by-break*/; iRetry++){
      sqlite3_str *pStr = sqlite3_str_new(0);
      append_escaped_arg(pStr, zSsh, 1);
      if( iPort>0 ) sqlite3_str_appendf(pStr, " -p %d", iPort);
      if( bCompress ) sqlite3_str_appendf(pStr, " -C");
      sqlite3_str_appendf(pStr, " -e none --");
      append_escaped_arg(pStr, ctx.zReplica, 1);
      if( iRetry==1 ) add_path_argument(pStr);
      append_escaped_arg(pStr, zExe, 1);
      append_escaped_arg(pStr, "--replica", 0);
      if( ctx.bCommCheck ){
        append_escaped_arg(pStr, "--commcheck", 0);
        if( ctx.eVerbose==0 ) ctx.eVerbose = 1;
      }
      if( zRemoteErrFile ){
        append_escaped_arg(pStr, "--errorfile", 0);
        append_escaped_arg(pStr, zRemoteErrFile, 2);
      }
      if( zRemoteDebugFile ){
        append_escaped_arg(pStr, "--debugfile", 0);
        append_escaped_arg(pStr, zRemoteDebugFile, 2);
      }
      if( ctx.bWalOnly ){
        append_escaped_arg(pStr, "--wal-only", 0);
      }
      if( ctx.nWrTimeout ){
        sqlite3_str_appendf(pStr, " --write-timeout %u", ctx.nWrTimeout);
      }
      if( ctx.msDelay ){
        sqlite3_str_appendf(pStr, " --slow-replica %u", ctx.msDelay);
      }
      if( ctx.bStall ){
        append_escaped_arg(pStr, "--stall-replica", 0);
      }
      if( ctx.bStallHash ){
        append_escaped_arg(pStr, "--stall-hashes", 0);
      }
      if( ctx.bFlood ){
        append_escaped_arg(pStr, "--flood-replica", 0);
      }
#ifdef SQLITE_HAS_CODEC
      if( ctx.replicaKey.zPragma ){
        append_escaped_arg(pStr, "--key-from-stdin", 0);
      }
#endif
      append_escaped_arg(pStr, file_tail(ctx.zOrigin), 2);
      append_escaped_arg(pStr, zDiv, 2);
      if( nHexEncode>0 ){
        sqlite3_str_appendf(pStr, " --encoded-filenames %d", nHexEncode);
      }
      if( ctx.eVerbose<2 && iRetry==0 ){
        append_escaped_arg(pStr, "2>/dev/null", 0);
      }
      sqlite3_free(zCmd);  /* From the previous try, if any */
      zCmd = sqlite3_str_finish(pStr);
      if( bDryRun ){
        printf("%s\n", zCmd);
        if( iRetry>=1 ) exit(0);
        continue;
      }
      if( ctx.eVerbose>=2 ){
        printf("ssh attempt %d: %s\n", iRetry+1, zCmd);
        fflush(stdout);
      }
      nSshTry = iRetry+1;
      if( ctx.bWatch ) watchIgnoreCtrlC(1);
      if( popen2(zCmd, &ctx.pIn, &ctx.pOut, &childPid, 0) ){
        if( iRetry>=1 ){
          fprintf(stderr, "Could not start auxiliary process: %s\n", zCmd);
          return 1;
        }else if( ctx.eVerbose>=2 ){
          printf("ssh FAILED.  Retry with a PATH= argument...\n");
        }
        continue;
      }
      if( ctx.bWatch ) watchIgnoreCtrlC(0);
#ifdef SQLITE_HAS_CODEC
      if( ctx.replicaKey.zPragma ) sendKey(&ctx, &ctx.replicaKey);
#endif
      originSide(&ctx);
      if( ctx.nHashSent==0 && ctx.nIn==0 && iRetry==0 ){
        pclose2(ctx.pIn, ctx.pOut, childPid);
        continue;
      }
      break;
    }
  }else{
    /* Local ORIGIN and REPLICA */
    sqlite3_str *pStr = sqlite3_str_new(0);
    append_escaped_arg(pStr, argv[0], 1);
    append_escaped_arg(pStr, "--replica", 0);
    if( ctx.bCommCheck ){
      append_escaped_arg(pStr, "--commcheck", 0);
    }
    if( zRemoteErrFile ){
      append_escaped_arg(pStr, "--errorfile", 0);
      append_escaped_arg(pStr, zRemoteErrFile, 2);
    }
    if( zRemoteDebugFile ){
      append_escaped_arg(pStr, "--debugfile", 0);
      append_escaped_arg(pStr, zRemoteDebugFile, 2);
    }
    if( ctx.nWrTimeout ){
      sqlite3_str_appendf(pStr, " --write-timeout %u", ctx.nWrTimeout);
    }
    if( ctx.msDelay ){
      sqlite3_str_appendf(pStr, " --slow-replica %u", ctx.msDelay);
    }
    if( ctx.bStall ){
      append_escaped_arg(pStr, "--stall-replica", 0);
    }
    if( ctx.bStallHash ){
      append_escaped_arg(pStr, "--stall-hashes", 0);
    }
    if( ctx.bFlood ){
      append_escaped_arg(pStr, "--flood-replica", 0);
    }
#ifdef SQLITE_HAS_CODEC
    if( ctx.replicaKey.zPragma ){
      append_escaped_arg(pStr, "--key-from-stdin", 0);
    }
#endif
    append_escaped_arg(pStr, ctx.zOrigin, 2);
    append_escaped_arg(pStr, ctx.zReplica, 2);
    if( nHexEncode>0 ){
      sqlite3_str_appendf(pStr, " --encoded-filenames %d", nHexEncode);
    }
    zCmd = sqlite3_str_finish(pStr);
    if( bDryRun ){ printf("%s\n", zCmd); exit(0); }
    if( ctx.eVerbose>=2 ) printf("%s\n", zCmd);
    if( ctx.bWatch ) watchIgnoreCtrlC(1);
    if( popen2(zCmd, &ctx.pIn, &ctx.pOut, &childPid, 0) ){
      fprintf(stderr, "Could not start auxiliary process: %s\n", zCmd);
      return 1;
    }
    if( ctx.bWatch ) watchIgnoreCtrlC(0);
#ifdef SQLITE_HAS_CODEC
    if( ctx.replicaKey.zPragma ) sendKey(&ctx, &ctx.replicaKey);
#endif
    originSide(&ctx);
  }
  ctx.nErr += !!pclose2(ctx.pIn, ctx.pOut, childPid);
  watchDeadline(0);
  if( ctx.pLog ) fclose(ctx.pLog);
  tmEnd = currentTime();
  tmElapse = tmEnd - tmStart;  /* Elapse time in milliseconds */
  if( ctx.nErr && nSshTry>=2 && ctx.nHashSent==0 && ctx.eVerbose<2 ){
    /* The first attempt's stderr went to /dev/null */
    fprintf(stderr, "the first ssh attempt got no answer, so it was tried"
                    " again with PATH set; any errors above are from the"
                    " second attempt (-vv shows both)\n");
  }
  /* The verdict goes to stderr, with the errors that led to it */
  if( ctx.nErr && ctx.bWatch && ctx.bSynced ){
    /* Each transaction since the first copy was applied whole */
    fprintf(stderr, "Replication stopped due to errors;"
                    " the replica holds the last complete transaction\n");
  }else if( ctx.nErr ){
    fprintf(stderr, "Databases were not synced due to errors\n");
  }
  if( ctx.eVerbose>=1 ){
    char *zMsg;
    sqlite3_int64 szTotal = (sqlite3_int64)ctx.nPage*(sqlite3_int64)ctx.szPage;
    sqlite3_int64 nIO = ctx.nOut +ctx.nIn;
    zMsg = sqlite3_mprintf("sent %,lld bytes, received %,lld bytes",
                           ctx.nOut, ctx.nIn);
    printf("%s", zMsg);
    sqlite3_free(zMsg);
    if( tmElapse>0 ){
      zMsg = sqlite3_mprintf(", %,.2f bytes/sec",
                             1000.0*(double)nIO/(double)tmElapse);
      printf("%s\n", zMsg);
      sqlite3_free(zMsg);
    }else{
      printf("\n");
    }
    if( ctx.nErr==0 ){
      if( nIO<=szTotal && nIO>0 ){
        zMsg = sqlite3_mprintf("total size %,lld  speedup is %.2f",
           szTotal, (double)szTotal/(double)nIO);
      }else{
        zMsg = sqlite3_mprintf("total size %,lld", szTotal);
      }
      printf("%s\n", zMsg);
      sqlite3_free(zMsg);
    }
    if( ctx.eVerbose>=3 ){
      printf("hashes: %lld  hash-rounds: %d"
             "  page updates: %d  protocol: %d\n",
             ctx.nHashSent, ctx.nRound, ctx.nPageSent, ctx.iProtocol);
    }
  }
  sqlite3_free(zCmd);
  if( pIn!=0 && pOut!=0 ){
    pclose2(pIn, pOut, childPid);
  }
  sqlite3_shutdown();
  /* Not the error count: an exit status of 256 or more would wrap */
  return ctx.nErr!=0;
}
