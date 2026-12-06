#include "XlibInt.h"

int
XFreeGC(
    Display *display,
    GC gc)
{
    gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_FREE_GC);
    if (!gc) return Success;
    if (!BrowserDeleteRegisteredGC(gc)) {
	(void)BrowserReportXError(display, BadGC, (XID)(uintptr_t)gc,
		X11_WASM_XREQ_FREE_GC, 0);
	return Success;
    }
    return XNoOp(display);
}
