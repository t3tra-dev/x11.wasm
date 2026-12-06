#include "XlibInt.h"

int XFreeCursor(Display *display, Cursor cursor)
{
    X11WasmResource *resourcePtr;

    resourcePtr = BrowserCursorResourceOrError(&display, cursor,
	    X11_WASM_XREQ_FREE_CURSOR);
    if (resourcePtr == NULL) {
	return Success;
    }
    resourcePtr->clientReleased = 1;
    if (resourcePtr->referenceCount > 0) {
	return Success;
    }
    (void)X11WasmJsDestroyResource(BrowserJsXId(cursor));
    X11WasmDeleteResource(cursor);
    return Success;
}
