#include "XlibInt.h"

int
XCirculateSubwindows(
    Display *display,
    Window window,
    int direction)
{
    X11WasmResource *parentPtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_CIRCULATE_WINDOW);
    X11WasmResource *resourcePtr;
    BrowserVisibilitySnapshot visibilitySnapshot;
    int place = PlaceOnTop;

    if (parentPtr == NULL) {
	return Success;
    }
    if (!BrowserValueOrError(&display, direction,
	    (direction == RaiseLowest) || (direction == LowerHighest),
	    X11_WASM_XREQ_CIRCULATE_WINDOW)) {
	return Success;
    }
    resourcePtr = BrowserFindCirculateSubwindow(parentPtr, direction, &place);
    if (BrowserRedirectsRequest(display, parentPtr, SubstructureRedirectMask)) {
	if (resourcePtr != NULL) {
	    (void)BrowserQueueCirculateRequest(resourcePtr, place);
	}
	return Success;
    }
    BrowserCaptureVisibilitySnapshot(parentPtr, &visibilitySnapshot);
    resourcePtr = BrowserCirculateSubwindow(parentPtr, direction, &place);
    if (resourcePtr != NULL) {
	(void)BrowserQueueCirculateNotify(resourcePtr, place);
	BrowserRefreshVisibilityTree(parentPtr);
	BrowserQueueNewlyVisibleExposes(parentPtr, &visibilitySnapshot, None);
    }
    BrowserFreeVisibilitySnapshot(&visibilitySnapshot);
    return Success;
}
