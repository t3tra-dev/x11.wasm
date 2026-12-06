#include "XlibInt.h"

int
XGetPointerControl(
    Display *display,
    int *accelNumeratorReturn,
    int *accelDenominatorReturn,
    int *thresholdReturn)
{
    BrowserFlushPixmapRequests(display);
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (BrowserClientForDisplay(display) != NULL) {
	if (accelNumeratorReturn != NULL) {
	    *accelNumeratorReturn = x11wasm_browserDisplay.pointerAccelNumerator;
	}
	if (accelDenominatorReturn != NULL) {
	    *accelDenominatorReturn = x11wasm_browserDisplay.pointerAccelDenominator;
	}
	if (thresholdReturn != NULL) {
	    *thresholdReturn = x11wasm_browserDisplay.pointerThreshold;
	}
    } else {
	if (accelNumeratorReturn != NULL) {
	    *accelNumeratorReturn = 0;
	}
	if (accelDenominatorReturn != NULL) {
	    *accelDenominatorReturn = 0;
	}
	if (thresholdReturn != NULL) {
	    *thresholdReturn = 0;
	}
    }
    return XNoOp(display);
}
