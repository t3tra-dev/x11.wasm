#include "XlibInt.h"

void
BrowserRegionClear(
    X11WasmRegion *regionPtr)
{
    if (regionPtr == NULL) {
	return;
    }
    if (regionPtr->rects != NULL) {
	ckfree(regionPtr->rects);
    }
    regionPtr->rects = NULL;
    regionPtr->rectCount = 0;
    regionPtr->empty = 1;
    BrowserClearRectangle(&regionPtr->extents);
}

void
BrowserRegionSetRectangles(
    X11WasmRegion *regionPtr,
    const XRectangle *rects,
    int count)
{
    XRectangle extents;
    int rectCount = 0;
    XRectangle *copy = BrowserCopyRectangleList(rects, count, &rectCount,
	    &extents);

    if (regionPtr == NULL) {
	if (copy != NULL) {
	    ckfree(copy);
	}
	return;
    }
    BrowserRegionClear(regionPtr);
    regionPtr->rects = copy;
    regionPtr->rectCount = rectCount;
    regionPtr->empty = (rectCount == 0);
    regionPtr->extents = extents;
}

void
BrowserRegionAppendRectangle(
    X11WasmRegion *regionPtr,
    const XRectangle *rectPtr)
{
    int wasEmpty;

    if ((regionPtr == NULL) || BrowserRectangleIsEmpty(rectPtr)) {
	return;
    }
    wasEmpty = regionPtr->empty;
    BrowserAppendRectangle(&regionPtr->rects, &regionPtr->rectCount, rectPtr);
    BrowserUnionRectangle(&regionPtr->extents, &wasEmpty, rectPtr);
    regionPtr->empty = 0;
}

void
BrowserSortPolygonIntersections(
    BrowserPolygonIntersection *intersections,
    int count)
{
    int i, j;

    for (i = 1; i < count; i++) {
	BrowserPolygonIntersection key = intersections[i];

	j = i - 1;
	while ((j >= 0) && (intersections[j].x > key.x)) {
	    intersections[j + 1] = intersections[j];
	    j--;
	}
	intersections[j + 1] = key;
    }
}

void
BrowserAppendPolygonSpan(
    XRectangle **rectsPtr,
    int *countPtr,
    int left,
    int right,
    int y)
{
    XRectangle rect;
    XRectangle *lastPtr;
    int spanWidth;

    if (right <= left) {
	return;
    }
    spanWidth = right - left;
    if ((rectsPtr != NULL) && (*rectsPtr != NULL) && (countPtr != NULL)
	    && (*countPtr > 0)) {
	lastPtr = &(*rectsPtr)[*countPtr - 1];
	if ((lastPtr->x == (short)left)
		&& (spanWidth <= 0xffff)
		&& (lastPtr->width == (unsigned short)spanWidth)
		&& ((int)lastPtr->y + (int)lastPtr->height == y)
		&& (lastPtr->height < 0xffffU)) {
	    lastPtr->height++;
	    return;
	}
    }
    BrowserSetRectangleBounds(&rect, left, y, right, y + 1);
    BrowserAppendRectangle(rectsPtr, countPtr, &rect);
}

void
BrowserSubtractRectangle(
    const XRectangle *sourcePtr,
    const XRectangle *subtractPtr,
    XRectangle **rectsPtr,
    int *countPtr)
{
    XRectangle intersection;
    int sourceRight, sourceBottom, interRight, interBottom;
    XRectangle piece;

    if (BrowserRectangleIsEmpty(sourcePtr)) {
	return;
    }
    if (!BrowserIntersectRectangles(sourcePtr, subtractPtr, &intersection)) {
	BrowserAppendRectangle(rectsPtr, countPtr, sourcePtr);
	return;
    }

    sourceRight = sourcePtr->x + (int)sourcePtr->width;
    sourceBottom = sourcePtr->y + (int)sourcePtr->height;
    interRight = intersection.x + (int)intersection.width;
    interBottom = intersection.y + (int)intersection.height;

    BrowserSetRectangleBounds(&piece, sourcePtr->x, sourcePtr->y,
	    sourceRight, intersection.y);
    BrowserAppendRectangle(rectsPtr, countPtr, &piece);

    BrowserSetRectangleBounds(&piece, sourcePtr->x, interBottom,
	    sourceRight, sourceBottom);
    BrowserAppendRectangle(rectsPtr, countPtr, &piece);

    BrowserSetRectangleBounds(&piece, sourcePtr->x, intersection.y,
	    intersection.x, interBottom);
    BrowserAppendRectangle(rectsPtr, countPtr, &piece);

    BrowserSetRectangleBounds(&piece, interRight, intersection.y,
	    sourceRight, interBottom);
    BrowserAppendRectangle(rectsPtr, countPtr, &piece);
}

