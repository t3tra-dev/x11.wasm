#include "XlibInt.h"

int
XUnmapSubwindows(
    Display *display,
    Window window)
{
    X11WasmResource *parentPtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_UNMAP_SUBWINDOWS);
    X11WasmResource *childPtr;

    if (parentPtr == NULL) {
	return Success;
    }
    for (childPtr = parentPtr->firstChildPtr; childPtr != NULL; ) {
	X11WasmResource *nextPtr = childPtr->nextSiblingPtr;

	if (childPtr->type == X11_WASM_RESOURCE_WINDOW) {
	    (void)BrowserUnmapWindowResource(childPtr, False);
	}
	childPtr = nextPtr;
    }
    return Success;
}
