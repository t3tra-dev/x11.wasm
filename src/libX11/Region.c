#include "XlibInt.h"

int
XSetRegion(
    Display *display,
    GC gc,
    Region region)
{
    X11WasmRegion *regionPtr = (X11WasmRegion *)region;

    if ((gc = BrowserGCOrError(&display, gc,
	    X11_WASM_XREQ_SET_CLIP_RECTANGLES)) == NULL) {
	return Success;
    }
    gc->clip_x_origin = 0;
    gc->clip_y_origin = 0;
    BrowserReplaceGCReference(&((X11WasmGC *)gc)->clipMask, NULL);
    gc->clip_mask = None;
    if ((regionPtr == NULL) || regionPtr->empty) {
	BrowserSetGCClipRects(gc, 1, NULL, 0);
	return XNoOp(display);
    }
    BrowserSetGCClipRects(gc, 1, regionPtr->rects, regionPtr->rectCount);
    return XNoOp(display);
}

Region
XCreateRegion(void)
{
    X11WasmRegion *regionPtr = (X11WasmRegion *)ckalloc(sizeof(X11WasmRegion));
    memset(regionPtr, 0, sizeof(X11WasmRegion));
    regionPtr->empty = 1;
    return (Region)regionPtr;
}

int
XDestroyRegion(
    Region region)
{
    if (region != NULL) {
	BrowserRegionClear((X11WasmRegion *)region);
	ckfree(region);
    }
    return Success;
}

Bool
XEmptyRegion(
    Region region)
{
    return (region == NULL) || ((X11WasmRegion *)region)->empty;
}

int
XClipBox(
    Region region,
    XRectangle *rectReturn)
{
    if (rectReturn != NULL) {
	if (region == NULL) {
	    memset(rectReturn, 0, sizeof(XRectangle));
	} else {
	    *rectReturn = ((X11WasmRegion *)region)->extents;
	}
    }
    return Success;
}

int
XRectInRegion(
    Region region,
    int x,
    int y,
    unsigned int width,
    unsigned int height)
{
    X11WasmRegion *regionPtr = (X11WasmRegion *)region;
    XRectangle rect;
    XRectangle intersection;
    int intersects = 0;
    int i;

    if ((regionPtr == NULL) || regionPtr->empty || (width == 0)
	    || (height == 0)) {
	return RectangleOut;
    }
    BrowserSetRectangleBounds(&rect, x, y, x + (int)width,
	    y + (int)height);
    if (!BrowserIntersectRectangles(&regionPtr->extents, &rect,
	    &intersection)) {
	return RectangleOut;
    }
    for (i = 0; i < regionPtr->rectCount; i++) {
	if (BrowserIntersectRectangles(&regionPtr->rects[i], &rect,
		&intersection)) {
	    intersects = 1;
	    break;
	}
    }
    if (!intersects) {
	return RectangleOut;
    }
    if (BrowserRectangleCoveredByList(&rect, regionPtr->rects,
	    regionPtr->rectCount)) {
	return RectangleIn;
    }
    return RectanglePart;
}

Bool
XPointInRegion(
    Region region,
    int x,
    int y)
{
    X11WasmRegion *regionPtr = (X11WasmRegion *)region;
    int i;

    if ((regionPtr == NULL) || regionPtr->empty) {
	return False;
    }
    if ((x < regionPtr->extents.x)
	    || (x >= regionPtr->extents.x + (int)regionPtr->extents.width)
	    || (y < regionPtr->extents.y)
	    || (y >= regionPtr->extents.y + (int)regionPtr->extents.height)) {
	return False;
    }
    for (i = 0; i < regionPtr->rectCount; i++) {
	const XRectangle *rectPtr = &regionPtr->rects[i];
	int right = rectPtr->x + (int)rectPtr->width;
	int bottom = rectPtr->y + (int)rectPtr->height;

	if ((x >= rectPtr->x) && (x < right)
		&& (y >= rectPtr->y) && (y < bottom)) {
	    return True;
	}
    }
    return False;
}

