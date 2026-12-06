#include "XlibInt.h"

int
XCopyGC(
    Display *display,
    GC src,
    unsigned long valuemask,
    GC dest)
{
    if ((src = BrowserGCOrError(&display, src, X11_WASM_XREQ_COPY_GC)) == NULL) {
	return Success;
    }
    if ((dest = BrowserGCOrError(&display, dest, X11_WASM_XREQ_COPY_GC)) == NULL) {
	return Success;
    }
    if (!BrowserGCValueMaskOrError(&display, valuemask,
	    X11_WASM_XREQ_COPY_GC)) {
	return Success;
    }
    if (!BrowserGCDepthsMatchOrError(&display, src, dest,
	    X11_WASM_XREQ_COPY_GC)) {
	return Success;
    }
    BrowserCopyGCComponents(src, dest, valuemask);
    return XNoOp(display);
}
