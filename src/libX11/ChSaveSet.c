#include "XlibInt.h"

static int
BrowserChangeSaveSet(
    Display *display,
    Window window,
    int mode)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserValueOrError(&display, mode,
	    (mode == SetModeInsert) || (mode == SetModeDelete),
	    X11_WASM_XREQ_CHANGE_SAVE_SET)) {
	return Success;
    }
    X11WasmResource *resource = BrowserWindowResourceOrError(&display, window,
            X11_WASM_XREQ_CHANGE_SAVE_SET);
    if (!resource) return Success;
    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client) return Success;
    if (resource->clientSerial == client->id) {
        BrowserReportXError(display, BadMatch, window, X11_WASM_XREQ_CHANGE_SAVE_SET, 0);
        return Success;
    }
    BrowserSaveWindow(client, window, mode == SetModeInsert);
    WireServiceConnections();
    return XNoOp(display);
}

int
XChangeSaveSet(
    Display *display,
    Window window,
    int mode)
{
    return BrowserChangeSaveSet(display, window, mode);
}

int
XAddToSaveSet(
    Display *display,
    Window window)
{
    return BrowserChangeSaveSet(display, window, SetModeInsert);
}

int
XRemoveFromSaveSet(
    Display *display,
    Window window)
{
    return BrowserChangeSaveSet(display, window, SetModeDelete);
}
