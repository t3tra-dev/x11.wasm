#include "XlibInt.h"

unsigned int
BrowserStylePixmap(
    Pixmap pixmap)
{
    X11WasmResource *pixmapPtr = BrowserFindServerResource((XID)pixmap);

    if ((pixmapPtr == NULL)
	    || (pixmapPtr->type != X11_WASM_RESOURCE_PIXMAP)) {
	return 0;
    }
    return BrowserJsXId(pixmapPtr->id);
}

void
BrowserResolveWindowBackgroundStyle(
    X11WasmResource *resourcePtr,
    int *hasPixelPtr,
    unsigned long *pixelPtr,
    Pixmap *pixmapPtr)
{
    if (hasPixelPtr != NULL) {
	*hasPixelPtr = 0;
    }
    if (pixelPtr != NULL) {
	*pixelPtr = 0;
    }
    if (pixmapPtr != NULL) {
	*pixmapPtr = None;
    }
    while ((resourcePtr != NULL)
	    && (resourcePtr->type == X11_WASM_RESOURCE_WINDOW)) {
	if (resourcePtr->hasBackgroundPixel) {
	    if (hasPixelPtr != NULL) {
		*hasPixelPtr = 1;
	    }
	    if (pixelPtr != NULL) {
		*pixelPtr = resourcePtr->atts.background_pixel;
	    }
	    return;
	}
	if (resourcePtr->atts.background_pixmap != (Pixmap)ParentRelative) {
	    if (pixmapPtr != NULL) {
		*pixmapPtr = resourcePtr->atts.background_pixmap;
	    }
	    return;
	}
	resourcePtr = resourcePtr->parentPtr;
    }
}

void
BrowserResolveWindowBorderStyle(
    X11WasmResource *resourcePtr,
    int *hasPixelPtr,
    unsigned long *pixelPtr,
    Pixmap *pixmapPtr)
{
    if (hasPixelPtr != NULL) {
	*hasPixelPtr = 0;
    }
    if (pixelPtr != NULL) {
	*pixelPtr = 0;
    }
    if (pixmapPtr != NULL) {
	*pixmapPtr = None;
    }
    while ((resourcePtr != NULL)
	    && (resourcePtr->type == X11_WASM_RESOURCE_WINDOW)) {
	if (resourcePtr->hasBorderPixel) {
	    if (hasPixelPtr != NULL) {
		*hasPixelPtr = 1;
	    }
	    if (pixelPtr != NULL) {
		*pixelPtr = resourcePtr->atts.border_pixel;
	    }
	    return;
	}
	if (resourcePtr->atts.border_pixmap != (Pixmap)CopyFromParent) {
	    if (pixmapPtr != NULL) {
		*pixmapPtr = resourcePtr->atts.border_pixmap;
	    }
	    return;
	}
	resourcePtr = resourcePtr->parentPtr;
    }
}

int
BrowserWindowInheritsStyle(
    X11WasmResource *resourcePtr)
{
    return (resourcePtr != NULL)
	    && (resourcePtr->type == X11_WASM_RESOURCE_WINDOW)
	    && ((!resourcePtr->hasBackgroundPixel
		    && (resourcePtr->atts.background_pixmap
			    == (Pixmap)ParentRelative))
		    || (!resourcePtr->hasBorderPixel
			    && (resourcePtr->atts.border_pixmap
				    == (Pixmap)CopyFromParent))
		    || (resourcePtr->atts.cursor == None));
}

void
BrowserSyncInheritedChildStyles(
    X11WasmResource *resourcePtr)
{
    X11WasmResource *childPtr;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return;
    }
    for (childPtr = resourcePtr->firstChildPtr; childPtr != NULL;
	    childPtr = childPtr->nextSiblingPtr) {
	if (BrowserWindowInheritsStyle(childPtr)) {
	    BrowserSyncWindowStyle(childPtr);
	    BrowserSyncInheritedChildStyles(childPtr);
	}
    }
}

unsigned int
BrowserCursorShape(
    Cursor cursor)
{
    X11WasmResource *cursorPtr;

    if (cursor == None) {
	return 0;
    }
    cursorPtr = BrowserFindServerResource((XID)cursor);
    if ((cursorPtr == NULL) || (cursorPtr->type != X11_WASM_RESOURCE_CURSOR)) {
	return 0;
    }
    if (cursorPtr->hasCursorImage) {
	return BrowserJsXId(cursorPtr->id);
    }
    return cursorPtr->cursorShape;
}

Cursor
BrowserResolveWindowCursorStyle(
    X11WasmResource *resourcePtr)
{
    while ((resourcePtr != NULL)
	    && (resourcePtr->type == X11_WASM_RESOURCE_WINDOW)) {
	if (resourcePtr->atts.cursor != None) {
	    return resourcePtr->atts.cursor;
	}
	resourcePtr = resourcePtr->parentPtr;
    }
    return None;
}

void
BrowserRetainCursor(
    Cursor cursor)
{
    X11WasmResource *cursorPtr;

    if (cursor == None) {
	return;
    }
    cursorPtr = BrowserFindServerResource((XID)cursor);
    if ((cursorPtr == NULL) || (cursorPtr->type != X11_WASM_RESOURCE_CURSOR)) {
	return;
    }
    cursorPtr->referenceCount++;
}

void
BrowserReleaseCursor(
    Cursor cursor)
{
    X11WasmResource *cursorPtr;

    if (cursor == None) {
	return;
    }
    cursorPtr = BrowserFindServerResource((XID)cursor);
    if ((cursorPtr == NULL) || (cursorPtr->type != X11_WASM_RESOURCE_CURSOR)) {
	return;
    }
    if (cursorPtr->referenceCount > 0) {
	cursorPtr->referenceCount--;
    }
    if (cursorPtr->clientReleased && (cursorPtr->referenceCount == 0)) {
	(void)X11WasmJsDestroyResource(BrowserJsXId(cursor));
	X11WasmDeleteResource((XID)cursor);
    }
}

