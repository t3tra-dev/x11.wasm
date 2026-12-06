#include "XlibInt.h"

int
XSetFunction(
    Display *display,
    GC gc,
    int function)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (BrowserValidateGCFunction(&display, function,
	    X11_WASM_XREQ_CHANGE_GC)) {
	gc->function = function;
	return XNoOp(display);
    }
    return Success;
}
