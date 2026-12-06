#include "XlibInt.h"

int
XSetBackground(
    Display *display,
    GC gc,
    unsigned long background)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) != NULL) {
	gc->background = background;
	return XNoOp(display);
    }
    return Success;
}
