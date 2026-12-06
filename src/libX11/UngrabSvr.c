#include "XlibInt.h"

int XUngrabServer(Display *display)
{
    BrowserFlushPixmapRequests(display);
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    if (display == x11wasm_browserDisplay.serverGrabClient
            && x11wasm_browserDisplay.serverGrabDepth > 0) {
	if (--x11wasm_browserDisplay.serverGrabDepth == 0) x11wasm_browserDisplay.serverGrabClient = NULL;
	BrowserSyncServerGrabState();
    }
    int status = XFlush(display);
    WireServiceConnections();
    return status;
}
