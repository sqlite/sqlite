/*
  2027-01-01

  The author disclaims copyright to this source code.  In place of a
  legal notice, here is a blessing:

  *   May you do good and not evil.
  *   May you find forgiveness for yourself and forgive others.
  *   May you share freely, never taking more than you give.

  ***********************************************************************

  The Worker part of the OPFS locking tests. It performs the operations
  requested by test.js and responds to each one with an object which has
  either a "result" or an "error" property.
*/
'use strict';
const urlArgs = new URL(globalThis.location.href).searchParams;
const workerId = +urlArgs.get('id');
const vfs = urlArgs.get('vfs');
importScripts(urlArgs.get('sqlite3.dir')+'/sqlite3.js');

globalThis.sqlite3InitModule().then(function(sqlite3){
  let db;

  const openDb = (file)=>new sqlite3.oo1.DB({filename: file, vfs});

  /** Runs the given SQL without waiting on locks. Returns the symbolic
      name of its result code. */
  const tryExec = (db, sql)=>{
    let rc = 0;
    sqlite3.capi.sqlite3_busy_timeout(db, 0);
    try{ db.exec(sql) }
    catch(e){
      if( !e.resultCode ) throw e;
      rc = e.resultCode;
    }
    return sqlite3.capi.sqlite3_js_rc_str(rc);
  };

  const ops = {
    open: ({file})=>{
      db = openDb(file);
      sqlite3.capi.sqlite3_busy_timeout(db, 10000);
      db.exec("CREATE TABLE IF NOT EXISTS t(worker, n)");
    },

    close: ()=>{
      if( db ) db.close();
    },

    value: ({sql})=>db.selectValue(sql),

    /* Returns the number of rows which were successfully inserted. */
    insert: ({mode, rowCount})=>{
      let n = 0;
      const insertRow = ()=>db.exec({
        sql: "INSERT INTO t(worker, n) VALUES(?,?)",
        bind: [workerId, n]
      });
      for(let i = 0; i < rowCount; ++i){
        let stmt;
        try{
          switch(mode){
            case 'immediate':
              db.transaction('IMMEDIATE', insertRow);
              break;
            case 'select':
              stmt = db.prepare("SELECT 1 UNION ALL SELECT n FROM t");
              stmt.step();
              insertRow();
              ++n;
              insertRow();
              break;
            default:
              insertRow();
          }
          ++n;
        }catch(e){
          /* SQLITE_BUSY is legal here, so long as the row is not
             counted. */
          if( sqlite3.capi.SQLITE_BUSY!==e.resultCode ) throw e;
        }finally{
          if( stmt ) stmt.finalize();
        }
      }
      return n;
    },

    /* Write via a second connection while the first one is writing. */
    'second-connection': ({file})=>{
      const db2 = openDb(file);
      try{
        db.exec("BEGIN IMMEDIATE");
        const rc = tryExec(db2, "INSERT INTO t VALUES(0,0)");
        db.exec("COMMIT");
        return rc;
      }finally{
        db2.close();
      }
    },

    attach: ({file})=>{
      db.exec({sql: "ATTACH ? AS other", bind: [file]});
    },

    /* Lock the given schema. The lock is held until the db is closed. */
    lock: ({schema})=>{
      if( 'main'===schema ) db.exec("BEGIN");
      return tryExec(db, "SELECT count(*) FROM "+schema+".t");
    }
  };

  globalThis.onmessage = ({data})=>{
    try{
      postMessage({result: ops[data.op](data.args || {})});
    }catch(e){
      postMessage({error: data.op+": "+e.message});
    }
  };
  postMessage({result: 'ready'});
}).catch((e)=>postMessage({error: e.message}));
