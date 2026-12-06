#include "XlibInt.h"
#include "browser/WindowManagement.h"

int
XMapWindow(
    Display *display,
    Window window)
{
    X11WasmResource *resourcePtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_MAP_WINDOW);
    X11WasmResource *parentPtr;

    if ((resourcePtr == NULL) || resourcePtr->mapped) {
	return Success;
    }
    if (BrowserWindowSubstructureIsRedirected(display, resourcePtr)) {
	(void)BrowserQueueMapRequest(resourcePtr);
	return Success;
    }
    BrowserPreserveMapUnderlay(display, resourcePtr);
    resourcePtr->mapped = 1;
    (void)X11WasmJsMapWindow(BrowserJsXId(window));
    if ((BrowserIsRoot(resourcePtr->parentPtr))
	    && (resourcePtr->c_class == InputOutput)
	    && !resourcePtr->atts.override_redirect && X11WasmJsImplicitWmState()) {
	BrowserSetWindowWmState(window,
		BrowserInitialWmStateForMap(display, window));
    }
    (void)BrowserQueueMapNotify(resourcePtr);
    parentPtr = BrowserWindowParentResource(resourcePtr);
    BrowserRefreshVisibilityTree((parentPtr != NULL) ? parentPtr
	    : resourcePtr);
    BrowserQueueViewableExposeTree(resourcePtr);
    (void)BrowserQueuePointerCrossingEvents(x11wasm_browserDisplay.pointerState,
	    x11wasm_browserDisplay.pointerX, x11wasm_browserDisplay.pointerY, CurrentTime);
    return Success;
}
