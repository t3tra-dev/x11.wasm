#include "XlibInt.h"

int
XSetPlaneMask(
    Display *display,
    GC gc,
    unsigned long planeMask)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) != NULL) {
	gc->plane_mask = planeMask;
	return XNoOp(display);
    }
    return Success;
}