Bool
XEqualRegion(
    Region regionA,
    Region regionB)
{
    X11WasmRegion *aPtr = (X11WasmRegion *)regionA;
    X11WasmRegion *bPtr = (X11WasmRegion *)regionB;
    int i;

    if ((aPtr == NULL) || aPtr->empty) {
	return ((bPtr == NULL) || bPtr->empty) ? True : False;
    }
    if ((bPtr == NULL) || bPtr->empty) {
	return False;
    }
    if ((aPtr->extents.x != bPtr->extents.x)
	    || (aPtr->extents.y != bPtr->extents.y)
	    || (aPtr->extents.width != bPtr->extents.width)
	    || (aPtr->extents.height != bPtr->extents.height)) {
	return False;
    }
    for (i = 0; i < aPtr->rectCount; i++) {
	if (!BrowserRectangleCoveredByList(&aPtr->rects[i], bPtr->rects,
		bPtr->rectCount)) {
	    return False;
	}
    }
    for (i = 0; i < bPtr->rectCount; i++) {
	if (!BrowserRectangleCoveredByList(&bPtr->rects[i], aPtr->rects,
		aPtr->rectCount)) {
	    return False;
	}
    }
    return True;
}

static short
BrowserRegionOffsetShort(
    short value,
    int delta)
{
    long result = (long)value + (long)delta;

    if (result > SHRT_MAX) {
	return SHRT_MAX;
    }
    if (result < SHRT_MIN) {
	return SHRT_MIN;
    }
    return (short)result;
}

int
XOffsetRegion(
    Region region,
    int dx,
    int dy)
{
    X11WasmRegion *regionPtr = (X11WasmRegion *)region;
    if ((regionPtr != NULL) && !regionPtr->empty) {
	int i;

	regionPtr->extents.x = BrowserRegionOffsetShort(
		regionPtr->extents.x, dx);
	regionPtr->extents.y = BrowserRegionOffsetShort(
		regionPtr->extents.y, dy);
	for (i = 0; i < regionPtr->rectCount; i++) {
	    regionPtr->rects[i].x = BrowserRegionOffsetShort(
		    regionPtr->rects[i].x, dx);
	    regionPtr->rects[i].y = BrowserRegionOffsetShort(
		    regionPtr->rects[i].y, dy);
	}
    }
    return Success;
}

int
XShrinkRegion(
    Region region,
    int dx,
    int dy)
{
    X11WasmRegion *regionPtr = (X11WasmRegion *)region;
    XRectangle *rects = NULL;
    int count = 0;
    int i;

    if ((regionPtr == NULL) || regionPtr->empty) {
	return Success;
    }
    for (i = 0; i < regionPtr->rectCount; i++) {
	XRectangle rect;
	const XRectangle *sourcePtr = &regionPtr->rects[i];
	int left = sourcePtr->x + dx;
	int top = sourcePtr->y + dy;
	int right = sourcePtr->x + (int)sourcePtr->width - dx;
	int bottom = sourcePtr->y + (int)sourcePtr->height - dy;

	BrowserSetRectangleBounds(&rect, left, top, right, bottom);
	BrowserAppendRectangle(&rects, &count, &rect);
    }
    BrowserRegionSetRectangles(regionPtr, rects, count);
    if (rects != NULL) {
	ckfree(rects);
    }
    return Success;
}

int
XUnionRectWithRegion(
    XRectangle *rectangle,
    Region source,
    Region dest)
{
    X11WasmRegion *sourcePtr = (X11WasmRegion *)source;
    X11WasmRegion *destPtr = (X11WasmRegion *)dest;

    if (destPtr == NULL) {
	return Success;
    }
    if (destPtr != sourcePtr) {
	if ((sourcePtr != NULL) && !sourcePtr->empty) {
	    BrowserRegionSetRectangles(destPtr, sourcePtr->rects,
		    sourcePtr->rectCount);
	} else {
	    BrowserRegionClear(destPtr);
	}
    }
    BrowserRegionAppendRectangle(destPtr, rectangle);
    return Success;
}

