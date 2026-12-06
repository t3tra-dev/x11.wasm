#include "XlibInt.h"

unsigned short
BrowserClampUShort(
    unsigned int value)
{
    return (value > 0xffffU) ? 0xffffU : (unsigned short)value;
}

short
BrowserClampShort(
    int value)
{
    if (value > SHRT_MAX) {
	return SHRT_MAX;
    }
    if (value < SHRT_MIN) {
	return SHRT_MIN;
    }
    return (short)value;
}

void
BrowserClearRectangle(
    XRectangle *rectPtr)
{
    if (rectPtr != NULL) {
	memset(rectPtr, 0, sizeof(XRectangle));
    }
}

void
BrowserSetRectangleBounds(
    XRectangle *rectPtr,
    int left,
    int top,
    int right,
    int bottom)
{
    if (rectPtr == NULL) {
	return;
    }
    if ((right <= left) || (bottom <= top)) {
	BrowserClearRectangle(rectPtr);
	return;
    }
    rectPtr->x = BrowserClampShort(left);
    rectPtr->y = BrowserClampShort(top);
    rectPtr->width = BrowserClampUShort((unsigned int)(right - left));
    rectPtr->height = BrowserClampUShort((unsigned int)(bottom - top));
}

int
BrowserIntersectRectangles(
    const XRectangle *aPtr,
    const XRectangle *bPtr,
    XRectangle *destPtr)
{
    int left, top, right, bottom;

    if ((aPtr == NULL) || (bPtr == NULL)
	    || (aPtr->width == 0) || (aPtr->height == 0)
	    || (bPtr->width == 0) || (bPtr->height == 0)) {
	BrowserClearRectangle(destPtr);
	return 0;
    }
    left = (aPtr->x > bPtr->x) ? aPtr->x : bPtr->x;
    top = (aPtr->y > bPtr->y) ? aPtr->y : bPtr->y;
    right = (aPtr->x + (int)aPtr->width < bPtr->x + (int)bPtr->width)
	    ? aPtr->x + (int)aPtr->width : bPtr->x + (int)bPtr->width;
    bottom = (aPtr->y + (int)aPtr->height < bPtr->y + (int)bPtr->height)
	    ? aPtr->y + (int)aPtr->height : bPtr->y + (int)bPtr->height;
    if ((right <= left) || (bottom <= top)) {
	BrowserClearRectangle(destPtr);
	return 0;
    }
    BrowserSetRectangleBounds(destPtr, left, top, right, bottom);
    return 1;
}

void
BrowserUnionRectangle(
    XRectangle *destPtr,
    int *emptyPtr,
    const XRectangle *sourcePtr)
{
    int left, top, right, bottom;

    if ((destPtr == NULL) || (emptyPtr == NULL) || (sourcePtr == NULL)
	    || (sourcePtr->width == 0) || (sourcePtr->height == 0)) {
	return;
    }
    if (*emptyPtr) {
	*destPtr = *sourcePtr;
	*emptyPtr = 0;
	return;
    }
    left = (destPtr->x < sourcePtr->x) ? destPtr->x : sourcePtr->x;
    top = (destPtr->y < sourcePtr->y) ? destPtr->y : sourcePtr->y;
    right = (destPtr->x + (int)destPtr->width
	    > sourcePtr->x + (int)sourcePtr->width)
	    ? destPtr->x + (int)destPtr->width
	    : sourcePtr->x + (int)sourcePtr->width;
    bottom = (destPtr->y + (int)destPtr->height
	    > sourcePtr->y + (int)sourcePtr->height)
	    ? destPtr->y + (int)destPtr->height
	    : sourcePtr->y + (int)sourcePtr->height;
    BrowserSetRectangleBounds(destPtr, left, top, right, bottom);
}

int
BrowserRectangleIsEmpty(
    const XRectangle *rectPtr)
{
    return (rectPtr == NULL) || (rectPtr->width == 0)
	    || (rectPtr->height == 0);
}

void
BrowserAppendRectangle(
    XRectangle **rectsPtr,
    int *countPtr,
    const XRectangle *rectPtr)
{
    XRectangle *newRects;
    int count;

    if ((rectsPtr == NULL) || (countPtr == NULL)
	    || BrowserRectangleIsEmpty(rectPtr)) {
	return;
    }
    count = *countPtr;
    newRects = (XRectangle *)ckalloc(sizeof(XRectangle) * (size_t)(count + 1));
    if ((count > 0) && (*rectsPtr != NULL)) {
	memcpy(newRects, *rectsPtr, sizeof(XRectangle) * (size_t)count);
	ckfree(*rectsPtr);
    }
    newRects[count] = *rectPtr;
    *rectsPtr = newRects;
    *countPtr = count + 1;
}

XRectangle *
BrowserCopyRectangleList(
    const XRectangle *rects,
    int count,
    int *countPtr,
    XRectangle *extentsPtr)
{
    XRectangle *copy = NULL;
    int copyCount = 0;
    int empty = 1;
    int i;

    BrowserClearRectangle(extentsPtr);
    for (i = 0; (rects != NULL) && (i < count); i++) {
	if (BrowserRectangleIsEmpty(&rects[i])) {
	    continue;
	}
	BrowserAppendRectangle(&copy, &copyCount, &rects[i]);
	BrowserUnionRectangle(extentsPtr, &empty, &rects[i]);
    }
    if (countPtr != NULL) {
	*countPtr = copyCount;
    }
    if (copyCount == 0) {
	BrowserClearRectangle(extentsPtr);
    }
    return copy;
}
