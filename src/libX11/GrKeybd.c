#include "browser/EventInt.h"
#include "browser/XInputHooks.h"

EMSCRIPTEN_KEEPALIVE int
XGrabKeyboard(
    Display *display,
    Window window,
    Bool ownerEvents,
    int pointerMode,
    int keyboardMode,
    Time time)
{
    X11WasmResource *resourcePtr;
    Window resolvedWindow;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (!BrowserGrabModeIsValid(pointerMode)
	    || !BrowserGrabModeIsValid(keyboardMode)) {
	(void)BrowserReportXError(display, BadValue,
		(XID)(!BrowserGrabModeIsValid(pointerMode)
			? pointerMode : keyboardMode),
		X11_WASM_XREQ_GRAB_KEYBOARD, 0);
	return GrabSuccess;
    }
    if (!BrowserValidateBool(&display, ownerEvents,
	    X11_WASM_XREQ_GRAB_KEYBOARD)) {
	return GrabSuccess;
    }
    resourcePtr = BrowserWindowResourceOrError(&display, window,
	    X11_WASM_XREQ_GRAB_KEYBOARD);
    if (resourcePtr == NULL) {
	return GrabSuccess;
    }
    if (!BrowserRequestTimeIsValid(time, x11wasm_browserDisplay.keyboardGrabTime)) {
	return GrabInvalidTime;
    }
    if (!BrowserResourceIsVisible(resourcePtr)) {
	return GrabNotViewable;
    }
    resolvedWindow = BrowserResolveEventWindow(window);
    if ((x11wasm_browserDisplay.keyboardGrabWindow != None)
	    && BrowserWindowCanReceiveEvents(x11wasm_browserDisplay.keyboardGrabWindow)
	    && x11wasm_browserDisplay.keyboardGrabClient != display) {
	return AlreadyGrabbed;
    }
    if (x11wasm_browserDisplay.pointerGrabClient != NULL
	    && x11wasm_browserDisplay.pointerGrabClient != display
	    && x11wasm_browserDisplay.pointerGrabKeyboardMode == GrabModeSync) {
	return GrabFrozen;
    }
    const BrowserXInputHooks *xi = BrowserXInputExtension();
    int status = xi ? xi->grabStatus(display, BrowserKeyboardDevice) : GrabSuccess;
    if (status != GrabSuccess) return status;
    BrowserHoldInputProcessing();
    BrowserResetGrabStep(BrowserKeyboardDevice);
    Window previous = x11wasm_browserDisplay.keyboardGrabClient
	    ? x11wasm_browserDisplay.keyboardGrabWindow : x11wasm_browserDisplay.focusWindow;
    (void)BrowserQueueFocusEventPath(previous, resolvedWindow, time, NotifyGrab);
    x11wasm_browserDisplay.keyboardGrabClient = display;
    x11wasm_browserDisplay.keyboardGrabWindow = resolvedWindow;
    x11wasm_browserDisplay.keyboardGrabOwnerEvents = ownerEvents ? 1 : 0;
    x11wasm_browserDisplay.keyboardGrabPointerMode = pointerMode;
    x11wasm_browserDisplay.keyboardGrabKeyboardMode = keyboardMode;
    x11wasm_browserDisplay.keyboardGrabTime = BrowserRequestEffectiveTime(time);
    x11wasm_browserDisplay.keyboardGrabPassive = 0;
    if (keyboardMode == GrabModeAsync && x11wasm_browserDisplay.pointerGrabClient == display
            && x11wasm_browserDisplay.pointerGrabKeyboardMode == GrabModeSync) {
        x11wasm_browserDisplay.pointerGrabKeyboardMode = GrabModeAsync;
        BrowserSyncPointerGrabState();
    }
    BrowserSyncKeyboardGrabState();
    if (xi) xi->grabEnded(1);
    BrowserReleaseInputProcessing();
    return GrabSuccess;
}
