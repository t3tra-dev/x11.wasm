#include "browser/EventInt.h"

int
XSetInputFocus(
    Display *display,
    Window focus,
    int revertTo,
    Time time)
{
    Window oldFocusWindow;
    Window newFocus;
    Window newFocusWindow;
    X11WasmResource *resourcePtr = NULL;
    Time effectiveTime;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (!BrowserValueOrError(&display, revertTo,
	    (revertTo == RevertToNone) || (revertTo == RevertToPointerRoot)
	    || (revertTo == RevertToParent),
	    X11_WASM_XREQ_SET_INPUT_FOCUS)) {
	return Success;
    }
    oldFocusWindow = x11wasm_browserDisplay.focusWindow;
    if (focus == None) {
	newFocus = None;
    } else if (focus == PointerRoot) {
	newFocus = PointerRoot;
    } else {
	resourcePtr = BrowserWindowResourceOrError(&display, focus,
		X11_WASM_XREQ_SET_INPUT_FOCUS);
	if (resourcePtr == NULL) {
	    return Success;
	}
	if (!BrowserResourceIsVisible(resourcePtr)) {
	    (void)BrowserBadMatchOrError(&display, (XID)focus,
		    X11_WASM_XREQ_SET_INPUT_FOCUS);
	    return Success;
	}
	newFocus = focus;
    }
    if (!BrowserRequestTimeIsValid(time, x11wasm_browserDisplay.focusTime)) {
	return Success;
    }
    effectiveTime = BrowserRequestEffectiveTime(time);
    x11wasm_browserDisplay.focusRevertTo = revertTo;
    x11wasm_browserDisplay.focusWindow = newFocus;
    BrowserRecordFocusChangeTime(effectiveTime);
    newFocusWindow = BrowserGetFocusWindow();
    (void)X11WasmJsSetInputFocus(newFocusWindow != None,
	    (unsigned int)newFocusWindow);
    if (oldFocusWindow != newFocus) {
	(void)BrowserQueueFocusEventPath(oldFocusWindow, newFocus,
		effectiveTime, x11wasm_browserDisplay.keyboardGrabClient ? NotifyWhileGrabbed : NotifyNormal);
    }
    (void)display;
    return Success;
}
