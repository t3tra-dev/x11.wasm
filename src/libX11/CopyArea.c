#include "browser/Drawing.h"

int XCopyArea(Display *d, Drawable s, Drawable t, GC g, int sx, int sy,
	unsigned int w, unsigned int h, int dx, int dy)
{
    X11WasmResource *sourcePtr = BrowserDrawableResourceOrError(&d, s,
	    X11_WASM_XREQ_COPY_AREA);
    X11WasmResource *targetPtr;

    if (sourcePtr == NULL) {
	return Success;
    }
    targetPtr = BrowserDrawableResourceOrError(&d, t,
	    X11_WASM_XREQ_COPY_AREA);
    if (targetPtr == NULL) {
	return Success;
    }
    if (sourcePtr->screen != targetPtr->screen || sourcePtr->depth != targetPtr->depth) {
        (void)BrowserBadMatchOrError(&d, t, X11_WASM_XREQ_COPY_AREA);
        return Success;
    }
    if (!BrowserResolveDrawableGC(&d, targetPtr, t, &g,
	    X11_WASM_XREQ_COPY_AREA)) {
	return Success;
    }
    if (!BrowserValidateDrawableDimensions(&d, w, h,
	    X11_WASM_XREQ_COPY_AREA)) {
	return Success;
    }
    BrowserApplyGCStyle(g);
    BrowserApplyGCClip(g, t);
    if (!BrowserCopyWithInferiors(d, sourcePtr, targetPtr, g, sx, sy, w, h, dx, dy, 0)) {
        BrowserStorePixmapCopy(d, s, sourcePtr, targetPtr, g, sx, sy, w, h, dx,
                dy, 0, AllPlanes, 0);
        (void)X11WasmJsCopyArea(BrowserJsXId(s), BrowserJsXId(t), sx, sy, w, h,
                dx, dy);
    }
    BrowserMarkResourceDamage(targetPtr, dx, dy, w, h);
    (void)BrowserFinishCopyExposure(d, sourcePtr, targetPtr, t, g, sx, sy,
	    w, h, dx, dy, X11_WASM_XREQ_COPY_AREA);
    return XNoOp(d);
}
