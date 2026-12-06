#include "XlibInt.h"
#include <X11/extensions/shapeconst.h>
#include "browser/WindowShape.h"

void
BrowserMarkResourceDamage(
    X11WasmResource *resourcePtr,
    int x,
    int y,
    unsigned int width,
    unsigned int height)
{
    int x1, y1, x2, y2;
    int oldX1, oldY1, oldX2, oldY2;

    if ((resourcePtr == NULL) || (width == 0) || (height == 0)) {
	return;
    }
    if ((resourcePtr->type == X11_WASM_RESOURCE_WINDOW)
	    && (resourcePtr->c_class == InputOnly)) {
	return;
    }
    if (x < 0) {
	unsigned int clipped = (unsigned int)-x;
	if (clipped >= width) {
	    return;
	}
	width -= clipped;
	x = 0;
    }
    if (y < 0) {
	unsigned int clipped = (unsigned int)-y;
	if (clipped >= height) {
	    return;
	}
	height -= clipped;
	y = 0;
    }
    if (((unsigned int)x >= resourcePtr->width)
	    || ((unsigned int)y >= resourcePtr->height)) {
	return;
    }
    if (width > resourcePtr->width - (unsigned int)x) {
	width = resourcePtr->width - (unsigned int)x;
    }
    if (height > resourcePtr->height - (unsigned int)y) {
	height = resourcePtr->height - (unsigned int)y;
    }
    if ((width == 0) || (height == 0)) {
	return;
    }

    x1 = x;
    y1 = y;
    x2 = x + (int)width;
    y2 = y + (int)height;
    if (resourcePtr->damaged) {
	oldX1 = resourcePtr->damage.x;
	oldY1 = resourcePtr->damage.y;
	oldX2 = oldX1 + resourcePtr->damage.width;
	oldY2 = oldY1 + resourcePtr->damage.height;
	if (oldX1 < x1) x1 = oldX1;
	if (oldY1 < y1) y1 = oldY1;
	if (oldX2 > x2) x2 = oldX2;
	if (oldY2 > y2) y2 = oldY2;
    }

    resourcePtr->damaged = 1;
    resourcePtr->damage.x = BrowserClampShort(x1);
    resourcePtr->damage.y = BrowserClampShort(y1);
    resourcePtr->damage.width = BrowserClampUShort((unsigned int)(x2 - x1));
    resourcePtr->damage.height = BrowserClampUShort((unsigned int)(y2 - y1));
    resourcePtr->damageSerial = x11wasm_damageSerial++;
}

static int
BrowserSendExposeRegion(X11WasmResource *window, Region region)
{
    int queued = 0;
    for (int i = 0; i < region->rectCount; i++) {
        XRectangle *r = &region->rects[i];
        XEvent event;
        BrowserMarkResourceDamage(window, r->x, r->y, r->width, r->height);
        BrowserSetCommonEventFields(&event, Expose, window->id, CurrentTime);
        event.xexpose.window = window->id;
        event.xexpose.x = r->x;
        event.xexpose.y = r->y;
        event.xexpose.width = r->width;
        event.xexpose.height = r->height;
        event.xexpose.count = region->rectCount - i - 1;
        queued += BrowserQueueEvent(&event);
    }
    return queued;
}

/* Sibling windows cover the presentation but do not overwrite the canvas.
 * The window's own clip and mapped children still restrict client drawing. */

void
BrowserUpdateWindowBacking(X11WasmResource *window)
{
    Region old = window->backingValid;
    if (!BrowserMaintainsBacking(window)) {
        XDestroyRegion(old);
        window->backingValid = NULL;
        return;
    }
    /* An unmapped window can acquire Always before its first MapWindow.
     * Its background must already be available to CopyArea in that state. */
    if (!old && !BrowserResourceIsVisible(window)) {
        X11WasmJsClearArea(BrowserJsXId(window->id), 0, 0, window->width, window->height);
    }
    Region area = BrowserEffectiveShape(window, ShapeClip);
    for (X11WasmResource *child = window->firstChildPtr; child; child = child->nextSiblingPtr)
        BrowserSubtractWindow(area, child, window);
    window->backingValid = area;
    if (BrowserResourceWantsEvent(window, ExposureMask)) {
        if (old) XSubtractRegion(area, old, old);
        BrowserSendExposeRegion(window, old ? old : area);
    }
    XDestroyRegion(old);
}

