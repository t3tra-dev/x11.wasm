#include "XlibInt.h"

XID
X11WasmAllocXId(
    Display *display)
{
    BrowserInitDisplay();
    BrowserClient *c = BrowserClientForDisplay(display);
    if (c && c->requestedId) {
        XID id = c->requestedId;
        c->requestedId = 0;
        return id;
    }
    if (x11wasm_browserDisplay.nextXId >= 0x10000000u) return None;
    return x11wasm_browserDisplay.nextXId++;
}

X11WasmResource *
BrowserFindServerResource(
    XID id)
{
    X11WasmResource *resourcePtr;

    BrowserInitDisplay();
    for (resourcePtr = x11wasm_browserDisplay.resourceList; resourcePtr != NULL;
	    resourcePtr = resourcePtr->nextPtr) {
	if ((resourcePtr->id == id) && !(resourcePtr->type == X11_WASM_RESOURCE_PIXMAP
                && resourcePtr->clientReleased)) {
	    return resourcePtr;
	}
    }
    return NULL;
}

X11WasmResource *
X11WasmFindResource(XID id)
{
    /* The embedding API can inspect the pixmap it just created without a
     * Display argument. Protocol lookups only see submitted resources. */
    X11WasmResource *resource = BrowserFindServerResource(id);
    if (!resource && BrowserFlushPixmapById(id))
        resource = BrowserFindServerResource(id);
    return resource;
}

X11WasmResource *
X11WasmCreateResource(
    Display *display,
    X11WasmResourceType type)
{
    BrowserFlushPixmapRequests(display);
    return BrowserCreateResourceWithId(display, type, X11WasmAllocXId(display));
}

X11WasmResource *
BrowserCreateResourceWithId(Display *display, X11WasmResourceType type, XID id)
{
    X11WasmResource *resourcePtr;

    BrowserInitDisplay();
    if (display == NULL) {
	display = &x11wasm_browserDisplay.display;
    }
    resourcePtr = (X11WasmResource *)ckalloc(sizeof(X11WasmResource));
    memset(resourcePtr, 0, sizeof(X11WasmResource));
    resourcePtr->id = id;
    resourcePtr->type = type;
    resourcePtr->display = display;
    resourcePtr->clientSerial = BrowserClientForDisplay(display)->id;
    resourcePtr->width = 1;
    resourcePtr->height = 1;
    resourcePtr->visibilityState = X11_WASM_VISIBILITY_NOT_VIEWABLE;
    resourcePtr->depth = 24;
    resourcePtr->c_class = InputOutput;
    resourcePtr->atts.colormap = x11wasm_browserDisplay.defaultColormap;
    resourcePtr->atts.bit_gravity = ForgetGravity;
    resourcePtr->atts.win_gravity = NorthWestGravity;
    resourcePtr->atts.backing_store = NotUseful;
    resourcePtr->atts.backing_planes = ~0UL;
    resourcePtr->nextPtr = x11wasm_browserDisplay.resourceList;
    x11wasm_browserDisplay.resourceList = resourcePtr;
    return resourcePtr;
}

