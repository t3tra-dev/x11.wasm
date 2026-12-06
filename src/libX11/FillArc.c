#include "browser/Drawing.h"

int XFillArc(Display *d, Drawable dr, GC g, int x, int y, unsigned int w,
	unsigned int h, int a1, int a2)
{
    if (!BrowserFillArc(&d, dr, g, x, y, w, h, a1, a2,
	    X11_WASM_XREQ_POLY_FILL_ARC)) {
	return Success;
    }
    return XNoOp(d);
}
