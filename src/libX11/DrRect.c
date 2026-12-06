#include "browser/Drawing.h"

int XDrawRectangle(Display *d, Drawable dr, GC g, int x, int y,
	unsigned int w, unsigned int h)
{
    if (!BrowserDrawRectangle(&d, dr, g, x, y, w, h,
	    X11_WASM_XREQ_POLY_RECTANGLE)) {
	return Success;
    }
    return XNoOp(d);
}
