#include "XlibInt.h"

int
XChangeGC(
    Display *display,
    GC gc,
    unsigned long mask,
    XGCValues *values)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (!BrowserGCValueMaskOrError(&display, mask,
	    X11_WASM_XREQ_CHANGE_GC)) {
	return Success;
    }
    if (!BrowserValidateGCValueEnums(&display, mask, values,
	    X11_WASM_XREQ_CHANGE_GC)) {
	return Success;
    }
    if (!BrowserValidateGCValueReferences(&display, mask, values,
	    BrowserGCDepth(gc), BrowserGCScreen(gc), X11_WASM_XREQ_CHANGE_GC)) {
	return Success;
    }
    BrowserApplyGCValues(gc, mask, values);
    return XNoOp(display);
}
