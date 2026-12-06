#include "XlibInt.h"

int XChangeWindowAttributes(Display *display, Window window, unsigned long mask, XSetWindowAttributes *atts)
{
    X11WasmResource *r = BrowserWindowResourceOrError(&display, window,
	    X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES);
    Colormap oldColormap = None, colormap = None;

    if (r == NULL) {
	return Success;
    }
    if (!BrowserValidateInputOnlyChangeWindowAttributes(&display, r, mask,
	    X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES)) {
	return Success;
    }
    if (!BrowserValidateWindowAttributeValues(&display, r->depth, r->screen, mask, atts,
	    X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES) || atts == NULL) {
	return Success;
    }
    if (!BrowserCheckParentPixmapDepth(&display, BrowserWindowParentResource(r), r->depth,
            mask, atts, X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES)) return Success;
    if ((mask & CWColormap) && atts) {
	oldColormap = r->atts.colormap;
	if (!BrowserResolveWindowColormap(&display, BrowserWindowParentResource(r),
		r->visual, atts->colormap, &colormap, X11_WASM_XREQ_CHANGE_WINDOW_ATTRIBUTES)) {
	    return Success;
	}
    }
    if ((mask & CWEventMask) && !BrowserSelectMask(display, r, atts->event_mask)) {
        return Success;
    }
    BrowserApplyWindowAttributes(r, mask, atts);
    if (mask & (CWEventMask | CWDontPropagate)) {
	BrowserSyncWindowEventMask(r);
    }
    if (mask & CWColormap) {
	r->atts.colormap = colormap;
	BrowserSyncWindowColormap(r);
	BrowserNotifyWindowColormap(r, oldColormap);
    }
    if (mask & (CWBitGravity | CWWinGravity | CWBackingStore
	    | CWBackingPlanes | CWBackingPixel | CWOverrideRedirect
	    | CWSaveUnder)) {
	BrowserSyncWindowAttributes(r);
    }
    BrowserSyncWindowStyle(r);
    if (mask & CWBackingStore) BrowserUpdateWindowBacking(r);
    if (mask & (CWBackPixmap | CWBackPixel | CWBorderPixmap | CWBorderPixel
	    | CWCursor)) {
	BrowserSyncInheritedChildStyles(r);
    }
    return Success;
}
