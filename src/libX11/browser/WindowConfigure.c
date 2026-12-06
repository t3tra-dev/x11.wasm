#include "XlibInt.h"
#include "browser/WindowManagement.h"

int
BrowserWinGravityHorizontalOffset(
    int gravity,
    int deltaWidth)
{
    switch (gravity) {
    case NorthGravity:
    case CenterGravity:
    case SouthGravity:
	return deltaWidth / 2;
    case NorthEastGravity:
    case EastGravity:
    case SouthEastGravity:
	return deltaWidth;
    default:
	return 0;
    }
}

int
BrowserWinGravityVerticalOffset(
    int gravity,
    int deltaHeight)
{
    switch (gravity) {
    case WestGravity:
    case CenterGravity:
    case EastGravity:
	return deltaHeight / 2;
    case SouthWestGravity:
    case SouthGravity:
    case SouthEastGravity:
	return deltaHeight;
    default:
	return 0;
    }
}

void
BrowserApplyChildWinGravity(
    X11WasmResource *parentPtr,
    unsigned int oldWidth,
    unsigned int oldHeight,
    int deltaX,
    int deltaY)
{
    X11WasmResource *childPtr;
    int deltaWidth;
    int deltaHeight;

    if ((parentPtr == NULL)
	    || (parentPtr->type != X11_WASM_RESOURCE_WINDOW)
	    || ((parentPtr->width == oldWidth)
		&& (parentPtr->height == oldHeight))) {
	return;
    }
    deltaWidth = (int)parentPtr->width - (int)oldWidth;
    deltaHeight = (int)parentPtr->height - (int)oldHeight;
    for (childPtr = parentPtr->firstChildPtr; childPtr != NULL;
	    childPtr = childPtr->nextSiblingPtr) {
	int xOffset;
	int yOffset;

	if (childPtr->type != X11_WASM_RESOURCE_WINDOW) {
	    continue;
	}
	if (childPtr->atts.win_gravity == UnmapGravity) {
	    (void)BrowserUnmapWindowResource(childPtr, True);
	    continue;
	}
	if (childPtr->atts.win_gravity == StaticGravity) {
	    xOffset = -deltaX;
	    yOffset = -deltaY;
	} else {
	    xOffset = BrowserWinGravityHorizontalOffset(childPtr->atts.win_gravity,
		    deltaWidth);
	    yOffset = BrowserWinGravityVerticalOffset(childPtr->atts.win_gravity,
		    deltaHeight);
	}
	if ((xOffset == 0) && (yOffset == 0)) {
	    continue;
	}
	childPtr->x += xOffset;
	childPtr->y += yOffset;
	(void)X11WasmJsConfigureWindow(BrowserJsXId(childPtr->id),
		childPtr->x, childPtr->y, childPtr->width, childPtr->height,
		childPtr->borderWidth, CWX | CWY);
	(void)BrowserQueueGravityNotify(childPtr);
    }
    BrowserSyncWindowShapeTree(parentPtr);
}

int
BrowserWindowSubstructureIsRedirected(
    Display *display,
    X11WasmResource *resourcePtr)
{
    X11WasmResource *parentPtr;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
	    || resourcePtr->atts.override_redirect) {
	return 0;
    }
    parentPtr = BrowserWindowResource(resourcePtr->parent);
    return BrowserRedirectsRequest(display, parentPtr, SubstructureRedirectMask);
}

static int
BrowserWindowResizeIsRedirected(
    Display *display,
    X11WasmResource *resourcePtr,
    unsigned int valueMask,
    XWindowChanges *changes)
{
    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
	    || (changes == NULL)
	    || !BrowserRedirectsRequest(display, resourcePtr, ResizeRedirectMask)) {
	return 0;
    }
    return ((valueMask & CWWidth)
	    && (resourcePtr->width != (unsigned int)changes->width))
	    || ((valueMask & CWHeight)
	    && (resourcePtr->height != (unsigned int)changes->height));
}

