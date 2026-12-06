#include "XlibInt.h"

int XSetClipOrigin(Display *display, GC gc, int x, int y)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) != NULL) {
	gc->clip_x_origin = x;
	gc->clip_y_origin = y;
	return XNoOp(display);
    }
    return Success;
}
