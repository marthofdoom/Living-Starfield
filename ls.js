// Loads lsgen.wasm (a WASI reactor) and wraps its C API. Used by the worker and by check.mjs.
export async function loadGenerator(wasmBytes, libraryBytes) {
  let mem = null;
  const u32 = (p, v) => new DataView(mem.buffer).setUint32(p, v, true);
  // The core does no I/O; these are what the C library asks for at startup and in printf.
  const wasi = {
    fd_write(fd, iovs, n, written) {
      const d = new DataView(mem.buffer);
      let total = 0;
      for (let i = 0; i < n; i++) total += d.getUint32(iovs + 8 * i + 4, true);
      u32(written, total);
      return 0;
    },
    environ_sizes_get(count, size) { u32(count, 0); u32(size, 0); return 0; },
    environ_get: () => 0,
    fd_close: () => 0,
    fd_seek: () => 70,
    fd_fdstat_get: () => 8,
    proc_exit(code) { throw new Error('generator exited with ' + code); },
  };
  const module = await WebAssembly.compile(wasmBytes);
  const imports = { wasi_snapshot_preview1: {} };
  WebAssembly.Module.imports(module).forEach((i) => {
    imports.wasi_snapshot_preview1[i.name] = wasi[i.name] || (() => 52);  // ENOSYS
  });
  const x = (await WebAssembly.instantiate(module, imports)).exports;
  mem = x.memory;
  if (x._initialize) x._initialize();

  const str = (p) => {
    const a = new Uint8Array(mem.buffer);
    let e = p;
    while (a[e]) e++;
    return new TextDecoder().decode(a.subarray(p, e));
  };
  const give = (bytes) => {
    const p = x.ls_buffer(bytes.length);
    new Uint8Array(mem.buffer).set(bytes, p);
    return p;
  };
  give(new Uint8Array(libraryBytes));
  if (!x.ls_load()) throw new Error('modules.lsm: ' + str(x.ls_error()));
  return {
    recipes: () => JSON.parse(str(x.ls_recipes())),
    // seed is a decimal string or BigInt (64 bit); the result is the text of `lsgen dump`.
    generate: (recipe, seed, holder) => str(x.ls_generate(give(new TextEncoder().encode(recipe + '\0')), BigInt(seed), holder)),
  };
}
