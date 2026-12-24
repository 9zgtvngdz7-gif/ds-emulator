// Lädt den GBA-Kern (mGBA als WebAssembly) und gibt ihm dieselben Funktionsnamen wie dem DS-Kern.
async function createGBA(wasm) { // wasm: WebAssembly.Module
  let mem = null;
  const dv = () => new DataView(mem.buffer);
  const wasi = {
    clock_time_get: (id, p, out) => { dv().setBigUint64(out, BigInt(Math.floor(Date.now())) * 1000000n, true); return 0; },
    fd_write: (fd, iov, n, out) => { let s = 0; for (let i = 0; i < n; i++) s += dv().getUint32(iov + i * 8 + 4, true); dv().setUint32(out, s, true); return 0; },
    proc_exit: (c) => { throw new Error('GBA-Kern beendet (' + c + ')'); },
    environ_sizes_get: (a, b) => { dv().setUint32(a, 0, true); dv().setUint32(b, 0, true); return 0; },
    environ_get: () => 0,
  };
  const imports = {};
  for (const i of WebAssembly.Module.imports(wasm)) (imports[i.module] = imports[i.module] || {})[i.name] = wasi[i.name] || (() => 8); // 8: Datei gibt es nicht
  const x = (await WebAssembly.instantiate(wasm, imports)).exports;
  mem = x.memory; if (x._initialize) x._initialize();
  const M = {HEAPU8: new Uint8Array(mem.buffer), gba: true};
  for (const k in x) if (typeof x[k] === 'function') M['_' + k] = x[k];
  M._setClockOffset(-60 * new Date().getTimezoneOffset());
  return M;
}
