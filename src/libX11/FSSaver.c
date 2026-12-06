#include "browser/EventInt.h"

int XForceScreenSaver(Display *display, int mode)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    if ((mode != ScreenSaverReset) && (mode != ScreenSaverActive)) {
	(void)BrowserValueOrError(&display, mode, 0,
		X11_WASM_XREQ_FORCE_SCREEN_SAVER);
	return Success;
    }
    if (BrowserClientForDisplay(display) != NULL) {
	BrowserForceScreenSaverMode(mode);
    }
    return XNoOp(display);
}

int XActivateScreenSaver(Display *display)
{ return XForceScreenSaver(display, ScreenSaverActive); }

int XResetScreenSaver(Display *display)
{ return XForceScreenSaver(display, ScreenSaverReset); }
