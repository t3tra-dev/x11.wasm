#include "XlibInt.h"

static int
BrowserAllowEventsModeIsValid(
    int mode)
{
    return (mode == AsyncPointer) || (mode == SyncPointer)
	    || (mode == ReplayPointer) || (mode == AsyncKeyboard)
	    || (mode == SyncKeyboard) || (mode == ReplayKeyboard)
	    || (mode == AsyncBoth) || (mode == SyncBoth);
}

static int
BrowserAllowEventsTimeIsValid(Display *client, Time time)
{
    if (time == CurrentTime) return 1;
    if ((int32_t)(time - x11wasm_eventTime) > 0) return 0;
    return (x11wasm_browserDisplay.pointerGrabClient != client
               || (int32_t)(time - x11wasm_browserDisplay.pointerGrabTime) >= 0)
            && (x11wasm_browserDisplay.keyboardGrabClient != client
               || (int32_t)(time - x11wasm_browserDisplay.keyboardGrabTime) >= 0);
}

EMSCRIPTEN_KEEPALIVE int
XAllowEvents(
    Display *display,
    int eventMode,
    Time time)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserValueOrError(&display, eventMode,
	    BrowserAllowEventsModeIsValid(eventMode),
	    X11_WASM_XREQ_ALLOW_EVENTS)) {
	return Success;
    }
    if (BrowserClientForDisplay(display) && BrowserAllowEventsTimeIsValid(display, time)) {
        BrowserAllowGrabbedInput(display, eventMode);
    }
    return XNoOp(display);
}
