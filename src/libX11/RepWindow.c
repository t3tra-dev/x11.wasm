#include "XlibInt.h"

int
XReparentWindow(
    Display *display,
    Window window,
    Window parent,
    int x,
    int y)
{
    X11WasmResource *resourcePtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_REPARENT_WINDOW);
    X11WasmResource *parentPtr;
    BrowserVisibilitySnapshot oldVisibilitySnapshot;
    Window oldParent;
    int wasMapped;

    if (resourcePtr == NULL) {
	return Success;
    }
    parentPtr = BrowserWindowResourceOrError(&display, parent,
	    X11_WASM_XREQ_REPARENT_WINDOW);
    if (parentPtr == NULL) {
	return Success;
    }
    if (BrowserIsRoot(resourcePtr) || parentPtr->screen != resourcePtr->screen
	    || (!resourcePtr->hasBackgroundPixel
		    && resourcePtr->atts.background_pixmap == ParentRelative
		    && resourcePtr->depth != parentPtr->depth)
	    || BrowserWindowInTree(parent, window)) {
	(void)BrowserBadMatchOrError(&display, (XID)window,
		X11_WASM_XREQ_REPARENT_WINDOW);
	return Success;
    }
    if ((parentPtr->c_class == InputOnly)
	    && (resourcePtr->c_class != InputOnly)) {
	(void)BrowserBadMatchOrError(&display, (XID)parent,
		X11_WASM_XREQ_REPARENT_WINDOW);
	return Success;
    }
    oldParent = resourcePtr->parent;
    wasMapped = resourcePtr->mapped;
    if (wasMapped) {
	BrowserCaptureVisibilitySnapshot(BrowserWindowResource(oldParent),
		&oldVisibilitySnapshot);
	resourcePtr->mapped = 0;
	(void)X11WasmJsUnmapWindow(BrowserJsXId(window));
	(void)BrowserQueueUnmapNotify(resourcePtr, False);
	BrowserRefreshVisibilityTree(BrowserWindowResource(oldParent));
	BrowserQueueNewlyVisibleExposes(BrowserWindowResource(oldParent),
		&oldVisibilitySnapshot, window);
	BrowserFreeVisibilitySnapshot(&oldVisibilitySnapshot);
    }
    BrowserUnlinkChild(resourcePtr);
    resourcePtr->parent = parent;
    resourcePtr->x = x;
    resourcePtr->y = y;
    BrowserLinkChildAtTop(resourcePtr, parent);
    (void)X11WasmJsReparentWindow(BrowserJsXId(window),
	    BrowserJsXId(parent), x, y);
    BrowserSyncWindowShapeTree(resourcePtr);
    if (BrowserWindowInheritsStyle(resourcePtr)) {
	BrowserSyncWindowStyle(resourcePtr);
	BrowserSyncInheritedChildStyles(resourcePtr);
    }
    BrowserSyncTransientStacking();
    (void)BrowserQueueReparentNotify(resourcePtr, oldParent, parent, x, y);
    if (wasMapped) {
	(void)XMapWindow(display, window);
    }
    return Success;
}
