/*
** 2017-08-10
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**    May you do good and not evil.
**    May you find forgiveness for yourself and forgive others.
**    May you share freely, never taking more than you give.
**
*******************************************************************************
**
** This file implements a virtual table that records diagnostic information
** using SQL when its key interfaces are called.
**
************************ TESTING AND DEBUGGING USE ONLY ***********************
**
** This file is intended for use during testing and debugging only.  It is
** subject to change or removal at any time and without prior notice.  It
** is not (and should not) be part of any deliverable.  This virtual table
** probably contains bugs - serious bugs that can cause memory errors if
** abused.  Do not use this virtual table in any production or deliverable
** application.
**
*********************************** USAGE *************************************
**
** Example:
** 
**     .load ./vtablog
**     CREATE VIRTUAL TABLE t1 USING vtablog(
**        schema='CREATE TABLE x(a,b,c)',
**        rows=25,
**        command='SELECT shell_putsnl($content)'
**     );
**     SELECT * FROM t1;
**
** The schema= argument defines the schema of the virtual table.  The
** rows= argument defines the number of rows.  The number of rows is
** capped at VTABLOG_MAX_ROWS, which defaults to 100000 and can be changed
** at compile-time using -DVTABLOG_MAX_ROWS=N.  The command= argument is
** SQL to which the logging information is sent.  The following parameters
** are available to the command:
**
**     $content            JSON text describing parameters to the virtual
**                         table method being logged.  Might be NULL for
**                         some methods.
**
**     $table              The name of the virtual table.
**
**     $api                Name of the virtual table method that provoked
**                         the command.
**
** A command can also be given for a single method using an argument
** whose name is the name of that method, in any case.  For example,
** xDestroy='SELECT 1' or XUPDATE='SELECT 2'.  A method that has its own
** command runs that command in place of the command= command.  Every
** method of sqlite3_module except xShadowName can have its own command.
**
** Errors in the command are normally ignored.  If the relay_errors=1
** argument is given, then an error in a command given by command= or
** by a method argument becomes an error of the virtual table method that
** ran it, and so is relayed to the statement that invoked that method.
** Errors in the command run by xDisconnect, xEof, and xFindFunction are
** still ignored, since those methods have no way to report an error.
**
** Any other table whose name starts with the name of this virtual table
** followed by "_" and contains the text "shadow" is considered a shadow
** table.
**
********************************* COMPILING ***********************************
**
** Compile as a loadable extension using a command like one of the following:
**
**   (linux)    gcc -fPIC -shared vtablog.c -o vtablog.so
**   (mac)      clang -fPIC -dynamiclib vtablog.c -o vtablog.dylib
**   (windows)  cl vtablog.c -link -dll -out:vtablog.dll
**
** Add -DVTABLOG_MAX_ROWS=N to change the maximum number of rows.
*/
/* Requires virtual table support */
#ifndef SQLITE_OMIT_VIRTUALTABLE

#ifndef TH3_VERSION
  /* These bits for separate compilation as a loadable extension, only */
  #include "sqlite3ext.h"
  SQLITE_EXTENSION_INIT1
  #include <stdlib.h>
  #include <string.h>
  #include <assert.h>
  #include <ctype.h>
  #define ISSPACE(X) isspace((int)(X))
  #define ATOI(X)    atoi(X)
#else
  #define ISSPACE(X) th3isspace((unsigned char)(X))
  #define ATOI(X)    (int)th3atoi64(X)
#endif


/* The maximum number of rows in a vtablog table */
#ifndef VTABLOG_MAX_ROWS
# define VTABLOG_MAX_ROWS 100000
#endif

/* Index of each method in vtablog_vtab.azCmd[] and azVtablogMethod[] */
#define VTABLOG_XCREATE        0
#define VTABLOG_XCONNECT       1
#define VTABLOG_XBESTINDEX     2
#define VTABLOG_XDISCONNECT    3
#define VTABLOG_XDESTROY       4
#define VTABLOG_XOPEN          5
#define VTABLOG_XCLOSE         6
#define VTABLOG_XFILTER        7
#define VTABLOG_XNEXT          8
#define VTABLOG_XEOF           9
#define VTABLOG_XCOLUMN       10
#define VTABLOG_XROWID        11
#define VTABLOG_XUPDATE       12
#define VTABLOG_XBEGIN        13
#define VTABLOG_XSYNC         14
#define VTABLOG_XCOMMIT       15
#define VTABLOG_XROLLBACK     16
#define VTABLOG_XFINDFUNCTION 17
#define VTABLOG_XRENAME       18
#define VTABLOG_XSAVEPOINT    19
#define VTABLOG_XRELEASE      20
#define VTABLOG_XROLLBACKTO   21
#define VTABLOG_XINTEGRITY    22
#define VTABLOG_NMETHOD       23

