/*
  2026-12-14

  The author disclaims copyright to this source code.  In place of a
  legal notice, here is a blessing:

  *   May you do good and not evil.
  *   May you find forgiveness for yourself and forgive others.
  *   May you share freely, never taking more than you give.

  ***********************************************************************

  loader-head.pp.js, loader-body.pp.js and loader-tail.js replace
  the Emscripten-generated module loader in builds which do not use
  Emscripten. They produce the same shape of code as Emscripten's
  -sMODULARIZE output so that pre-js.pp.js, the post-js files, and
  extern-post-js.pp.js work unchanged:

    var sqlite3InitModule = (()=>{
      return async function(moduleArg = {}){
        var Module = moduleArg;
        ... pre-js ...         (may install Module.locateFile/instantiateWasm)
        ... loader-body ...    (loads sqlite3.wasm: wasmExports, wasmMemory)
        ... post-js ...        (installs Module.runSQLite3PostLoadInit)
        return Module;         (loader-tail.js)
      };
    })();
    ... extern-post-js ...     (replaces sqlite3InitModule)

  The resulting function resolves to the Module object, which
  extern-post-js.pp.js then hands to Module.runSQLite3PostLoadInit().
*/
var sqlite3InitModule =
    /* ^^^ FIXME (related to notes below): this currently breaks if
       we use 'let' or 'const'. */
    (function
     /* TODO: remove the reassignment of sqlite3InitModule done in
        extern-post.pp.js and give this function a file-local
        name. The current structure is a limitation inherited from

        https://github.com/emscripten-core/emscripten/issues/18071

        which we can work around now that we can name this function.
        Doing so right now breaks the build, though, and will continue
        to do so for as long as we support both clang and emcc
        toolchains.
     */
     /*sqlite3InitModule*/(){
//#if not defined "target:es6-module"
  /* document.currentScript is only set while the script is first
     being evaluated, so capture it now. */
  let _scriptName = globalThis.document?.currentScript?.src;
//#/if
  return async function(moduleArg = Object.create(null)){
    /* ^^^ TODO/FIXME, post-emcc: define an arguments object to
       replace the sqlite3ApiConfig kludge. Historically this arg
       is defined/owned by emcc. */
    const Module = moduleArg;
