#include "browser/Drawing.h"

int XDrawLine(Display *d, Drawable dr, GC g, int x1, int y1, int x2, int y2)
{
    if (!BrowserDrawLine(&d, dr, g, x1, y1, x2, y2, True, NULL,
	    X11_WASM_XREQ_POLY_LINE)) {
	return Success;
    }
    return XNoOp(d);
}
