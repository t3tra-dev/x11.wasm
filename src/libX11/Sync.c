#include "XlibInt.h"

int XSync(Display *display, Bool discard)
{
    int result;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    LastKnownRequestProcessed(display)++;
    if (display == &x11wasm_browserDisplay.display) {
	x11wasm_browserDisplay.syncSerial++;
    }
    result = BrowserFlushToJs(display);
    if (discard) {
	BrowserClearClientQueue(BrowserClientForDisplay(display));
    }
    return result;
}
