#include "XlibInt.h"

int
XMapSubwindows(
    Display *display,
    Window window)
{
    X11WasmResource *parentPtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_MAP_SUBWINDOWS);
    X11WasmResource *childPtr;

    if (parentPtr == NULL) {
	return Success;
    }
    for (childPtr = parentPtr->lastChildPtr; childPtr != NULL; ) {
	X11WasmResource *prevPtr = childPtr->prevSiblingPtr;

	if (childPtr->type == X11_WASM_RESOURCE_WINDOW) {
	    (void)XMapWindow(display, (Window)childPtr->id);
	}
	childPtr = prevPtr;
    }
    return Success;
}
