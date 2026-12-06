#include "XlibInt.h"

int
XSetForeground(
    Display *display,
    GC gc,
    unsigned long foreground)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) != NULL) {
	gc->foreground = foreground;
	return XNoOp(display);
    }
    return Success;
}
