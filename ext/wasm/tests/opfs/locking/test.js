/*
  2027-01-01

  The author disclaims copyright to this source code.  In place of a
  legal notice, here is a blessing:

  *   May you do good and not evil.
  *   May you find forgiveness for yourself and forgive others.
  *   May you share freely, never taking more than you give.

  ***********************************************************************

  Locking tests for the "opfs" and "opfs-wl" VFSes. Each test starts
  two Workers, each of which has its own database connection. See
  worker.js for the operations which they support.

  The final result is sent to console.debug() in the same form which
  tester1 uses, for the sake of headless test runs.
*/
'use strict';
(async function(){
  const urlArgsJs = new URL(document.currentScript.src).searchParams;
  const urlArgsHtml = new URL(globalThis.location.href).searchParams;
  const sqlite3Dir = urlArgsJs.get('sqlite3.dir');
  const vfsList = urlArgsHtml.has('vfs')
        ? [urlArgsHtml.get('vfs')] : ['opfs', 'opfs-wl'];
  const rowCount = +urlArgsHtml.get('rows') || 25;
  /* A Worker which takes longer than this to respond is presumed to be
     deadlocked. */
  const maxWaitTime = 25000 + rowCount*200;

  const eOut = document.querySelector('#test-output');
  const log = (cssClass,...args)=>{
    const ln = document.createElement('div');
    if( cssClass ) ln.classList.add(cssClass);
    ln.append(document.createTextNode(args.join(' ')));
    eOut.append(ln);
  };

  /** Resolves to the next message from Worker w. Rejects if the Worker
      reports an error or does not respond in time. */
  const nextMessage = (w)=>new Promise((resolve,reject)=>{
    const timer = setTimeout(
      ()=>reject(new Error("Timeout: possible deadlock.")), maxWaitTime
    );
    w.onmessage = ({data})=>{
      clearTimeout(timer);
      if( data.error ) reject(new Error(data.error));
      else resolve(data.result);
    };
    w.onerror = (e)=>{
      clearTimeout(timer);
      reject(new Error(e.message));
    };
  });

  /** Runs the given worker.js operation and resolves to its result. */
  const run = (w, op, args)=>{
    const rc = nextMessage(w);
    w.postMessage({op, args});
    return rc;
  };

  const assert = (cond,...msg)=>{
    if( !cond ) throw new Error(msg.join(' '));
  };

  /** Has both Workers insert rows at the same time, then checks that
      each successful INSERT left a row behind. */
  const testInserts = (mode)=>async (w, files)=>{
    await Promise.all(w.map((x)=>run(x, 'open', {file: files[0]})));
    const counts = await Promise.all(
      w.map((x)=>run(x, 'insert', {mode, rowCount}))
    );
    const nInserted = counts[0] + counts[1];
    const nFound = await run(w[0], 'value', {sql: 'SELECT count(*) FROM t'});
    const check = await run(w[1], 'value', {sql: 'PRAGMA integrity_check'});
    assert(nInserted>0, "No rows were inserted.");
    assert(nInserted===nFound,
           nInserted, "rows were inserted but", nFound, "were found.");
    assert('ok'===check, "integrity_check:", check);
    return nFound+" rows";
  };

  const tests = {
    "Concurrent INSERTs": testInserts('autocommit'),
    "Concurrent INSERTs with BEGIN IMMEDIATE": testInserts('immediate'),
    /* COMMIT downgrades to a SHARED lock while a SELECT is active. */
    "Concurrent INSERTs with an active SELECT": testInserts('select'),
    "Two connections in one Worker": async (w, files)=>{
      await run(w[0], 'open', {file: files[0]});
      const rc = await run(w[0], 'second-connection', {file: files[0]});
      assert('SQLITE_BUSY'===rc, "Expected SQLITE_BUSY but got", rc);
      return rc;
    },
    "Two databases locked in opposite order": async (w, files)=>{
      await run(w[0], 'open', {file: files[0]});
      await run(w[1], 'open', {file: files[1]});
      await run(w[0], 'attach', {file: files[1]});
      await run(w[1], 'attach', {file: files[0]});
      for(const x of w) await run(x, 'lock', {schema: 'main'});
      const rc = await Promise.all(
        w.map((x)=>run(x, 'lock', {schema: 'other'}))
      );
      assert(rc.includes('SQLITE_BUSY'), "Expected SQLITE_BUSY but got", rc);
      return rc.join(', ');
    }
  };

  const runTest = async (vfs, name, test)=>{
    const prefix = '/locking-test-'+Date.now();
    const files = [prefix+'-1.db', prefix+'-2.db'];
    const workers = [];
    const timeStart = performance.now();
    let pass = false, msg;
    try{
      for(let i = 0; i < 2; ++i){
        const w = new Worker(
          'worker.js?sqlite3.dir='+sqlite3Dir+'&vfs='+vfs+'&id='+i
        );
        workers.push(w);
        await nextMessage(w) /* the 'ready' message */;
      }
      msg = await test(workers, files);
      for(const w of workers) await run(w, 'close');
      pass = true;
    }catch(e){
      msg = e.message;
    }
    workers.forEach((w)=>w.terminate());
    const dir = await navigator.storage.getDirectory();
    for(const f of files){
      for(const suffix of ['', '-journal']){
        /* Most of these files do not exist. */
        await dir.removeEntry(f.substring(1)+suffix).catch(()=>{});
      }
    }
    msg = [
      vfs+':', name+':', pass ? 'ok:' : 'FAILED:', msg,
      '('+Math.round(performance.now() - timeStart)+'ms)'
    ].join(' ');
    log(pass ? '' : 'error', msg);
    (pass ? console.log : console.error)(msg);
    return pass;
  };

  let pass = true;
  for(const vfs of vfsList){
    for(const name in tests){
      if( !await runTest(vfs, name, tests[name]) ) pass = false;
    }
  }
  log(pass ? 'tests-pass' : 'tests-fail',
      pass ? "All tests passed." : "There were test failures.");
  console.debug("locking Final test status:", pass);
})();
