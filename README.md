# x11.wasm

Browser-oriented X11/Xlib compatibility layer for WASM applications.

## npm distribution

The [JavaScript API](npm/README.md) provides a browser X server, independent
client displays and windows through the npm ES module entry point.
Publishing a stable GitHub Release (`vX.Y.Z`) builds its tagged sources and
publishes the tarball to npm. The trusted publisher is the GitHub Actions
workflow `publish.yml` in this repository, with direct publishing enabled
and the environment field left empty.

To pack an existing release, run `Publish to npm` from `main` in Actions
and enter its tag. Download the `npm-package` artifact to inspect or install
the tarball. Select `Publish the tarball to npm` to publish that version.

## Display model

The package root includes the standard extension set. For a core-only server
or an application-specific set, import from `x11.wasm/core` and pass the
desired extension descriptors at initialization. Each server owns its own
registry. Xt Intrinsics link into the application and work with a core-only
server. The [npm guide](npm/README.md) lists the extension entries and the
compiler and linker options for buffered and direct Xt clients.
Build the SDKs with `make xt-sdk` and run the Xt browser checks with
`make test-xt`.

By default, the server has one screen with a 24-bit TrueColor root visual.
To create multiple screens on the same server, supply a separate DOM element
for each root. Each screen has its own dimensions, window tree, visuals and
default colormap. For example, this opens a connection whose default root
uses an 8-bit indexed colormap on the second screen.

```js
const server = await createX11Server({
  screens: [{ root: "#main" }, { root: "#preview", defaultVisual: "PseudoColor" }]
});
const preview = server.openDisplay({ screen: 1 });
```

Xlib clients can select the same screen with `XOpenDisplay("browser:0.1")`.
Use `ScreenCount`, `ScreenOfDisplay`, `XGetVisualInfo` and `XListDepths`
to enumerate each screen's capabilities. The server supplies a 24-bit
TrueColor visual and 8-bit PseudoColor, GrayScale and DirectColor visuals.
Pixmap depths are 1, 8 and 24.

By default, x11.wasm captures DOM wheel events and exposes them to Xlib clients
through `X11_WASM_BROWSER_WHEEL_MASK` (bit 28). Embedders can set
`browserWheelEvents: false` in `createX11Server` or `createX11App` to leave
wheel input to the page. In that configuration, Xlib and wire connections
accept only X11 core window event masks and report `BadValue` for bit 28.
For a raw Emscripten factory, pass `x11WasmBrowserWheelEvents: false` at startup.

Each successful `XOpenDisplay` opens a logical client connection to the same
Wasm instance. Clients share the screens, XIDs, atoms and properties. Each
has its own `Display *`, event queue, window event masks and default GC.
`XGetWindowAttributes` reports the caller's mask in `your_event_mask` and the
union in `all_event_masks`. Select input explicitly on the root when needed.
`XSync(dpy, True)` discards only that connection's queued events. Closing a
connection releases its subscriptions and applies its resource close-down mode.

The default Xlib error handler writes a diagnostic to stderr and exits the
Wasm program. It returns after reporting `BadImplementation`, following Xlib.
Applications that handle protocol errors themselves can install a handler
with `XSetErrorHandler`. The default fatal I/O handler also reports and exits.

Xlib can load BDF core fonts from the module's filesystem. Add the
BDF files and a standard `fonts.dir` index under `/browser/fonts`, or select
another directory with `XSetFontPath`. `XListFonts` uses the registered names,
and `XQueryFont` returns the character metrics and properties for a font or GC.
Core text drawing uses the BDF glyph bitmaps, bearings and advances for both
8-bit and 16-bit strings. Browser-backed font families use Canvas text rendering.

Virtual XI1 keyboard devices emit an `x11wasmdevicefeedback` DOM event on
the server root when a client changes their LEDs or displays a string or
integer. Its `detail` contains `deviceId`, `feedbackClass`, `feedbackId`
and `value`. Strings support up to 16 printable ASCII symbols. Integer
outputs use signed 32-bit values and LED outputs use a 32-bit mask.
`XDeviceBell` uses the browser bell with the selected feedback's volume,
pitch and duration.

## Buffered Xlib and XCB clients

Build the X11 server and the upstream client libraries with `make protocol-sdk`.
The first build downloads checksum-pinned X.Org sources. It needs Emscripten,
Ninja, Make, a host C compiler, pkg-config and Python 3 with XML support.
Set `PYTHON` to select the interpreter. The server handles the 120 X11 core
request opcodes in both byte orders. The setup reply advertises the configured roots, visuals and pixmap
formats. The maximum core request length is 65,535 words.

Compile the application against the SDK headers and use the archive paths
explicitly. Emscripten treats `-lX11` as a system library flag.

