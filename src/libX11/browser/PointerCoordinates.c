#include "XlibInt.h"

void
BrowserWindowCoordinatesFromRoot(
    Window window,
    int rootX,
    int rootY,
    int *xPtr,
    int *yPtr)
{
    int windowRootX = 0;
    int windowRootY = 0;

    BrowserWindowRootOffset(window, &windowRootX, &windowRootY);
    if (xPtr != NULL) {
	*xPtr = rootX - windowRootX;
    }
    if (yPtr != NULL) {
	*yPtr = rootY - windowRootY;
    }
}

Window
BrowserPointerRoot(void)
{
    return RootWindow(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.pointerScreen);
}

Bool
BrowserPointerCoordinates(Window window, int rootX, int rootY, int *x, int *y)
{
    if (BrowserRootForWindow(window) != BrowserPointerRoot()) {
        *x = *y = 0;
        return False;
    }
    BrowserWindowCoordinatesFromRoot(window, rootX, rootY, x, y);
    return True;
}

void
BrowserClampPointerToGrabConfine(
    int *rootXPtr,
    int *rootYPtr)
{
    Window confine = x11wasm_browserDisplay.pointerGrabConfineWindow;
    if (!rootXPtr || !rootYPtr || confine == None) return;

    BrowserVisibilityRect bounds;
    X11WasmResource *window = BrowserWindowResource(confine);
    if (!BrowserVisibilityVisibleRect(window, &bounds, False)) {
	BrowserDeactivatePointerGrab();
	return;
    }
    x11wasm_browserDisplay.pointerScreen = window->screen;
    if (*rootXPtr < bounds.x1) *rootXPtr = bounds.x1;
    if (*rootXPtr >= bounds.x2) *rootXPtr = bounds.x2 - 1;
    if (*rootYPtr < bounds.y1) *rootYPtr = bounds.y1;
    if (*rootYPtr >= bounds.y2) *rootYPtr = bounds.y2 - 1;
}

void
BrowserTranslateWindowCoordinates(
    Window source,
    Window destination,
    int sourceX,
    int sourceY,
    int *destXPtr,
    int *destYPtr)
{
    int sourceRootX = 0;
    int sourceRootY = 0;
    int destinationRootX = 0;
    int destinationRootY = 0;

    BrowserWindowRootOffset(source, &sourceRootX, &sourceRootY);
    BrowserWindowRootOffset(destination, &destinationRootX, &destinationRootY);
    if (destXPtr != NULL) {
	*destXPtr = sourceX + sourceRootX - destinationRootX;
    }
    if (destYPtr != NULL) {
	*destYPtr = sourceY + sourceRootY - destinationRootY;
    }
}

Window
BrowserResolvePointerEventWindow(
    Window window,
    int *xPtr,
    int *yPtr)
{
    int rootX = (xPtr != NULL) ? *xPtr : 0;
    int rootY = (yPtr != NULL) ? *yPtr : 0;
    Window target;
    Window rawTarget;
    Window grabWindow;
    int hasGrab;

    (void)window;
    BrowserInitDisplay();
    rawTarget = BrowserHitTestRoot(rootX, rootY, NULL, NULL);
    grabWindow = x11wasm_browserDisplay.pointerGrabWindow;
    hasGrab = BrowserWindowCanReceiveEvents(grabWindow);

    target = rawTarget;
    if (hasGrab && !x11wasm_browserDisplay.pointerGrabOwnerEvents) {
	target = grabWindow;
    } else if (!hasGrab
	    && BrowserWindowCanReceiveEvents(
		    x11wasm_browserDisplay.pointerCaptureWindow)) {
	target = x11wasm_browserDisplay.pointerCaptureWindow;
    }
    if (!BrowserWindowCanReceiveEvents(target)) {
	target = BrowserResolveEventWindow(target);
    }
    if (!BrowserWindowCanReceiveEvents(target)) {
	target = BrowserResolveEventWindow(target);
    }

    BrowserWindowCoordinatesFromRoot(target, rootX, rootY, xPtr, yPtr);
    return target;
}

void
BrowserUpdatePointerState(
    Window window,
    int rootX,
    int rootY,
    unsigned int state)
{
    x11wasm_browserDisplay.pointerWindow = window;
    x11wasm_browserDisplay.pointerX = rootX;
    x11wasm_browserDisplay.pointerY = rootY;
    x11wasm_browserDisplay.pointerState = state;
    BrowserSyncPointerState();
}
