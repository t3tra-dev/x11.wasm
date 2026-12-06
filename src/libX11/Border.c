#include "XlibInt.h"

int XSetWindowBorder(Display *display, Window window, unsigned long pixel)
{
    X11WasmResource *resourcePtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES);

    if (resourcePtr != NULL) {
	if (resourcePtr->c_class == InputOnly) {
	    (void)BrowserBadMatchOrError(&display, (XID)window,
		    X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES);
	    return Success;
	}
	resourcePtr->atts.border_pixmap = None;
	resourcePtr->atts.border_pixel = pixel;
	resourcePtr->hasBorderPixel = 1;
	BrowserSyncWindowStyle(resourcePtr);
	BrowserSyncInheritedChildStyles(resourcePtr);
    }
    return Success;
}
