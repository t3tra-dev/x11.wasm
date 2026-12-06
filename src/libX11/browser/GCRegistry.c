#include "XlibInt.h"

X11WasmTrackedGC *
BrowserTrackedGC(
    GC gc)
{
    X11WasmTrackedGC *gcPtr;

    if (gc == NULL) {
	return NULL;
    }
    for (gcPtr = x11wasm_gcList; gcPtr != NULL; gcPtr = gcPtr->nextPtr) {
	if (gcPtr->gc == gc) {
	    return gcPtr;
	}
    }
    return NULL;
}

X11WasmTrackedGC *
BrowserTrackedGCForGContext(
    GContext gcontext)
{
    X11WasmTrackedGC *gcPtr;

    if (gcontext == None) {
	return NULL;
    }
    for (gcPtr = x11wasm_gcList; gcPtr != NULL; gcPtr = gcPtr->nextPtr) {
	if (gcPtr->gcontext == gcontext) {
	    return gcPtr;
	}
    }
    return NULL;
}

int
BrowserGCScreen(GC gc)
{
    if (gc == &x11wasm_browserDisplay.defaultGC.values) {
	return 0;
    }
    X11WasmTrackedGC *tracked = BrowserTrackedGC(gc);
    return tracked != NULL ? tracked->screen : -1;
}

unsigned int
BrowserGCDepth(
    GC gc)
{
    X11WasmTrackedGC *gcPtr;

    BrowserInitDisplay();
    if (gc == &x11wasm_browserDisplay.defaultGC.values) {
	return (unsigned int)DefaultDepth(&x11wasm_browserDisplay.display, 0);
    }
    gcPtr = BrowserTrackedGC(gc);
    return (gcPtr != NULL) ? gcPtr->depth : 0U;
}

GContext
BrowserGCContext(
    GC gc)
{
    X11WasmTrackedGC *gcPtr;

    BrowserInitDisplay();
    if (gc == &x11wasm_browserDisplay.defaultGC.values) {
	return x11wasm_browserDisplay.defaultGCContext;
    }
    gcPtr = BrowserTrackedGC(gc);
    return (gcPtr != NULL) ? gcPtr->gcontext : None;
}

void
BrowserRegisterGC(
    Display *display,
    GC gc,
    GContext gcontext,
    const X11WasmResource *drawable)
{
    X11WasmTrackedGC *gcPtr;

    if ((gc == NULL) || BrowserIsKnownGC(gc)) {
	return;
    }
    gcPtr = (X11WasmTrackedGC *)ckalloc(sizeof(X11WasmTrackedGC));
    gcPtr->gc = gc;
    gcPtr->gcontext = gcontext;
    gcPtr->depth = drawable->depth;
    gcPtr->screen = drawable->screen;
    gcPtr->clientSerial = BrowserClientForDisplay(display)->id;
    gcPtr->retained = 0;
    gcPtr->temporary = 0;
    gcPtr->nextPtr = x11wasm_gcList;
    x11wasm_gcList = gcPtr;
}

int
BrowserUnregisterGC(
    GC gc)
{
    X11WasmTrackedGC **linkPtr = &x11wasm_gcList;

    while (*linkPtr != NULL) {
	X11WasmTrackedGC *gcPtr = *linkPtr;

	if (gcPtr->gc == gc) {
	    *linkPtr = gcPtr->nextPtr;
	    ckfree(gcPtr);
	    return 1;
	}
	linkPtr = &gcPtr->nextPtr;
    }
    return 0;
}

int
BrowserDeleteRegisteredGC(
    GC gc)
{
    if (!BrowserUnregisterGC(gc)) {
	return 0;
    }
    BrowserReleaseGCResources(gc);
    BrowserDeleteGCClip(gc);
    BrowserDeleteGCDashes(gc);
    ckfree(gc);
    return 1;
}

int
BrowserIsKnownGC(
    GC gc)
{
    if (gc == NULL) {
	return 0;
    }
    BrowserInitDisplay();
    if (gc == &x11wasm_browserDisplay.defaultGC.values) {
	return 1;
    }
    return BrowserTrackedGC(gc) != NULL;
}

GC
BrowserGCOrError(
    Display **displayPtr,
    GC gc,
    unsigned char requestCode)
{
    Display *display = (displayPtr != NULL) ? *displayPtr : NULL;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	if (displayPtr != NULL) {
	    *displayPtr = display;
	}
    }
    BrowserFlushPixmapRequests(display);
    if (!BrowserIsKnownGC(gc)) {
        (void)BrowserReportXError(display, BadGC, (XID)(uintptr_t)gc, requestCode, 0);
        return NULL;
    }
    X11WasmGC *handle = (X11WasmGC *)gc;
    if (handle->hasClientGContext) {
        /* Wire decoders have already resolved their client's numeric XID. */
        BrowserClient *client = BrowserClientForDisplay(display);
        if (client && client->wire) return gc;
        GContext id = handle->clientGContext;
        if (id == x11wasm_browserDisplay.defaultGCContext)
            return &x11wasm_browserDisplay.defaultGC.values;
        X11WasmTrackedGC *server = BrowserTrackedGCForGContext(id);
        if (server) return server->gc;
        (void)BrowserReportXError(display, BadGC, id, requestCode, 0);
        return NULL;
    }
    return gc;
}

int
BrowserOptionalGCOrError(
    Display **displayPtr,
    GC gc,
    unsigned char requestCode)
{
    if (gc == NULL) {
	return 1;
    }
    return BrowserGCOrError(displayPtr, gc, requestCode) != NULL;
}

unsigned long
BrowserGCPixel(
    GC gc)
{
    if (gc == NULL) {
	return 0;
    }
    return gc->foreground;
}

unsigned int
BrowserGCLineWidth(
    GC gc)
{
    if ((gc == NULL) || (gc->line_width <= 0)) {
	return 1;
    }
    return (unsigned int)gc->line_width;
}
