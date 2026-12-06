#include "XlibInt.h"

int
BrowserNormalizeCopyArea(
    X11WasmResource *sourcePtr,
    X11WasmResource *targetPtr,
    int *srcXPtr,
    int *srcYPtr,
    unsigned int *widthPtr,
    unsigned int *heightPtr,
    int *destXPtr,
    int *destYPtr)
{
    long long srcX, srcY, destX, destY, width, height;
    long long sourceWidth, sourceHeight, targetWidth, targetHeight;
    long long amount;

    if ((sourcePtr == NULL) || (targetPtr == NULL) || (srcXPtr == NULL)
	    || (srcYPtr == NULL) || (widthPtr == NULL)
	    || (heightPtr == NULL) || (destXPtr == NULL)
	    || (destYPtr == NULL)) {
	return 0;
    }
    srcX = *srcXPtr;
    srcY = *srcYPtr;
    destX = *destXPtr;
    destY = *destYPtr;
    width = *widthPtr;
    height = *heightPtr;
    sourceWidth = sourcePtr->width;
    sourceHeight = sourcePtr->height;
    targetWidth = targetPtr->width;
    targetHeight = targetPtr->height;
    if ((width <= 0) || (height <= 0) || (sourceWidth <= 0)
	    || (sourceHeight <= 0) || (targetWidth <= 0)
	    || (targetHeight <= 0)) {
	return 0;
    }

    if (destX < 0) {
	amount = -destX;
	if (amount >= width) {
	    return 0;
	}
	srcX += amount;
	width -= amount;
	destX = 0;
    }
    if (destY < 0) {
	amount = -destY;
	if (amount >= height) {
	    return 0;
	}
	srcY += amount;
	height -= amount;
	destY = 0;
    }
    if (srcX < 0) {
	amount = -srcX;
	if (amount >= width) {
	    return 0;
	}
	destX += amount;
	width -= amount;
	srcX = 0;
    }
    if (srcY < 0) {
	amount = -srcY;
	if (amount >= height) {
	    return 0;
	}
	destY += amount;
	height -= amount;
	srcY = 0;
    }
    if ((srcX >= sourceWidth) || (srcY >= sourceHeight)
	    || (destX >= targetWidth) || (destY >= targetHeight)) {
	return 0;
    }
    if (width > sourceWidth - srcX) {
	width = sourceWidth - srcX;
    }
    if (height > sourceHeight - srcY) {
	height = sourceHeight - srcY;
    }
    if (width > targetWidth - destX) {
	width = targetWidth - destX;
    }
    if (height > targetHeight - destY) {
	height = targetHeight - destY;
    }
    if ((width <= 0) || (height <= 0) || (srcX > INT_MAX)
	    || (srcY > INT_MAX) || (destX > INT_MAX) || (destY > INT_MAX)
	    || (width > UINT_MAX) || (height > UINT_MAX)) {
	return 0;
    }

    *srcXPtr = (int)srcX;
    *srcYPtr = (int)srcY;
    *destXPtr = (int)destX;
    *destYPtr = (int)destY;
    *widthPtr = (unsigned int)width;
    *heightPtr = (unsigned int)height;
    return 1;
}

int
BrowserGCClipContains(
    GC gc,
    int x,
    int y)
{
    X11WasmGCClip *clipPtr = BrowserFindGCClip(gc, 0);
    int i;

    if ((clipPtr == NULL) || !clipPtr->enabled) {
	return 1;
    }
    for (i = 0; i < clipPtr->rectCount; i++) {
	long left = (long)clipPtr->rects[i].x
		+ ((gc != NULL) ? gc->clip_x_origin : 0);
	long top = (long)clipPtr->rects[i].y
		+ ((gc != NULL) ? gc->clip_y_origin : 0);
	long right = left + clipPtr->rects[i].width;
	long bottom = top + clipPtr->rects[i].height;

	if (((long)x >= left) && ((long)y >= top)
		&& ((long)x < right) && ((long)y < bottom)) {
	    return 1;
	}
    }
    return 0;
}

int
BrowserGCClipMaskContains(
    GC gc,
    int x,
    int y)
{
    X11WasmResource *maskPtr;
    int maskX, maskY;

    if ((gc == NULL) || (gc->clip_mask == None)) {
	return 1;
    }
    maskPtr = ((X11WasmGC *)gc)->clipMask;
    if ((maskPtr == NULL) || (maskPtr->type != X11_WASM_RESOURCE_PIXMAP)
	    || (maskPtr->width == 0)
	    || (maskPtr->height == 0)) {
	return 0;
    }
    maskX = x - gc->clip_x_origin;
    maskY = y - gc->clip_y_origin;
    if ((maskX < 0) || (maskY < 0)
	    || ((unsigned int)maskX >= maskPtr->width)
	    || ((unsigned int)maskY >= maskPtr->height)) {
	return 0;
    }
    if (maskPtr->bitmapData != NULL) {
	return BrowserBitmapGetPixel(maskPtr, (unsigned int)maskX,
		(unsigned int)maskY);
    }
    if (maskPtr->backingData != NULL) {
	XImage backingImage;

	if (BrowserInitPixmapBackingImage(maskPtr, &backingImage)) {
	    return (BrowserImageGetPixel(&backingImage, maskX, maskY) & 1UL)
		    != 0;
	}
    }
    return 0;
}

