// Link this library into the Xlib/XCB client module. The server module owns
// the display and DOM. Each device open creates a separate X11 connection.
addToLibrary({
  $X11WasmDevice__deps: ['$FS', '$ENV'],
  $X11WasmDevice__postset: "if (!ENV['DISPLAY']) ENV['DISPLAY'] = ':0';",
  $X11WasmDevice: {
    installed: false,
    install() {
      if (this.installed) return;
      const server = Module['x11WasmServer'];
      if (!server) throw new Error('Supply x11WasmServer when instantiating the client');
      FS.createDevice.major ??= 64;
      const dev = FS.makedev(FS.createDevice.major++, 0);
      FS.registerDevice(dev, {
        open(stream) {
          stream.seekable = false;
          // The Emscripten poll implementation waits on FS nodes. A
          // notification retries readiness for each selected descriptor.
          stream.wire = server['openX11Connection'](() => {
            const flags = (stream.wire.pending ? {{{ cDefs.POLLIN }}} : 0) |
              (stream.wire.closed ? {{{ cDefs.POLLHUP }}} : 0);
            if (flags) stream.node.notifyListeners(flags);
          });
        },
        close(stream) {
          stream.wire.close();
        },
        ioctl(stream, op, arg) {
          if (op === {{{ cDefs.FIONREAD }}}) {
            HEAP32[arg >> 2] = stream.wire.pending;
            return 0;
          }
          throw new FS.ErrnoError({{{ cDefs.ENOTTY }}});
        },
        poll(stream) {
          const readable = stream.wire.pending;
          const closed = stream.wire.closed;
          return (readable ? {{{ cDefs.POLLIN }}} : 0) |
            (closed ? {{{ cDefs.POLLHUP }}} : {{{ cDefs.POLLOUT }}});
        },
        read(stream, buffer, offset, length) {
          const n = Math.min(length, stream.wire.pending);
          if (!n) {
            if (!length || stream.wire.closed) return 0;
            throw new FS.ErrnoError({{{ cDefs.EAGAIN }}});
          }
          return stream.wire.readInto(buffer, offset, n);
        },
        write(stream, buffer, offset, length) {
          if (!length) return 0;
          if (!stream.wire.write(buffer.subarray(offset, offset + length)))
            throw new FS.ErrnoError({{{ cDefs.EPIPE }}});
          return length;
        },
      });
      FS.mkdev('/dev/x11', 0o666, dev);
      this.installed = true;
    },
  },
  X11WasmOpenDevice__deps: ['$X11WasmDevice', '$FS'],
  X11WasmOpenDevice: () => {
    X11WasmDevice.install();
    try {
      return FS.open('/dev/x11', {{{ cDefs.O_RDWR }}}).fd;
    } catch (error) {
      if (error instanceof FS.ErrnoError) return -1;
      throw error;
    }
  },
  // Older static client archives call this directly for a single display.
  X11WasmWaitReadable__deps: ['$FS'],
  X11WasmWaitReadable__async: true,
  X11WasmWaitReadable: (fd) => Asyncify.handleAsync(() => FS.getStream(fd).wire.waitReadable()),
});
