#include "XlibInt.h"

Bool
XQueryPointer(
    Display *display,
    Window window,
    Window *rootReturn,
    Window *childReturn,
    int *rootXReturn,
    int *rootYReturn,
    int *winXReturn,
    int *winYReturn,
    unsigned int *maskReturn)
{
    X11WasmResource *resourcePtr;
    X11WasmResource *childPtr = NULL;
    int winX = x11wasm_browserDisplay.pointerX;
    int winY = x11wasm_browserDisplay.pointerY;

    if (rootReturn) *rootReturn = None;
    if (childReturn) *childReturn = None;
    if (rootXReturn) *rootXReturn = 0;
    if (rootYReturn) *rootYReturn = 0;
    if (winXReturn) *winXReturn = 0;
    if (winYReturn) *winYReturn = 0;
    if (maskReturn) *maskReturn = 0;

    resourcePtr = BrowserWindowResourceOrError(&display, window,
	    X11_WASM_XREQ_QUERY_POINTER);
    if (resourcePtr == NULL) {
	return False;
    }
    int screen = x11wasm_browserDisplay.pointerScreen;
    if (rootReturn) *rootReturn = RootWindow(display, screen);
    if (rootXReturn) *rootXReturn = x11wasm_browserDisplay.pointerX;
    if (rootYReturn) *rootYReturn = x11wasm_browserDisplay.pointerY;
    if (maskReturn) *maskReturn = x11wasm_browserDisplay.pointerState;
    if (resourcePtr->screen != screen) return False;
    BrowserWindowCoordinatesFromRoot(window, x11wasm_browserDisplay.pointerX,
	    x11wasm_browserDisplay.pointerY, &winX, &winY);
    childPtr = BrowserFindTopVisibleChildAt(resourcePtr, winX, winY);
    if (childReturn) {
	*childReturn = (childPtr != NULL) ? (Window)childPtr->id : None;
    }
    if (winXReturn) *winXReturn = winX;
    if (winYReturn) *winYReturn = winY;
    return True;
}
