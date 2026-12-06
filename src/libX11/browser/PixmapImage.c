#include "XlibInt.h"

int
BrowserBitmapBytesPerLine(
    unsigned int width)
{
    return (int)((width + 7U) / 8U);
}

void
BrowserFreePixmapBacking(
    X11WasmResource *resourcePtr)
{
    if ((resourcePtr != NULL) && (resourcePtr->backingData != NULL)) {
	ckfree(resourcePtr->backingData);
	resourcePtr->backingData = NULL;
	resourcePtr->backingBytesPerLine = 0;
	resourcePtr->backingBitsPerPixel = 0;
    }
}

int
BrowserEnsurePixmapBacking(
    X11WasmResource *resourcePtr)
{
    int bitsPerPixel;
    int bytesPerLine;
    unsigned long byteCount;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_PIXMAP)
	    || (resourcePtr->width == 0) || (resourcePtr->height == 0)) {
	return 0;
    }
    bitsPerPixel = BrowserImageBitsPerPixel(resourcePtr->depth);
    bytesPerLine = BrowserImageBytesPerLine(resourcePtr->width, bitsPerPixel,
	    32);
    byteCount = (unsigned long)bytesPerLine * (unsigned long)resourcePtr->height;
    if ((bytesPerLine <= 0) || (byteCount > (unsigned long)INT_MAX)) {
	return 0;
    }
    if ((resourcePtr->backingData != NULL)
	    && (resourcePtr->backingBytesPerLine == bytesPerLine)
	    && (resourcePtr->backingBitsPerPixel == bitsPerPixel)) {
	return 1;
    }
    BrowserFreePixmapBacking(resourcePtr);
    resourcePtr->backingData = (unsigned char *)ckalloc((unsigned int)byteCount);
    memset(resourcePtr->backingData, 0, (unsigned int)byteCount);
    resourcePtr->backingBytesPerLine = bytesPerLine;
    resourcePtr->backingBitsPerPixel = bitsPerPixel;
    return 1;
}

int
BrowserInitPixmapBackingImage(
    X11WasmResource *resourcePtr,
    XImage *imagePtr)
{
    if ((resourcePtr == NULL) || (imagePtr == NULL)
	    || (resourcePtr->backingData == NULL)
	    || (resourcePtr->backingBytesPerLine <= 0)
	    || (resourcePtr->backingBitsPerPixel <= 0)) {
	return 0;
    }
    memset(imagePtr, 0, sizeof(XImage));
    imagePtr->width = (int)resourcePtr->width;
    imagePtr->height = (int)resourcePtr->height;
    imagePtr->format = ZPixmap;
    imagePtr->data = (char *)resourcePtr->backingData;
    imagePtr->byte_order = LSBFirst;
    imagePtr->bitmap_unit = 32;
    imagePtr->bitmap_bit_order = LSBFirst;
    imagePtr->bitmap_pad = 32;
    imagePtr->depth = (int)resourcePtr->depth;
    imagePtr->bits_per_pixel = resourcePtr->backingBitsPerPixel;
    imagePtr->bytes_per_line = resourcePtr->backingBytesPerLine;
    BrowserSetImageMasks(imagePtr);
    BrowserInitImageFuncs(imagePtr);
    return 1;
}

int
BrowserReadPixmapBacking(
    X11WasmResource *resourcePtr,
    XImage *destImage,
    int srcX,
    int srcY,
    unsigned int width,
    unsigned int height)
{
    XImage backingImage;
    unsigned int ix, iy;

    if ((destImage == NULL) || (resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_PIXMAP)
	    || (resourcePtr->backingData == NULL)
	    || !BrowserInitPixmapBackingImage(resourcePtr, &backingImage)) {
	return 0;
    }
    for (iy = 0; iy < height; iy++) {
	for (ix = 0; ix < width; ix++) {
	    (void)BrowserImagePutPixel(destImage, (int)ix, (int)iy,
		    BrowserImageGetPixel(&backingImage, srcX + (int)ix,
			    srcY + (int)iy));
	}
    }
    return 1;
}

