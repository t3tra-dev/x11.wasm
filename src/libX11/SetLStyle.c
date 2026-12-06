#include "XlibInt.h"

int
XSetLineAttributes(
    Display *display,
    GC gc,
    unsigned int lineWidth,
    int lineStyle,
    int capStyle,
    int joinStyle)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (BrowserValidateCard16(&display, (long)lineWidth, 1,
	    X11_WASM_XREQ_CHANGE_GC)
	    && BrowserValidateGCLineStyle(&display, lineStyle,
		    X11_WASM_XREQ_CHANGE_GC)
	    && BrowserValidateGCCapStyle(&display, capStyle,
		    X11_WASM_XREQ_CHANGE_GC)
	    && BrowserValidateGCJoinStyle(&display, joinStyle,
		    X11_WASM_XREQ_CHANGE_GC)) {
	gc->line_width = (int)lineWidth;
	gc->line_style = lineStyle;
	gc->cap_style = capStyle;
	gc->join_style = joinStyle;
	return XNoOp(display);
    }
    return Success;
}
