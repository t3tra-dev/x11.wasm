#include "browser/EventInt.h"
#include "browser/XInputHooks.h"

EMSCRIPTEN_KEEPALIVE int
XGrabPointer(
    Display *display,
    Window grabWindow,
    Bool ownerEvents,
    unsigned int eventMask,
    int pointerMode,
    int keyboardMode,
    Window confineTo,
    Cursor cursor,
    Time time)
{
    X11WasmResource *grabPtr;
    X11WasmResource *confinePtr = NULL;
    Window resolvedGrabWindow;

    /* Xlib sends this argument in a CARD16 request field. */
    eventMask = (uint16_t)eventMask;
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (!BrowserGrabModeIsValid(pointerMode)
	    || !BrowserGrabModeIsValid(keyboardMode)) {
	(void)BrowserReportXError(display, BadValue,
		(XID)(!BrowserGrabModeIsValid(pointerMode)
			? pointerMode : keyboardMode),
		X11_WASM_XREQ_GRAB_POINTER, 0);
	return GrabSuccess;
    }
    if (!BrowserValidateBool(&display, ownerEvents,
	    X11_WASM_XREQ_GRAB_POINTER)) {
	return GrabSuccess;
    }
    if (!BrowserPointerGrabEventMaskIsValid(eventMask)) {
	(void)BrowserReportXError(display, BadValue, (XID)eventMask,
		X11_WASM_XREQ_GRAB_POINTER, 0);
	return GrabSuccess;
    }
    grabPtr = BrowserWindowResourceOrError(&display, grabWindow,
	    X11_WASM_XREQ_GRAB_POINTER);
    if (grabPtr == NULL) {
	return GrabSuccess;
    }
    if (confineTo != None) {
	confinePtr = BrowserWindowResourceOrError(&display, confineTo,
		X11_WASM_XREQ_GRAB_POINTER);
	if (confinePtr == NULL) {
	    return GrabSuccess;
	}
    }
    if ((cursor != None) && (BrowserCursorResourceOrError(&display, cursor,
	    X11_WASM_XREQ_GRAB_POINTER) == NULL)) {
	return GrabSuccess;
    }
    if (!BrowserRequestTimeIsValid(time, x11wasm_browserDisplay.pointerGrabTime)) {
	return GrabInvalidTime;
    }
    BrowserVisibilityRect bounds;
    if (!BrowserResourceIsVisible(grabPtr)
	    || (confinePtr && (!BrowserResourceIsVisible(confinePtr)
		    || !BrowserVisibilityVisibleRect(confinePtr, &bounds, False)))) {
	return GrabNotViewable;
    }
    resolvedGrabWindow = BrowserResolveEventWindow(grabWindow);
    if ((x11wasm_browserDisplay.pointerGrabWindow != None)
	    && BrowserWindowCanReceiveEvents(x11wasm_browserDisplay.pointerGrabWindow)
	    && x11wasm_browserDisplay.pointerGrabClient != display) {
	return AlreadyGrabbed;
    }
    if (x11wasm_browserDisplay.keyboardGrabClient != NULL
	    && x11wasm_browserDisplay.keyboardGrabClient != display
	    && x11wasm_browserDisplay.keyboardGrabPointerMode == GrabModeSync) {
	return GrabFrozen;
    }
    const BrowserXInputHooks *xi = BrowserXInputExtension();
    int status = xi ? xi->grabStatus(display, BrowserPointerDevice) : GrabSuccess;
    if (status != GrabSuccess) return status;
    BrowserHoldInputProcessing();
    BrowserResetGrabStep(BrowserPointerDevice);
    BrowserEnterPointerGrab(resolvedGrabWindow, confineTo, time);
    x11wasm_browserDisplay.pointerGrabClient = display;
    x11wasm_browserDisplay.pointerGrabWindow = resolvedGrabWindow;
    x11wasm_browserDisplay.pointerGrabOwnerEvents = ownerEvents ? 1 : 0;
    x11wasm_browserDisplay.pointerGrabEventMask = eventMask;
    BrowserSetPointerGrabCursor(cursor);
    x11wasm_browserDisplay.pointerGrabPointerMode = pointerMode;
    x11wasm_browserDisplay.pointerGrabKeyboardMode = keyboardMode;
    x11wasm_browserDisplay.pointerGrabTime = BrowserRequestEffectiveTime(time);
    x11wasm_browserDisplay.pointerGrabPassive = 0;
    if (pointerMode == GrabModeAsync && x11wasm_browserDisplay.keyboardGrabClient == display
	    && x11wasm_browserDisplay.keyboardGrabPointerMode == GrabModeSync) {
	x11wasm_browserDisplay.keyboardGrabPointerMode = GrabModeAsync;
	BrowserSyncKeyboardGrabState();
    }
    BrowserSyncPointerState();
    BrowserSyncPointerGrabCursor();
    BrowserSyncPointerGrabState();
    if (xi) xi->grabEnded(0);
    BrowserReleaseInputProcessing();
    return GrabSuccess;
}
