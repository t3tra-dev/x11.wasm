#include "XlibInt.h"

EMSCRIPTEN_KEEPALIVE int
XUngrabPointer(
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
    if (display == x11wasm_browserDisplay.pointerGrabClient
	    && BrowserRequestTimeIsValid(time, x11wasm_browserDisplay.pointerGrabTime)
	    && (x11wasm_browserDisplay.pointerGrabWindow != None)) {
	effectiveTime = BrowserRequestEffectiveTime(time);
	BrowserDeactivatePointerGrab();
	x11wasm_browserDisplay.pointerGrabTime = effectiveTime;
    }
    return XNoOp(display);
}
