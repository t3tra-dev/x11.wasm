#include "browser/EventInt.h"

Status
XSendEvent(
    Display *display,
    Window window,
    Bool propagate,
    long mask,
    XEvent *event)
{
    BrowserFlushPixmapRequests(display);
    if (event == NULL) {
	return False;
    }
    if (((event->type < KeyPress) || (event->type >= LASTEvent))
	    && (event->type != X11_WASM_BROWSER_WHEEL_EVENT)
            && (event->type != X11_WASM_SHAPE_EVENT_BASE)) {
	if (display == NULL) {
	    display = X11WasmGetDisplay(NULL);
	}
	(void)BrowserReportXError(display, BadValue, (XID)event->type,
		X11_WASM_XREQ_SEND_EVENT, 0);
	return True;
    }
    if (event->type == ClientMessage && event->xclient.format != 8
	    && event->xclient.format != 16 && event->xclient.format != 32) {
	(void)BrowserReportXError(display, BadValue, (XID)event->xclient.format,
		X11_WASM_XREQ_SEND_EVENT, 0);
	return True;
    }
    if (!BrowserValidateBool(&display, propagate, X11_WASM_XREQ_SEND_EVENT)) {
	return True;
    }
    return BrowserSendClientEvent(display, window, propagate, mask, event);
}
