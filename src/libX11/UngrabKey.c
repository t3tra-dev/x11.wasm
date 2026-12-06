#include "browser/EventInt.h"

EMSCRIPTEN_KEEPALIVE int
XUngrabKey(
    Display *display,
    int keycode,
    unsigned int modifiers,
    Window grabWindow)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserValueOrError(&display, keycode,
	    BrowserPassiveGrabKeycodeIsValid(display, keycode),
	    X11_WASM_XREQ_UNGRAB_KEY)
	    || !BrowserValueOrError(&display, (long)modifiers,
		    BrowserPassiveGrabModifierMaskIsValid(modifiers),
		    X11_WASM_XREQ_UNGRAB_KEY)) {
	return Success;
    }
    if (BrowserWindowResourceOrError(&display, grabWindow,
	    X11_WASM_XREQ_UNGRAB_KEY) == NULL) {
	return Success;
    }
    if (BrowserClientForDisplay(display)) {
	BrowserRemovePassiveKeyGrabs(display, grabWindow, keycode, modifiers);
    }
    return XNoOp(display);
}
