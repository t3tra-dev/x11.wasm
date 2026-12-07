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

### Choose server extensions

The package root starts the full server. Import `x11.wasm/core` to start a
server with an explicit extension set. Each extension entry references its own
Wasm asset. A core-only import has no dependency on the optional assets.
Vite and webpack can emit the assets referenced by the application. At startup
the browser fetches the core Wasm and the extensions passed to that server.
The JavaScript bridge for browser drawing and input is shared.

```js
import { createX11Server } from "x11.wasm/core";
import { shape } from "x11.wasm/extensions/shape";
import createEditor from "./editor.mjs";

const server = await createX11Server({ root: "#screen", extensions: [shape] });
await server.connectClient(createEditor);
```

Extensions are installed once, before the first connection. Omitting
`extensions` on the core entry selects the empty set. Each server on the
page owns its configuration. Use Xlib or the wire protocol's ordinary
`QueryExtension` and `ListExtensions` calls to discover its capabilities.

| Import under `x11.wasm/extensions/` | JS export | X11 name | Available to |
| --- | --- | --- | --- |
| `big-requests` | `bigRequests` | `BIG-REQUESTS` | direct and wire |
| `shape` | `shape` | `SHAPE` | direct and wire |
| `xinput` | `xinput` | `XInputExtension` (XI1) | direct and wire |
| `xtest` | `xtest` | `XTEST` | direct and wire |
| `screensaver` | `screenSaver` | `MIT-SCREEN-SAVER` | direct |
| `x11-wasm` | `x11Wasm` | `X11-WASM` | direct |

XTEST supports core input on its own. Include `xinput` for XTEST's XI
device operations. Core screen-saver requests work in the empty set.

### Displays and windows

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

Windows start unmapped and expose `id`, `map()`, `unmap()` and `destroy()`.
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

For a smaller statically linked direct application, use `lib/libx11wasm-core.a`.
Link each required `lib/libx11wasm-<feature>.a` and call its installer from
`<X11Wasm/Extensions.h>` before opening a display. For example, call
`X11WasmInstallShape()` for `libx11wasm-shape.a`. Check the return value
for success.

### Xt Intrinsics

Xt resides in the application Wasm. To build an Xt client for
`server.connectClient()`, use the buffered SDK:

```sh
sdk=node_modules/x11.wasm
emcc editor.c -I"$sdk/xt/include" -I"$sdk/protocol/include" \
  "$sdk/xt/lib/libXt.a" "$sdk/protocol/lib/libX11.a" "$sdk/protocol/lib/libxcb.a" \
  --js-library "$sdk/protocol/device.js" -sASYNCIFY -sMODULARIZE -sEXPORT_ES6 \
  -o editor.mjs
```

A direct application hosted by `createX11App()` uses the direct ABI and the
port's Xlib headers first. The protocol include directory supplies platform
headers such as `X11/Xos.h`.

```sh
sdk=node_modules/x11.wasm
emcc editor.c -DX11_WASM_POLLABLE_DISPLAY \
  -I"$sdk/xt/direct/include" -I"$sdk/include" -I"$sdk/protocol/include" \
  "$sdk/xt/direct/lib/libXt.a" "$sdk/lib/libx11wasm.a" \
  --js-library "$sdk/js/library.js" --pre-js "$sdk/js/dom.js" \
  -sASYNCIFY -sMODULARIZE -sEXPORT_ES6 -o editor.mjs
```

The two Xt archives use different Xlib `Display` layouts. Choose the
archive that matches the application's Xlib. Both support browser event-loop
waits with Asyncify. This build uses Xt's single-threaded configuration and
disables XSMP session-manager transport.

For a static site using the full server, serve `index.js`, `client.js`,
`x11-server.mjs` and `x11-server.wasm` together. The core entry also uses
`core.js`, `x11-core.mjs`, `x11-core.wasm`, `extensions/descriptor.js` and
the JS and Wasm files for the selected extensions. The browser port is built
with Emscripten 7.0.1. See `LICENSE`, `THIRD_PARTY_NOTICES.md`, `LICENSES/`,
`protocol/licenses/` and `xt/licenses/` for redistribution terms.
