#include "XlibInt.h"

int XSetWindowBackground(Display *display, Window window, unsigned long pixel)
{
    X11WasmResource *resourcePtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES);

    if (resourcePtr != NULL) {
	if (resourcePtr->c_class == InputOnly) {
	    (void)BrowserBadMatchOrError(&display, (XID)window,
		    X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES);
	    return Success;
	}
	resourcePtr->atts.background_pixmap = None;
	resourcePtr->atts.background_pixel = pixel;
	resourcePtr->hasBackgroundPixel = 1;
	BrowserSyncWindowStyle(resourcePtr);
	BrowserSyncInheritedChildStyles(resourcePtr);
    }
    return Success;
}
