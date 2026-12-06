#include "XlibInt.h"

int
XGetInputFocus(
    Display *display,
    Window *focusReturn,
    int *revertReturn)
{
    if (!BrowserWaitForServer(display)) return BadImplementation;
    BrowserFlushPixmapRequests(display);
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    if (focusReturn) {
	*focusReturn = x11wasm_browserDisplay.focusWindow;
    }
    if (revertReturn) *revertReturn = x11wasm_browserDisplay.focusRevertTo;
    return Success;
}