int
BrowserCopyDestinationRectangle(
    X11WasmResource *sourcePtr,
    X11WasmResource *targetPtr,
    int srcX,
    int srcY,
    unsigned int width,
    unsigned int height,
    int destX,
    int destY,
    XRectangle *rectPtr)
{
    if (!BrowserNormalizeCopyArea(sourcePtr, targetPtr, &srcX, &srcY,
	    &width, &height, &destX, &destY)) {
	BrowserClearRectangle(rectPtr);
	return 0;
    }
    BrowserSetRectangleBounds(rectPtr, destX, destY, destX + (int)width,
	    destY + (int)height);
    return !BrowserRectangleIsEmpty(rectPtr);
}

int
BrowserCopyTargetRectangle(
    X11WasmResource *targetPtr,
    unsigned int width,
    unsigned int height,
    int destX,
    int destY,
    XRectangle *rectPtr)
{
    XRectangle targetBounds;
    XRectangle requestedRect;

    BrowserClearRectangle(rectPtr);
    if ((targetPtr == NULL) || (width == 0) || (height == 0)) {
	return 0;
    }
    BrowserSetRectangleBounds(&targetBounds, 0, 0, (int)targetPtr->width,
	    (int)targetPtr->height);
    BrowserSetRectangleBounds(&requestedRect, destX, destY,
	    destX + (int)width, destY + (int)height);
    return BrowserIntersectRectangles(&targetBounds, &requestedRect, rectPtr);
}

static void
BrowserClipCopyExposures(GC gc, Region region, XRectangle **exposedRects, int *exposedCount)
{
    X11WasmGCClip *clip = BrowserFindGCClip(gc, 0);
    if (clip && clip->enabled) {
        Region client = XCreateRegion();
        BrowserRegionSetRectangles(client, clip->rects, clip->rectCount);
        XOffsetRegion(client, gc->clip_x_origin, gc->clip_y_origin);
        XIntersectRegion(region, client, region);
        XDestroyRegion(client);
    }
    if (gc && ((X11WasmGC *)gc)->clipMask) {
        X11WasmResource *mask = ((X11WasmGC *)gc)->clipMask;
        XRectangle bounds = {gc->clip_x_origin, gc->clip_y_origin, mask->width, mask->height};
        for (int i = 0; i < region->rectCount; i++) {
            XRectangle r;
            if (!BrowserIntersectRectangles(&region->rects[i], &bounds, &r)) continue;
            for (int y = r.y; y < r.y + r.height; y++) {
                int right = r.x + r.width;
                for (int x = r.x; x < right;) {
                    while (x < right && !BrowserGCClipMaskContains(gc, x, y)) x++;
                    int left = x;
                    while (x < right && BrowserGCClipMaskContains(gc, x, y)) x++;
                    if (left < x) BrowserAppendPolygonSpan(exposedRects, exposedCount, left, x, y);
                }
            }
        }
    } else {
        *exposedRects = region->rects;
        *exposedCount = region->rectCount;
        region->rects = NULL;
    }
}

