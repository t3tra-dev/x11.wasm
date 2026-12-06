#include "XlibInt.h"

int XGrabServer(Display *display)
{
    BrowserFlushPixmapRequests(display);
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    if (!x11wasm_browserDisplay.serverGrabClient || x11wasm_browserDisplay.serverGrabClient == display) {
        x11wasm_browserDisplay.serverGrabClient = display;
	x11wasm_browserDisplay.serverGrabDepth++;
	BrowserSyncServerGrabState();
    }
    return XNoOp(display);
}