/* Names of the methods.  These are also the names of the arguments
** that set a command for a single method.
*/
static const char *const azVtablogMethod[VTABLOG_NMETHOD] = {
  "xCreate",     "xConnect",     "xBestIndex",   "xDisconnect",
  "xDestroy",    "xOpen",        "xClose",       "xFilter",
  "xNext",       "xEof",         "xColumn",      "xRowid",
  "xUpdate",     "xBegin",       "xSync",        "xCommit",
  "xRollback",   "xFindFunction","xRename",      "xSavepoint",
  "xRelease",    "xRollbackTo",  "xIntegrity"
};

/* vtablog_vtab is a subclass of sqlite3_vtab which will
** serve as the underlying representation of a vtablog virtual table
*/
typedef struct vtablog_vtab vtablog_vtab;
struct vtablog_vtab {
  sqlite3_vtab base;  /* Base class - must be first */
  sqlite3 *db;        /* The database connection */
  char *zDb;          /* Schema name.  argv[1] of xConnect/xCreate */
  char *zName;        /* Table name.  argv[2] of xConnect/xCreate */
  char *zCommand;     /* SQL used to log API operations */
  char *azCmd[VTABLOG_NMETHOD];  /* SQL for each method, or NULL */
  int nRow;           /* Number of rows in the table */
  int nCursor;        /* Number of cursors created */
  int bRelayErr;      /* Relay errors in commands to the caller */
};

/* vtablog_cursor is a subclass of sqlite3_vtab_cursor which will
** serve as the underlying representation of a cursor that scans
** over rows of the result
*/
typedef struct vtablog_cursor vtablog_cursor;
struct vtablog_cursor {
  sqlite3_vtab_cursor base;  /* Base class - must be first */
  int iCursor;               /* Cursor number */
  sqlite3_int64 iRowid;      /* The rowid */
};

/* Skip leading whitespace.  Return a pointer to the first non-whitespace
** character, or to the zero terminator if the string has only whitespace */
static const char *vtablog_skip_whitespace(const char *z){
  while( ISSPACE(z[0]) ) z++;
  return z;
}

/* Remove trailing whitespace from the end of string z[] */
static void vtablog_trim_whitespace(char *z){
  size_t n = strlen(z);
  while( n>0 && ISSPACE(z[n-1]) ) n--;
  z[n] = 0;
}

/* Dequote the string */
static void vtablog_dequote(char *z){
  int j;
  char cQuote = z[0];
  size_t i, n;

  if( cQuote!='\'' && cQuote!='"' ) return;
  n = strlen(z);
  if( n<2 || z[n-1]!=z[0] ) return;
  for(i=1, j=0; i<n-1; i++){
    if( z[i]==cQuote && z[i+1]==cQuote ) i++;
    z[j++] = z[i];
  }
  z[j] = 0;
}

/* Check to see if the string is of the form:  "TAG = VALUE" with optional
** whitespace before and around tokens.  TAG is matched without regard
** to case.  If it is, return a pointer to the first character of VALUE.
** If it is not, return NULL.
*/
static const char *vtablog_parameter(const char *zTag, int nTag, const char *z){
  z = vtablog_skip_whitespace(z);
  if( sqlite3_strnicmp(zTag, z, nTag)!=0 ) return 0;
  z = vtablog_skip_whitespace(z+nTag);
  if( z[0]!='=' ) return 0;
  return vtablog_skip_whitespace(z+1);
}

/* Decode a parameter that requires a dequoted string.
**
** Return 0 if zArg is not parameter zParam, 1 if it is and was decoded
** into *pzVal, or -1 on an error.
*/
static int vtablog_string_parameter(
  char **pzErr,            /* Leave the error message here, if there is one */
  const char *zParam,      /* Parameter we are checking for */
  const char *zArg,        /* Raw text of the virtual table argment */
  char **pzVal             /* Write the dequoted string value here */
){
  const char *zValue;
  zValue = vtablog_parameter(zParam,(int)strlen(zParam),zArg);
  if( zValue==0 ) return 0;
  if( *pzVal ){
    *pzErr = sqlite3_mprintf("more than one '%s' parameter", zParam);
    return -1;
  }
  *pzVal = sqlite3_mprintf("%s", zValue);
  if( *pzVal==0 ){
    *pzErr = sqlite3_mprintf("out of memory");
    return -1;
  }
  vtablog_trim_whitespace(*pzVal);
  vtablog_dequote(*pzVal);
  return 1;
}

