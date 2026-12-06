#include "XlibInt.h"

int
XChangePointerControl(
    Display *display,
    Bool doAccel,
    Bool doThreshold,
    int accelNumerator,
    int accelDenominator,
    int threshold)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserValidateBool(&display, doAccel,
	    X11_WASM_XREQ_CHANGE_POINTER_CONTROL)
	    || !BrowserValidateBool(&display, doThreshold,
		    X11_WASM_XREQ_CHANGE_POINTER_CONTROL)) {
	return Success;
    }
    if (doAccel
	    && (!BrowserValueOrError(&display, accelNumerator,
		    accelNumerator >= -1,
		    X11_WASM_XREQ_CHANGE_POINTER_CONTROL)
	    || !BrowserValueOrError(&display, accelDenominator,
		    (accelDenominator >= -1) && (accelDenominator != 0),
		    X11_WASM_XREQ_CHANGE_POINTER_CONTROL))) {
	return Success;
    }
    if (doThreshold
	    && !BrowserValueOrError(&display, threshold, threshold >= -1,
		    X11_WASM_XREQ_CHANGE_POINTER_CONTROL)) {
	return Success;
    }
    if (BrowserClientForDisplay(display) != NULL) {
	if (doAccel) {
	    if ((accelNumerator == -1) || (accelDenominator == -1)) {
		x11wasm_browserDisplay.pointerAccelNumerator = 1;
		x11wasm_browserDisplay.pointerAccelDenominator = 1;
	    } else {
		x11wasm_browserDisplay.pointerAccelNumerator = accelNumerator;
		x11wasm_browserDisplay.pointerAccelDenominator = accelDenominator;
	    }
	}
	if (doThreshold) {
	    x11wasm_browserDisplay.pointerThreshold =
		    (threshold == -1) ? 0 : threshold;
	}
    }
    return XNoOp(display);
}
