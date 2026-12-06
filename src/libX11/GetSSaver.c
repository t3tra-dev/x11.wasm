#include "XlibInt.h"

int
XGetScreenSaver(
    Display *display,
    int *timeoutReturn,
    int *intervalReturn,
    int *preferBlankingReturn,
    int *allowExposuresReturn)
{
    BrowserFlushPixmapRequests(display);
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    if (timeoutReturn != NULL) {
	*timeoutReturn = x11wasm_browserDisplay.screenSaverTimeout;
    }
    if (intervalReturn != NULL) {
	*intervalReturn = x11wasm_browserDisplay.screenSaverInterval;
    }
    if (preferBlankingReturn != NULL) {
	*preferBlankingReturn = x11wasm_browserDisplay.screenSaverPreferBlanking;
    }
    if (allowExposuresReturn != NULL) {
	*allowExposuresReturn = x11wasm_browserDisplay.screenSaverAllowExposures;
    }
    return XNoOp(display);
}
