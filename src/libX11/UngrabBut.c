#include "browser/EventInt.h"

EMSCRIPTEN_KEEPALIVE int
XUngrabButton(
    Display *display,
    unsigned int button,
    unsigned int modifiers,
    Window grabWindow)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserValueOrError(&display, (long)button,
	    BrowserPassiveGrabButtonIsValid(button),
	    X11_WASM_XREQ_UNGRAB_BUTTON)
	    || !BrowserValueOrError(&display, (long)modifiers,
		    BrowserPassiveGrabModifierMaskIsValid(modifiers),
		    X11_WASM_XREQ_UNGRAB_BUTTON)) {
	return Success;
    }
    if (BrowserWindowResourceOrError(&display, grabWindow,
	    X11_WASM_XREQ_UNGRAB_BUTTON) == NULL) {
	return Success;
    }
    if (BrowserClientForDisplay(display)) {
	BrowserRemovePassiveButtonGrabs(display, grabWindow, button, modifiers);
    }
    return XNoOp(display);
}
