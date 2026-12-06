#include "browser/Drawing.h"

int
BrowserFillRectangle(
    Display **displayPtr,
    Drawable drawable,
    GC gc,
    int x,
    int y,
    unsigned int width,
    unsigned int height,
    unsigned char requestCode)
{
    X11WasmResource *resourcePtr = BrowserDrawableResourceOrError(displayPtr,
	    drawable, requestCode);

    if (resourcePtr == NULL) {
	return 0;
    }
    if (!BrowserResolveDrawableGC(displayPtr, resourcePtr, drawable,
	    &gc, requestCode)) {
	return 0;
    }
    if (!BrowserValidateDrawableDimensions(displayPtr, width, height,
	    requestCode)) {
	return 0;
    }
    BrowserApplyGCStyle(gc);
    BrowserApplyGCClip(gc, drawable);
    BrowserPaintFilledRectangle(resourcePtr, gc, BrowserGCPixel(gc), x, y, width, height);
    BrowserMarkResourceDamage(resourcePtr, x, y, width, height);
    return 1;
}
