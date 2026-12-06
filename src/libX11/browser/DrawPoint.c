#include "browser/Drawing.h"

int
BrowserDrawPoint(
    Display **displayPtr,
    Drawable drawable,
    GC gc,
    int x,
    int y,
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
    int targetX = x, targetY = y;
    if (gc && gc->subwindow_mode == IncludeInferiors && resourcePtr->firstChildPtr) {
        resourcePtr = BrowserPointDrawable(resourcePtr, &targetX, &targetY);
        if (!resourcePtr)
            return 1;
    }
    /* PolyPoint uses the foreground pixel regardless of the GC fill style. */
    (void)X11WasmJsSetDrawStyle(gc ? gc->function : GXcopy, 1, LineSolid,
            CapButt, JoinMiter, 0, 4, NULL, 0, FillSolid, None, None, 0, 0,
            0, 14, "sans-serif", gc ? gc->plane_mask : AllPlanes);
    BrowserApplyGCClipAt(gc, resourcePtr->id, targetX - x, targetY - y);
    (void)X11WasmJsDrawRectangle(BrowserJsXId(resourcePtr->id), BrowserGCPixel(gc),
            targetX, targetY, 1, 1, 1);
    BrowserMarkResourceDamage(resourcePtr, targetX, targetY, 1, 1);
    return 1;
}
