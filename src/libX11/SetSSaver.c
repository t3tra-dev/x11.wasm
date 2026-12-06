#include "XlibInt.h"

int
XSetScreenSaver(
    Display *display,
    int timeout,
    int interval,
    int preferBlanking,
    int allowExposures)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    if (!BrowserValueOrError(&display, timeout, timeout >= -1,
	    X11_WASM_XREQ_SET_SCREEN_SAVER)
	    || !BrowserValueOrError(&display, interval, interval >= -1,
		    X11_WASM_XREQ_SET_SCREEN_SAVER)
	    || !BrowserValidateScreenSaverPreferBlanking(&display,
		    preferBlanking, X11_WASM_XREQ_SET_SCREEN_SAVER)
	    || !BrowserValidateScreenSaverAllowExposures(&display,
		    allowExposures, X11_WASM_XREQ_SET_SCREEN_SAVER)) {
	return Success;
    }
    if (BrowserClientForDisplay(display) != NULL) {
	timeout = (timeout == -1) ? X11_WASM_DEFAULT_SCREEN_SAVER_TIMEOUT
		: timeout;
	interval = (interval == -1) ? X11_WASM_DEFAULT_SCREEN_SAVER_INTERVAL
		: interval;
	x11wasm_browserDisplay.screenSaverTimeout = timeout;
	x11wasm_browserDisplay.screenSaverInterval = interval;
	x11wasm_browserDisplay.screenSaverPreferBlanking = preferBlanking;
	x11wasm_browserDisplay.screenSaverAllowExposures = allowExposures;
	(void)X11WasmJsSetScreenSaverSettings(timeout, interval,
		preferBlanking, allowExposures);
    }
    return XNoOp(display);
}
