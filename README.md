# x11.wasm

Run X11 applications in the browser. Each server draws into a DOM container and can host independent JavaScript, Xlib and XCB clients.

## JavaScript API

Install with `npm install x11.wasm`. This ES module opens a window in a page containing `<div id="screen" style="height: 320px"></div>`.

```js
import { createX11Server } from "x11.wasm";

const server = await createX11Server({ root: "#screen", windowManager: true });
const display = server.openDisplay();
const win = display.createWindow({
  title: "Preview", width: 240, height: 120, background: 0xeaf2ff,
});
win.map();
```

`root` accepts an element or CSS selector. To reuse a canvas for the root window, put it directly inside that container. Each `openDisplay()` shares the server's windows and has its own event queue. Call `win.destroy()` to remove one window or `display.close()` to close the client. [JavaScript API](npm/README.md)

The package entry point starts the full server. To select extensions when building from this checkout, import `createX11Server` from `x11.wasm/core` and pass an `extensions` array at startup. For example, import `shape` from `x11.wasm/extensions/shape` and use `extensions: [shape]`. The core entry point loads only the selected extensions. [Extension imports](npm/README.md#choose-server-extensions)

## C API

**Xlib in the application module.** Include `<X11/Xlib.h>`, open a connection with `XOpenDisplay(NULL)` and create and map windows with the usual Xlib calls. Link the npm package's `lib/libx11wasm.a` and browser glue as below. [Example C client](test/browser/sdk-client.c)

```sh
sdk=node_modules/x11.wasm
emcc client.c -I"$sdk/include" "$sdk/lib/libx11wasm.a" \
  --js-library "$sdk/js/library.js" --pre-js "$sdk/js/dom.js" \
  -sMODULARIZE -sASYNCIFY -o client.mjs
```

Import `createX11App` from `x11.wasm` and the default `factory` from `./client.mjs`. Start the application with `await createX11App(factory, { root: "#screen" })`.

**Xlib or XCB on a shared server.** Compile with the headers in `protocol/include/` and link with `protocol/lib/libxcb.a` and `--js-library protocol/device.js`. Xlib clients also link `protocol/lib/libX11.a` before `libxcb.a`. Pass the client factory to `await server.connectClient(factory)`. These clients buffer requests. Submit them with `XFlush` or `xcb_flush`. Xlib clients can wait for completion with `XSync`. A raw protocol client can use `server.openConnection()`. [C wire API](include/X11Wasm/Wire.h)

For Xt Intrinsics, link the application with the `libXt.a` that matches its Xlib ABI. The SDK provides both direct and buffered variants. [Xt link examples](npm/README.md#xt-intrinsics)

## Event loop

Browser input arrives when the page yields. In a C application with a blocking event loop, link with `-sASYNCIFY` so `XNextEvent` can suspend until an event arrives. A direct Xlib build without stack suspension returns `BadImplementation` if a blocking read would have to wait.

If the host owns the loop, use `XPending` and `XCheck*Event` to process queued events, then return control to the browser. A direct embedder can schedule this work with `Module.x11WasmEventsQueued`. Notifications may be coalesced, so check the queue on each wakeup.

## Build and test

Use Emscripten 7.0.1, Make, Ninja, Python 3 and Node.js with npm. The protocol SDK also uses a host C compiler and pkg-config. XTS uses a host C compiler and `patch`.

```sh
npm ci
make browser
npx playwright install chromium
make test
make test-protocol
```

`make browser` writes the browser app to `build/browser/`. Use `make lib` for the direct Xlib archive and `make protocol-sdk` for the buffered client libraries. `make xt-sdk` builds both Xt variants.

<a id="direct-xts-tests"></a>

## X Test Suite coverage

The X.Org X Test Suite runs in the browser against `libx11wasm.a`, without a host X server or native Xlib. The results below use revision `6cf94400`. Point `XTS_SRC` at a checkout of that revision to reproduce them. [X.Org X Test Suite](https://gitlab.freedesktop.org/xorg/test/xts)

```sh
make test-xts XTS_SRC=/path/to/xts
```

Each upstream test purpose is counted once across byte orders, function and macro variants, and screen configurations. The default visual, depth and colormap tests run with TrueColor, PseudoColor and GrayScale primary screens.

| Suite | Purposes run / upstream | TET PASS |
| --- | ---: | ---: |
| Xlib 3–17 and X/Open | 3,653 / 3,653 | 3,083 |
| Xproto | 389 / 389 | 389 |
| X Input (XI) | 316 / 316 | 285 |
| XIproto | 108 / 108 | 108 |
| SHAPE | 11 / 11 | 11 |
| Xt Intrinsics | 1,458 / 1,458 | 1,092 |
| **Total** | **5,935 / 5,935** | **4,968** |

Across these suites the other verdicts were 672 UNTESTED, 273 NOTINUSE, 18 UNSUPPORTED and 4 FAIL. All four failures concern Xt geometry. [Geometry assertions](test/xts-direct/intrinsics-geometry.md)

[License](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.md)
