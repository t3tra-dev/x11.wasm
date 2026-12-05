# x11.wasm

Browser-oriented X11/Xlib compatibility layer for WASM applications.

## Display model

The browser backend intentionally exposes a small X11 display model:

- one shared browser display with one screen (`DefaultScreen == 0`, `ScreenCount == 1`);
- one 24-bit `TrueColor` default visual (`visualid == 1`, RGB masks
  `0xff0000`, `0x00ff00`, and `0x0000ff`, `bits_per_rgb == 8`);
- one window depth (`24`) plus pixmap formats for depth 1 bitmap pixmaps and
  depth 24 pixmaps stored as 32 bpp canvas data;
- colormaps are valid only for the default visual.

Unsupported screens, depths, visual classes, and non-default visuals are
reported as missing by visual/depth queries and rejected by window or colormap
creation with `BadMatch`. Adding multiple screens, other depths, PseudoColor,
or alternate visuals should update the runtime harness expectations at the same
time.

Each successful `XOpenDisplay` opens a logical client connection to the same
WASM instance. Clients share the root window, XIDs, atoms and properties. Each
has its own `Display *`, event queue, window event masks and default GC.
`XGetWindowAttributes` reports the caller's mask in `your_event_mask` and the
union in `all_event_masks`. Select input explicitly on the root when needed.
`XSync(dpy, True)` discards only that connection's queued events. Closing a
connection releases its subscriptions and applies its resource close-down mode.

Core font queries can read BDF metrics from the module's filesystem. Add the
BDF files and a standard `fonts.dir` index under `/browser/fonts`, or select
another directory with `XSetFontPath`. `XListFonts` uses the registered names,
and `XQueryFont` returns the character metrics and properties for a font or GC.
Text rendering uses browser fonts.

## Buffered Xlib and XCB clients

Build the X11 server and the upstream client libraries with `make protocol-sdk`.
The first build downloads checksum-pinned X.Org sources. It needs Emscripten,
Ninja, Make, a host C compiler, pkg-config and Python 3 with XML support.
Set `PYTHON` to select the interpreter. The server handles the 120 X11 core
request opcodes in both byte orders. Its setup advertises one screen, depths
1 and 24, a maximum request length of 65,535 words and no wire extensions.

Compile the application against the SDK headers and use the archive paths
explicitly. Emscripten treats `-lX11` as a system library flag.

```sh
sdk=build/protocol-client
emcc app.c -I"$sdk/include" "$sdk/lib/libX11.a" "$sdk/lib/libxcb.a" \
  --js-library src/protocol-client/device.js -sASYNCIFY -sMODULARIZE \
  -sEXPORT_NAME=createApp -o build/browser/app.js
```

Load `x11-server.js` and `app.js` on the same page, then instantiate them.

```js
const server = await createX11Server();
const app = await createApp({ x11WasmServer: server });
```

Each `XOpenDisplay(":0")` or `xcb_connect(":0", NULL)` opens a separate local
descriptor. Xlib and XCB own their request buffers. `XFlush` submits queued
requests and `XSync` waits until the server has processed them. Blocking reads
yield to the browser through Asyncify. Multiple application modules can share
the same server object.

For a byte-stream client, use `server.openX11Connection()` or the C functions
in `include/X11Wasm/Wire.h`. Start with the X11 connection prefix. A write may
contain part of a packet or several packets. Reads return available bytes,
including replies, errors and events, in connection order.

The existing `libx11wasm.a` and bundled headers provide the direct-call ABI
used by embedded applications such as Tk. This ABI retains immediate request
execution. Use the protocol SDK when client-side buffering or a pollable
`ConnectionNumber` is required.

## X Test Suite and coverage

`make test` runs the browser regressions. Install both browser binaries with
`npx playwright install chromium`. The tab focus tests use full Chromium to
exercise native tab activation. The other tests default to Chromium Headless Shell.

`make test-protocol` also builds
upstream Xlib/XCB and checks flush visibility and blocking event reads with
independent Wasm clients.

The XTS adapter runs unmodified native test binaries against the Wasm display in
Chromium. Build XTS on the host and use the LLVM tools matching the Emscripten
compiler. Set `XTS_SRC` and `XTS_BUILD` to the XTS source and build directories.
CI links the native tests to libX11 built with `--disable-loadable-xcursor`.
This keeps the first depth-1 pixmap creation buffered as XSync purpose 2
expects. Loading Xcursor can flush that request while probing for RENDER.

```sh
make test-xts XTS_SRC="$XTS_SRC" XTS_BUILD="$XTS_BUILD"
```

The baseline runs every upstream Xproto executable and selected Xlib purposes
for window geometry and stacking, image transfer, fonts, properties, selections,
GCs, event delivery and buffered requests. See the selectors in
`tools/xts-results.py`. The runner copies the upstream pixel references into
the test working directories. The adapter installs the XTS BDF fonts and sets
`x11WasmImplicitWmState: false` so the tests start with no window-manager-owned
`WM_STATE` property on newly mapped windows.