int
BrowserFinishCopyExposure(
    Display *display,
    X11WasmResource *sourcePtr,
    X11WasmResource *targetPtr,
    Drawable drawable,
    GC gc,
    int srcX,
    int srcY,
    unsigned int width,
    unsigned int height,
    int destX,
    int destY,
    unsigned char requestCode)
{
    XRectangle targetRect;
    XRectangle copiedRect;
    XRectangle copiedTargetRect;
    XRectangle *exposedRects = NULL;
    int exposedCount = 0;
    int i;
    int copied = 0;

    int sendEvents = gc && gc->graphics_exposures;
    int windowTarget = targetPtr && targetPtr->type == X11_WASM_RESOURCE_WINDOW;
    if (!sendEvents && !windowTarget)
        return 0;
    if (!BrowserCopyTargetRectangle(targetPtr, width, height, destX, destY,
	    &targetRect)) {
	return sendEvents && BrowserQueueNoExposeEvent(display, drawable, requestCode);
    }
    if ((sourcePtr != NULL)
	    && ((sourcePtr->type != X11_WASM_RESOURCE_WINDOW)
		    || BrowserResourceIsVisible(sourcePtr) || BrowserMaintainsBacking(sourcePtr))
	    && BrowserCopyDestinationRectangle(sourcePtr, targetPtr, srcX, srcY,
		    width, height, destX, destY, &copiedRect)) {
	copied = BrowserIntersectRectangles(&targetRect, &copiedRect,
		&copiedTargetRect);
    }
    Region sourceShape = BrowserCopyWindowShape(sourcePtr, gc);
    Region targetShape = BrowserCopyWindowShape(targetPtr, gc);
    if (sourceShape || targetShape) {
        Region region = XCreateRegion();
        XUnionRectWithRegion(&targetRect, region, region);
        if (targetShape) XIntersectRegion(region, targetShape, region);
        if (copied) {
            Region valid = XCreateRegion();
            XUnionRectWithRegion(&copiedTargetRect, valid, valid);
            if (sourceShape) {
                XOffsetRegion(sourceShape, destX - srcX, destY - srcY);
                XIntersectRegion(valid, sourceShape, valid);
            }
            XSubtractRegion(region, valid, region);
            XDestroyRegion(valid);
        }
        BrowserClipCopyExposures(gc, region, &exposedRects, &exposedCount);
        XDestroyRegion(region);
        XDestroyRegion(sourceShape);
        XDestroyRegion(targetShape);
    } else if (copied) {
	BrowserSubtractRectangle(&targetRect, &copiedTargetRect, &exposedRects,
		&exposedCount);
    } else {
	BrowserAppendRectangle(&exposedRects, &exposedCount, &targetRect);
    }
    if (exposedCount == 0) {
	return sendEvents && BrowserQueueNoExposeEvent(display, drawable, requestCode);
    }
    for (i = 0; i < exposedCount; i++) {
        XRectangle *rect = &exposedRects[i];
        if (windowTarget)
            X11WasmJsClearCopyArea(BrowserJsXId(drawable), rect->x, rect->y,
                    rect->width, rect->height);
        if (sendEvents)
            BrowserQueueGraphicsExposeEvent(display, drawable, rect, exposedCount - i - 1, requestCode);
    }
    ckfree(exposedRects);
    return exposedCount;
}

int
BrowserRectangleCoveredByList(
    const XRectangle *rectPtr,
    const XRectangle *rects,
    int count)
{
    XRectangle *remaining = NULL;
    int remainingCount = 0;
    int i, j;

    if (BrowserRectangleIsEmpty(rectPtr)) {
	return 1;
    }
    BrowserAppendRectangle(&remaining, &remainingCount, rectPtr);
    for (i = 0; i < count && remainingCount > 0; i++) {
	XRectangle *next = NULL;
	int nextCount = 0;

	for (j = 0; j < remainingCount; j++) {
	    BrowserSubtractRectangle(&remaining[j], &rects[i], &next,
		    &nextCount);
	}
	if (remaining != NULL) {
	    ckfree(remaining);
	}
	remaining = next;
	remainingCount = nextCount;
    }
    if (remaining != NULL) {
	ckfree(remaining);
    }
    return remainingCount == 0;
}
