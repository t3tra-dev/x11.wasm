#include "XlibInt.h"

int
XQueryKeymap(
    Display *display,
    char keysReturn[32])
{
    BrowserFlushPixmapRequests(display);
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if ((BrowserClientForDisplay(display) != NULL) && (keysReturn != NULL)) {
	memcpy(keysReturn, x11wasm_browserDisplay.keymap, sizeof(x11wasm_browserDisplay.keymap));
    } else if (keysReturn != NULL) {
	memset(keysReturn, 0, 32);
    }
    return XNoOp(display);
}
