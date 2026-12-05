// Copy the LLVM profile while the Wasm display is still alive.
Module['coverageProfile'] = function () {
  const runtime = wasmExports;
  const len = Number(runtime['__llvm_profile_get_size_for_buffer']());
  const ptr = _malloc(len);
  if (!ptr) throw new Error('Cannot allocate profile');
  try {
    if (runtime['__llvm_profile_write_buffer'](ptr)) throw new Error('Cannot write profile');
    let data = '';
    for (let i = 0; i < len; i += 8192) {
      data += String.fromCharCode(...HEAPU8.subarray(ptr + i, ptr + Math.min(i + 8192, len)));
    }
    return btoa(data);
  } finally {
    _free(ptr);
  }
};
