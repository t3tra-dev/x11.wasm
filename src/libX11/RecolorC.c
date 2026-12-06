#include "browser/Cursor.h"

int
XRecolorCursor(
    Display *display,
    Cursor cursor,
    XColor *foreground,
    XColor *background)
{
    X11WasmResource *resourcePtr;

    resourcePtr = BrowserCursorResourceOrError(&display, cursor,
	    X11_WASM_XREQ_RECOLOR_CURSOR);
    if (resourcePtr == NULL) {
	return Success;
    }
    BrowserStoreCursorColors(resourcePtr, foreground, background);
    (void)BrowserRecreateCursorImage(resourcePtr);
    BrowserSyncCursorUsers(cursor);
    return Success;
}
