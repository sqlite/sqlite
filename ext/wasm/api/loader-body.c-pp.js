/* BEGIN FILE: loader-body.c-pp.js (see loader-head.c-pp.js) */
    /* The directory, with trailing '/', from which to load sqlite3.wasm
       if neither Module.locateFile() nor Module.instantiateWasm() is
       set. */
    let scriptDirectory = '';
//#if target:es6-module
    scriptDirectory = new URL('.', import.meta.url).href;
//#else
    if( globalThis.WorkerGlobalScope && globalThis.self?.location ){
      _scriptName = self.location.href;
    }
    try{
      if( _scriptName ) scriptDirectory = new URL('.', _scriptName).href;
    }catch(e){
      /* A blob: or data: URL. Leave scriptDirectory empty. */
    }
//#/if
    let wasmExports, wasmMemory;
    {
      const toNum = Number /* argument may be a BigInt in 64-bit builds */;
      const heap8u = ()=>new Uint8Array(wasmMemory.buffer);
      const env = {
        /** Impls for a number of C functions historically provided as
            imports to the WASM file by Emscripten. */
        /* Milliseconds since the epoch, for time() and friends. */
        wasm_now_ms: ()=>Date.now(),
        /* Populate the struct tm at pTm for time t (seconds since the
           epoch) in the local time zone. */
        wasm_localtime: (t, pTm)=>{
          const d = new Date(t * 1000);
          const dv = new DataView(wasmMemory.buffer);
          const jan1 = new Date(d.getFullYear(), 0, 1);
          let i = 0;
          pTm = toNum(pTm);
          for(const v of [
            d.getSeconds(), d.getMinutes(), d.getHours(), d.getDate(),
            d.getMonth(), d.getFullYear() - 1900, d.getDay(),
            Math.floor((d - jan1) / 864e5), -1
          ]){
            dv.setInt32(pTm + 4 * i++, v, true);
          }
        },
        /* Fill n bytes at p with random bytes. Returns 0. */
        wasm_entropy: (p, n)=>{
          p = toNum(p); n = toNum(n);
          for(let i = 0; i < n; i += 65536){
            /* getRandomValues() is limited to 64kb per call. */
            globalThis.crypto.getRandomValues(
              heap8u().subarray(p + i, p + Math.min(n, i + 65536))
            );
          }
          return 0;
        },
        wasm_fmod: (x, y)=>x % y,
        /* Append n bytes at p to the output buffer of file descriptor
           fd (1=stdout, 2=stderr) and emit any complete lines via
           Module.print() resp. Module.printErr().  If n is 0, emit
           any partial line.  Only test programs and builds with
           assert() enabled import this. */
        wasm_write: (fd, p, n)=>{
          const out = (2===fd)
                ? (Module['printErr'] || console.error.bind(console))
                : (Module['print'] || console.log.bind(console));
          const b = (outBuf[fd] ??= {s: '', td: new TextDecoder()});
          p = toNum(p); n = toNum(n);
          if( n ){
            b.s += b.td.decode(heap8u().slice(p, p + n), {stream: true});
            let i;
            while( (i = b.s.indexOf('\n')) >= 0 ){
              out(b.s.slice(0, i));
              b.s = b.s.slice(i + 1);
            }
          }else if( b.s ){
            out(b.s);
            b.s = '';
          }
        },
        /* exit(): only test programs and fiddle import this. The name
           and status properties match Emscripten's equivalent. */
        wasm_exit: (rc)=>{
          const e = new Error("WASM program called exit("+rc+")");
          e.name = 'ExitStatus';
          e.status = rc;
          throw e;
        }
      };
      const outBuf = [];
      for(const f of ['acos','acosh','asin','asinh','atan','atanh','cos',
                      'cosh','exp','log','log10','log2','sin','sinh',
                      'tan','tanh','atan2','pow']){
        env['wasm_' + f] = Math[f];
      }
      const imports = {env};
      let instance;
      if( Module['instantiateWasm'] ){
        /* Same interface as Emscripten's Module.instantiateWasm():
           instantiateWasm(imports, onSuccess(instance, module)). */
        instance = await new Promise((resolve, reject)=>{
          try{
            const rv = Module['instantiateWasm'](imports, resolve);
            if( rv instanceof Promise ) rv.catch(reject);
          }catch(e){
            reject(e);
          }
        });
      }else{
//#@ push policy error delimiter "<<<" ">>>"
//#if target:es6-bundler-friendly
        /* Bundlers look for this exact form, with a string literal. */
        const uri = new URL('<<<sqlite3.wasm>>>', import.meta.url).href;
//#else
        const locate = (path)=>Module['locateFile']
              ? Module['locateFile'](path, scriptDirectory)
              : scriptDirectory + path;
        const uri = locate('<<<sqlite3.wasm>>>');
//#/if
//#@ pop policy delimiter
//#if target:node
        const fs = await import('node:fs');
        const bytes = fs.readFileSync(
          uri.startsWith('file:') ? new URL(uri) : uri
        );
        instance = (await WebAssembly.instantiate(bytes, imports)).instance;
//#else
        const wfetch = ()=>fetch(uri, {credentials: 'same-origin'});
        try{
          instance = (await WebAssembly.instantiateStreaming(
            wfetch(), imports
          )).instance;
        }catch(e){
          /* Most likely a server which does not serve .wasm files with
             the application/wasm MIME type, or a browser without
             instantiateStreaming(). */
          console.warn("WebAssembly.instantiateStreaming() failed.",
                       "Falling back to WebAssembly.instantiate().", e);
          const r = await wfetch();
          if( !r.ok ) throw new Error("Fetching "+uri+" failed: "+r.status);
          instance = (await WebAssembly.instantiate(
            await r.arrayBuffer(), imports
          )).instance;
        }
//#/if
      }
      wasmExports = instance.exports;
      wasmMemory = wasmExports.memory;
      Module['wasmMemory'] = wasmMemory;
      Module['wasmExports'] = wasmExports;
      wasmExports.__wasm_call_ctors?.();
    }
/* END FILE: loader-body.c-pp.js */
