#include "XlibInt.h"

int
XSetAccessControl(
    Display *display,
    int mode)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    if (!BrowserValueOrError(&display, mode,
	    (mode == EnableAccess) || (mode == DisableAccess),
	    X11_WASM_XREQ_SET_ACCESS_CONTROL)) {
	return Success;
    }
    if (BrowserClientForDisplay(display) != NULL) {
	x11wasm_browserDisplay.hostAccessEnabled = (mode == EnableAccess);
	BrowserSyncHostAccessControl();
    }
    return XNoOp(display);
}

int
XEnableAccessControl(
    Display *display)
{
    return XSetAccessControl(display, EnableAccess);
}

int
XDisableAccessControl(
    Display *display)
{
    return XSetAccessControl(display, DisableAccess);
}
