#include "XlibInt.h"

int XDefineCursor(Display *display, Window window, Cursor cursor)
{
    X11WasmResource *resourcePtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES);

    if (resourcePtr == NULL) {
	return Success;
    }
    if ((cursor != None) && (BrowserCursorResourceOrError(&display, cursor,
	    X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES) == NULL)) {
	return Success;
    }
    BrowserSetWindowCursor(resourcePtr, cursor);
    BrowserSyncWindowStyle(resourcePtr);
    BrowserSyncInheritedChildStyles(resourcePtr);
    return Success;
}
