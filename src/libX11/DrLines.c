#include "browser/Drawing.h"

int XDrawLines(Display *d, Drawable dr, GC g, XPoint *p, int n, int m)
{
    int i;
    int x;
    int y;

    if ((p == NULL) || (n <= 1)) {
	return Success;
    }
    X11WasmResource *resource = BrowserDrawableResourceOrError(&d, dr,
            X11_WASM_XREQ_POLY_LINE);
    if (!resource) {
        return Success;
    }
    if (!BrowserValidateCoordMode(&d, m, X11_WASM_XREQ_POLY_LINE)) {
	return Success;
    }
    GC wideGC = g;
    if (!BrowserResolveDrawableGC(&d, resource, dr, &wideGC, X11_WASM_XREQ_POLY_LINE))
        return Success;
    if (BrowserWideLine(wideGC)) {
        if (BrowserDrawWidePath(&d, resource, wideGC, (StrokePoint){p[0].x, p[0].y},
                                    p, n, m, NULL, X11_WASM_XREQ_POLY_LINE))
            return XNoOp(d);
        return Success;
    }
    StrokeDash dash = {0};
    x = p[0].x;
    y = p[0].y;
    for (i = 1; i < n; i++) {
	int nextX = p[i].x;
	int nextY = p[i].y;

	if (m == CoordModePrevious) {
	    nextX += x;
	    nextY += y;
	}
	int last = i == n - 1 && (n == 2 || nextX != p[0].x || nextY != p[0].y);
	if (!BrowserDrawLine(&d, dr, g, x, y, nextX, nextY, last, &dash,
		X11_WASM_XREQ_POLY_LINE)) {
	    return Success;
	}
	x = nextX;
	y = nextY;
    }
    return XNoOp(d);
}
