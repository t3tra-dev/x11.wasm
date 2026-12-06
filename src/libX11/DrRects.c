#include "browser/Drawing.h"

int XDrawRectangles(Display *d, Drawable dr, GC g, XRectangle *r, int n)
{
    int i;

    if ((r == NULL) || (n <= 0)) {
	return Success;
    }
    if (BrowserDrawableResourceOrError(&d, dr,
	    X11_WASM_XREQ_POLY_RECTANGLE) == NULL) {
	return Success;
    }
    if (!BrowserOptionalGCOrError(&d, g, X11_WASM_XREQ_POLY_RECTANGLE)) {
	return Success;
    }
    for (i = 0; i < n; i++) {
	if (!BrowserDrawRectangle(&d, dr, g, r[i].x, r[i].y, r[i].width,
		r[i].height, X11_WASM_XREQ_POLY_RECTANGLE)) {
	    return Success;
	}
    }
    return XNoOp(d);
}