void
X11WasmDeleteResource(
    XID id)
{
    X11WasmResource **linkPtr;
    X11WasmResource *aliasPtr;
    Cursor pointerGrabCursorToRelease = None;
    Cursor windowCursorToRelease = None;

    BrowserInitDisplay();
    for (aliasPtr = x11wasm_browserDisplay.resourceList; aliasPtr != NULL;
	    aliasPtr = aliasPtr->nextPtr) {
	if (aliasPtr->metadataTarget == (Window)id) {
	    aliasPtr->metadataTarget = None;
	    aliasPtr->metadataRootToplevelSet = 0;
	    aliasPtr->metadataIsRootToplevel = 0;
	}
    }
    linkPtr = &x11wasm_browserDisplay.resourceList;
    while (*linkPtr != NULL) {
	X11WasmResource *resourcePtr = *linkPtr;
	int pointerStateChanged = 0;

	if (resourcePtr->id == id) {
	    if (BrowserIsRoot(resourcePtr)) {
		return;
	    }
	    while (resourcePtr->firstChildPtr != NULL) {
		X11WasmResource *childPtr = resourcePtr->firstChildPtr;

		BrowserUnlinkChild(childPtr);
		childPtr->parent = None;
	    }
	    BrowserUnlinkChild(resourcePtr);
	    if (x11wasm_browserDisplay.focusWindow == (Window)id) {
		x11wasm_browserDisplay.focusWindow = None;
	    }
	    if (x11wasm_browserDisplay.pointerWindow == (Window)id) {
		x11wasm_browserDisplay.pointerWindow = RootWindow(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.pointerScreen);
		pointerStateChanged = 1;
	    }
	    if (x11wasm_browserDisplay.pointerCaptureWindow == (Window)id) {
		x11wasm_browserDisplay.pointerCaptureWindow = None;
		pointerStateChanged = 1;
	    }
		    if (pointerStateChanged) {
			BrowserSyncPointerState();
		    }
		    if (x11wasm_browserDisplay.pointerGrabWindow == (Window)id) {
			x11wasm_browserDisplay.pointerGrabWindow = None;
			x11wasm_browserDisplay.pointerGrabConfineWindow = None;
			x11wasm_browserDisplay.pointerGrabOwnerEvents = 0;
			x11wasm_browserDisplay.pointerGrabEventMask = 0;
			pointerGrabCursorToRelease = x11wasm_browserDisplay.pointerGrabCursor;
			x11wasm_browserDisplay.pointerGrabCursor = None;
			x11wasm_browserDisplay.pointerGrabPointerMode = GrabModeAsync;
			x11wasm_browserDisplay.pointerGrabKeyboardMode = GrabModeAsync;
			x11wasm_browserDisplay.pointerGrabPassive = 0;
			BrowserSyncPointerGrabCursor();
			BrowserSyncPointerGrabState();
		    } else if (x11wasm_browserDisplay.pointerGrabConfineWindow == (Window)id) {
			x11wasm_browserDisplay.pointerGrabConfineWindow = None;
			BrowserSyncPointerGrabState();
		    }
		    if (x11wasm_browserDisplay.keyboardGrabWindow == (Window)id) {
			x11wasm_browserDisplay.keyboardGrabWindow = None;
			x11wasm_browserDisplay.keyboardGrabOwnerEvents = 0;
			x11wasm_browserDisplay.keyboardGrabPointerMode = GrabModeAsync;
			x11wasm_browserDisplay.keyboardGrabKeyboardMode = GrabModeAsync;
			x11wasm_browserDisplay.keyboardGrabPassive = 0;
			BrowserSyncKeyboardGrabState();
		    }
		    BrowserDeletePassiveGrabsForWindow((Window)id);
		    if (resourcePtr->type == X11_WASM_RESOURCE_WINDOW) {
			windowCursorToRelease = resourcePtr->atts.cursor;
			resourcePtr->atts.cursor = None;
		    }
	    BrowserDeleteSelectionOwnersForWindow((Window)id);
	    BrowserFreePixmapBacking(resourcePtr);
	    if (resourcePtr->bitmapData != NULL) {
		ckfree(resourcePtr->bitmapData);
	    }
	    if (resourcePtr->type == X11_WASM_RESOURCE_CURSOR) {
		BrowserFreeCursorSnapshot(resourcePtr);
	    }
	    if (resourcePtr->type == X11_WASM_RESOURCE_FONT) {
                BrowserFreeBdfBitmaps(resourcePtr->bdfBitmaps);
                if (resourcePtr->bdfMetrics) XFreeFontInfo(NULL, resourcePtr->bdfMetrics, 1);
	    }
	    if (resourcePtr->fontFamily != NULL) {
		ckfree(resourcePtr->fontFamily);
	    }
            if (resourcePtr->type == X11_WASM_RESOURCE_WINDOW) {
                BrowserForgetSavedWindow(resourcePtr->id);
            }
	    XDestroyRegion(resourcePtr->backingValid);
	    BrowserFreeWindowShapes(resourcePtr);
	    BrowserFreeSubscriptions(resourcePtr);
	    BrowserFreePropertyList(resourcePtr);
	    if (resourcePtr->type == X11_WASM_RESOURCE_COLORMAP) {
		BrowserReleaseColormap((Colormap)id);
	    }
	    BrowserFreeColorList(resourcePtr);
	    *linkPtr = resourcePtr->nextPtr;
	    ckfree(resourcePtr);
	    BrowserReleaseCursor(pointerGrabCursorToRelease);
	    BrowserReleaseCursor(windowCursorToRelease);
	    return;
	}
	linkPtr = &resourcePtr->nextPtr;
    }
}

void
BrowserStartNextClient(void)
{
    do {
	x11wasm_primaryClient.id = x11wasm_browserDisplay.nextClientSerial++;
    } while (x11wasm_primaryClient.id == 0);
}

static void
BrowserDeleteCloseDownResource(
    X11WasmResource *resourcePtr)
{
    XID id;

    if ((resourcePtr == NULL) || (BrowserIsRoot(resourcePtr))) {
	return;
    }
    id = resourcePtr->id;
    if (resourcePtr->type == X11_WASM_RESOURCE_WINDOW) {
	(void)BrowserDestroyWindowResource(resourcePtr);
	return;
    }
    if (resourcePtr->type == X11_WASM_RESOURCE_PIXMAP || resourcePtr->type == X11_WASM_RESOURCE_FONT) {
        BrowserFreeReferencedResource(resourcePtr);
        return;
    }
    if (resourcePtr->type == X11_WASM_RESOURCE_CURSOR) {
	(void)X11WasmJsDestroyResource(BrowserJsXId(id));
    }
    X11WasmDeleteResource(id);
}

