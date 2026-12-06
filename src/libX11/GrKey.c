#include "browser/EventInt.h"

EMSCRIPTEN_KEEPALIVE int
XGrabKey(
    Display *display,
    int keycode,
    unsigned int modifiers,
    Window grabWindow,
    Bool ownerEvents,
    int pointerMode,
    int keyboardMode)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserValueOrError(&display, keycode,
	    BrowserPassiveGrabKeycodeIsValid(display, keycode),
	    X11_WASM_XREQ_GRAB_KEY)
	    || !BrowserValueOrError(&display, (long)modifiers,
		    BrowserPassiveGrabModifierMaskIsValid(modifiers),
		    X11_WASM_XREQ_GRAB_KEY)
	    || !BrowserValidateBool(&display, ownerEvents,
		    X11_WASM_XREQ_GRAB_KEY)
	    || !BrowserValueOrError(&display, pointerMode,
		    BrowserGrabModeIsValid(pointerMode),
		    X11_WASM_XREQ_GRAB_KEY)
	    || !BrowserValueOrError(&display, keyboardMode,
		    BrowserGrabModeIsValid(keyboardMode),
		    X11_WASM_XREQ_GRAB_KEY)) {
	return Success;
    }
    if (BrowserWindowResourceOrError(&display, grabWindow,
	    X11_WASM_XREQ_GRAB_KEY) == NULL) {
	return Success;
    }
    return BrowserRegisterPassiveKeyGrab(display, keycode, modifiers, grabWindow, ownerEvents,
            pointerMode, keyboardMode);
}
