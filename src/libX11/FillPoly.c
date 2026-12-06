#include "browser/Drawing.h"

int XFillPolygon(Display *d, Drawable dr, GC g, XPoint *p, int n, int shape,
	int mode)
{
    if (!BrowserFillPolygon(&d, dr, g, p, n, shape, mode,
	    X11_WASM_XREQ_FILL_POLY)) {
	return Success;
    }
    return XNoOp(d);
}