int
BrowserCopyTargetContains(
    GC gc,
    int x,
    int y)
{
    return BrowserGCClipContains(gc, x, y)
	    && BrowserGCClipMaskContains(gc, x, y);
}

void
BrowserStorePixmapCopyImage(
    X11WasmResource *targetPtr,
    GC gc,
    XImage *sourceImage,
    int destX,
    int destY,
    unsigned int width,
    unsigned int height,
    int copyPlane,
    unsigned long foreground,
    unsigned long background,
    unsigned long plane,
    int transparentZero)
{
    XImage backingImage;
    unsigned int ix, iy;
    int function = (gc != NULL) ? gc->function : GXcopy;
    unsigned long planeMask = (gc != NULL) ? gc->plane_mask : AllPlanes;

    if ((targetPtr == NULL) || (targetPtr->type != X11_WASM_RESOURCE_PIXMAP)
	    || (sourceImage == NULL)
	    || !BrowserEnsurePixmapBacking(targetPtr)
	    || !BrowserInitPixmapBackingImage(targetPtr, &backingImage)) {
	return;
    }
    if (targetPtr->depth == 1) {
	(void)BrowserEnsureBitmapStorage(targetPtr);
    }
    for (iy = 0; iy < height; iy++) {
	for (ix = 0; ix < width; ix++) {
	    int targetX = destX + (int)ix;
	    int targetY = destY + (int)iy;
	    unsigned long sourcePixel;
	    unsigned long source;
	    unsigned long dest;
	    unsigned long result;

	    if ((targetX < 0) || (targetY < 0)
		    || ((unsigned int)targetX >= targetPtr->width)
		    || ((unsigned int)targetY >= targetPtr->height)
		    || !BrowserCopyTargetContains(gc, targetX, targetY)) {
		continue;
	    }
	    sourcePixel = BrowserImageGetPixel(sourceImage, (int)ix, (int)iy);
	    if (copyPlane) {
		int bit = (sourcePixel & plane) != 0;

		if (!bit && transparentZero) {
		    continue;
		}
		source = bit ? foreground : background;
	    } else {
		source = sourcePixel;
	    }
	    dest = BrowserImageGetPixel(&backingImage, targetX, targetY);
	    result = BrowserApplyPlaneMaskedRasterFunction(function, source,
		    dest, targetPtr->depth, planeMask);
	    (void)BrowserImagePutPixel(&backingImage, targetX, targetY,
		    result);
	    if ((targetPtr->depth == 1) && (targetPtr->bitmapData != NULL)) {
		BrowserBitmapPutPixel(targetPtr, (unsigned int)targetX,
			(unsigned int)targetY, (result & 1UL) != 0);
	    }
	}
    }
}

void
BrowserStorePixmapCopy(
    Display *display,
    Drawable source,
    X11WasmResource *sourcePtr,
    X11WasmResource *targetPtr,
    GC gc,
    int srcX,
    int srcY,
    unsigned int width,
    unsigned int height,
    int destX,
    int destY,
    int copyPlane,
    unsigned long plane,
    int transparentZero)
{
    XImage *sourceImage;
    unsigned long foreground = (gc != NULL) ? gc->foreground : 0;
    unsigned long background = (gc != NULL) ? gc->background : 0xffffffUL;

    if ((targetPtr == NULL) || (targetPtr->type != X11_WASM_RESOURCE_PIXMAP)
	    || (sourcePtr == NULL)) {
	return;
    }
    if (!copyPlane && (sourcePtr->depth != targetPtr->depth)) {
	return;
    }
    if ((sourcePtr->type == X11_WASM_RESOURCE_WINDOW)
	    && !BrowserResourceIsVisible(sourcePtr)) {
	return;
    }
    if (!BrowserNormalizeCopyArea(sourcePtr, targetPtr, &srcX, &srcY,
	    &width, &height, &destX, &destY)) {
	return;
    }
    sourceImage = XGetImage(display, source, srcX, srcY, width, height,
	    AllPlanes, ZPixmap);
    if (sourceImage == NULL) {
	return;
    }
    BrowserStorePixmapCopyImage(targetPtr, gc, sourceImage, destX, destY,
	    width, height, copyPlane, foreground, background, plane,
	    transparentZero);
    (void)XDestroyImage(sourceImage);
}