/*
** Record a virtual table operation log entry.
**
** If pzErr is not NULL and the command fails, write the error message
** into *pzErr and return the error code.  Otherwise return SQLITE_OK.
*/
static int vtablogDoLog(
  sqlite3 *db,
  const char *zCmd,
  const char *zTabName,
  const char *zApiName,
  sqlite3_str *pOut,
  char **pzErr            /* Write errors here.  NULL to ignore errors */
){
  sqlite3_stmt *pStmt = 0;
  int rc;
  int i;
  char *zContent = pOut ? sqlite3_str_finish(pOut) : 0;

  if( zCmd==0 ){
    rc = SQLITE_OK;
    goto done_log;
  }
  rc = sqlite3_prepare_v2(db, zCmd, -1, &pStmt, 0);
  if( rc!=SQLITE_OK || pStmt==0 ){
    goto done_log;
  }
  i = sqlite3_bind_parameter_index(pStmt, "$table");
  if( i ){
    sqlite3_bind_text(pStmt, i, zTabName, -1, SQLITE_STATIC);
  }
  i = sqlite3_bind_parameter_index(pStmt, "$api");
  if( i ){
    sqlite3_bind_text(pStmt, i, zApiName, -1, SQLITE_STATIC);
  }
  if( zContent!=0 ){
    i = sqlite3_bind_parameter_index(pStmt, "$content");
    if( i ){
      size_t n = strlen(zContent);
      while( n>0 && ISSPACE(zContent[n-1]) ) n--;
      sqlite3_bind_text(pStmt, i, zContent, (int)n, sqlite3_free);
      zContent = 0;
    }
  }
  while( SQLITE_ROW==sqlite3_step(pStmt) ){}
  rc = sqlite3_reset(pStmt);
done_log:
  if( rc!=SQLITE_OK && pzErr ){
    sqlite3_free(*pzErr);
    *pzErr = sqlite3_mprintf("%s", sqlite3_errmsg(db));
  }
  sqlite3_finalize(pStmt);
  sqlite3_free(zContent);
  return pzErr ? rc : SQLITE_OK;
}

/*
** Return the command for method iMethod of virtual table pTab.  This is
** the command given for that method, or else the command= command, or
** else NULL.
*/
static const char *vtablogCmd(vtablog_vtab *pTab, int iMethod){
  const char *zCmd = pTab->azCmd[iMethod];
  return zCmd ? zCmd : pTab->zCommand;
}

/*
** Run the command for method iMethod of virtual table pTab.  Return
** an error code if the command fails and relay_errors=1 is set, leaving
** the error message in pTab->base.zErrMsg.  Otherwise return SQLITE_OK.
*/
static int vtablogLog(
  vtablog_vtab *pTab,
  int iMethod,
  sqlite3_str *pOut
){
  const char *zCmd = vtablogCmd(pTab, iMethod);
  return vtablogDoLog(pTab->db, zCmd, pTab->zName, azVtablogMethod[iMethod],
                      pOut, pTab->bRelayErr && zCmd ? &pTab->base.zErrMsg : 0);
}

/*
** Free a vtablog_vtab object and everything it owns.
*/
static void vtablogFree(vtablog_vtab *pTab){
  int i;
  sqlite3_free(pTab->zDb);
  sqlite3_free(pTab->zName);
  sqlite3_free(pTab->zCommand);
  for(i=0; i<VTABLOG_NMETHOD; i++) sqlite3_free(pTab->azCmd[i]);
  sqlite3_free(pTab->base.zErrMsg);
  sqlite3_free(pTab);
}