`build/xts/results.json` records each TET result and `build/xts/wire-coverage.txt`
contains the LLVM report. Individual journals, logs and the profile are under
`build/xts/`.

To run individual test purposes, pass `--tp EXECUTABLE N[,N...]`. Repeated
selections for the same executable are combined. A positional executable or
suite directory runs in full. The runner reports `INCOMPLETE` and exits with
an error if the journal omits a selected purpose.

```sh
ninja -f build.ninja wire-server
node tools/xts-display.cjs --tcp \
  python3 tools/xts-results.py --config "$XTS_SRC/xts5/tetexec.cfg.in" \
  --output build/xts-events --tp "$XTS_BUILD/xts5/Xlib12/XSendEvent" 1
```

The Xproto harness requires the adapter's loopback TCP listener. The default
transport for Xlib clients is a Unix socket in a private temporary directory.

At XTS revision `6cf94400`, the baseline ran 488 purposes from 168 executables.
TET recorded 363 PASS, 122 UNTESTED, 2 UNSUPPORTED and 1 NOTINUSE.
LLVM recorded 1,721 of 1,882 lines (91.45%) and 1,277 of 1,456 branches
(87.71%) across the seven `src/libX11/Wire*.c` files. In `WireEvents.c` it
covered 284 of 292 lines (97.26%) and 545 of 556 branches (98.02%).

## Waiting for X events

`XNextEvent`, `XPeekEvent`, `XMaskEvent`, `XWindowEvent`, `XIfEvent`, and
`XPeekIfEvent` check the queue, flush on a miss, and wait for a matching
event. Other events stay in queue order. Link the browser application with
`-sASYNCIFY=1` to let these calls suspend. A JavaScript caller can await a C
entry point with `Module.ccall(name, type, argTypes, args, {async: true})`
when `ccall` is exported. In a build without suspension, a blocking read
that would have to wait returns `BadImplementation`.

An embedding that owns its event loop can use `XPending` and the
`XCheck*Event` functions to poll. Set the optional
`Module.x11WasmEventsQueued` callback to schedule that work after events
arrive. Enqueues within one JavaScript turn may share a notification.
Check the queue in the callback because another reader may already have
consumed the event.

## Optional window manager

Decoration controls bundle Lucide icons locally. See `THIRD_PARTY_NOTICES.md`
and `LICENSES/Lucide.txt` for the pinned source and redistribution terms.

Decorations are disabled by default. Set `Module.x11WasmWindowManager = true`
before initializing the runtime, or pass `windowManager: true` to
`X11WasmDOM.createBackend({ root, module, windowManager: true })` when creating
a backend directly. The native manager bridge must be included in the build.

The manager decorates normal, dialog, and utility root-level InputOutput
windows. Native identity resolves Tk wrapper/client metadata and excludes
widget children, InputOnly, override-redirect, and menu/popup windows. The
first recognized EWMH window type takes precedence over fallback types.
Closing requests `WM_DELETE_WINDOW`; the application may refuse.
`backend.setWindowManagerEnabled(false)` removes decorations and restores the
original DOM presentation without changing the logical X11 window tree.
Call `backend.setWindowManagerEnabled(true)` to enable them again.

The root-local window taskbar lists mapped and minimized windows. Select a
window there to restore it or explicitly bring an offscreen titlebar back
into the root. Enabling decorations does not move the client, including
windows initially at `y=0` or with explicit position hints.

Move, eight-direction resize, activation, and state controls use the native
manager bridge. Resize and maximization honor normal size hints. Maximize
reserves 28 pixels for the titlebar and 32 for the taskbar; it is separate from
browser fullscreen. Minimize preserves maximization, and Restore returns to
the saved normal geometry. Explicit program geometry while maximized updates
that restore target; root-size reflow does not. Native refusal leaves state
unchanged. Gesture capture is released on cancellation, blur, unmap, destroy,
or disabling decorations.

## Chrome test logs

On POSIX systems, crash reporting or updater descendants may retain Chrome's
stderr pipe and delay Playwright shutdown. Enable per-run regular-file logs
for the same installed Chrome without changing timeouts or exit status:

```sh
PLAYWRIGHT_CHANNEL=chrome PLAYWRIGHT_CHROME_STDIO_DIR=build/internal/chrome-stdio npm run test:browser -- --workers=1
```

The printed `run-*/chrome-<pid>.log` files are retained under that directory.
The wrapper preserves the browser PID, arguments, and CDP pipes. For a custom
Chrome installation, set `PLAYWRIGHT_CHROME_EXECUTABLE` to its absolute path.
Leaving `PLAYWRIGHT_CHROME_STDIO_DIR` unset preserves the normal launch path.

## License

Original project code is licensed under the [MIT License](LICENSE).
X11-derived public headers and generated tables retain their upstream terms.
See [Third-Party Notices](THIRD_PARTY_NOTICES.md) and [LICENSES](LICENSES/).

Library and JavaScript build targets collect the license texts next to the
archive and JS build directory; the browser target also collects them in
`build/browser/`. Include these notices when redistributing build outputs.
To collect only the notices, run `ninja -f build.ninja x11wasm_licenses`.
