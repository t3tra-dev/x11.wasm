#include "XlibInt.h"

int
XSetState(
    Display *display,
    GC gc,
    unsigned long foreground,
    unsigned long background,
    int function,
    unsigned long planeMask)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (BrowserValidateGCFunction(&display, function,
	    X11_WASM_XREQ_CHANGE_GC)) {
	gc->foreground = foreground;
	gc->background = background;
	gc->function = function;
	gc->plane_mask = planeMask;
	return XNoOp(display);
    }
    return Success;
}