/*
** The vtablogConnect() method is invoked to create a new
** vtablog_vtab that describes the vtablog virtual table.
**
** Think of this routine as the constructor for vtablog_vtab objects.
**
** All this routine needs to do is:
**
**    (1) Allocate the vtablog_vtab object and initialize all fields.
**
**    (2) Tell SQLite (via the sqlite3_declare_vtab() interface) what the
**        result set of queries against vtablog will look like.
*/
static int vtablogConnectCreate(
  sqlite3 *db,
  void *pAux,
  int argc, const char *const*argv,
  sqlite3_vtab **ppVtab,
  char **pzErr,
  int isCreate
){
  vtablog_vtab *pNew = 0;
  int i, j;
  int rc = SQLITE_OK;
  int bRelayErr = 0;
  char *zSchema = 0;
  char *zNRow = 0;
  char *zCommand = 0;
  char *zRelay = 0;
  char *azCmd[VTABLOG_NMETHOD];
  int iApi = isCreate ? VTABLOG_XCREATE : VTABLOG_XCONNECT;
  const char *zCmd;
  sqlite3_str *pOut = sqlite3_str_new(db);

  memset(azCmd, 0, sizeof(azCmd));

  sqlite3_str_appendf(pOut, "{argc:%d,\n argv:[", argc);
  for(i=0; i<argc; i++){
    if( argv[i] ){
      sqlite3_str_appendf(pOut,"  \"%s\",\n", argv[i]);
    }else{
      sqlite3_str_appendf(pOut,"  NULL,\n");
    }
  }
  sqlite3_str_appendchar(pOut, 1, ']');

  for(i=3; i<argc; i++){
    const char *z = argv[i];
    int k;   /* 0: no match yet.  1: matched.  -1: error */

    /* Stop at the first parameter name that matches */
    k = vtablog_string_parameter(pzErr, "schema", z, &zSchema);
    if( k==0 ) k = vtablog_string_parameter(pzErr, "rows", z, &zNRow);
    if( k==0 ) k = vtablog_string_parameter(pzErr, "command", z, &zCommand);
    if( k==0 ) k = vtablog_string_parameter(pzErr, "relay_errors", z, &zRelay);
    for(j=0; k==0 && j<VTABLOG_NMETHOD; j++){
      k = vtablog_string_parameter(pzErr, azVtablogMethod[j], z, &azCmd[j]);
    }
    if( k<0 ){
      rc = SQLITE_ERROR;
      goto vtablog_end_connect;
    }
  }
  if( zRelay ) bRelayErr = ATOI(zRelay)!=0;
  if( zSchema==0 ){
    zSchema = sqlite3_mprintf("%s","CREATE TABLE x(a,b);");
    if( zSchema==0 ){
      rc = SQLITE_NOMEM;
      goto vtablog_end_connect;
    }
  }
  sqlite3_str_appendf(pOut,",schema:\"%s\"", zSchema);
  rc = sqlite3_declare_vtab(db, zSchema);
  if( rc==SQLITE_OK ){
    pNew = sqlite3_malloc( sizeof(*pNew) );
    *ppVtab = (sqlite3_vtab*)pNew;
    if( pNew==0 ){
      rc = SQLITE_NOMEM;
      goto vtablog_end_connect;
    }
    memset(pNew, 0, sizeof(*pNew));
    pNew->db = db;
    pNew->nRow = 10;
    if( zNRow ) pNew->nRow = ATOI(zNRow);
    if( pNew->nRow>VTABLOG_MAX_ROWS ) pNew->nRow = VTABLOG_MAX_ROWS;
    sqlite3_str_appendf(pOut,",nrow:%d", pNew->nRow);
    pNew->zDb = sqlite3_mprintf("%s", argv[1]);
    pNew->zName = sqlite3_mprintf("%s", argv[2]);
    pNew->bRelayErr = bRelayErr;
    sqlite3_str_appendf(pOut, ",command:%Q", zCommand);
    for(j=0; j<VTABLOG_NMETHOD; j++){
      if( azCmd[j] ){
        sqlite3_str_appendf(pOut, ",%s:%Q", azVtablogMethod[j], azCmd[j]);
      }
    }
    sqlite3_str_appendf(pOut, ",relay_errors:%d", bRelayErr);

    /* Move the commands into the new object */
    pNew->zCommand = zCommand;
    zCommand = 0;
    memcpy(pNew->azCmd, azCmd, sizeof(azCmd));
    memset(azCmd, 0, sizeof(azCmd));
  }

vtablog_end_connect:
  sqlite3_str_appendchar(pOut, 1, '}');
  if( pNew ){
    zCmd = vtablogCmd(pNew, iApi);
  }else{
    zCmd = azCmd[iApi] ? azCmd[iApi] : zCommand;
  }
  if( rc==SQLITE_OK && bRelayErr && zCmd ){
    rc = vtablogDoLog(db, zCmd, argv[2], azVtablogMethod[iApi], pOut, pzErr);
    if( rc!=SQLITE_OK ){
      /* SQLite does not call xDisconnect after a failed constructor */
      vtablogFree(pNew);
      *ppVtab = 0;
    }
  }else{
    vtablogDoLog(db, zCmd, argv[2], azVtablogMethod[iApi], pOut, 0);
  }
  sqlite3_free(zSchema);
  sqlite3_free(zNRow);
  sqlite3_free(zCommand);
  sqlite3_free(zRelay);
  for(j=0; j<VTABLOG_NMETHOD; j++) sqlite3_free(azCmd[j]);
  return rc;
}
static int vtablogCreate(
  sqlite3 *db,
  void *pAux,
  int argc, const char *const*argv,
  sqlite3_vtab **ppVtab,
  char **pzErr
){
  return vtablogConnectCreate(db,pAux,argc,argv,ppVtab,pzErr,1);
}
static int vtablogConnect(
  sqlite3 *db,
  void *pAux,
  int argc, const char *const*argv,
  sqlite3_vtab **ppVtab,
  char **pzErr
){
  return vtablogConnectCreate(db,pAux,argc,argv,ppVtab,pzErr,0);
}