```sh
sdk=build/protocol-client
emcc app.c -I"$sdk/include" "$sdk/lib/libX11.a" "$sdk/lib/libxcb.a" \
  --js-library src/protocol-client/device.js -sASYNCIFY -sMODULARIZE \
  -sEXPORT_NAME=createApp -o build/browser/app.js
```

Import the server and pass the buffered application factory:

```js
import { createX11Server } from "x11.wasm";
const server = await createX11Server({ root: "#screen" });
const app = await server.connectClient(createApp);
```

Each `XOpenDisplay(":0")` or `xcb_connect(":0", NULL)` opens a separate local
descriptor. Xlib and XCB own their request buffers. `XFlush` submits queued
requests and `XSync` waits until the server has processed them. Blocking reads
yield to the browser through Asyncify. Multiple application modules can share
the same server object.

For a byte-stream client, use `server.openConnection()` or the C functions
in `include/X11Wasm/Wire.h`. Start with the X11 connection prefix. A write may
contain part of a packet or several packets. Reads return available bytes,
including replies, errors and events, in connection order.

`libx11wasm.a` and the bundled headers provide the direct-call ABI used by
embedded applications such as Tk. Most requests execute immediately.
`XCreatePixmap` reserves an XID and queues creation on the issuing
`Display`. After `XSync` on that connection, another client can use the
pixmap. Embedders calling `X11WasmFindResource` on its pending XID also
submit the creator's queued pixmaps. Use the protocol SDK for general Xlib
output buffering. Direct Xt clients use `X11WasmPollableConnectionNumber` via
the `X11_WASM_POLLABLE_DISPLAY` compile-time option to poll each display’s event queue.

While another connection owns a server grab, direct clients queue property
changes, deletions and rotations in request order. With Asyncify, property
reads, atom interning and `XSync` can wait for the grab to end. The wire
server checks the grab before dispatching each request.

XTEST 2.2 accepts core and XI1 input through `<X11/extensions/XTest.h>` and
the wire protocol. A delayed wire request suspends only the issuing connection.
Direct-call applications use Asyncify to yield while a positive delay elapses.
Without stack suspension a direct-call delayed input function returns zero.
`XTestDiscard` discards queued pixmap creations on the given direct
connection and returns whether it discarded any requests.

## C source layout

