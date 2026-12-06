#include "browser/Drawing.h"

int XDrawPoints(Display *d, Drawable dr, GC g, XPoint *p, int n, int m)
{
    int i;
    int x = 0;
    int y = 0;

    if ((p == NULL) || (n <= 0)) {
	return Success;
    }
    if (BrowserDrawableResourceOrError(&d, dr,
	    X11_WASM_XREQ_POLY_POINT) == NULL) {
	return Success;
    }
    if (!BrowserValidateCoordMode(&d, m, X11_WASM_XREQ_POLY_POINT)) {
	return Success;
    }
    if (!BrowserOptionalGCOrError(&d, g, X11_WASM_XREQ_POLY_POINT)) {
	return Success;
    }
    for (i = 0; i < n; i++) {
	if ((m == CoordModePrevious) && (i > 0)) {
	    x += p[i].x;
	    y += p[i].y;
	} else {
	    x = p[i].x;
	    y = p[i].y;
	}
	if (!BrowserDrawPoint(&d, dr, g, x, y,
		X11_WASM_XREQ_POLY_POINT)) {
	    return Success;
	}
    }
    return XNoOp(d);
}