/*
** This method is the destructor for vtablog_vtab objects.
*/
static int vtablogDisconnect(sqlite3_vtab *pVtab){
  vtablog_vtab *pTab = (vtablog_vtab*)pVtab;
  vtablogDoLog(pTab->db, vtablogCmd(pTab, VTABLOG_XDISCONNECT),
               pTab->zName, "xDisconnect", 0, 0);
  vtablogFree(pTab);
  return SQLITE_OK;
}

/*
** This method is (also) the destructor for vtablog_vtab objects.
*/
static int vtablogDestroy(sqlite3_vtab *pVtab){
  vtablog_vtab *pTab = (vtablog_vtab*)pVtab;
  int rc = vtablogLog(pTab, VTABLOG_XDESTROY, 0);
  if( rc!=SQLITE_OK ){
    /* The DROP TABLE fails and the table remains in use */
    return rc;
  }
  vtablogFree(pTab);
  return SQLITE_OK;
}

/*
** Constructor for a new vtablog_cursor object.
*/
static int vtablogOpen(sqlite3_vtab *p, sqlite3_vtab_cursor **ppCursor){
  vtablog_vtab *pTab = (vtablog_vtab*)p;
  vtablog_cursor *pCur;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  int rc;
  sqlite3_str_appendf(pOut,"{cursor=%d}", ++pTab->nCursor);
  rc = vtablogLog(pTab, VTABLOG_XOPEN, pOut);
  if( rc!=SQLITE_OK ) return rc;
  pCur = sqlite3_malloc( sizeof(*pCur) );
  if( pCur==0 ) return SQLITE_NOMEM;
  memset(pCur, 0, sizeof(*pCur));
  pCur->iCursor = pTab->nCursor;
  *ppCursor = &pCur->base;
  return SQLITE_OK;
}

/*
** Destructor for a vtablog_cursor.
*/
static int vtablogClose(sqlite3_vtab_cursor *cur){
  vtablog_cursor *pCur = (vtablog_cursor*)cur;
  vtablog_vtab *pTab = (vtablog_vtab*)cur->pVtab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  int rc;
  sqlite3_str_appendf(pOut,"{cursor=%d}", pCur->iCursor);
  rc = vtablogLog(pTab, VTABLOG_XCLOSE, pOut);
  sqlite3_free(cur);
  return rc;
}


/*
** Advance a vtablog_cursor to its next row of output.
*/
static int vtablogNext(sqlite3_vtab_cursor *cur){
  vtablog_cursor *pCur = (vtablog_cursor*)cur;
  vtablog_vtab *pTab = (vtablog_vtab*)cur->pVtab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{cursor=%d,old_rowid:%lld,new_rowid:%lld}",
                      pCur->iCursor, pCur->iRowid, pCur->iRowid+1);
  pCur->iRowid++;
  return vtablogLog(pTab, VTABLOG_XNEXT, pOut);
}

/*
** Return values of columns for the row at which the vtablog_cursor
** is currently pointing.
*/
static int vtablogColumn(
  sqlite3_vtab_cursor *cur,   /* The cursor */
  sqlite3_context *ctx,       /* First argument to sqlite3_result_...() */
  int i                       /* Which column to return */
){
  vtablog_cursor *pCur = (vtablog_cursor*)cur;
  vtablog_vtab *pTab = (vtablog_vtab*)cur->pVtab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  char zVal[50];

  if( i<26 ){
    sqlite3_snprintf(sizeof(zVal),zVal,"%c%lld", 
                     "abcdefghijklmnopqrstuvwxyz"[i], pCur->iRowid);
  }else{
    sqlite3_snprintf(sizeof(zVal),zVal,"{%d}%lld", i, pCur->iRowid);
  }
  sqlite3_str_appendf(pOut,"{cursor:%d, i:%d, val:\"%s\"}",
                      pCur->iCursor, i, zVal);
  sqlite3_result_text(ctx, zVal, -1, SQLITE_TRANSIENT);
  return vtablogLog(pTab, VTABLOG_XCOLUMN, pOut);
}

/*
** Return the rowid for the current row.  In this implementation, the
** rowid is the same as the output value.
*/
static int vtablogRowid(sqlite3_vtab_cursor *cur, sqlite_int64 *pRowid){
  vtablog_cursor *pCur = (vtablog_cursor*)cur;
  vtablog_vtab *pTab = (vtablog_vtab*)cur->pVtab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{cursor:%d, rowid:%lld}",
                      pCur->iCursor, pCur->iRowid);
  *pRowid = pCur->iRowid;
  return vtablogLog(pTab, VTABLOG_XROWID, pOut);
}

