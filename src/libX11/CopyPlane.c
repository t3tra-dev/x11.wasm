#include "browser/Drawing.h"

static int
BrowserValidateCopyPlanePlane(
    Display **displayPtr,
    unsigned long plane,
    unsigned int depth,
    unsigned char requestCode)
{
    Display *display;
    unsigned long depthMask = BrowserDepthPlaneMask(depth);

    if ((plane != 0UL) && ((plane & (plane - 1UL)) == 0UL)
	    && ((plane & ~depthMask) == 0UL)) {
	return 1;
    }
    display = (displayPtr != NULL) ? *displayPtr : NULL;
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	if (displayPtr != NULL) {
	    *displayPtr = display;
	}
    }
    (void)BrowserReportXError(display, BadValue, (XID)plane, requestCode, 0);
    return 0;
}

int XCopyPlane(Display *d, Drawable s, Drawable t, GC g, int sx, int sy,
	unsigned int w, unsigned int h, int dx, int dy, unsigned long p)
{
    X11WasmResource *sourcePtr = BrowserDrawableResourceOrError(&d, s,
	    X11_WASM_XREQ_COPY_PLANE);
    X11WasmResource *targetPtr;

    if (sourcePtr == NULL) {
	return Success;
    }
    targetPtr = BrowserDrawableResourceOrError(&d, t,
	    X11_WASM_XREQ_COPY_PLANE);
    if (targetPtr == NULL) {
	return Success;
    }
    if (sourcePtr->screen != targetPtr->screen) {
        (void)BrowserBadMatchOrError(&d, t, X11_WASM_XREQ_COPY_PLANE);
        return Success;
    }
    if (!BrowserResolveDrawableGC(&d, targetPtr, t, &g,
	    X11_WASM_XREQ_COPY_PLANE)) {
	return Success;
    }
    if (!BrowserValidateDrawableDimensions(&d, w, h,
	    X11_WASM_XREQ_COPY_PLANE)) {
	return Success;
    }
    if (!BrowserValidateCopyPlanePlane(&d, p, sourcePtr->depth,
	    X11_WASM_XREQ_COPY_PLANE)) {
	return Success;
    }
    BrowserApplyGCStyle(g);
    BrowserApplyGCClip(g, t);
    if (!BrowserCopyWithInferiors(d, sourcePtr, targetPtr, g, sx, sy, w, h, dx, dy, p)) {

        int sourceIsClipMask = g && ((X11WasmGC *)g)->clipMask == sourcePtr;
        BrowserStorePixmapCopy(d, s, sourcePtr, targetPtr, g, sx, sy, w, h, dx,
                dy, 1, p, sourceIsClipMask);
        (void)X11WasmJsCopyPlane(BrowserJsXId(s), BrowserJsXId(t), sx, sy,
                w, h, dx, dy, (g != NULL) ? g->foreground : 0,
                (g != NULL) ? g->background : 0xffffff, p,
                sourceIsClipMask);
    }
    BrowserMarkResourceDamage(targetPtr, dx, dy, w, h);
    (void)BrowserFinishCopyExposure(d, sourcePtr, targetPtr, t, g, sx, sy,
	    w, h, dx, dy, X11_WASM_XREQ_COPY_PLANE);
    return XNoOp(d);
}
