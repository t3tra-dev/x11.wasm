#include "XlibInt.h"

int
XSetFont(
    Display *display,
    GC gc,
    Font font)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (BrowserFontResourceOrError(&display, font,
	    X11_WASM_XREQ_CHANGE_GC) == NULL) {
	return Success;
    }
    BrowserApplyGCValues(gc, GCFont, &(XGCValues){ .font = font });
    return XNoOp(display);
}
