#include "browser/Drawing.h"

int XDrawSegments(Display *d, Drawable dr, GC g, XSegment *s, int n)
{
    int i;

    if ((s == NULL) || (n <= 0)) {
	return Success;
    }
    if (BrowserDrawableResourceOrError(&d, dr,
	    X11_WASM_XREQ_POLY_SEGMENT) == NULL) {
	return Success;
    }
    if (!BrowserOptionalGCOrError(&d, g, X11_WASM_XREQ_POLY_SEGMENT)) {
	return Success;
    }
    for (i = 0; i < n; i++) {
	if (!BrowserDrawLine(&d, dr, g, s[i].x1, s[i].y1, s[i].x2,
		s[i].y2, True, NULL, X11_WASM_XREQ_POLY_SEGMENT)) {
	    return Success;
	}
    }
    return XNoOp(d);
}