int
BrowserQueueExpose(
    X11WasmResource *resourcePtr,
    int x,
    int y,
    unsigned int width,
    unsigned int height)
{
    XEvent event;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
	    || (resourcePtr->c_class == InputOnly)
	    || (!BrowserResourceIsVisible(resourcePtr) && !BrowserMaintainsBacking(resourcePtr))
	    || !BrowserResourceWantsEvent(resourcePtr, ExposureMask)) {
	return 0;
    }
    if (BrowserHasWindowShape(resourcePtr, False) || resourcePtr->backingValid) {
        Region clip = resourcePtr->backingValid ? resourcePtr->backingValid : BrowserInheritedShape(resourcePtr, ShapeClip);
        Region requested = XCreateRegion();
        XRectangle rect = {x, y, width, height};
        XUnionRectWithRegion(&rect, requested, requested);
        XIntersectRegion(requested, clip, requested);
        int queued = BrowserSendExposeRegion(resourcePtr, requested);
        if (!resourcePtr->backingValid) XDestroyRegion(clip);
        XDestroyRegion(requested);
        return queued;
    }
    BrowserMarkResourceDamage(resourcePtr, x, y, width, height);
    BrowserSetCommonEventFields(&event, Expose, (Window)resourcePtr->id,
	    CurrentTime);
    event.xexpose.window = (Window)resourcePtr->id;
    event.xexpose.x = x;
    event.xexpose.y = y;
    event.xexpose.width = (int)width;
    event.xexpose.height = (int)height;
    event.xexpose.count = 0;
    return BrowserQueueEvent(&event);
}

static void BrowserQueueNewlyVisibleExposeForWindow(X11WasmResource *resourcePtr,
    BrowserVisibilitySnapshot *snapshotPtr);

void
BrowserQueueViewableExposeTree(
    X11WasmResource *resourcePtr)
{
    X11WasmResource *childPtr;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
	    || !BrowserResourceIsVisible(resourcePtr)) {
	return;
    }
    BrowserQueueNewlyVisibleExposeForWindow(resourcePtr, NULL);
    for (childPtr = resourcePtr->firstChildPtr; childPtr != NULL;
	    childPtr = childPtr->nextSiblingPtr) {
	if (childPtr->mapped) {
            /* A mapped inferior becomes viewable when its ancestor maps. */
            if (childPtr->c_class == InputOutput && childPtr->atts.backing_store != Always) {
                (void)X11WasmJsClearArea(BrowserJsXId(childPtr->id), 0, 0,
                        childPtr->width, childPtr->height);
            }
	    BrowserQueueViewableExposeTree(childPtr);
	}
    }
}

static int
BrowserVisibilityRectIsEmpty(
    const BrowserVisibilityRect *rectPtr)
{
    return (rectPtr == NULL) || (rectPtr->x1 >= rectPtr->x2)
	    || (rectPtr->y1 >= rectPtr->y2);
}

static int
BrowserVisibilityRectIntersect(
    BrowserVisibilityRect *rectPtr,
    const BrowserVisibilityRect *clipPtr)
{
    if ((rectPtr == NULL) || (clipPtr == NULL)) {
	return 0;
    }
    if (rectPtr->x1 < clipPtr->x1) rectPtr->x1 = clipPtr->x1;
    if (rectPtr->y1 < clipPtr->y1) rectPtr->y1 = clipPtr->y1;
    if (rectPtr->x2 > clipPtr->x2) rectPtr->x2 = clipPtr->x2;
    if (rectPtr->y2 > clipPtr->y2) rectPtr->y2 = clipPtr->y2;
    return !BrowserVisibilityRectIsEmpty(rectPtr);
}

static int
BrowserVisibilityResourceRect(
    X11WasmResource *resourcePtr,
    BrowserVisibilityRect *rectPtr)
{
    int rootX = 0;
    int rootY = 0;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
	    || (rectPtr == NULL)
	    || (resourcePtr->width == 0)
	    || (resourcePtr->height == 0)) {
	return 0;
    }
    BrowserWindowRootOffset((Window)resourcePtr->id, &rootX, &rootY);
    rectPtr->x1 = rootX;
    rectPtr->y1 = rootY;
    rectPtr->x2 = rootX + (int)resourcePtr->width;
    rectPtr->y2 = rootY + (int)resourcePtr->height;
    return !BrowserVisibilityRectIsEmpty(rectPtr);
}

