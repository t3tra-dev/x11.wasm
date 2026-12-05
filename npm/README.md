# x11.wasm

A browser X server with JavaScript, Xlib and XCB interfaces. The npm entry
point is an ES module. It includes type declarations generated from JSDoc.

```js
import { createX11Server } from "x11.wasm";

const server = await createX11Server({ root: "#screen", windowManager: true });
const display = server.openDisplay();
const win = display.createWindow({
  x: 20, y: 30, width: 320, height: 180, title: "Preview", background: 0xeaf2ff,
});
win.map();
// Later, release this client's windows and display connection.
display.close();
```

Each `openDisplay()` opens an independent client. To host multiple X screens,
supply one container per screen and select a default screen for each client:

```js
const server = await createX11Server({
  screens: [{ root: "#left" }, { root: "#right", defaultVisual: "PseudoColor" }],
});
const left = server.openDisplay();
const right = server.openDisplay({ screen: 1 });
```

Each container reuses its direct child canvas, or creates one if needed. Screen
zero is the default. A C client can select screen one with `XOpenDisplay(":0.1")`.
The same `screens` option is available to `createX11App`.

Windows
start unmapped and expose `id`, `map()`, `unmap()` and `destroy()`.
`server.openConnection()` opens a byte-stream connection with `write(bytes)`,
`readInto(bytes, offset?, length?)`, `waitReadable()`, `pending`, `closed`
and `close()`. A wire client starts by sending the X11 setup request.

For a buffered Emscripten Xlib/XCB application, link against `protocol/include`,
`protocol/lib/libX11.a`, `protocol/lib/libxcb.a` and
`--js-library protocol/device.js`, then call
`await server.connectClient(createApp, options)` with the application's factory.

For a direct-call Emscripten application, compile with the package's
`include/` and link `lib/libx11wasm.a`, `--js-library js/library.js`,
`--pre-js js/dom.js` and `-sMODULARIZE`. The exported
`createX11App(createApp, { root, windowManager })` initializes its built-in
display and returns the application instance. Use `-sASYNCIFY` for blocking
event reads.

For a static site, serve `index.js`, `x11-server.mjs` and `x11-server.wasm`
together and import `./index.js`. The browser port is built with Emscripten
7.0.1. Redistribution terms accompany the package in `LICENSE`,
`THIRD_PARTY_NOTICES.md`, `LICENSES/` and `protocol/licenses/`.