/*
** Return TRUE if the cursor has been moved off of the last
** row of output.
*/
static int vtablogEof(sqlite3_vtab_cursor *cur){
  vtablog_cursor *pCur = (vtablog_cursor*)cur;
  vtablog_vtab *pTab = (vtablog_vtab*)cur->pVtab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  int rc = pCur->iRowid >= pTab->nRow;
  sqlite3_str_appendf(pOut,"{cursor:%d, eof:%d}", pCur->iCursor, rc);
  vtablogDoLog(db, vtablogCmd(pTab, VTABLOG_XEOF), pTab->zName, "xEof",
               pOut, 0);
  return rc;
}

/*
** Output an sqlite3_value object's value as a JSON literal.
*/
static void vtablogQuote(sqlite3_str *pOut, sqlite3_value *p){
  char z[50];
  switch( sqlite3_value_type(p) ){
    case SQLITE_NULL: {
      sqlite3_str_appendf(pOut,"null");
      break;
    }
    case SQLITE_INTEGER: {
      sqlite3_snprintf(50,z,"%lld", sqlite3_value_int64(p));
      sqlite3_str_appendf(pOut,"%s", z);
      break;
    }
    case SQLITE_FLOAT: {
      sqlite3_snprintf(50,z,"%!.17g", sqlite3_value_double(p));
      sqlite3_str_appendf(pOut,"%s", z);
      break;
    }
    case SQLITE_BLOB: {
      const unsigned char *zx = (const unsigned char*)sqlite3_value_blob(p);
      int n = sqlite3_value_bytes(p);
      int i;
      sqlite3_str_appendchar(pOut,1,'"');
      for(i=0; i<n; i++) sqlite3_str_appendf(pOut,"%02x", zx[i]);
      sqlite3_str_appendchar(pOut,1,'"');
      break;
    }
    case SQLITE_TEXT: {
      const char *zx = (const char*)sqlite3_value_text(p);
      int i;
      char c;
      if( zx==0 ) zx = "";
      sqlite3_str_appendchar(pOut,1,'"');
      for(i=0; (c = zx[i])!=0; i++){
        if( c>=' ' && c!='\\' && c!='"' ){
          sqlite3_str_appendchar(pOut, 1, c);
        }else{
          sqlite3_str_appendf(pOut,"\\u%04x",(unsigned char)c);
        }
      }
      sqlite3_str_appendchar(pOut, 1, '"');
      break;
    }
  }
}

/*
** This method is called to "rewind" the vtablog_cursor object back
** to the first row of output.  This method is always called at least
** once prior to any call to vtablogColumn() or vtablogRowid() or 
** vtablogEof().
*/
static int vtablogFilter(
  sqlite3_vtab_cursor *cur,
  int idxNum, const char *idxStr,
  int argc, sqlite3_value **argv
){
  vtablog_cursor *pCur = (vtablog_cursor *)cur;
  vtablog_vtab *pTab = (vtablog_vtab*)cur->pVtab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  int i;
  sqlite3_str_appendf(pOut,"{cursor:%d, idxNum:%d, idxStr:\"%s\", argv=[\n",
                      pCur->iCursor, idxNum, idxStr);
  for(i=0; i<argc; i++){
    sqlite3_str_appendf(pOut, "  ");
    vtablogQuote(pOut, argv[i]);
    sqlite3_str_appendf(pOut,",\n");
  }
  sqlite3_str_appendf(pOut,"]}");
  pCur->iRowid = 0;
  return vtablogLog(pTab, VTABLOG_XFILTER, pOut);
}

/*
** Return an sqlite3_index_info operator name in static space.
** The name is possibly overwritten on subsequent calls.
*/
static char *vtablogOpName(unsigned char op){
  static char zUnknown[30];
  char *zOut;
  switch( op ){
    case SQLITE_INDEX_CONSTRAINT_EQ:        zOut = "EQ";        break;
    case SQLITE_INDEX_CONSTRAINT_GT:        zOut = "GT";        break;
    case SQLITE_INDEX_CONSTRAINT_LE:        zOut = "LE";        break;
    case SQLITE_INDEX_CONSTRAINT_LT:        zOut = "LT";        break;
    case SQLITE_INDEX_CONSTRAINT_GE:        zOut = "GE";        break;
    case SQLITE_INDEX_CONSTRAINT_MATCH:     zOut = "MATCH";     break;
    case SQLITE_INDEX_CONSTRAINT_LIKE:      zOut = "LIKE";      break;
    case SQLITE_INDEX_CONSTRAINT_GLOB:      zOut = "GLOB";      break;
    case SQLITE_INDEX_CONSTRAINT_REGEXP:    zOut = "REGEXP";    break;
    case SQLITE_INDEX_CONSTRAINT_NE:        zOut = "NE";        break;
    case SQLITE_INDEX_CONSTRAINT_ISNOT:     zOut = "ISNOT";     break;
    case SQLITE_INDEX_CONSTRAINT_ISNOTNULL: zOut = "ISNOTNULL"; break;
    case SQLITE_INDEX_CONSTRAINT_ISNULL:    zOut = "ISNULL";    break;
    case SQLITE_INDEX_CONSTRAINT_IS:        zOut = "IS";        break;
    case SQLITE_INDEX_CONSTRAINT_LIMIT:     zOut = "LIMIT";     break;
    case SQLITE_INDEX_CONSTRAINT_OFFSET:    zOut = "OFFSET";    break;
    case SQLITE_INDEX_CONSTRAINT_FUNCTION:  zOut = "FUNCTION";  break;
    default:
      sqlite3_snprintf(sizeof(zUnknown),zUnknown,"%d",op);
      zOut = zUnknown;
      break;
  }
  return zOut;
}

