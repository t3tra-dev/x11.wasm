#include "XlibInt.h"

int
XSetGraphicsExposures(
    Display *display,
    GC gc,
    Bool graphicsExposures)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (BrowserValidateGCBool(&display, graphicsExposures,
	    X11_WASM_XREQ_CHANGE_GC)) {
	gc->graphics_exposures = graphicsExposures;
	return XNoOp(display);
    }
    return Success;
}

int
XSetSubwindowMode(
    Display *display,
    GC gc,
    int subwindowMode)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (BrowserValidateGCSubwindowMode(&display, subwindowMode,
	    X11_WASM_XREQ_CHANGE_GC)) {
	gc->subwindow_mode = subwindowMode;
	return XNoOp(display);
    }
    return Success;
}

int
XSetFillStyle(
    Display *display,
    GC gc,
    int fillStyle)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (BrowserValidateGCFillStyle(&display, fillStyle,
	    X11_WASM_XREQ_CHANGE_GC)) {
	gc->fill_style = fillStyle;
	return XNoOp(display);
    }
    return Success;
}

int
XSetFillRule(
    Display *display,
    GC gc,
    int fillRule)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (BrowserValidateGCFillRule(&display, fillRule,
	    X11_WASM_XREQ_CHANGE_GC)) {
	gc->fill_rule = fillRule;
	return XNoOp(display);
    }
    return Success;
}

int
XSetArcMode(
    Display *display,
    GC gc,
    int arcMode)
{
    if ((gc = BrowserGCOrError(&display, gc, X11_WASM_XREQ_CHANGE_GC)) == NULL) {
	return Success;
    }
    if (BrowserValidateGCArcMode(&display, arcMode,
	    X11_WASM_XREQ_CHANGE_GC)) {
	gc->arc_mode = arcMode;
	return XNoOp(display);
    }
    return Success;
}
