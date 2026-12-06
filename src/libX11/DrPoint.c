#include "browser/Drawing.h"

int XDrawPoint(Display *d, Drawable dr, GC g, int x, int y)
{
    if (!BrowserDrawPoint(&d, dr, g, x, y, X11_WASM_XREQ_POLY_POINT)) {
	return Success;
    }
    return XNoOp(d);
}
