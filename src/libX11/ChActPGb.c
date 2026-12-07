#include "XlibInt.h"

EMSCRIPTEN_KEEPALIVE int
XChangeActivePointerGrab(
    Display *display,
    unsigned int eventMask,
    Cursor cursor,
    Time time)
{
    /* Xlib sends this argument in a CARD16 request field. */
    eventMask = (uint16_t)eventMask;
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserValueOrError(&display, (long)eventMask,
	    BrowserPointerGrabEventMaskIsValid(eventMask),
	    X11_WASM_XREQ_CHANGE_ACTIVE_POINTER_GRAB)) {
	return Success;
    }
    if ((cursor != None) && (BrowserCursorResourceOrError(&display, cursor,
	    X11_WASM_XREQ_CHANGE_ACTIVE_POINTER_GRAB) == NULL)) {
	return Success;
    }
    if (!BrowserRequestTimeIsValid(time, x11wasm_browserDisplay.pointerGrabTime)) {
	return Success;
    }
    if (display == x11wasm_browserDisplay.pointerGrabClient
            && x11wasm_browserDisplay.pointerGrabWindow != None) {
	x11wasm_browserDisplay.pointerGrabEventMask = eventMask;
	BrowserSetPointerGrabCursor(cursor);
	BrowserSyncPointerGrabCursor();
	BrowserSyncPointerGrabState();
    }
    return XNoOp(display);
}
