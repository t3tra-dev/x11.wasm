#ifndef X11WASM_EXTENSIONS_H
#define X11WASM_EXTENSIONS_H

#ifdef __cplusplus
extern "C" {
#endif

/* Install the extensions linked into a selectable direct client before its
 * first Xlib or wire connection. Each installer returns nonzero on success.
 * The compatibility archive already installs all six at startup. */
int X11WasmInstallBigRequests(void);
int X11WasmInstallBrowserMarker(void);
int X11WasmInstallScreenSaver(void);
int X11WasmInstallShape(void);
int X11WasmInstallXInput(void);
int X11WasmInstallXTest(void);

#ifdef __cplusplus
}
#endif

#endif