int
XUnionRegion(
    Region sourceA,
    Region sourceB,
    Region dest)
{
    X11WasmRegion *aPtr = (X11WasmRegion *)sourceA;
    X11WasmRegion *bPtr = (X11WasmRegion *)sourceB;
    X11WasmRegion *destPtr = (X11WasmRegion *)dest;
    XRectangle *rects = NULL;
    int count = 0;
    int i;

    if (destPtr == NULL) {
	return Success;
    }
    if ((aPtr != NULL) && !aPtr->empty) {
	for (i = 0; i < aPtr->rectCount; i++) {
	    BrowserAppendRectangle(&rects, &count, &aPtr->rects[i]);
	}
    }
    if ((bPtr != NULL) && !bPtr->empty) {
	for (i = 0; i < bPtr->rectCount; i++) {
	    BrowserAppendRectangle(&rects, &count, &bPtr->rects[i]);
	}
    }
    BrowserRegionSetRectangles(destPtr, rects, count);
    if (rects != NULL) {
	ckfree(rects);
    }
    return Success;
}

int
XIntersectRegion(
    Region sourceA,
    Region sourceB,
    Region dest)
{
    X11WasmRegion *aPtr = (X11WasmRegion *)sourceA;
    X11WasmRegion *bPtr = (X11WasmRegion *)sourceB;
    X11WasmRegion *destPtr = (X11WasmRegion *)dest;
    XRectangle *rects = NULL;
    int count = 0;
    int i, j;

    if (destPtr == NULL) {
	return Success;
    }
    if ((aPtr == NULL) || aPtr->empty || (bPtr == NULL) || bPtr->empty) {
	BrowserRegionClear(destPtr);
	return Success;
    }
    for (i = 0; i < aPtr->rectCount; i++) {
	for (j = 0; j < bPtr->rectCount; j++) {
	    XRectangle intersection;

	    if (BrowserIntersectRectangles(&aPtr->rects[i], &bPtr->rects[j],
		    &intersection)) {
		BrowserAppendRectangle(&rects, &count, &intersection);
	    }
	}
    }
    BrowserRegionSetRectangles(destPtr, rects, count);
    if (rects != NULL) {
	ckfree(rects);
    }
    return Success;
}

int
XSubtractRegion(
    Region sourceA,
    Region sourceB,
    Region dest)
{
    X11WasmRegion *aPtr = (X11WasmRegion *)sourceA;
    X11WasmRegion *bPtr = (X11WasmRegion *)sourceB;
    X11WasmRegion *destPtr = (X11WasmRegion *)dest;
    XRectangle *current = NULL;
    int currentCount = 0;
    int i, j;

    if (destPtr == NULL) {
	return Success;
    }
    if ((aPtr == NULL) || aPtr->empty) {
	BrowserRegionClear(destPtr);
	return Success;
    }
    current = BrowserCopyRectangleList(aPtr->rects, aPtr->rectCount,
	    &currentCount, NULL);
    for (i = 0; (bPtr != NULL) && !bPtr->empty && (i < bPtr->rectCount)
	    && (currentCount > 0); i++) {
	XRectangle *next = NULL;
	int nextCount = 0;

	for (j = 0; j < currentCount; j++) {
	    BrowserSubtractRectangle(&current[j], &bPtr->rects[i], &next,
		    &nextCount);
	}
	if (current != NULL) {
	    ckfree(current);
	}
	current = next;
	currentCount = nextCount;
    }
    BrowserRegionSetRectangles(destPtr, current, currentCount);
    if (current != NULL) {
	ckfree(current);
    }
    return Success;
}

int
XXorRegion(
    Region sourceA,
    Region sourceB,
    Region dest)
{
    Region onlyA;
    Region onlyB;

    if (dest == NULL) {
	return Success;
    }
    onlyA = XCreateRegion();
    onlyB = XCreateRegion();
    (void)XSubtractRegion(sourceA, sourceB, onlyA);
    (void)XSubtractRegion(sourceB, sourceA, onlyB);
    (void)XUnionRegion(onlyA, onlyB, dest);
    (void)XDestroyRegion(onlyA);
    (void)XDestroyRegion(onlyB);
    return Success;
}