int
BrowserVisibilityVisibleRect(
    X11WasmResource *resourcePtr,
    BrowserVisibilityRect *rectPtr,
    Bool includeBorder)
{
    X11WasmResource *ancestorPtr;
    BrowserVisibilityRect clip;

    if (!BrowserVisibilityResourceRect(resourcePtr, rectPtr)) {
	return 0;
    }
    if (includeBorder) {
        int border = (int)resourcePtr->borderWidth;
        rectPtr->x1 -= border;
        rectPtr->y1 -= border;
        rectPtr->x2 += border;
        rectPtr->y2 += border;
    }
    for (ancestorPtr = BrowserWindowParentResource(resourcePtr);
	    ancestorPtr != NULL;
	    ancestorPtr = BrowserWindowParentResource(ancestorPtr)) {
	if (!BrowserVisibilityResourceRect(ancestorPtr, &clip)
		|| !BrowserVisibilityRectIntersect(rectPtr, &clip)) {
	    return 0;
	}
    }
    return 1;
}

/* Root coordinates let snapshots compare the same screen pixels before and
 * after a change of geometry, stacking, or shape. */

static Region
BrowserVisibleRegion(X11WasmResource *window, int kind, int subtractChildren)
{
    if (window->c_class == InputOnly || !BrowserResourceIsVisible(window))
        return XCreateRegion();
    Region region = BrowserInheritedShape(window, kind);
    for (X11WasmResource *node = window; node && !XEmptyRegion(region);
            node = BrowserWindowParentResource(node)) {
        for (X11WasmResource *above = node->nextSiblingPtr; above;
                above = above->nextSiblingPtr)
            BrowserSubtractWindow(region, above, window);
    }
    if (subtractChildren) {
        for (X11WasmResource *child = window->firstChildPtr; child; child = child->nextSiblingPtr)
            BrowserSubtractWindow(region, child, window);
    }
    int x, y;
    BrowserWindowRootOffset(window->id, &x, &y);
    XOffsetRegion(region, x, y);
    return region;
}

static int
BrowserWindowVisibilityState(X11WasmResource *window)
{
    if (window->c_class == InputOnly || !BrowserResourceIsVisible(window))
        return X11_WASM_VISIBILITY_NOT_VIEWABLE;
    Region visible = BrowserVisibleRegion(window, ShapeBounding, False);
    Region full = BrowserEffectiveShape(window, ShapeBounding);
    int x, y;
    BrowserWindowRootOffset(window->id, &x, &y);
    XOffsetRegion(full, x, y);
    int state = XEmptyRegion(visible) ? VisibilityFullyObscured :
            XEqualRegion(full, visible) ? VisibilityUnobscured : VisibilityPartiallyObscured;
    XDestroyRegion(visible);
    XDestroyRegion(full);
    return state;
}

int
BrowserQueueVisibilityNotify(
    X11WasmResource *resourcePtr,
    int state)
{
    XEvent event;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
	    || (resourcePtr->c_class == InputOnly)
	    || !BrowserResourceWantsEvent(resourcePtr, VisibilityChangeMask)) {
	return 0;
    }
    BrowserSetCommonEventFields(&event, VisibilityNotify,
	    (Window)resourcePtr->id, CurrentTime);
    event.xvisibility.window = (Window)resourcePtr->id;
    event.xvisibility.state = state;
    return BrowserQueueEvent(&event);
}

static BrowserVisibilitySnapshotEntry *
BrowserFindVisibilitySnapshotEntry(
    BrowserVisibilitySnapshot *snapshotPtr,
    Window window)
{
    BrowserVisibilitySnapshotEntry *entryPtr;

    if (snapshotPtr == NULL) {
	return NULL;
    }
    for (entryPtr = snapshotPtr->firstEntryPtr; entryPtr != NULL;
	    entryPtr = entryPtr->nextPtr) {
	if (entryPtr->window == window) {
	    return entryPtr;
	}
    }
    return NULL;
}

