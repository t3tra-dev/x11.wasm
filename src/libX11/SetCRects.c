#include "XlibInt.h"

int
XSetClipRectangles(
    Display *display,
    GC gc,
    int clipXOrigin,
    int clipYOrigin,
    XRectangle rectangles[],
    int n,
    int ordering)
{
    if ((gc = BrowserGCOrError(&display, gc,
	    X11_WASM_XREQ_SET_CLIP_RECTANGLES)) == NULL) {
	return Success;
    }
    if (!BrowserValidateGCClipRectangles(&display, rectangles, n, ordering,
	    X11_WASM_XREQ_SET_CLIP_RECTANGLES)) {
	return Success;
    }
    gc->clip_x_origin = clipXOrigin;
    gc->clip_y_origin = clipYOrigin;
    BrowserReplaceGCReference(&((X11WasmGC *)gc)->clipMask, NULL);
    gc->clip_mask = None;
    BrowserSetGCClipRects(gc, 1, rectangles, n);
    return XNoOp(display);
}
