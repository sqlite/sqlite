/*
** 2026-10-26
**
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**    May you do good and not evil.
**    May you find forgiveness for yourself and forgive others.
**    May you share freely, never taking more than you give.
**
******************************************************************************
**
** This is an extension used for testing SQLite.  It is not intended for
** production use.  The interface might change.  This file might go out
** of support and disappear at any moment.  Do not depend on this extension.
**
** Apart from comments in the code, this extension is undocumented.
**
** This SQLite extension implements the SQL function tryeval(). The tryeval()
** function takes zero or more arguments, each of which is an SQL statement.
** The tryeval() function returns the first column of the first row that
** has a non-NULL first column across each of the argument SQL statements.
** Evaluation stops as soon as the first row with a non-NULL first column
** is encountered.  Errors in evaluation are silently ignored, moving on
** the next SQL statement argument. If none of the arguments successfully
** executes and returns a row with a non-NULL first column, then NULL is
** returned.
**
** Update:  Also the expire(V) and expire(V,N) functions.  See comments
** below for details.
**
** Update (2026-11-24):  If any argument to tryeval() is the magic string
** "FAIL" then if the next argument returns an error, that error is
** propagated up to the caller of tryeval() instead of being ignored.
**
** The purpose of this function is to help evaluate recursive
** behavior, and expecially the bug report at
** sqlite.org/bugs/info/3577bc69c52237a4 (2026-10-25T19:26:00Z)
** as well as other bugs.
**
** To build (with SODIR being the directory that contains your
** sqlite3.h and sqlite3ext.h headers):
**
** Linux: gcc -O2 -shared -I$SQDIR -fPIC -o tryeval.so tryeval.c
** Mac:   gcc -O2 -dynamiclib -fPIC -I$SQDIR -o tryeval.dylib tryeval.c
** Win32: cl /Os -I%SQDIR% tryeval.c -link -dll -out:tryeval.dll
*/
#include "sqlite3ext.h"
SQLITE_EXTENSION_INIT1
#include <string.h>

/*
** Implementation of the tryeval(...)
*/
static void tryEvalFunc(
  sqlite3_context *context,
  int argc,
  sqlite3_value **argv
){
  const char *zSql;       /* Next SQL statement to evaluate */
  sqlite3 *db;            /* The database connection */
  sqlite3_stmt *pStmt;    /* Compiled bytecode for zSql */
  int bDone = 0;          /* True if a row with non-NULL first column seen */
  int rc;                 /* Result from sqlite3 API calls */
  int i;                  /* Loop counter */
  int bFail = 0;          /* True if "FAIL" seen */
  int depth;              /* Recursion depth */
  int *pDepth;            /* Prior depth */
  static const char zDepth[] = "tryeval-extension-depth";

  db = sqlite3_context_db_handle(context);
  pDepth = (int*)sqlite3_get_clientdata(db, zDepth);
  depth = pDepth ? 1+*pDepth : 1;
  if( depth>10 ){
    sqlite3_result_error(context, "tryeval() nested too deep", -1);
    return;
  }
  sqlite3_set_clientdata(db, zDepth, &depth, 0);
  for(i=0; !bDone && i<argc; i++){
    zSql = (const char*)sqlite3_value_text(argv[i]);
    if( zSql==0 ) continue;
    if( strcmp(zSql,"FAIL")==0){
      bFail = 1;
      continue;
    }
    rc = sqlite3_prepare_v2(db, zSql, -1, &pStmt, 0);
    if( rc==SQLITE_OK ){
      while( sqlite3_step(pStmt)==SQLITE_ROW ){
        if( sqlite3_column_type(pStmt,0)==SQLITE_NULL ) continue;
        sqlite3_result_value(context, sqlite3_column_value(pStmt,0));
        bDone = 1;
        break;
      }
    }else if( bFail ){
      sqlite3_result_error(context, sqlite3_errmsg(db), -1);
      sqlite3_result_error_code(context, rc);
      sqlite3_finalize(pStmt);
      break;
    }
    rc = sqlite3_finalize(pStmt);
    if( bFail && rc ){
      sqlite3_result_error(context, sqlite3_errmsg(db), -1);
      sqlite3_result_error_code(context, rc);
      break;
    }
  }
  sqlite3_set_clientdata(db, zDepth, pDepth, 0);
}

/* SQL function:   expire(v,n)
**
** Return the first argument.  But before doing so, expire all prepared
** statements that use schema n (0,1,...) or if n==-1 expire all prepared
** statements.  If the second argument is omitted, it is assumed to be -1.
**
** This routine requires the (new) SQLITE_TESTCTRL_EXPIRE_STMTS test
** control.  If your SQLite does not support that test control, or if
** you compile with test controls disabled (you ought not do that!) then
** this routine is just copies its first argument as its result.
*/
static void expireFunc(
  sqlite3_context *context,
  int argc,
  sqlite3_value **argv
){
  sqlite3 *db = sqlite3_context_db_handle(context);
  int iDb = argc>=2 ? sqlite3_value_int(argv[1]) : -1;
#ifdef SQLITE_TESTCTRL_EXPIRE_STMTS
  sqlite3_test_control(SQLITE_TESTCTRL_EXPIRE_STMTS, db, iDb);
#endif
  sqlite3_result_value(context, argv[0]);
}

#ifdef _WIN32
__declspec(dllexport)
#endif
int sqlite3_tryeval_init(
  sqlite3 *db, 
  char **pzErrMsg, 
  const sqlite3_api_routines *pApi
){
  int rc = SQLITE_OK;
  SQLITE_EXTENSION_INIT2(pApi);
  (void)pzErrMsg;  /* Unused parameter */
  rc = sqlite3_create_function(db, "tryeval", -1, 
                               SQLITE_UTF8, 0,
                               tryEvalFunc, 0, 0);
  if( rc==SQLITE_OK ){
    rc = sqlite3_create_function(db, "expire", 1, 
                               SQLITE_UTF8|SQLITE_DETERMINISTIC, 0,
                               expireFunc, 0, 0);
  }
  if( rc==SQLITE_OK ){
    rc = sqlite3_create_function(db, "expire", 2, 
                               SQLITE_UTF8|SQLITE_DETERMINISTIC, 0,
                               expireFunc, 0, 0);
  }
  return rc;
}