static void
BrowserCaptureVisibilitySnapshotTree(
    X11WasmResource *resourcePtr,
    BrowserVisibilitySnapshot *snapshotPtr)
{
    X11WasmResource *childPtr;
    if (!resourcePtr || resourcePtr->type != X11_WASM_RESOURCE_WINDOW || !snapshotPtr)
        return;
    if (resourcePtr->c_class != InputOnly && BrowserResourceWantsEvent(resourcePtr, ExposureMask)) {
        BrowserVisibilitySnapshotEntry *entry = ckalloc(sizeof(*entry));
        entry->window = resourcePtr->id;
        entry->visible = BrowserVisibleRegion(resourcePtr, ShapeClip, True);
        entry->nextPtr = snapshotPtr->firstEntryPtr;
        snapshotPtr->firstEntryPtr = entry;
    }
    for (childPtr = resourcePtr->firstChildPtr; childPtr != NULL;
	    childPtr = childPtr->nextSiblingPtr) {
	if (childPtr->type == X11_WASM_RESOURCE_WINDOW) {
	    BrowserCaptureVisibilitySnapshotTree(childPtr, snapshotPtr);
	}
    }
}

void
BrowserCaptureVisibilitySnapshot(
    X11WasmResource *resourcePtr,
    BrowserVisibilitySnapshot *snapshotPtr)
{
    if (snapshotPtr == NULL) {
	return;
    }
    snapshotPtr->firstEntryPtr = NULL;
    BrowserCaptureVisibilitySnapshotTree(resourcePtr, snapshotPtr);
}

void
BrowserFreeVisibilitySnapshot(
    BrowserVisibilitySnapshot *snapshotPtr)
{
    BrowserVisibilitySnapshotEntry *entryPtr;

    if (snapshotPtr == NULL) {
	return;
    }
    entryPtr = snapshotPtr->firstEntryPtr;
    while (entryPtr != NULL) {
	BrowserVisibilitySnapshotEntry *nextPtr = entryPtr->nextPtr;

	XDestroyRegion(entryPtr->visible);
	ckfree(entryPtr);
	entryPtr = nextPtr;
    }
    snapshotPtr->firstEntryPtr = NULL;
}

static void
BrowserQueueNewlyVisibleExposeForWindow(
    X11WasmResource *resourcePtr,
    BrowserVisibilitySnapshot *snapshotPtr)
{
    if (resourcePtr->backingValid || resourcePtr->c_class == InputOnly ||
            !BrowserResourceWantsEvent(resourcePtr, ExposureMask)) return;
    Region exposed = BrowserVisibleRegion(resourcePtr, ShapeClip, True);
    BrowserVisibilitySnapshotEntry *old = BrowserFindVisibilitySnapshotEntry(snapshotPtr, resourcePtr->id);
    if (old) XSubtractRegion(exposed, old->visible, exposed);
    int x, y;
    BrowserWindowRootOffset(resourcePtr->id, &x, &y);
    XOffsetRegion(exposed, -x, -y);
    BrowserSendExposeRegion(resourcePtr, exposed);
    XDestroyRegion(exposed);
}

void
BrowserQueueNewlyVisibleExposes(
    X11WasmResource *resourcePtr,
    BrowserVisibilitySnapshot *snapshotPtr,
    Window excludeSubtree)
{
    X11WasmResource *childPtr;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return;
    }
    if ((excludeSubtree == None)
	    || !BrowserWindowInTree((Window)resourcePtr->id, excludeSubtree)) {
	BrowserQueueNewlyVisibleExposeForWindow(resourcePtr, snapshotPtr);
    } else {
	return;
    }
    for (childPtr = resourcePtr->firstChildPtr; childPtr != NULL;
	    childPtr = childPtr->nextSiblingPtr) {
	if (childPtr->type == X11_WASM_RESOURCE_WINDOW) {
	    BrowserQueueNewlyVisibleExposes(childPtr, snapshotPtr,
		    excludeSubtree);
	}
    }
}

void
BrowserRefreshVisibilityTree(
    X11WasmResource *resourcePtr)
{
    X11WasmResource *childPtr;
    int state;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)) {
	return;
    }
    state = BrowserWindowVisibilityState(resourcePtr);
    if (state == X11_WASM_VISIBILITY_NOT_VIEWABLE) {
	resourcePtr->visibilityState = X11_WASM_VISIBILITY_NOT_VIEWABLE;
    } else if (resourcePtr->visibilityState != state) {
	(void)BrowserQueueVisibilityNotify(resourcePtr, state);
	resourcePtr->visibilityState = state;
    }
    BrowserUpdateWindowBacking(resourcePtr);
    for (childPtr = resourcePtr->firstChildPtr; childPtr != NULL;
	    childPtr = childPtr->nextSiblingPtr) {
	if (childPtr->type == X11_WASM_RESOURCE_WINDOW) {
	    BrowserRefreshVisibilityTree(childPtr);
	}
    }
}