`src/libX11/` follows the [X.Org libX11 source tree](https://gitlab.freedesktop.org/xorg/lib/libx11/-/tree/1b169059efaf9d52f31bf5f25a3f9eece2c2e955/src).
For example, `XCreateWindow` lives in `CrWindow.c`, and `XNextEvent` in
`NextEvent.c`. Locale and input-method code, keyboard bindings, and color
management follow the upstream `xlibi18n/`, `xkb/`, and `xcms/` directories.

Browser-side resources, drawing and input delivery live in `src/libX11/browser/`.
Extension APIs live in `src/libX11/extensions/`. The byte-stream server lives
in `src/protocol-server/`, and C regression probes in `test/browser/probes/`.

After adding or moving a core, browser, wire or probe source, run
`python3 tools/gen_xlib_sources.py` to refresh the Ninja fragment used by
standalone and embedded builds. `make compile_commands` reads the same build graph.

## Browser tests and X Test Suite

`make test` runs the browser regressions. Install both browser binaries with
`npx playwright install chromium`. The tab focus tests use full Chromium to
exercise native tab activation. The other tests default to Chromium Headless Shell.

`make test-protocol` also builds
upstream Xlib/XCB for Wasm and checks flush visibility and blocking event reads with
independent Wasm clients.

### Direct XTS tests

`make test-xts` builds upstream Xlib, X/Open, Xproto, X Input (XI and
XIproto), SHAPE and Xt Intrinsics test purposes against `libx11wasm.a`.
Xt also links its direct `libXt.a` and the upstream XTS test widgets. The C tests use
the bundled X11 headers. The protocol tests use the upstream Xst request
encoders, reply decoders, and verdicts over the archive's in-memory wire
connections. Each selected protocol purpose runs in both byte orders, with
a fresh Wasm instance for each Xst child. Xproto also uses the R5 Xst client
for checks that require BIG-REQUESTS to be disabled. The R6 client enables
it during connection setup.

The build requires the XTS source tree, a host C compiler and `patch` for
the XTS source generator, Emscripten, Ninja, Python 3 and Playwright Chromium.
The suite runs without a host X server or native libX11. CI pins the XTS
revision.

```sh
npm ci
npx playwright install chromium
make test-xts XTS_SRC=/path/to/xts
make test-xts XTS_SRC=/path/to/xts XTS_CATEGORIES="xrm utility"
```

The manifests in `test/xts-direct/*.txt` select upstream programs and purpose
numbers. Each purpose runs in its own browser page with a new Wasm instance.
The adapter supplies the test environment and calls the startup, test and
cleanup functions generated by XTS. The build compares each selected test
body with the one generated for the complete upstream program.

The event tests use a browser implementation of the XTS `block()` helper.
It schedules an observer for the next browser task and calls the Xlib
function. An immediate return cancels the observer. When the read suspends
through Asyncify, the observer opens a second connection and sends the
upstream wakeup event. The test checks the return order, the event and
the Xlib output buffer using the original assertions.

Three server-grab purposes run the TET parent and child callbacks on separate
Wasm stacks. Both use direct Xlib connections to the same server. The parent
checks for a property notification while it owns the grab, then checks again
after it releases the grab or closes its connection. The browser runner waits
for the final TET verdict after both callbacks finish.

The default error-handler purposes run the child branch in an independent
Wasm instance. The parent reads the child's redirected output and checks
that the handler terminated the instance.

The build applies local input corrections from `tools/xts-inputs/` to
copies of the pinned XTS sources. In `XI/UngrabDeviceButton` TP2 the
generator must initialize the grab
arguments before the first request. In XIproto the request encoder writes
resolution controls in the client's byte order, and the string feedback
fixture includes the keysym array in its length. Both byte orders run the
original protocol assertions.

The `XGetClassHint` fixture writes correctly sized 8- and 16-bit properties.
The `XcmsVisualOfCCC` fixture obtains a color conversion context from the
default colormap before checking its visual ID. The `XUnsetICFocus` fixture
creates and focuses an input context. It verifies that the configured focus window
is preserved and observes the browser input method losing focus.

Each purpose expects TET PASS by default. A manifest line can also record
other observed verdicts. For example, `Xlib11/CreateNotify 1 NOTINUSE: 2`
runs both purposes, expects PASS for TP1 and NOTINUSE for TP2. UNTESTED,
UNSUPPORTED and known FAIL results use the same syntax. Any change in verdict fails the regression
check, including an unexpected PASS. The console summary counts actual TET
verdicts separately from Playwright's count of matching expectations.

`build/xts-direct/plan.json` records the selection and its expectations.
Each completed TET invocation adds its actual verdict to the test result's
`TET` annotations in `results.json`, in execution order. The full run also
writes `inventory.json` with the selected variants and the remaining
purposes for every upstream chapter. An unselected
purpose has no verdict in that run. The denominator includes upstream
UNTESTED and NOTINUSE purposes. The direct tests use two browser screens
with independent roots. One screen uses an indexed default visual, and Xcms
runs with a PseudoColor primary screen as well. The XTS configuration uses
core X11 event masks. The browser regressions cover the default wheel-enabled
configuration.

At XTS revision `6cf94400`, the non-Xt chapters cover 4,521 program/purpose
pairs across 809 program variants. The table counts each upstream purpose
once per source program, including purposes exercised in both byte orders
or as both a function and a macro.

| Suite | TET PASS | Executed purposes | Upstream purposes |
| --- | ---: | ---: | ---: |
| Xlib3–17 and X/Open | 3,083 | 3,653 | 3,653 |
| Xproto | 389 | 389 | 389 |
| XI | 285 | 316 | 316 |
| XIproto | 108 | 108 | 108 |
| SHAPE | 11 | 11 | 11 |
| X11 subtotal | 3,876 | 4,477 | 4,477 |
| Xt3–15, XtC and XtE | 1,092 | 1,458 | 1,458 |
| Total | 4,968 | 5,935 | 5,935 |

The other 601 X11 purposes return UNTESTED (318), NOTINUSE (270), or
UNSUPPORTED (13).

The 282 Xt programs also report 354 UNTESTED, 3 NOTINUSE, 5 UNSUPPORTED
and 4 FAIL. Of the UNTESTED purposes, 349 are upstream XTS stubs. Five
allocation tests observe Xt's fatal `allocError` but also require the allocation call
to return NULL after this fatal error. The UNSUPPORTED cases target earlier
releases of the Intrinsics. The four FAIL results preserve libXt 1.3.1's
geometry behavior for existing Xaw and Motif applications. See the
[geometry assertions](test/xts-direct/intrinsics-geometry.md) and the
[per-purpose results](test/xts-direct/intrinsics.txt).

The Xt AVS harness runs a fresh Wasm instance for each purpose. Its child
adapter supports the parent waiting for a child and inspecting its exit
status, event counters, or redirected output. Parallel Unix processes are
outside the scope of this adapter.

To run only the full XI and XIproto chapters, build them separately and
point Playwright at that output.

```sh
python3 tools/build-xts-direct.py --xts-src /path/to/xts --xi-suite XI --xi-suite XIproto --output build/xi-all
XTS_DIRECT_OUTPUT=build/xi-all npx playwright test -c test/xts-direct/playwright.config.cjs
```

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
