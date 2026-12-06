#include "XlibInt.h"

int
XSetDashes(
    Display *display,
    GC gc,
    int dashOffset,
    _Xconst char *dashList,
    int n)
{
    if (((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_SET_DASHES)) != NULL)
	    && BrowserValidateCard16(&display, (long)dashOffset, 1,
		    X11_WASM_XREQ_SET_DASHES)
	    && BrowserValidateGCDashList(&display, dashList, n,
		    X11_WASM_XREQ_SET_DASHES)) {
	gc->dash_offset = dashOffset;
	gc->dashes = dashList[0];
	BrowserSetGCDashes(gc, dashList, n);
	return XNoOp(display);
    }
    return Success;
}
