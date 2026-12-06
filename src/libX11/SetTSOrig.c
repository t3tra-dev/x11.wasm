#include "XlibInt.h"

int XSetTSOrigin(Display *display, GC gc, int x, int y)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) != NULL) {
	gc->ts_x_origin = x;
	gc->ts_y_origin = y;
	return XNoOp(display);
    }
    return Success;
}
