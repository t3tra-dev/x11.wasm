#include "XlibInt.h"
#include "browser/DrawableImage.h"

XImage *
XGetImage(
    Display *display,
    Drawable drawable,
    int x,
    int y,
    unsigned int width,
    unsigned int height,
    unsigned long planeMask,
    int format)
{
    X11WasmResource *resourcePtr;

    resourcePtr = BrowserDrawableResourceOrError(&display, drawable,
	    X11_WASM_XREQ_GET_IMAGE);
    if (resourcePtr == NULL) {
	return NULL;
    }
    if (!BrowserValueOrError(&display, format,
	    (format == XYPixmap) || (format == ZPixmap),
	    X11_WASM_XREQ_GET_IMAGE)) {
	return NULL;
    }
    if (!BrowserValidateCard16(&display, (long)width, 1,
	    X11_WASM_XREQ_GET_IMAGE)
	    || !BrowserValidateCard16(&display, (long)height, 1,
		    X11_WASM_XREQ_GET_IMAGE)) {
	return NULL;
    }
    if (!BrowserGetImageDrawableMatches(&display, resourcePtr, drawable,
	    x, y, width, height)) {
	return NULL;
    }
    return BrowserReadDrawableImage(display, resourcePtr, x, y, width, height, planeMask, format);
}

XImage *
XGetSubImage(
    Display *display,
    Drawable drawable,
    int x,
    int y,
    unsigned int width,
    unsigned int height,
    unsigned long planeMask,
    int format,
    XImage *destImage,
    int destX,
    int destY)
{
    X11WasmResource *resourcePtr;
    XImage *sourceImage;
    unsigned int ix, iy;

    resourcePtr = BrowserDrawableResourceOrError(&display, drawable,
	    X11_WASM_XREQ_GET_IMAGE);
    if (resourcePtr == NULL) {
	return NULL;
    }
    if (destImage && (unsigned int)destImage->depth != resourcePtr->depth) {
	(void)BrowserBadMatchOrError(&display, (XID)drawable,
		X11_WASM_XREQ_GET_IMAGE);
	return NULL;
    }
    sourceImage = XGetImage(display, drawable, x, y, width, height, planeMask,
	    format);
    if (sourceImage == NULL) {
	return NULL;
    }
    if (!destImage) {
        XDestroyImage(sourceImage);
        return NULL;
    }
    for (iy = 0; iy < height; iy++) {
	for (ix = 0; ix < width; ix++) {
	    (void)BrowserImagePutPixel(destImage, destX + (int)ix,
		    destY + (int)iy, BrowserImageGetPixel(sourceImage,
			    (int)ix, (int)iy));
	}
    }
    (void)XDestroyImage(sourceImage);
    return destImage;
}