void
BrowserSetPointerGrabCursor(
    Cursor cursor)
{
    Cursor oldCursor = x11wasm_browserDisplay.pointerGrabCursor;

    if (oldCursor == cursor) {
	return;
    }
    BrowserRetainCursor(cursor);
    x11wasm_browserDisplay.pointerGrabCursor = cursor;
    BrowserReleaseCursor(oldCursor);
}

void
BrowserSetWindowCursor(
    X11WasmResource *resourcePtr,
    Cursor cursor)
{
    Cursor oldCursor;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return;
    }
    oldCursor = resourcePtr->atts.cursor;
    if (oldCursor == cursor) {
	return;
    }
    BrowserRetainCursor(cursor);
    resourcePtr->atts.cursor = cursor;
    BrowserReleaseCursor(oldCursor);
}

void
BrowserSyncWindowStyle(
    X11WasmResource *resourcePtr)
{
    int hasCursor;
    int hasBackgroundPixel;
    int hasBorderPixel;
    unsigned long backgroundPixel;
    unsigned long borderPixel;
    Pixmap backgroundPixmap;
    Pixmap borderPixmap;
    Cursor cursor;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return;
    }
    cursor = BrowserResolveWindowCursorStyle(resourcePtr);
    hasCursor = cursor != None;
    BrowserResolveWindowBackgroundStyle(resourcePtr, &hasBackgroundPixel,
	    &backgroundPixel, &backgroundPixmap);
    BrowserResolveWindowBorderStyle(resourcePtr, &hasBorderPixel,
	    &borderPixel, &borderPixmap);
    (void)X11WasmJsSetWindowStyle(BrowserJsXId(resourcePtr->id),
	    hasBackgroundPixel, backgroundPixel,
	    BrowserStylePixmap(backgroundPixmap),
	    hasBorderPixel, borderPixel, BrowserStylePixmap(borderPixmap),
	    hasCursor, BrowserCursorShape(cursor), !resourcePtr->hasBackgroundPixel
	    && resourcePtr->atts.background_pixmap == ParentRelative);
}

void
BrowserSyncPointerGrabCursor(void)
{
    Cursor cursor = x11wasm_browserDisplay.pointerGrabCursor;
    unsigned int cursorShape = BrowserCursorShape(cursor);

    (void)X11WasmJsSetPointerGrabCursor(
	    (cursor != None) && (cursorShape != 0), cursorShape);
}

void
BrowserSyncPointerGrabState(void)
{
    Window grabWindow = x11wasm_browserDisplay.pointerGrabWindow;
    Window confineWindow = x11wasm_browserDisplay.pointerGrabConfineWindow;
    Cursor cursor = x11wasm_browserDisplay.pointerGrabCursor;
    unsigned int cursorShape = BrowserCursorShape(cursor);
    int enabled = grabWindow != None;

    (void)X11WasmJsSetPointerGrabState(enabled,
	    enabled ? BrowserJsXId(grabWindow) : 0,
	    enabled ? x11wasm_browserDisplay.pointerGrabOwnerEvents : 0,
	    enabled ? x11wasm_browserDisplay.pointerGrabEventMask : 0,
	    (enabled && (confineWindow != None)) ? BrowserJsXId(confineWindow) : 0,
	    enabled ? cursorShape : 0,
	    enabled ? x11wasm_browserDisplay.pointerGrabPointerMode : GrabModeAsync,
	    enabled ? x11wasm_browserDisplay.pointerGrabKeyboardMode : GrabModeAsync);
}

void
BrowserSyncCursorUsers(
    Cursor cursor)
{
    X11WasmResource *resourcePtr;

    if (cursor == None) {
	return;
    }
    for (resourcePtr = x11wasm_browserDisplay.resourceList; resourcePtr != NULL;
	    resourcePtr = resourcePtr->nextPtr) {
	if ((resourcePtr->type == X11_WASM_RESOURCE_WINDOW)
		&& (resourcePtr->atts.cursor == cursor)) {
	    BrowserSyncWindowStyle(resourcePtr);
	    BrowserSyncInheritedChildStyles(resourcePtr);
	}
    }
    if (x11wasm_browserDisplay.pointerGrabCursor == cursor) {
	BrowserSyncPointerGrabCursor();
	BrowserSyncPointerGrabState();
    }
}

void
BrowserSyncPointerState(void)
{
    (void)X11WasmJsSetPointerState(x11wasm_browserDisplay.pointerX,
	    x11wasm_browserDisplay.pointerY,
	    BrowserJsXId(x11wasm_browserDisplay.pointerWindow),
	    x11wasm_browserDisplay.pointerState,
	    (x11wasm_browserDisplay.pointerCaptureWindow != None)
		? BrowserJsXId(x11wasm_browserDisplay.pointerCaptureWindow) : 0);
}

void
BrowserSyncKeyboardGrabState(void)
{
    Window grabWindow = x11wasm_browserDisplay.keyboardGrabWindow;
    int enabled = grabWindow != None;

    (void)X11WasmJsSetKeyboardGrabState(enabled,
	    enabled ? BrowserJsXId(grabWindow) : 0,
	    enabled ? x11wasm_browserDisplay.keyboardGrabOwnerEvents : 0,
	    enabled ? x11wasm_browserDisplay.keyboardGrabPointerMode : GrabModeAsync,
	    enabled ? x11wasm_browserDisplay.keyboardGrabKeyboardMode : GrabModeAsync);
}
