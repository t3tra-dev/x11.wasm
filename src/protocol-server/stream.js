// Emscripten --post-js. Each endpoint speaks the standard X11 byte stream.
Module['openX11Connection'] = function () {
  let wire = _X11WasmWireOpen();
  if (!wire) throw new Error('Unable to open an X11 connection');
  let scratch = 0, capacity = 0;
  function reserve(size) {
    if (capacity >= size) return;
    const replacement = _malloc(size);
    if (!replacement) throw new Error('Unable to allocate X11 transfer buffer');
    _free(scratch);
    scratch = replacement;
    capacity = size;
  }
  return {
    write(bytes) {
      if (!wire || this.closed) return false;
      reserve(bytes.length);
      if (bytes.length) HEAPU8.set(bytes, scratch);
      return !!_X11WasmWireWrite(wire, scratch, bytes.length);
    },
    readInto(bytes, offset = 0, length = bytes.length - offset) {
      if (!Number.isInteger(offset) || !Number.isInteger(length) ||
          offset < 0 || length < 0 || offset + length > bytes.length)
        throw new RangeError("Invalid X11 read range");
      if (!wire || !length) return 0;
      const size = Math.min(this.pending, length);
      if (!size) return 0;
      reserve(size);
      const count = _X11WasmWireRead(wire, scratch, size);
      bytes.set(HEAPU8.subarray(scratch, scratch + count), offset);
      return count;
    },
    get pending() { return wire ? _X11WasmWirePending(wire) : 0; },
    get closed() { return !wire || !!_X11WasmWireClosed(wire); },
    async waitReadable() {
      while (!this.closed && !this.pending)
        await Module['x11WasmWaitForWire'](wire);
    },
    close() {
      if (!wire) return;
      _X11WasmWireClose(wire);
      _free(scratch);
      wire = scratch = capacity = 0;
    },
  };
};
