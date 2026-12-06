#include "XlibInt.h"

EMSCRIPTEN_KEEPALIVE int
XUngrabKeyboard(
    Display *display,
    Time time)
{
    BrowserFlushPixmapRequests(display);
    Time effectiveTime;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (display == x11wasm_browserDisplay.keyboardGrabClient
	    && BrowserRequestTimeIsValid(time, x11wasm_browserDisplay.keyboardGrabTime)
	    && (x11wasm_browserDisplay.keyboardGrabWindow != None)) {
	effectiveTime = BrowserRequestEffectiveTime(time);
	BrowserDeactivateKeyboardGrab();
	x11wasm_browserDisplay.keyboardGrabTime = effectiveTime;
    }
    return XNoOp(display);
}
