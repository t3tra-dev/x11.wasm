#include "browser/Drawing.h"

int XFillArcs(Display *d, Drawable dr, GC g, XArc *a, int n)
{
    int i;

    if ((a == NULL) || (n <= 0)) {
	return Success;
    }
    if (BrowserDrawableResourceOrError(&d, dr,
	    X11_WASM_XREQ_POLY_FILL_ARC) == NULL) {
	return Success;
    }
    if (!BrowserOptionalGCOrError(&d, g, X11_WASM_XREQ_POLY_FILL_ARC)) {
	return Success;
    }
    for (i = 0; i < n; i++) {
	if (!BrowserFillArc(&d, dr, g, a[i].x, a[i].y, a[i].width,
		a[i].height, a[i].angle1, a[i].angle2,
		X11_WASM_XREQ_POLY_FILL_ARC)) {
	    return Success;
	}
    }
    return XNoOp(d);
}
