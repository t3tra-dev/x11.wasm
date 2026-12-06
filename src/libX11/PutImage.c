#include "XlibInt.h"
#include "browser/DrawableImage.h"

int
XPutImage(
    Display *display,
    Drawable drawable,
    GC gc,
    XImage *image,
    int srcX,
    int srcY,
    int destX,
    int destY,
    unsigned int width,
    unsigned int height)
{
    X11WasmResource *resourcePtr = BrowserDrawableResourceOrError(&display,
	    drawable, X11_WASM_XREQ_PUT_IMAGE);
    XImage *putImage = image;

    if (resourcePtr == NULL) {
	return Success;
    }
    if (!BrowserResolveDrawableGC(&display, resourcePtr, drawable,
	    &gc, X11_WASM_XREQ_PUT_IMAGE)) {
	return Success;
    }
    if (!BrowserValidateCard16(&display, (long)width, 1,
	    X11_WASM_XREQ_PUT_IMAGE)
	    || !BrowserValidateCard16(&display, (long)height, 1,
		    X11_WASM_XREQ_PUT_IMAGE)) {
	return Success;
    }
    if ((image != NULL) && !BrowserValueOrError(&display, image->format,
	    BrowserImageFormatIsValid(image->format),
	    X11_WASM_XREQ_PUT_IMAGE)) {
	return Success;
    }
    if (!BrowserPutImageDrawableMatches(&display, resourcePtr, drawable,
	    image)) {
	return Success;
    }
    BrowserApplyGCStyle(gc);
    BrowserApplyGCClip(gc, drawable);
    putImage = BrowserConvertImageForPut(resourcePtr, gc, image,
	    srcX, srcY, width, height);
    if (putImage == NULL) {
	return Success;
    }
    if (putImage != image)
        srcX = srcY = 0;
    if (gc && gc->subwindow_mode == IncludeInferiors && resourcePtr->firstChildPtr) {
        BrowserImageTransfer transfer = { putImage, gc, srcX, srcY, destX, destY };
        XRectangle region;
        if (BrowserCopyTargetRectangle(resourcePtr, width, height, destX, destY, &region))
            BrowserPutVisibleImage(resourcePtr, &transfer, &region);
    } else {
        (void)X11WasmJsPutImage(BrowserJsXId(drawable), putImage->data,
                BrowserImageDataLength(putImage), srcX, srcY, destX, destY, width, height,
                putImage->bytes_per_line, putImage->bits_per_pixel);
        BrowserStorePixmapImage(resourcePtr, gc, putImage, srcX, srcY, destX, destY, width, height);
    }
    if ((putImage != NULL) && (putImage != image)) {
	(void)XDestroyImage(putImage);
    }
    BrowserMarkResourceDamage(resourcePtr, destX, destY, width, height);
    return Success;
}