/*
** SQLite will invoke this method one or more times while planning a query
** that uses the vtablog virtual table.  This routine needs to create
** a query plan for each invocation and compute an estimated cost for that
** plan.
*/
static int vtablogBestIndex(
  sqlite3_vtab *tab,
  sqlite3_index_info *p
){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  int i;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{colUsed:     %lld,\n", p->colUsed);
  sqlite3_str_appendf(pOut," nConstraint: %d,\n", p->nConstraint);
  sqlite3_str_appendf(pOut," constraints: [\n");
  for(i=0; i<p->nConstraint; i++){
    sqlite3_value *pVal = 0;
    int rc = sqlite3_vtab_rhs_value(p, i, &pVal);
    sqlite3_str_appendf(pOut,
      "    {col:%d,termid:%d,op:\"%s\",usabled:%d,coll:\"%s\",rhs:",
       p->aConstraint[i].iColumn,
       p->aConstraint[i].iTermOffset,
       vtablogOpName(p->aConstraint[i].op),
       p->aConstraint[i].usable,
       sqlite3_vtab_collation(p,i)
    );
    if( rc==SQLITE_OK ){
      vtablogQuote(pOut, pVal);
      sqlite3_str_appendf(pOut,"},\n");
    }else{
      sqlite3_str_appendf(pOut,"\"N/A\"},\n");
    }
  }
  sqlite3_str_appendf(pOut, " ],\n");
  sqlite3_str_appendf(pOut," nOrderBy:%d,\n", p->nOrderBy);
  sqlite3_str_appendf(pOut, " orderby: [\n");
  for(i=0; i<p->nOrderBy; i++){
    sqlite3_str_appendf(pOut,"    {col:%d,desc:%d},\n",
       p->aOrderBy[i].iColumn,
       p->aOrderBy[i].desc);
  }
  sqlite3_str_appendf(pOut, " ],\n");
  p->estimatedCost = (double)500;
  p->estimatedRows = 500;
  sqlite3_str_appendf(pOut," idxNum:          %d,\n", p->idxNum);
  sqlite3_str_appendf(pOut," orderByConsumed: %d,\n", p->orderByConsumed);
  sqlite3_str_appendf(pOut," estimatedCost:   %g,\n", p->estimatedCost);
  sqlite3_str_appendf(pOut," estimatedRows:   %lld\n}", p->estimatedRows);
  return vtablogLog(pTab, VTABLOG_XBESTINDEX, pOut);
}

/*
** SQLite invokes this method to INSERT, UPDATE, or DELETE content from
** the table. 
**
** This implementation does not actually make any changes to the table
** content.  It merely logs the fact that the method was invoked
*/
static int vtablogUpdate(
  sqlite3_vtab *tab,
  int argc,
  sqlite3_value **argv,
  sqlite_int64 *pRowid
){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  int i;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{argc:%d\n argv:[\n", argc);
  for(i=0; i<argc; i++){
    sqlite3_str_appendf(pOut, "    ");
    vtablogQuote(pOut, argv[i]);
    sqlite3_str_appendf(pOut,",\n");
  }
  sqlite3_str_appendf(pOut,"]}");
  return vtablogLog(pTab, VTABLOG_XUPDATE, pOut);
}

static int vtablogBegin(sqlite3_vtab *tab){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  return vtablogLog(pTab, VTABLOG_XBEGIN, 0);
}
static int vtablogSync(sqlite3_vtab *tab){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  return vtablogLog(pTab, VTABLOG_XSYNC, 0);
}
static int vtablogCommit(sqlite3_vtab *tab){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  return vtablogLog(pTab, VTABLOG_XCOMMIT, 0);
}
static int vtablogRollback(sqlite3_vtab *tab){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  return vtablogLog(pTab, VTABLOG_XROLLBACK, 0);
}
static int vtablogSavepoint(sqlite3_vtab *tab, int N){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{N:%d}", N);
  return vtablogLog(pTab, VTABLOG_XSAVEPOINT, pOut);
}
static int vtablogRelease(sqlite3_vtab *tab, int N){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{N:%d}", N);
  return vtablogLog(pTab, VTABLOG_XRELEASE, pOut);
}
static int vtablogRollbackTo(sqlite3_vtab *tab, int N){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{N:%d}", N);
  return vtablogLog(pTab, VTABLOG_XROLLBACKTO, pOut);
}

static int vtablogFindMethod(
  sqlite3_vtab *tab,
  int nArg,
  const char *zName,
  void (**pxFunc)(sqlite3_context*,int,sqlite3_value**),
  void **ppArg
){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{nArg:%d, zName:\"%s\"}", nArg, zName);
  vtablogDoLog(db, vtablogCmd(pTab, VTABLOG_XFINDFUNCTION), pTab->zName,
               "xFindMethod", pOut, 0);
  return SQLITE_OK;
}
static int vtablogRename(sqlite3_vtab *tab, const char *zNew){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  int rc;
  sqlite3_str_appendf(pOut,"{zNew:\"%s\"}", zNew);
  rc = vtablogLog(pTab, VTABLOG_XRENAME, pOut);
  if( rc!=SQLITE_OK ) return rc;
  sqlite3_free(pTab->zName);
  pTab->zName = sqlite3_mprintf("%s", zNew);
  return SQLITE_OK;
}

/* Any table name that contains the text "shadow" is seen as a
** shadow table.  Nothing else is.
*/
static int vtablogShadowName(const char *zName){
  return sqlite3_strglob("*shadow*", zName)==0;
}

static int vtablogIntegrity(
  sqlite3_vtab *tab,
  const char *zSchema,
  const char *zTabName,
  int mFlags,
  char **pzErr
){
  vtablog_vtab *pTab = (vtablog_vtab*)tab;
  sqlite3 *db = pTab->db;
  sqlite3_str *pOut = sqlite3_str_new(db);
  sqlite3_str_appendf(pOut,"{zSchema:\"%s\", zTabName:\"%s\", mFlags=%d}",
                      zSchema, zTabName, mFlags);
  return vtablogLog(pTab, VTABLOG_XINTEGRITY, pOut);
}

/*
** This following structure defines all the methods for the 
** vtablog virtual table.
*/
static sqlite3_module vtablogModule = {
  4,                         /* iVersion */
  vtablogCreate,             /* xCreate */
  vtablogConnect,            /* xConnect */
  vtablogBestIndex,          /* xBestIndex */
  vtablogDisconnect,         /* xDisconnect */
  vtablogDestroy,            /* xDestroy */
  vtablogOpen,               /* xOpen - open a cursor */
  vtablogClose,              /* xClose - close a cursor */
  vtablogFilter,             /* xFilter - configure scan constraints */
  vtablogNext,               /* xNext - advance a cursor */
  vtablogEof,                /* xEof - check for end of scan */
  vtablogColumn,             /* xColumn - read data */
  vtablogRowid,              /* xRowid - read data */
  vtablogUpdate,             /* xUpdate */
  vtablogBegin,              /* xBegin */
  vtablogSync,               /* xSync */
  vtablogCommit,             /* xCommit */
  vtablogRollback,           /* xRollback */
  vtablogFindMethod,         /* xFindFunction */
  vtablogRename,             /* xRename */
  vtablogSavepoint,          /* xSavepoint */
  vtablogRelease,            /* xRelease */
  vtablogRollbackTo,         /* xRollbackTo */
  vtablogShadowName,         /* xShadowName */
  vtablogIntegrity           /* xIntegrity */
};

#ifdef TH3_VERSION
static void vtablog_init(th3state *p, int iDb, char *zArg){
  sqlite3 *db = th3dbPointer(p, iDb);
  sqlite3_create_module(db, "vtablog", &vtablogModule, 0);
}
#else
#ifdef _WIN32
__declspec(dllexport)
#endif
int sqlite3_vtablog_init(
  sqlite3 *db, 
  char **pzErrMsg, 
  const sqlite3_api_routines *pApi
){
  int rc;
  SQLITE_EXTENSION_INIT2(pApi);
  rc = sqlite3_create_module(db, "vtablog", &vtablogModule, 0);
  return rc;
}
#endif /* TH3_VERSION */
#endif /* !defined(SQLITE_OMIT_VIRTUAL_TABLE */
