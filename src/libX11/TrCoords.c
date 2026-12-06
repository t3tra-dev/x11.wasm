#include "XlibInt.h"

Bool
XTranslateCoordinates(
    Display *display,
    Window source,
    Window destination,
    int sourceX,
    int sourceY,
    int *destXReturn,
    int *destYReturn,
    Window *childReturn)
{
    X11WasmResource *resourcePtr;
    X11WasmResource *childPtr = NULL;
    int destX = sourceX;
    int destY = sourceY;

    if (destXReturn != NULL) *destXReturn = 0;
    if (destYReturn != NULL) *destYReturn = 0;
    if (childReturn != NULL) *childReturn = None;

    X11WasmResource *sourcePtr = BrowserWindowResourceOrError(&display, source,
            X11_WASM_XREQ_TRANSLATE_COORDINATES);
    if (sourcePtr == NULL) {
	return False;
    }
    resourcePtr = BrowserWindowResourceOrError(&display, destination,
	    X11_WASM_XREQ_TRANSLATE_COORDINATES);
    if (resourcePtr == NULL || resourcePtr->screen != sourcePtr->screen) {
	return False;
    }
    BrowserTranslateWindowCoordinates(source, destination, sourceX, sourceY,
	    &destX, &destY);
    childPtr = BrowserFindTopVisibleChildAt(resourcePtr, destX, destY);
    if (destXReturn != NULL) *destXReturn = destX;
    if (destYReturn != NULL) *destYReturn = destY;
    if (childReturn != NULL) {
	*childReturn = (childPtr != NULL) ? (Window)childPtr->id : None;
    }
    return True;
}
