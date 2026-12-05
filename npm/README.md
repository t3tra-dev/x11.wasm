# x11.wasm

A browser X11 server and two Xlib interfaces built with Emscripten 7.0.1.

Install with `npm install x11.wasm`. Serve `x11-server.js` and
`x11-server.wasm` together. Load the server as a classic browser script:

```html
<script src="./x11-server.js"></script>
<script>
  createX11Server().then(server => {
    const connection = server.openX11Connection();
    connection.close();
  });
</script>
```

For the direct-call library, compile with `-I node_modules/x11.wasm/include`
and link `lib/libx11wasm.a`, `--js-library js/library.js` and
`--pre-js js/dom.js` from the package. Use `-sASYNCIFY` for blocking event reads.

For buffered Xlib/XCB, use `protocol/include`, `protocol/lib/libX11.a`,
`protocol/lib/libxcb.a` and `--js-library protocol/device.js`. Pass the
server instance as `x11WasmServer` when instantiating the client module.

See the [source repository](https://github.com/t3tra-dev/x11.wasm) for the
display model and linking examples. Redistribution notices are in
`LICENSE`, `THIRD_PARTY_NOTICES.md`, `LICENSES/` and `protocol/licenses/`.