void
BrowserDeleteRetainedResources(Bool temporaryOnly)
{
    X11WasmResource *resourcePtr;
    X11WasmTrackedGC *gcPtr;

    BrowserCloseColorAllocations(0, DestroyAll, temporaryOnly);
    BrowserRestoreRetainedSaveSets(0, temporaryOnly);
    for (;;) {
	for (gcPtr = x11wasm_gcList; gcPtr != NULL; gcPtr = gcPtr->nextPtr) {
	    if (gcPtr->retained && (!temporaryOnly || gcPtr->temporary)) {
		break;
	    }
	}
	if (gcPtr != NULL) {
	    (void)BrowserDeleteRegisteredGC(gcPtr->gc);
	    continue;
	}
	for (resourcePtr = x11wasm_browserDisplay.resourceList; resourcePtr != NULL;
		resourcePtr = resourcePtr->nextPtr) {
	    if ((!BrowserIsRoot(resourcePtr))
		    && resourcePtr->retained && (!temporaryOnly || resourcePtr->temporary)) {
		break;
	    }
	}
	if (resourcePtr == NULL) {
	    return;
	}
	BrowserDeleteCloseDownResource(resourcePtr);
    }
}

void
BrowserDeleteClientResources(
    unsigned long clientSerial)
{
    X11WasmResource *resourcePtr;
    X11WasmTrackedGC *gcPtr;

    if (clientSerial == 0) {
	return;
    }
    BrowserCloseColorAllocations(clientSerial, DestroyAll, False);
    BrowserRestoreRetainedSaveSets(clientSerial, False);
    for (;;) {
	for (gcPtr = x11wasm_gcList; gcPtr != NULL; gcPtr = gcPtr->nextPtr) {
	    if (gcPtr->clientSerial == clientSerial) {
		break;
	    }
	}
	if (gcPtr != NULL) {
	    (void)BrowserDeleteRegisteredGC(gcPtr->gc);
	    continue;
	}
	for (resourcePtr = x11wasm_browserDisplay.resourceList; resourcePtr != NULL;
		resourcePtr = resourcePtr->nextPtr) {
	    if ((!BrowserIsRoot(resourcePtr))
		    && (resourcePtr->clientSerial == clientSerial)) {
		break;
	    }
	}
	if (resourcePtr == NULL) {
	    return;
	}
	BrowserDeleteCloseDownResource(resourcePtr);
    }
}

void
BrowserApplyCloseDownMode(unsigned long clientId, int mode)
{
    X11WasmResource *resourcePtr;
    X11WasmTrackedGC *gcPtr;

    if (mode == DestroyAll) {
	BrowserDeleteClientResources(clientId);
	return;
    }
    BrowserCloseColorAllocations(clientId, mode, False);

    for (resourcePtr = x11wasm_browserDisplay.resourceList; resourcePtr != NULL;
	    resourcePtr = resourcePtr->nextPtr) {
	if ((!BrowserIsRoot(resourcePtr))
		&& !resourcePtr->retained
		&& (resourcePtr->clientSerial == clientId)) {
	    resourcePtr->retained = 1;
	    resourcePtr->temporary =
		    mode == RetainTemporary;
	}
    }
    for (gcPtr = x11wasm_gcList; gcPtr != NULL; gcPtr = gcPtr->nextPtr) {
	if (!gcPtr->retained
		&& (gcPtr->clientSerial == clientId)) {
	    gcPtr->retained = 1;
	    gcPtr->temporary = mode == RetainTemporary;
	}
    }
}

void
X11WasmSetPixmapColormap(
    Pixmap pixmap,
    Colormap colormap)
{
    X11WasmResource *pixmapPtr;

    BrowserInitDisplay();
    pixmapPtr = X11WasmFindResource((XID)pixmap);
    if ((pixmapPtr == NULL)
	    || (pixmapPtr->type != X11_WASM_RESOURCE_PIXMAP)) {
	return;
    }
    if ((colormap != None) && (colormap != x11wasm_browserDisplay.defaultColormap)) {
	X11WasmResource *colormapPtr = BrowserFindServerResource((XID)colormap);

	if ((colormapPtr == NULL)
		|| (colormapPtr->type != X11_WASM_RESOURCE_COLORMAP)) {
	    return;
	}
    }
    pixmapPtr->atts.colormap = (colormap != None)
	    ? colormap : x11wasm_browserDisplay.defaultColormap;
}
