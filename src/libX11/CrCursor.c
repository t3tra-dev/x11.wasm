#include "XlibInt.h"

Cursor
XCreatePixmapCursor(
    Display *display,
    Pixmap source,
    Pixmap mask,
    XColor *foreground,
    XColor *background,
    unsigned int x,
    unsigned int y)
{
    X11WasmResource *resourcePtr;
    X11WasmResource *sourcePtr;
    X11WasmResource *maskPtr = NULL;

    sourcePtr = BrowserPixmapResourceOrError(&display, source,
	    X11_WASM_XREQ_CREATE_CURSOR);
    if (sourcePtr == NULL) {
	return None;
    }
    if (mask != None) {
	maskPtr = BrowserPixmapResourceOrError(&display, mask,
		X11_WASM_XREQ_CREATE_CURSOR);
	if (maskPtr == NULL) {
	    return None;
	}
    }
    if ((sourcePtr->depth != 1) || (sourcePtr->width == 0)
	    || (sourcePtr->height == 0)
	    || ((maskPtr != NULL)
		    && ((maskPtr->depth != 1)
			    || (maskPtr->width != sourcePtr->width)
			    || (maskPtr->height != sourcePtr->height)))
	    || (x >= sourcePtr->width) || (y >= sourcePtr->height)) {
	(void)BrowserReportXError(display, BadMatch, (XID)source,
		X11_WASM_XREQ_CREATE_CURSOR, 0);
	return None;
    }
    resourcePtr = X11WasmCreateResource(display, X11_WASM_RESOURCE_CURSOR);
    resourcePtr->cursorShape = XC_X_cursor;
    (void)BrowserCreatePixmapCursorImage(resourcePtr, source, mask, foreground,
	    background, x, y);
    return (Cursor)resourcePtr->id;
}