void
BrowserStorePixmapImage(
    X11WasmResource *resourcePtr,
    GC gc,
    XImage *image,
    int srcX,
    int srcY,
    int destX,
    int destY,
    unsigned int width,
    unsigned int height)
{
    XImage backingImage;
    unsigned int ix, iy;
    int function = (gc != NULL) ? gc->function : GXcopy;
    unsigned long planeMask = (gc != NULL) ? gc->plane_mask : AllPlanes;
    int updateBitmap = 0;

    if ((image == NULL) || !BrowserEnsurePixmapBacking(resourcePtr)
	    || !BrowserInitPixmapBackingImage(resourcePtr, &backingImage)) {
	return;
    }
    if (resourcePtr->depth == 1) {
	updateBitmap = BrowserEnsureBitmapStorage(resourcePtr);
    }
    for (iy = 0; iy < height; iy++) {
	for (ix = 0; ix < width; ix++) {
	    int targetX = destX + (int)ix;
	    int targetY = destY + (int)iy;
	    unsigned long source;
	    unsigned long dest;
	    unsigned long result;

	    if ((targetX < 0) || (targetY < 0)
		    || ((unsigned int)targetX >= resourcePtr->width)
		    || ((unsigned int)targetY >= resourcePtr->height)
		    || !BrowserCopyTargetContains(gc, targetX, targetY)) {
		continue;
	    }
	    source = BrowserImageGetPixel(image, srcX + (int)ix,
		    srcY + (int)iy);
	    dest = BrowserImageGetPixel(&backingImage, targetX, targetY);
	    result = BrowserApplyPlaneMaskedRasterFunction(function, source,
		    dest, resourcePtr->depth, planeMask);
	    (void)BrowserImagePutPixel(&backingImage, targetX, targetY, result);
	    if (updateBitmap) {
		BrowserBitmapPutPixel(resourcePtr, (unsigned int)targetX,
			(unsigned int)targetY, (result & 1UL) != 0);
	    }
	}
    }
}

int
BrowserEnsureBitmapStorage(
    X11WasmResource *resourcePtr)
{
    unsigned long byteCount;
    int bytesPerLine;

    if ((resourcePtr == NULL) || (resourcePtr->depth != 1)
	    || (resourcePtr->width == 0) || (resourcePtr->height == 0)) {
	return 0;
    }
    bytesPerLine = BrowserBitmapBytesPerLine(resourcePtr->width);
    byteCount = (unsigned long)bytesPerLine * (unsigned long)resourcePtr->height;
    if (byteCount > (unsigned long)0x7fffffff) {
	return 0;
    }
    if ((resourcePtr->bitmapData != NULL)
	    && (resourcePtr->bitmapBytesPerLine == bytesPerLine)) {
	return 1;
    }
    if (resourcePtr->bitmapData != NULL) {
	ckfree(resourcePtr->bitmapData);
    }
    resourcePtr->bitmapData = (unsigned char *)ckalloc((unsigned int)byteCount);
    memset(resourcePtr->bitmapData, 0, (unsigned int)byteCount);
    resourcePtr->bitmapBytesPerLine = bytesPerLine;
    return 1;
}

int
BrowserBitmapGetPixel(
    X11WasmResource *resourcePtr,
    unsigned int x,
    unsigned int y)
{
    unsigned int bitOffset;

    if ((resourcePtr == NULL) || (resourcePtr->bitmapData == NULL)
	    || (x >= resourcePtr->width) || (y >= resourcePtr->height)) {
	return 0;
    }
    bitOffset = y * (unsigned int)resourcePtr->bitmapBytesPerLine * 8U + x;
    return (resourcePtr->bitmapData[bitOffset >> 3] >> (bitOffset & 7U)) & 1U;
}

void
BrowserBitmapPutPixel(
    X11WasmResource *resourcePtr,
    unsigned int x,
    unsigned int y,
    int bit)
{
    unsigned int bitOffset;
    unsigned char *bytePtr;
    unsigned char mask;

    if ((resourcePtr == NULL) || (resourcePtr->bitmapData == NULL)
	    || (x >= resourcePtr->width) || (y >= resourcePtr->height)) {
	return;
    }
    bitOffset = y * (unsigned int)resourcePtr->bitmapBytesPerLine * 8U + x;
    bytePtr = resourcePtr->bitmapData + (bitOffset >> 3);
    mask = (unsigned char)(1U << (bitOffset & 7U));
    if (bit) {
	*bytePtr |= mask;
    } else {
	*bytePtr &= (unsigned char)~mask;
    }
}

void
BrowserStoreBitmapImage(
    X11WasmResource *resourcePtr,
    XImage *image,
    int srcX,
    int srcY,
    int destX,
    int destY,
    unsigned int width,
    unsigned int height)
{
    unsigned int ix, iy;

    if ((resourcePtr == NULL) || (image == NULL)
	    || (resourcePtr->depth != 1) || (image->bits_per_pixel != 1)
	    || !BrowserEnsureBitmapStorage(resourcePtr)) {
	return;
    }
    for (iy = 0; iy < height; iy++) {
	for (ix = 0; ix < width; ix++) {
	    int targetX = destX + (int)ix;
	    int targetY = destY + (int)iy;

	    if ((targetX < 0) || (targetY < 0)
		    || ((unsigned int)targetX >= resourcePtr->width)
		    || ((unsigned int)targetY >= resourcePtr->height)) {
		continue;
	    }
	    BrowserBitmapPutPixel(resourcePtr, (unsigned int)targetX,
		    (unsigned int)targetY,
		    (int)BrowserImageGetPixel(image, srcX + (int)ix,
			    srcY + (int)iy));
	}
    }
}
