#include "extensions/XIEvents.h"

/* Report physical key transitions even when the browser delivers committed
 * text separately, or consumes the key in its IME or clipboard handling. */
EMSCRIPTEN_KEEPALIVE int
X11WasmQueueDeviceKey(int type, unsigned keycode, unsigned keysym, unsigned state, int x, int y, Time time)
{
    if (type != KeyPress && type != KeyRelease) return 0;
    BrowserInitDisplay();
    XID id = BrowserXiCoreKeyboard == BROWSER_XI_KEYBOARD ? BROWSER_XI_CORE_KEYBOARD : BROWSER_XI_KEYBOARD;
    int offset = type == KeyPress ? XI_DeviceKeyPress : XI_DeviceKeyRelease;
    return BrowserXIInput(id, BROWSER_XI_EVENT + offset, BrowserNormalizeKeycode(keycode, keysym),
            state, x, y, time, 0, 0, NULL);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueKeyEventFields(
    int type,
    unsigned int window,
    unsigned int keycode,
    unsigned int keySym,
    unsigned int state,
    int x,
    int y,
    unsigned int time)
{
    return BrowserQueueKeyEventFields(type, window, keycode, keySym, state,
	    x, y, time, 0);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueIMKeyEventFields(
    int type,
    unsigned int window,
    unsigned int keycode,
    unsigned int state,
    int x,
    int y,
    unsigned int time)
{
    return BrowserQueueKeyEventFields(type, window, keycode, NoSymbol, state,
	    x, y, time, 1);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueKeyEvent(
    int type,
    unsigned int window,
    unsigned int keySym,
    unsigned int state,
    unsigned int time)
{
    BrowserInitDisplay();
    return X11WasmQueueKeyEventFields(type, window,
	    BrowserKeycodeFromKeySym((KeySym)keySym), keySym, state,
	    x11wasm_browserDisplay.pointerX, x11wasm_browserDisplay.pointerY, time);
}

static unsigned int
BrowserTextKeycode(
    KeySym keySym,
    unsigned int *statePtr)
{
    unsigned int keycode = BrowserKeycodeFromKeySym(keySym);
    int level = (*statePtr & ShiftMask) ? 1 : 0;

    if ((BrowserKeySymForKeycodeLevel(keycode, level) != keySym)
	    && (BrowserKeySymForKeycodeLevel(keycode, level ^ 1) == keySym)) {
	*statePtr ^= ShiftMask;
    }
    return keycode;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueTextEventFields(
    int type,
    unsigned int window,
    unsigned int codepoint,
    unsigned int state,
    unsigned int time)
{
    KeySym keySym = BrowserKeySymFromCodepoint(codepoint);
    unsigned int keycode;

    BrowserInitDisplay();
    if (((type != KeyPress) && (type != KeyRelease))
	    || (keySym == NoSymbol)) {
	return 0;
    }
    keycode = BrowserTextKeycode(keySym, &state);
    return X11WasmQueueKeyEventFields(type, window,
	    keycode, (unsigned int)keySym, state,
	    x11wasm_browserDisplay.pointerX, x11wasm_browserDisplay.pointerY, time);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueTextEventFieldsAtWindow(
    int type,
    unsigned int window,
    unsigned int codepoint,
    unsigned int state,
    unsigned int time)
{
    KeySym keySym = BrowserKeySymFromCodepoint(codepoint);
    unsigned int keycode;

    BrowserInitDisplay();
    if (((type != KeyPress) && (type != KeyRelease))
	    || (keySym == NoSymbol)) {
	return 0;
    }
    keycode = BrowserTextKeycode(keySym, &state);
    return BrowserQueueKeyEventFieldsAtWindow(type, window,
	    keycode, (unsigned int)keySym, state,
	    x11wasm_browserDisplay.pointerX, x11wasm_browserDisplay.pointerY, time, 0);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueTextEvent(
    unsigned int window,
    unsigned int codepoint,
    unsigned int state,
    unsigned int time)
{
    return X11WasmQueueTextEventFields(KeyPress, window, codepoint, state,
	    time);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueCompositionEvent(
    int phase,
    unsigned int window,
    const char *utf8,
    int utf8Length)
{
    const char *eventName = BrowserCompositionEventName(phase);
    Window target;
    XEvent event;
    unsigned long payloadId = 0;

    if (eventName == NULL) {
	return 0;
    }
    if (utf8 == NULL) {
	utf8 = "";
	utf8Length = 0;
    } else if (utf8Length < 0) {
	utf8Length = (int)strlen(utf8);
    }
    if (((Window)window != x11wasm_browserDisplay.rootWindow)
	    && BrowserWindowCanReceiveEvents((Window)window)) {
	target = (Window)window;
    } else {
	target = BrowserResolveKeyEventWindow((Window)window);
    }
    if (!BrowserWindowCanReceiveEvents(target)) {
	return 0;
    }
    BrowserSetCommonEventFields(&event, ClientMessage, target, CurrentTime);
    event.xclient.message_type = XInternAtom(&x11wasm_browserDisplay.display,
	    eventName, False);
    event.xclient.format = 32;
    event.xclient.data.l[0] = (long)phase;
    event.xclient.data.l[1] = (long)utf8Length;
    payloadId = BrowserStoreCompositionPayload(BrowserClientForDisplay(
            BrowserWindowResource(target)->display)->id, utf8, utf8Length);
    event.xclient.data.l[2] = (long)payloadId;
    if (!BrowserQueueEvent(&event)) {
	BrowserForgetCompositionPayload(payloadId);
	return 0;
    }
    BrowserUpdateFocusedICPreedit(target, phase, utf8, utf8Length);
    return 1;
}

unsigned long
BrowserStoreCompositionPayload(
    unsigned long clientId,
    const char *utf8,
    int utf8Length)
{
    X11WasmCompositionPayload *payloadPtr;

    if ((utf8 == NULL) || (utf8Length <= 0)) {
	return 0;
    }
    payloadPtr = (X11WasmCompositionPayload *)ckalloc(
	    sizeof(X11WasmCompositionPayload));
    payloadPtr->clientId = clientId;
    payloadPtr->utf8 = (char *)ckalloc((size_t)utf8Length + 1);
    memcpy(payloadPtr->utf8, utf8, (size_t)utf8Length);
    payloadPtr->utf8[utf8Length] = '\0';
    payloadPtr->utf8Length = utf8Length;
    payloadPtr->id = x11wasm_nextCompositionPayloadId++;
    if (x11wasm_nextCompositionPayloadId == 0) {
	x11wasm_nextCompositionPayloadId = 1;
    }
    payloadPtr->nextPtr = x11wasm_compositionPayloadList;
    x11wasm_compositionPayloadList = payloadPtr;
    return payloadPtr->id;
}

void
BrowserForgetCompositionPayload(
    unsigned long payloadId)
{
    X11WasmCompositionPayload **linkPtr = &x11wasm_compositionPayloadList;

    if (payloadId == 0) {
	return;
    }
    while (*linkPtr != NULL) {
	X11WasmCompositionPayload *payloadPtr = *linkPtr;

	if (payloadPtr->id == payloadId) {
	    *linkPtr = payloadPtr->nextPtr;
	    ckfree(payloadPtr->utf8);
	    ckfree(payloadPtr);
	    return;
	}
	linkPtr = &payloadPtr->nextPtr;
    }
}

void
BrowserClearCompositionPayloads(unsigned long clientId)
{
    X11WasmCompositionPayload **link = &x11wasm_compositionPayloadList;
    while (*link) {
        X11WasmCompositionPayload *payloadPtr = *link;
        if (payloadPtr->clientId != clientId) {
            link = &payloadPtr->nextPtr;
            continue;
        }
        *link = payloadPtr->nextPtr;
	ckfree(payloadPtr->utf8);
	ckfree(payloadPtr);
    }
}

char *
X11WasmTakeCompositionText(
    XEvent *eventPtr,
    int *utf8LengthReturn)
{
    X11WasmCompositionPayload **linkPtr = &x11wasm_compositionPayloadList;
    unsigned long payloadId;

    if (utf8LengthReturn != NULL) {
	*utf8LengthReturn = 0;
    }
    if ((eventPtr == NULL) || (eventPtr->type != ClientMessage)) {
	return NULL;
    }
    payloadId = (unsigned long)eventPtr->xclient.data.l[2];
    if (payloadId == 0) {
	return NULL;
    }
    while (*linkPtr != NULL) {
	X11WasmCompositionPayload *payloadPtr = *linkPtr;

	if (payloadPtr->id == payloadId) {
	    char *utf8 = payloadPtr->utf8;

	    *linkPtr = payloadPtr->nextPtr;
	    if (utf8LengthReturn != NULL) {
		*utf8LengthReturn = payloadPtr->utf8Length;
	    }
	    ckfree(payloadPtr);
	    eventPtr->xclient.data.l[2] = 0;
	    return utf8;
	}
	linkPtr = &payloadPtr->nextPtr;
    }
    eventPtr->xclient.data.l[2] = 0;
    return NULL;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmSetExternalClipboardText(
    const char *utf8,
    int utf8Length)
{
    BrowserSetExternalClipboardText(utf8, utf8Length);
    return 1;
}

int
X11WasmSetClipboardText(
    const char *utf8,
    int utf8Length)
{
    if (utf8 == NULL) {
	utf8 = "";
	utf8Length = 0;
    } else if (utf8Length < 0) {
	utf8Length = (int)strlen(utf8);
    }
    (void)X11WasmJsSetClipboardText(utf8, utf8Length);
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueFocusEvent(
    int type,
    unsigned int window,
    unsigned int time)
{
    XEvent event;
    Window target;
    Window eventTarget;
    Window oldFocusWindow;

    if ((type != FocusIn) && (type != FocusOut)) {
	return 0;
    }
    if ((Window)window == x11wasm_browserDisplay.rootWindow) {
	if ((type == FocusOut)
		&& BrowserWindowCanReceiveEvents(x11wasm_browserDisplay.focusWindow)) {
	    target = x11wasm_browserDisplay.focusWindow;
	} else if (BrowserWindowCanReceiveEvents(x11wasm_browserDisplay.pointerWindow)) {
	    target = x11wasm_browserDisplay.pointerWindow;
	} else {
	    target = BrowserResolveEventWindow((Window)window);
	}
    } else {
	target = BrowserWindowCanReceiveEvents((Window)window)
		? (Window)window : BrowserResolveEventWindow((Window)window);
	if (!BrowserWindowCanReceiveEvents((Window)window)
		&& BrowserWindowCanReceiveEvents(x11wasm_browserDisplay.pointerWindow)) {
	    target = x11wasm_browserDisplay.pointerWindow;
	}
    }
    eventTarget = target;
    oldFocusWindow = BrowserGetFocusWindow();
    BrowserRecordFocusChangeTime((Time)time);
    if (type == FocusIn) {
	x11wasm_browserDisplay.focusWindow = target;
    } else {
	if ((x11wasm_browserDisplay.focusWindow == target)
		|| (x11wasm_browserDisplay.focusWindow == eventTarget)) {
	    x11wasm_browserDisplay.focusWindow = None;
	}
    }

    BrowserSetCommonEventFields(&event, type, eventTarget, (Time)time);
    event.xfocus.send_event = True;
    event.xfocus.serial = ++LastKnownRequestProcessed(&x11wasm_browserDisplay.display);
    BrowserSyncRequestState(&x11wasm_browserDisplay.display);
    event.xfocus.mode = NotifyNormal;
    event.xfocus.detail = BrowserFocusEndpointDetail(type, oldFocusWindow,
	    (type == FocusOut) ? None : eventTarget);
    if (BrowserSelectedEventTarget(eventTarget, BrowserEventMask(&event), 0)
	    == None) {
	return 0;
    }
    return BrowserQueueEvent(&event);
}

int
BrowserEventMatchesFocusedIC(
    XEvent *eventPtr,
    Window window)
{
    Window target;
    Window focusWindow;
    long eventMask;

    if ((x11wasm_focusedInputContext == NULL) || !x11wasm_focusedInputContext->focused
	    || (eventPtr == NULL)) {
	return 0;
    }
    eventMask = BrowserEventMask(eventPtr);
    if ((eventMask == NoEventMask)
	    || ((x11wasm_focusedInputContext->filterEvents & eventMask) == 0)) {
	return 0;
    }
    target = (window != None) ? window : BrowserEventWindow(eventPtr);
    focusWindow = (x11wasm_focusedInputContext->focusWindow != None)
	    ? x11wasm_focusedInputContext->focusWindow
	    : x11wasm_focusedInputContext->clientWindow;
    if ((target == None) || (focusWindow == None)) {
	return 0;
    }
    return target == focusWindow;
}

int
BrowserFilterEventForIM(
    XEvent *eventPtr,
    Window window)
{
    if ((eventPtr == NULL) || eventPtr->xany.send_event) {
	return 0;
    }
    if (((eventPtr->type == KeyPress) || (eventPtr->type == KeyRelease))
	    && (eventPtr->xkey.state & X11_WASM_IME_CONTROL_STATE)
	    && BrowserEventMatchesFocusedIC(eventPtr, window)) {
	return 1;
    }
    return 0;
}
