#include "browser/EventInt.h"

EMSCRIPTEN_KEEPALIVE int
XGrabButton(
    Display *display,
    unsigned int button,
    unsigned int modifiers,
    Window grabWindow,
    Bool ownerEvents,
    unsigned int eventMask,
    int pointerMode,
    int keyboardMode,
    Window confineTo,
    Cursor cursor)
{
    /* Xlib sends this argument in a CARD16 request field. */
    eventMask = (uint16_t)eventMask;
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserValueOrError(&display, (long)button,
	    BrowserPassiveGrabButtonIsValid(button),
	    X11_WASM_XREQ_GRAB_BUTTON)
	    || !BrowserValueOrError(&display, (long)modifiers,
		    BrowserPassiveGrabModifierMaskIsValid(modifiers),
		    X11_WASM_XREQ_GRAB_BUTTON)
	    || !BrowserValidateBool(&display, ownerEvents,
		    X11_WASM_XREQ_GRAB_BUTTON)
	    || !BrowserValueOrError(&display, (long)eventMask,
		    BrowserPointerGrabEventMaskIsValid(eventMask),
		    X11_WASM_XREQ_GRAB_BUTTON)
	    || !BrowserValueOrError(&display, pointerMode,
		    BrowserGrabModeIsValid(pointerMode),
		    X11_WASM_XREQ_GRAB_BUTTON)
	    || !BrowserValueOrError(&display, keyboardMode,
		    BrowserGrabModeIsValid(keyboardMode),
		    X11_WASM_XREQ_GRAB_BUTTON)) {
	return Success;
    }
    if (BrowserWindowResourceOrError(&display, grabWindow,
	    X11_WASM_XREQ_GRAB_BUTTON) == NULL) {
	return Success;
    }
    if ((confineTo != None) && (BrowserWindowResourceOrError(&display,
	    confineTo, X11_WASM_XREQ_GRAB_BUTTON) == NULL)) {
	return Success;
    }
    if ((cursor != None) && (BrowserCursorResourceOrError(&display, cursor,
	    X11_WASM_XREQ_GRAB_BUTTON) == NULL)) {
	return Success;
    }
    return BrowserRegisterPassiveButtonGrab(display, button, modifiers, grabWindow, ownerEvents,
            eventMask, pointerMode, keyboardMode, confineTo, cursor);
}
