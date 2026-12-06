#include "XlibInt.h"

int XSelectInput(Display *display, Window window, long mask)
{
    X11WasmResource *r = BrowserWindowResourceOrError(&display, window,
	    X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES);

    if (r != NULL) {
	if (!BrowserValidateWindowEventMask(&display, mask,
		x11wasm_browserDisplay.allowedWindowEventMask,
		X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES)) {
	    return Success;
	}
	if (!BrowserSelectMask(display, r, mask)) return Success;
	BrowserSyncWindowEventMask(r);
    }
    return Success;
}
