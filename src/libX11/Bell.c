#include "XlibInt.h"

int
BrowserEffectiveBellPercent(
    int basePercent,
    int percent)
{
    if (percent < 0) {
	return basePercent + ((basePercent * percent) / 100);
    }
    return basePercent - (basePercent * percent) / 100 + percent;
}

int
XBell(
    Display *display,
    int percent)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserValueOrError(&display, percent,
	    (percent >= -100) && (percent <= 100), X11_WASM_XREQ_BELL)) {
	return Success;
    }
    if (BrowserClientForDisplay(display) != NULL) {
	return X11WasmJsBell(BrowserEffectiveBellPercent(
		x11wasm_browserDisplay.bellPercent, percent),
		(int)x11wasm_browserDisplay.bellPitch, (int)x11wasm_browserDisplay.bellDuration);
    }
    return Success;
}