int
BrowserConfigureWindow(
    Display *display,
    Window window,
    unsigned int valueMask,
    XWindowChanges *changes,
    int *badMatch)
{
    X11WasmResource *resourcePtr = BrowserWindowResourceOrError(&display,
	    window, X11_WASM_XREQ_CONFIGURE_WINDOW);
    X11WasmResource *visibilityRootPtr;
    BrowserVisibilitySnapshot visibilitySnapshot;
    X11WasmResource *oldSiblingPtr;
    int geometryChanged;
    int sizeChanged;
    unsigned int oldWidth;
    unsigned int oldHeight;
    XWindowChanges effectiveChanges;

    if (resourcePtr == NULL) {
	return Success;
    }
    if (!BrowserValidateConfigureWindowValues(&display, resourcePtr,
	    valueMask, changes, X11_WASM_XREQ_CONFIGURE_WINDOW, badMatch)) {
	return Success;
    }
    if (BrowserIsRoot(resourcePtr)) {
	return Success;
    }
    if (changes == NULL) {
	return Success;
    }
    visibilityRootPtr = BrowserWindowParentResource(resourcePtr);
    if (visibilityRootPtr == NULL) {
	visibilityRootPtr = resourcePtr;
    }
    if (BrowserWindowSubstructureIsRedirected(display, resourcePtr)) {
	(void)BrowserQueueConfigureRequest(resourcePtr, valueMask, changes);
	return Success;
    }
    BrowserCaptureVisibilitySnapshot(visibilityRootPtr, &visibilitySnapshot);
    if (BrowserWindowResizeIsRedirected(display, resourcePtr, valueMask, changes)) {
	effectiveChanges = *changes;
	(void)BrowserQueueResizeRequest(resourcePtr, valueMask, changes);
	if (valueMask & CWWidth) {
	    effectiveChanges.width = (int)resourcePtr->width;
	}
	if (valueMask & CWHeight) {
	    effectiveChanges.height = (int)resourcePtr->height;
	}
	changes = &effectiveChanges;
    }
    int oldOriginX = resourcePtr->x + (int)resourcePtr->borderWidth;
    int oldOriginY = resourcePtr->y + (int)resourcePtr->borderWidth;
    oldWidth = resourcePtr->width;
    oldHeight = resourcePtr->height;
    sizeChanged = ((valueMask & CWWidth)
	    && (resourcePtr->width != (unsigned int)changes->width))
	    || ((valueMask & CWHeight)
	    && (resourcePtr->height != (unsigned int)changes->height));
    geometryChanged = sizeChanged
	    || ((valueMask & CWX) && (resourcePtr->x != changes->x))
	    || ((valueMask & CWY) && (resourcePtr->y != changes->y))
	    || ((valueMask & CWBorderWidth)
		    && (resourcePtr->borderWidth != (unsigned int)changes->border_width));
    oldSiblingPtr = resourcePtr->prevSiblingPtr;
    if (valueMask & CWX) resourcePtr->x = changes->x;
    if (valueMask & CWY) resourcePtr->y = changes->y;
    if (valueMask & CWWidth) resourcePtr->width = (unsigned int)changes->width;
    if (valueMask & CWHeight) resourcePtr->height = (unsigned int)changes->height;
    if (valueMask & CWBorderWidth) {
	resourcePtr->borderWidth = (unsigned int)changes->border_width;
    }
    if (valueMask & (CWSibling | CWStackMode)) {
	BrowserRestackWindow(resourcePtr, valueMask, changes);
    }
    int canvasStatus = X11WasmJsConfigureWindow(BrowserJsXId(window), resourcePtr->x,
	    resourcePtr->y, resourcePtr->width, resourcePtr->height,
	    resourcePtr->borderWidth, valueMask);
    if (geometryChanged || (oldSiblingPtr != resourcePtr->prevSiblingPtr)) {
	Window above = resourcePtr->prevSiblingPtr != NULL
		? (Window)resourcePtr->prevSiblingPtr->id : None;
	(void)BrowserQueueConfigureNotify(resourcePtr, above);
    }
    if (sizeChanged) {
        Region saved = resourcePtr->backingValid;
        if (saved) {
            int gravity = resourcePtr->atts.bit_gravity;
            if (gravity == ForgetGravity || canvasStatus < 0) {
                XDestroyRegion(saved);
                resourcePtr->backingValid = NULL;
            } else {
                int dx = gravity == StaticGravity ? oldOriginX - resourcePtr->x - (int)resourcePtr->borderWidth :
                        BrowserWinGravityHorizontalOffset(gravity, (int)resourcePtr->width - (int)oldWidth);
                int dy = gravity == StaticGravity ? oldOriginY - resourcePtr->y - (int)resourcePtr->borderWidth :
                        BrowserWinGravityVerticalOffset(gravity, (int)resourcePtr->height - (int)oldHeight);
                XOffsetRegion(saved, dx, dy);
            }
        }
	BrowserApplyChildWinGravity(resourcePtr, oldWidth, oldHeight,
		resourcePtr->x + (int)resourcePtr->borderWidth - oldOriginX,
		resourcePtr->y + (int)resourcePtr->borderWidth - oldOriginY);
    } else if (geometryChanged) {
        BrowserSyncWindowShapeTree(resourcePtr);
    }
    BrowserRefreshVisibilityTree(visibilityRootPtr);
    BrowserQueueNewlyVisibleExposes(visibilityRootPtr, &visibilitySnapshot,
	    (Window)resourcePtr->id);
    BrowserFreeVisibilitySnapshot(&visibilitySnapshot);
    if (sizeChanged && !resourcePtr->backingValid && resourcePtr->c_class != InputOnly) {
	(void)BrowserQueueExpose(resourcePtr, 0, 0, resourcePtr->width,
		resourcePtr->height);
    }
    (void)BrowserQueuePointerCrossingEvents(x11wasm_browserDisplay.pointerState,
	    x11wasm_browserDisplay.pointerX, x11wasm_browserDisplay.pointerY, CurrentTime);
    return Success;
}
