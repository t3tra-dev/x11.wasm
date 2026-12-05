#include "XIEvents.h"
#include "XIGrabs.h"
#include "XIDevice.h"

typedef struct BrowserTypedEventMatch {
    Window window;
    int type;
    int matchWindow;
} BrowserTypedEventMatch;

typedef struct BrowserUserEventPredicate {
    Bool (*predicate)(Display *display, XEvent *eventPtr, XPointer arg);
    XPointer arg;
} BrowserUserEventPredicate;

struct X11WasmPassiveButtonGrab {
    Display *client;
    Window window;
    unsigned int button;
    unsigned int modifiers;
    int ownerEvents;
    unsigned int eventMask;
    int pointerMode;
    int keyboardMode;
    Window confineTo;
    Cursor cursor;
    X11WasmPassiveButtonGrab *nextPtr;
};

struct X11WasmPassiveKeyGrab {
    Display *client;
    Window window;
    int keycode;
    unsigned int modifiers;
    int ownerEvents;
    int pointerMode;
    int keyboardMode;
    X11WasmPassiveKeyGrab *nextPtr;
};

static int
BrowserKeyboardPercentIsValid(
    int value)
{
    return (value == -1) || ((value >= 0) && (value <= 100));
}

static int
BrowserKeyboardAutoRepeatModeIsValid(
    int mode)
{
    return (mode == AutoRepeatModeOff) || (mode == AutoRepeatModeOn)
	    || (mode == AutoRepeatModeDefault);
}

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

static unsigned long
BrowserScreenSaverIdle(void)
{
    int idle = X11WasmJsGetUserIdleTime();

    return (idle > 0) ? (unsigned long)idle : 0UL;
}

static int
BrowserScreenSaverEventMaskIsValid(
    unsigned long eventMask)
{
    const unsigned long allowedMask = ScreenSaverNotifyMask
	    | ScreenSaverCycleMask;

    return (eventMask & ~allowedMask) == 0UL;
}

static int
BrowserQueueScreenSaverNotify(
    int state,
    int forced)
{
    XEvent event;
    XScreenSaverNotifyEvent *notifyPtr;

    BrowserSetCommonEventFields(&event,
	    X11_WASM_SCREENSAVER_EVENT_BASE + ScreenSaverNotify,
	    x11wasm_browserDisplay.rootWindow, CurrentTime);
    notifyPtr = (XScreenSaverNotifyEvent *)&event;
    notifyPtr->root = x11wasm_browserDisplay.rootWindow;
    notifyPtr->state = state;
    notifyPtr->kind = ScreenSaverInternal;
    notifyPtr->forced = forced ? True : False;
    notifyPtr->time = x11wasm_eventTime;
    int delivered = 0;
    for (BrowserClient *c = &x11wasm_primaryClient; c; c = c->next) {
        if (c->screenSaverMask & ScreenSaverNotifyMask)
            delivered |= BrowserEnqueue(c, &event, 0, 0);
    }
    return delivered;
}

static void
BrowserForceScreenSaverMode(
    int mode)
{
    unsigned long idle = BrowserScreenSaverIdle();
    int wasActive = x11wasm_browserDisplay.screenSaverActive;

    if (mode == ScreenSaverActive) {
	if (!x11wasm_browserDisplay.screenSaverActive) {
	    x11wasm_browserDisplay.screenSaverActivatedIdle = idle;
	}
	x11wasm_browserDisplay.screenSaverActive = 1;
	if (!wasActive) {
	    (void)BrowserQueueScreenSaverNotify(ScreenSaverOn, True);
	}
    } else {
	x11wasm_browserDisplay.screenSaverActive = 0;
	x11wasm_browserDisplay.screenSaverActivatedIdle = 0UL;
	x11wasm_browserDisplay.screenSaverTimerResetIdle = idle;
	if (wasActive) {
	    (void)BrowserQueueScreenSaverNotify(ScreenSaverOff, True);
	}
    }
    (void)X11WasmJsForceScreenSaver(mode);
}

void
BrowserResetScreenSaverForInput(void)
{
    int wasActive = x11wasm_browserDisplay.screenSaverActive;

    x11wasm_browserDisplay.screenSaverActive = 0;
    x11wasm_browserDisplay.screenSaverActivatedIdle = 0UL;
    x11wasm_browserDisplay.screenSaverTimerResetIdle = BrowserScreenSaverIdle();
    if (wasActive) {
	(void)BrowserQueueScreenSaverNotify(ScreenSaverOff, False);
	(void)X11WasmJsForceScreenSaver(ScreenSaverReset);
    }
}

static void
BrowserSetKeyBit(
    char bits[32],
    unsigned int keycode,
    int enabled)
{
    unsigned int index;
    unsigned char mask;

    if (keycode > X11_WASM_MAX_KEYCODE) {
	return;
    }
    index = keycode >> 3;
    mask = (unsigned char)(1U << (keycode & 7U));
    if (enabled) {
	bits[index] = (char)((unsigned char)bits[index] | mask);
    } else {
	bits[index] = (char)((unsigned char)bits[index] & ~mask);
    }
}

static unsigned int
BrowserPassiveGrabModifierMask(void)
{
    return ShiftMask | LockMask | ControlMask | Mod1Mask | Mod2Mask
	    | Mod3Mask | Mod4Mask | Mod5Mask;
}

static int
BrowserPassiveGrabModifiersMatch(
    unsigned int grabModifiers,
    unsigned int state)
{
    if (grabModifiers == AnyModifier) {
	return 1;
    }
    return (state & BrowserPassiveGrabModifierMask()) == grabModifiers;
}

static int
BrowserPassiveGrabWindowMatches(
    Window eventWindow,
    Window grabWindow)
{
    return (eventWindow == grabWindow)
	    || BrowserWindowInTree(eventWindow, grabWindow);
}

static void
BrowserFreePassiveButtonGrab(
    X11WasmPassiveButtonGrab *grabPtr)
{
    if (grabPtr == NULL) {
	return;
    }
    BrowserReleaseCursor(grabPtr->cursor);
    ckfree(grabPtr);
}

static void
BrowserFreePassiveKeyGrab(
    X11WasmPassiveKeyGrab *grabPtr)
{
    if (grabPtr != NULL) {
	ckfree(grabPtr);
    }
}

void
BrowserDeactivatePointerGrab(void)
{
    Window previous = x11wasm_browserDisplay.pointerGrabWindow;
    BrowserResetGrabStep(BrowserPointerDevice);
    x11wasm_browserDisplay.pointerCaptureWindow = None;
    BrowserSyncPointerState();
    x11wasm_browserDisplay.pointerGrabClient = NULL;
    x11wasm_browserDisplay.pointerGrabWindow = None;
    x11wasm_browserDisplay.pointerGrabConfineWindow = None;
    x11wasm_browserDisplay.pointerGrabOwnerEvents = 0;
    x11wasm_browserDisplay.pointerGrabEventMask = 0;
    BrowserSetPointerGrabCursor(None);
    x11wasm_browserDisplay.pointerGrabPointerMode = GrabModeAsync;
    x11wasm_browserDisplay.pointerGrabKeyboardMode = GrabModeAsync;
    x11wasm_browserDisplay.pointerGrabPassive = 0;
    BrowserSyncPointerGrabCursor();
    BrowserSyncPointerGrabState();
    BrowserQueueGrabCrossing(previous, x11wasm_browserDisplay.pointerWindow, CurrentTime, NotifyUngrab);
    BrowserXICoreGrabEnded(0);
    BrowserResumeGrabbedInput();
}

static int BrowserQueueFocusEventPath(Window source, Window dest, Time time, int mode);

static unsigned int passiveGrabKeycode;

void
BrowserDeactivateKeyboardGrab(void)
{
    BrowserResetGrabStep(BrowserKeyboardDevice);
    passiveGrabKeycode = 0;
    if (x11wasm_browserDisplay.keyboardGrabClient) {
	(void)BrowserQueueFocusEventPath(x11wasm_browserDisplay.keyboardGrabWindow,
		x11wasm_browserDisplay.focusWindow, CurrentTime, NotifyUngrab);
    }
    x11wasm_browserDisplay.keyboardGrabClient = NULL;
    x11wasm_browserDisplay.keyboardGrabWindow = None;
    x11wasm_browserDisplay.keyboardGrabOwnerEvents = 0;
    x11wasm_browserDisplay.keyboardGrabPointerMode = GrabModeAsync;
    x11wasm_browserDisplay.keyboardGrabKeyboardMode = GrabModeAsync;
    x11wasm_browserDisplay.keyboardGrabPassive = 0;
    BrowserSyncKeyboardGrabState();
    BrowserXICoreGrabEnded(1);
    BrowserResumeGrabbedInput();
}

void
BrowserReleaseInputForUnviewableWindow(
    X11WasmResource *resourcePtr)
{
    Window window;

    if ((resourcePtr == NULL)
	    || (resourcePtr == &x11wasm_browserDisplay.rootResource)) {
	return;
    }
    window = (Window)resourcePtr->id;
    if (BrowserWindowInTree(x11wasm_browserDisplay.pointerGrabWindow, window)
	    || BrowserWindowInTree(
		    x11wasm_browserDisplay.pointerGrabConfineWindow, window)) {
	BrowserDeactivatePointerGrab();
    }
    if (BrowserWindowInTree(x11wasm_browserDisplay.keyboardGrabWindow, window)) {
	BrowserDeactivateKeyboardGrab();
    }
    if (BrowserWindowInTree(x11wasm_browserDisplay.pointerCaptureWindow, window)) {
	x11wasm_browserDisplay.pointerCaptureWindow = None;
	BrowserSyncPointerState();
    }
    if (x11wasm_focusedInputContext != NULL) {
	XIC inputContext = x11wasm_focusedInputContext;

	if (BrowserWindowInTree(BrowserInputContextWindow(inputContext), window)
		|| BrowserWindowInTree(inputContext->clientWindow, window)) {
	    BrowserDiscardICCompositionEvents(inputContext);
	    XUnsetICFocus(inputContext);
	    BrowserClearICPreeditText(inputContext);
	}
    }
}

static X11WasmPassiveButtonGrab *
BrowserFindPassiveButtonGrab(
    Window eventWindow,
    unsigned int button,
    unsigned int state)
{
    X11WasmPassiveButtonGrab *grabPtr, *best = NULL;

    if (!BrowserWindowCanReceiveEvents(eventWindow)) {
	return NULL;
    }
    for (grabPtr = x11wasm_browserDisplay.passiveButtonGrabs; grabPtr != NULL;
	    grabPtr = grabPtr->nextPtr) {
	if (BrowserReplaySkipsGrab(grabPtr->window)
                || !BrowserWindowCanReceiveEvents(grabPtr->window)
		|| ((grabPtr->button != AnyButton)
		&& (grabPtr->button != button))
		|| !BrowserPassiveGrabModifiersMatch(grabPtr->modifiers, state)
		|| !BrowserPassiveGrabWindowMatches(eventWindow,
			grabPtr->window)) {
	    continue;
	}
	if (!best || BrowserWindowInTree(best->window, grabPtr->window)) best = grabPtr;
    }
    return best;
}

static X11WasmPassiveKeyGrab *
BrowserFindPassiveKeyGrab(
    Window eventWindow,
    unsigned int keycode,
    unsigned int state)
{
    X11WasmPassiveKeyGrab *grabPtr, *best = NULL;

    if (!BrowserWindowCanReceiveEvents(eventWindow)) {
	return NULL;
    }
    for (grabPtr = x11wasm_browserDisplay.passiveKeyGrabs; grabPtr != NULL;
	    grabPtr = grabPtr->nextPtr) {
	if (BrowserReplaySkipsGrab(grabPtr->window)
                || !BrowserWindowCanReceiveEvents(grabPtr->window)
		|| ((grabPtr->keycode != AnyKey)
		&& ((unsigned int)grabPtr->keycode != keycode))
		|| !BrowserPassiveGrabModifiersMatch(grabPtr->modifiers, state)
		|| !BrowserPassiveGrabWindowMatches(eventWindow,
			grabPtr->window)) {
	    continue;
	}
	if (!best || BrowserWindowInTree(best->window, grabPtr->window)) best = grabPtr;
    }
    return best;
}

static int
BrowserTypedQueuedEvent(
    Display *display,
    XEvent *eventPtr,
    XPointer arg)
{
    BrowserTypedEventMatch *matchPtr = (BrowserTypedEventMatch *)arg;

    (void)display;
    if ((eventPtr == NULL) || (matchPtr == NULL)) {
	return 0;
    }
    if (eventPtr->type != matchPtr->type) {
	return 0;
    }
    if (matchPtr->matchWindow
	    && (BrowserEventWindow(eventPtr) != matchPtr->window)) {
	return 0;
    }
    return 1;
}

static int
BrowserUserQueuedEvent(
    Display *display,
    XEvent *eventPtr,
    XPointer arg)
{
    BrowserUserEventPredicate *predicatePtr =
	    (BrowserUserEventPredicate *)arg;

    if ((predicatePtr == NULL) || (predicatePtr->predicate == NULL)) {
	return 0;
    }
    return predicatePtr->predicate(display, eventPtr, predicatePtr->arg)
	    ? 1 : 0;
}

/* Flushing or yielding can add events while a search is in progress.
 * XIfEvent predicates must see each queued event only once per call, even
 * if another consumer drains the queue or pushes an event onto its head. */
static int
BrowserFindQueuedEvent(
    Display *display,
    X11WasmQueuedEventPredicate predicate,
    XPointer arg,
    int remove,
    XEvent *event,
    int wait)
{
    if (!display) display = X11WasmGetDisplay(NULL);
    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client) return 0;
    unsigned long id = client->id;
    uint64_t checkedThrough = 0;
    if (BrowserTakeQueuedEvent(display, predicate, arg, remove, event,
	    NULL, &checkedThrough)) {
	return 1;
    }
    (void)XFlush(display);
    do {
	client = BrowserClientForDisplay(display);
	if (!client || client->id != id) break;
	if (BrowserTakeQueuedEvent(display, predicate, arg, remove, event,
		NULL, &checkedThrough)) {
	    return 1;
	}
    } while (wait && X11WasmJsWaitForEvent(id));
    return 0;
}

EMSCRIPTEN_KEEPALIVE int
XEventsQueued(
    Display *display,
    int mode)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (mode == QueuedAfterFlush) {
	(void)XFlush(display);
    }
    return display->qlen;
}

int
XPending(
    Display *display)
{
    return XEventsQueued(display, QueuedAfterFlush);
}

int
XPeekEvent(
    Display *display,
    XEvent *event)
{
    return BrowserFindQueuedEvent(display, NULL, NULL, 0, event, True)
	    ? Success : BadImplementation;
}

int
XNextEvent(
    Display *display,
    XEvent *event)
{
    return BrowserFindQueuedEvent(display, NULL, NULL, 1, event, True)
	    ? Success : BadImplementation;
}

int
XMaskEvent(
    Display *display,
    long mask,
    XEvent *event)
{
    long match[2];

    match[0] = (long)None;
    match[1] = mask;
    return BrowserFindQueuedEvent(display, BrowserWindowMaskQueuedEvent,
	    (XPointer)match, 1, event, True)
	    ? Success : BadImplementation;
}

Bool
XCheckMaskEvent(
    Display *display,
    long mask,
    XEvent *event)
{
    long match[2];

    match[0] = (long)None;
    match[1] = mask;
    return BrowserFindQueuedEvent(display,
	    BrowserWindowMaskQueuedEvent, (XPointer)match, 1, event, False);
}

Bool
XCheckWindowEvent(
    Display *display,
    Window window,
    long mask,
    XEvent *event)
{
    long match[2];

    match[0] = (long)window;
    match[1] = mask;
    return BrowserFindQueuedEvent(display,
	    BrowserWindowMaskQueuedEvent, (XPointer)match, 1, event, False);
}

Bool
XCheckTypedEvent(
    Display *display,
    int eventType,
    XEvent *event)
{
    BrowserTypedEventMatch match;

    match.window = None;
    match.type = eventType;
    match.matchWindow = 0;
    return BrowserFindQueuedEvent(display, BrowserTypedQueuedEvent,
	    (XPointer)&match, 1, event, False);
}

Bool
XCheckTypedWindowEvent(
    Display *display,
    Window window,
    int eventType,
    XEvent *event)
{
    BrowserTypedEventMatch match;

    match.window = window;
    match.type = eventType;
    match.matchWindow = 1;
    return BrowserFindQueuedEvent(display, BrowserTypedQueuedEvent,
	    (XPointer)&match, 1, event, False);
}

int
XIfEvent(
    Display *display,
    XEvent *event,
    Bool (*predicate)(Display *display, XEvent *eventPtr, XPointer arg),
    XPointer arg)
{
    BrowserUserEventPredicate userPredicate;

    userPredicate.predicate = predicate;
    userPredicate.arg = arg;
    return BrowserFindQueuedEvent(display, BrowserUserQueuedEvent,
	    (XPointer)&userPredicate, 1, event, True)
	    ? Success : BadImplementation;
}

Bool
XCheckIfEvent(
    Display *display,
    XEvent *event,
    Bool (*predicate)(Display *display, XEvent *eventPtr, XPointer arg),
    XPointer arg)
{
    BrowserUserEventPredicate userPredicate;

    userPredicate.predicate = predicate;
    userPredicate.arg = arg;
    return BrowserFindQueuedEvent(display, BrowserUserQueuedEvent,
	    (XPointer)&userPredicate, 1, event, False);
}

int
XPeekIfEvent(
    Display *display,
    XEvent *event,
    Bool (*predicate)(Display *display, XEvent *eventPtr, XPointer arg),
    XPointer arg)
{
    BrowserUserEventPredicate userPredicate;

    userPredicate.predicate = predicate;
    userPredicate.arg = arg;
    return BrowserFindQueuedEvent(display, BrowserUserQueuedEvent,
	    (XPointer)&userPredicate, 0, event, True)
	    ? Success : BadImplementation;
}

int
XPutBackEvent(
    Display *display,
    XEvent *event)
{
    BrowserInitDisplay();
    if (event != NULL) {
        BrowserEnqueue(BrowserClientForDisplay(display), event, 0, 1);
    }
    return Success;
}

int
XWindowEvent(
    Display *display,
    Window window,
    long mask,
    XEvent *event)
{
    long match[2] = {(long)window, mask};

    return BrowserFindQueuedEvent(display, BrowserWindowMaskQueuedEvent,
            (XPointer)match, 1, event, True)
	    ? Success : BadImplementation;
}

static void
BrowserHandleWmRequest(Display *display, X11WasmResource *root, const XEvent *event)
{
    X11WasmResource *window;
    int state;

    if (event->type == ClientMessage) {
	const XClientMessageEvent *message = &event->xclient;

	if (message->format != 32 || message->data.l[0] != IconicState
		|| message->message_type == None || message->message_type !=
		XInternAtom(display, "WM_CHANGE_STATE", True)) {
	    return;
	}
	window = BrowserWindowResource(message->window);
	state = IconicState;
    } else if (event->type == UnmapNotify && event->xunmap.event == root->id
	    && !event->xunmap.from_configure) {
	window = BrowserWindowResource(event->xunmap.window);
	state = WithdrawnState;
    } else {
	return;
    }

    if (!window || window->parentPtr != root || window->atts.override_redirect
	    || BrowserResourceWantsEvent(root, SubstructureRedirectMask)) {
	return;
    }
    if (state == IconicState) {
	(void)BrowserUnmapWindowResource(window, False);
    }
    BrowserSetWindowWmState(window->id, state);
}

Status
XSendEvent(
    Display *display,
    Window window,
    Bool propagate,
    long mask,
    XEvent *event)
{
    XEvent copy;
    Window target;
    X11WasmResource *resourcePtr;

    if (event == NULL) {
	return False;
    }
    if (((event->type < KeyPress) || (event->type >= LASTEvent))
	    && (event->type != X11_WASM_BROWSER_WHEEL_EVENT)
            && (event->type != X11_WASM_SHAPE_EVENT_BASE)) {
	if (display == NULL) {
	    display = X11WasmGetDisplay(NULL);
	}
	(void)BrowserReportXError(display, BadValue, (XID)event->type,
		X11_WASM_XREQ_SEND_EVENT, 0);
	return True;
    }
    if (event->type == ClientMessage && event->xclient.format != 8
	    && event->xclient.format != 16 && event->xclient.format != 32) {
	(void)BrowserReportXError(display, BadValue, (XID)event->xclient.format,
		X11_WASM_XREQ_SEND_EVENT, 0);
	return True;
    }
    if (!BrowserValidateBool(&display, propagate, X11_WASM_XREQ_SEND_EVENT)) {
	return True;
    }
    /* The built-in window manager handles root EWMH messages independently
     * of the event masks selected by application connections. */
    Bool wmState = event->type == ClientMessage
            && event->xclient.message_type == BrowserNetWmStateAtom();
    X11WasmResource *managerRoot = NULL;
    if ((window != PointerWindow) && (window != InputFocus)) {
	resourcePtr = BrowserWindowResourceOrError(&display, window,
		X11_WASM_XREQ_SEND_EVENT);
	if (resourcePtr == NULL) {
	    return True;
	}
	if (BrowserIsRoot(resourcePtr) && (mask & (SubstructureRedirectMask | SubstructureNotifyMask))) {
	    managerRoot = resourcePtr;
	}
	target = BrowserSendEventTarget((Window)resourcePtr->id, propagate,
		&mask);
    } else {
	if (display == NULL) {
	    display = X11WasmGetDisplay(NULL);
	}
	target = BrowserSendEventTarget(window, propagate, &mask);
    }
    /* Enqueued events carry the recipient's most recently processed request.
     * Advance the sender first so delivery on this same connection records
     * the SendEvent request itself. */
    ++LastKnownRequestProcessed(display);
    BrowserSyncRequestState(display);
    if (wmState && (managerRoot || target != None)) {
        BrowserApplyNetWmStateClientMessage(&event->xclient);
    }
    if (target != None) {
	copy = *event;
	copy.xany.send_event = True;
	(void)BrowserDeliverEvent(&copy, target, mask, 0);
    }
    if (managerRoot && !wmState) {
	BrowserHandleWmRequest(display, managerRoot, event);
    }
    (void)BrowserInvokeAfterFunction(display);
    return True;
}
Bool
XFilterEvent(
    XEvent *event,
    Window window)
{
    return BrowserFilterEventForIM(event, window) ? True : False;
}

Bool
XQueryPointer(
    Display *display,
    Window window,
    Window *rootReturn,
    Window *childReturn,
    int *rootXReturn,
    int *rootYReturn,
    int *winXReturn,
    int *winYReturn,
    unsigned int *maskReturn)
{
    X11WasmResource *resourcePtr;
    X11WasmResource *childPtr = NULL;
    int winX = x11wasm_browserDisplay.pointerX;
    int winY = x11wasm_browserDisplay.pointerY;

    if (rootReturn) *rootReturn = None;
    if (childReturn) *childReturn = None;
    if (rootXReturn) *rootXReturn = 0;
    if (rootYReturn) *rootYReturn = 0;
    if (winXReturn) *winXReturn = 0;
    if (winYReturn) *winYReturn = 0;
    if (maskReturn) *maskReturn = 0;

    resourcePtr = BrowserWindowResourceOrError(&display, window,
	    X11_WASM_XREQ_QUERY_POINTER);
    if (resourcePtr == NULL) {
	return False;
    }
    int screen = x11wasm_browserDisplay.pointerScreen;
    if (rootReturn) *rootReturn = RootWindow(display, screen);
    if (rootXReturn) *rootXReturn = x11wasm_browserDisplay.pointerX;
    if (rootYReturn) *rootYReturn = x11wasm_browserDisplay.pointerY;
    if (maskReturn) *maskReturn = x11wasm_browserDisplay.pointerState;
    if (resourcePtr->screen != screen) return False;
    BrowserWindowCoordinatesFromRoot(window, x11wasm_browserDisplay.pointerX,
	    x11wasm_browserDisplay.pointerY, &winX, &winY);
    childPtr = BrowserFindTopVisibleChildAt(resourcePtr, winX, winY);
    if (childReturn) {
	*childReturn = (childPtr != NULL) ? (Window)childPtr->id : None;
    }
    if (winXReturn) *winXReturn = winX;
    if (winYReturn) *winYReturn = winY;
    return True;
}

int
XGetInputFocus(
    Display *display,
    Window *focusReturn,
    int *revertReturn)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    if (focusReturn) {
	*focusReturn = x11wasm_browserDisplay.focusWindow;
    }
    if (revertReturn) *revertReturn = x11wasm_browserDisplay.focusRevertTo;
    return Success;
}

int
BrowserFocusEndpointDetail(
    int type,
    Window oldTarget,
    Window nextTarget)
{
    int nextIsInferior = BrowserWindowInTree(nextTarget, oldTarget);
    int oldIsInferior = BrowserWindowInTree(oldTarget, nextTarget);

    if (type == FocusOut) {
	if (nextIsInferior) {
	    return NotifyInferior;
	}
	if (oldIsInferior) {
	    return NotifyAncestor;
	}
	return NotifyNonlinear;
    }
    if (nextIsInferior) {
	return NotifyAncestor;
    }
    if (oldIsInferior) {
	return NotifyInferior;
    }
    return NotifyNonlinear;
}

static int
BrowserQueueFocusEventForWindow(XID device,
    Window window,
    int type,
    int detail,
    Time time,
    int mode)
{
    XEvent event;

    if (!BrowserWindowCanReceiveEvents(window)) {
	return 0;
    }
    if (device) {
        memset(&event, 0, sizeof(event));
        XDeviceFocusChangeEvent *focus = (XDeviceFocusChangeEvent *)&event;
        focus->type = BROWSER_XI_EVENT + (type == FocusIn ? XI_DeviceFocusIn : XI_DeviceFocusOut);
        focus->deviceid = device;
        focus->window = window;
        focus->mode = mode;
        focus->detail = detail;
        focus->time = BrowserRequestEffectiveTime(time);
        BrowserXINotify(device, window, &event);
        if (type == FocusIn) BrowserXIStateNotify(device, window, focus->time);
        return 0;
    }
    BrowserSetCommonEventFields(&event, type, window, time);
    event.xfocus.serial = ++LastKnownRequestProcessed(&x11wasm_browserDisplay.display);
    BrowserSyncRequestState(&x11wasm_browserDisplay.display);
    event.xfocus.mode = mode;
    event.xfocus.detail = detail;
    return BrowserQueueTransitionEvent(&event);
}

int
BrowserQueueRawFocusEvent(
    Window window,
    int type,
    Time time)
{
    return BrowserQueueFocusEventForWindow(None, window, type, NotifyNonlinear,
	    time, NotifyNormal);
}

static int
BrowserQueueFocusForResource(XID device,
    X11WasmResource *resourcePtr,
    int type,
    int detail,
    Time time,
    int mode)
{
    if (resourcePtr == NULL) {
	return 0;
    }
    return BrowserQueueFocusEventForWindow(device, (Window)resourcePtr->id, type,
	    detail, time, mode);
}

/* Walk the focus branch towards the root on loss, towards the leaf on
 * acquisition. The stop window is excluded from the branch. */
static int
BrowserQueueFocusBranch(XID device, Window leaf, Window stop, int type, int leafDetail,
	int ancestorDetail, Time time, int mode)
{
    X11WasmResource *node = BrowserWindowResource(leaf);
    int depth = 0;
    int queued = 0;
    for (X11WasmResource *p = node; p && p->id != stop; p = BrowserWindowParentResource(p)) {
	depth++;
    }
    for (int i = 0; i < depth; i++) {
	int level = type == FocusOut ? i : depth - 1 - i;
	X11WasmResource *p = BrowserWindowAncestorResource(node, level);
	queued += BrowserQueueFocusForResource(device, p, type,
		level ? ancestorDetail : leafDetail, time, mode);
    }
    return queued;
}

/* None and PointerRoot have distinct events on the screen root, including
 * the pointer's ancestor path when PointerRoot gains or loses focus. */
static int
BrowserQueueSpecialFocusEndpoint(XID device, Window focus, int type, Time time, int mode)
{
    Window pointer = x11wasm_browserDisplay.pointerWindow;
    int queued = 0;

    if (focus == None || focus == PointerRoot) {
        int detail = focus == None ? NotifyDetailNone : NotifyPointerRoot;
        if (focus == PointerRoot && type == FocusOut)
            queued += BrowserQueueFocusBranch(device, pointer, None, type, NotifyPointer, NotifyPointer, time, mode);

        Display *display = &x11wasm_browserDisplay.display;
        for (int i = 0; i < ScreenCount(display); i++)
            queued += BrowserQueueFocusEventForWindow(device, RootWindow(display, i), type, detail, time, mode);

        if (focus == PointerRoot && type == FocusIn)
            queued += BrowserQueueFocusBranch(device, pointer, None, type, NotifyPointer, NotifyPointer, time, mode);
    } else {
	int pointerInferior = pointer != focus && BrowserWindowInTree(pointer, focus);
	if (type == FocusOut && pointerInferior) {
	    queued += BrowserQueueFocusBranch(device, pointer, focus, type, NotifyPointer, NotifyPointer, time, mode);
	}
	queued += BrowserQueueFocusBranch(device, focus, None, type, NotifyNonlinear, NotifyNonlinearVirtual, time, mode);
	if (type == FocusIn && pointerInferior) {
	    queued += BrowserQueueFocusBranch(device, pointer, focus, type, NotifyPointer, NotifyPointer, time, mode);
	}
    }
    return queued;
}

/* When focus moves across the pointer's branch, its effective keyboard
 * focus changes on every window between the real focus and the pointer. */
static int
BrowserQueuePointerFocusBranch(XID device, Window focus, Window other, int type, Time time, int mode)
{
    Window pointer = x11wasm_browserDisplay.pointerWindow;
    if (!BrowserWindowInTree(pointer, focus) || BrowserWindowInTree(pointer, other)
            || BrowserWindowInTree(other, pointer)) return 0;
    return BrowserQueueFocusBranch(device, pointer, focus, type, NotifyPointer, NotifyPointer, time, mode);
}

static int
BrowserQueueDeviceFocusPath(XID device,
    Window source,
    Window dest,
    Time time,
    int mode)
{
    X11WasmResource *sourcePtr = BrowserWindowResource(source);
    X11WasmResource *destPtr = BrowserWindowResource(dest);
    int upLevels = 0;
    int downLevels = 0;
    int queued = 0;
    int i;

    if (source == dest) {
	return 0;
    }
    if (source == None || source == PointerRoot || dest == None || dest == PointerRoot) {
	queued = BrowserQueueSpecialFocusEndpoint(device, source, FocusOut, time, mode);
	return queued + BrowserQueueSpecialFocusEndpoint(device, dest, FocusIn, time, mode);
    }
    if ((sourcePtr == NULL) || (destPtr == NULL)) {
	queued += BrowserQueueFocusEventForWindow(device, source, FocusOut,
		NotifyNonlinear, time, mode);
	queued += BrowserQueueFocusEventForWindow(device, dest, FocusIn,
		NotifyNonlinear, time, mode);
	return queued;
    }

    queued += BrowserQueuePointerFocusBranch(device, source, dest, FocusOut, time, mode);
    (void)BrowserWindowCommonAncestorResource(sourcePtr, destPtr, &upLevels,
	    &downLevels);
    if (downLevels == 0) {
	X11WasmResource *resourcePtr;

	queued += BrowserQueueFocusForResource(device, sourcePtr, FocusOut,
		NotifyAncestor, time, mode);
	for (resourcePtr = BrowserWindowParentResource(sourcePtr),
		i = upLevels - 1;
		(resourcePtr != NULL) && (i > 0);
		resourcePtr = BrowserWindowParentResource(resourcePtr), i--) {
	    queued += BrowserQueueFocusForResource(device, resourcePtr, FocusOut,
		    NotifyVirtual, time, mode);
	}
	queued += BrowserQueueFocusForResource(device, destPtr, FocusIn,
		NotifyInferior, time, mode);
    } else if (upLevels == 0) {
	queued += BrowserQueueFocusForResource(device, sourcePtr, FocusOut,
		NotifyInferior, time, mode);
	for (i = downLevels - 1; i > 0; i--) {
	    X11WasmResource *resourcePtr =
		    BrowserWindowAncestorResource(destPtr, i);

	    queued += BrowserQueueFocusForResource(device, resourcePtr, FocusIn,
		    NotifyVirtual, time, mode);
	}
	queued += BrowserQueueFocusForResource(device, destPtr, FocusIn,
		NotifyAncestor, time, mode);
    } else {
	X11WasmResource *resourcePtr;

	queued += BrowserQueueFocusForResource(device, sourcePtr, FocusOut,
		NotifyNonlinear, time, mode);
	for (resourcePtr = BrowserWindowParentResource(sourcePtr),
		i = upLevels - 1;
		(resourcePtr != NULL) && (i > 0);
		resourcePtr = BrowserWindowParentResource(resourcePtr), i--) {
	    queued += BrowserQueueFocusForResource(device, resourcePtr, FocusOut,
		    NotifyNonlinearVirtual, time, mode);
	}
	for (i = downLevels - 1; i > 0; i--) {
	    resourcePtr = BrowserWindowAncestorResource(destPtr, i);
	    queued += BrowserQueueFocusForResource(device, resourcePtr, FocusIn,
		    NotifyNonlinearVirtual, time, mode);
	}
	queued += BrowserQueueFocusForResource(device, destPtr, FocusIn,
		NotifyNonlinear, time, mode);
    }
    queued += BrowserQueuePointerFocusBranch(device, dest, source, FocusIn, time, mode);
    return queued;
}

void
BrowserXIFocusTransition(XID device, Window from, Window to, Time time, int mode)
{
    if (from == FollowKeyboard) from = x11wasm_browserDisplay.focusWindow;
    if (to == FollowKeyboard) to = x11wasm_browserDisplay.focusWindow;
    BrowserQueueDeviceFocusPath(device, from, to, time, mode);
}

static int
BrowserQueueFocusEventPath(Window from, Window to, Time time, int mode)
{
    if (mode == NotifyNormal || mode == NotifyWhileGrabbed) {
        for (XID id = BROWSER_XI_CORE_POINTER; id <= BROWSER_XI_KEYBOARD; id++)
            if (id != BrowserXiCorePointer && id != BrowserXiCoreKeyboard &&
                    BrowserXIDeviceRawFocus(id) == FollowKeyboard)
                BrowserXIFocusTransition(id, from, to, time, mode);
    }
    return BrowserQueueDeviceFocusPath(None, from, to, time, mode);
}

static Window
BrowserClosestViewableFocusAncestor(
    X11WasmResource *focusPtr,
    X11WasmResource *unviewablePtr)
{
    X11WasmResource *resourcePtr;
    Window unviewable = (Window)unviewablePtr->id;

    for (resourcePtr = BrowserWindowParentResource(focusPtr);
	    resourcePtr != NULL;
	    resourcePtr = BrowserWindowParentResource(resourcePtr)) {
	Window candidate = (Window)resourcePtr->id;

	if (BrowserWindowInTree(candidate, unviewable)) {
	    continue;
	}
	if (BrowserResourceIsVisible(resourcePtr)) {
	    return candidate;
	}
    }
    return None;
}

void
BrowserRevertInputFocusForUnviewableWindow(
    X11WasmResource *resourcePtr)
{
    X11WasmResource *focusPtr;
    Window oldFocusWindow;
    Window newFocus;
    Window newFocusWindow;
    int newRevertTo;

    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
	    || (resourcePtr == &x11wasm_browserDisplay.rootResource)
	    || (x11wasm_browserDisplay.focusWindow == None)
	    || (x11wasm_browserDisplay.focusWindow == PointerRoot)
	    || !BrowserWindowInTree(x11wasm_browserDisplay.focusWindow,
		    (Window)resourcePtr->id)) {
	return;
    }
    focusPtr = BrowserWindowResource(x11wasm_browserDisplay.focusWindow);
    if (focusPtr == NULL) {
	return;
    }

    oldFocusWindow = x11wasm_browserDisplay.focusWindow;
    newFocus = x11wasm_browserDisplay.focusWindow;
    newRevertTo = x11wasm_browserDisplay.focusRevertTo;
    if (x11wasm_browserDisplay.focusRevertTo == RevertToParent) {
	newFocus = BrowserClosestViewableFocusAncestor(focusPtr, resourcePtr);
	newRevertTo = RevertToNone;
    } else if (x11wasm_browserDisplay.focusRevertTo == RevertToPointerRoot) {
	newFocus = PointerRoot;
    } else {
	newFocus = None;
    }

    x11wasm_browserDisplay.focusWindow = newFocus;
    x11wasm_browserDisplay.focusRevertTo = newRevertTo;
    newFocusWindow = BrowserGetFocusWindow();
    (void)X11WasmJsSetInputFocus(newFocusWindow != None,
	    (unsigned int)newFocusWindow);
    if (oldFocusWindow != newFocus) {
	(void)BrowserQueueFocusEventPath(oldFocusWindow, newFocus,
		CurrentTime, x11wasm_browserDisplay.keyboardGrabClient ? NotifyWhileGrabbed : NotifyNormal);
    }
}

int
BrowserGrabModeIsValid(
    int mode)
{
    return (mode == GrabModeSync) || (mode == GrabModeAsync);
}

int
BrowserPointerGrabEventMaskIsValid(
    unsigned int eventMask)
{
    const unsigned int allowedMask = ButtonPressMask | ButtonReleaseMask
	    | EnterWindowMask | LeaveWindowMask | PointerMotionMask
	    | PointerMotionHintMask | Button1MotionMask | Button2MotionMask
	    | Button3MotionMask | Button4MotionMask | Button5MotionMask
	    | ButtonMotionMask | KeymapStateMask;

    return (eventMask & ~allowedMask) == 0;
}

static int
BrowserPassiveGrabButtonIsValid(
    unsigned int button)
{
    return button <= 255U;
}

static int
BrowserPassiveGrabKeycodeIsValid(
    Display *display,
    int keycode)
{
    return (keycode == AnyKey)
	    || ((display != NULL) && (keycode >= display->min_keycode)
	    && (keycode <= display->max_keycode));
}

static int
BrowserPassiveGrabModifierMaskIsValid(
    unsigned int modifiers)
{
    const unsigned int modifierMask = ShiftMask | LockMask | ControlMask
	    | Mod1Mask | Mod2Mask | Mod3Mask | Mod4Mask | Mod5Mask;

    return (modifiers == AnyModifier)
	    || ((modifiers & ~(modifierMask)) == 0);
}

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

static void
BrowserInstallExactPassiveButtonGrab(
    Display *display,
    Window window,
    unsigned int button,
    unsigned int modifiers,
    Bool ownerEvents,
    unsigned int eventMask,
    int pointerMode,
    int keyboardMode,
    Window confineTo,
    Cursor cursor)
{
    X11WasmPassiveButtonGrab *grabPtr = (X11WasmPassiveButtonGrab *)ckalloc(sizeof(*grabPtr));
    grabPtr->window = window;
    grabPtr->client = display;
    grabPtr->button = button;
    grabPtr->modifiers = modifiers;
    grabPtr->nextPtr = x11wasm_browserDisplay.passiveButtonGrabs;
    x11wasm_browserDisplay.passiveButtonGrabs = grabPtr;
    grabPtr->ownerEvents = ownerEvents ? 1 : 0;
    grabPtr->eventMask = eventMask;
    grabPtr->pointerMode = pointerMode;
    grabPtr->keyboardMode = keyboardMode;
    grabPtr->confineTo = confineTo;
    BrowserRetainCursor(cursor);
    grabPtr->cursor = cursor;
}

static void
BrowserInstallPassiveButtonGrab(
    Display *display,
    Window window,
    unsigned int button,
    unsigned int modifiers,
    Bool ownerEvents,
    unsigned int eventMask,
    int pointerMode,
    int keyboardMode,
    Window confineTo,
    Cursor cursor)
{
    unsigned int buttonValue;
    unsigned int firstButton = (button == AnyButton) ? 1U : button;
    unsigned int lastButton = (button == AnyButton) ? 255U : button;
    unsigned int modifierMask = BrowserPassiveGrabModifierMask();

    for (buttonValue = firstButton; buttonValue <= lastButton;
	    buttonValue++) {
	if (modifiers == AnyModifier) {
	    unsigned int modifierValue;

	    for (modifierValue = 0; modifierValue <= modifierMask;
		    modifierValue++) {
		if ((modifierValue & ~modifierMask) != 0) {
		    continue;
		}
		BrowserInstallExactPassiveButtonGrab(display, window, buttonValue,
			modifierValue, ownerEvents, eventMask, pointerMode,
			keyboardMode, confineTo, cursor);
	    }
	} else {
	    BrowserInstallExactPassiveButtonGrab(display, window, buttonValue,
		    modifiers, ownerEvents, eventMask, pointerMode,
		    keyboardMode, confineTo, cursor);
	}
    }
}

static void
BrowserInstallExactPassiveKeyGrab(
    Display *display,
    Window window,
    int keycode,
    unsigned int modifiers,
    Bool ownerEvents,
    int pointerMode,
    int keyboardMode)
{
    X11WasmPassiveKeyGrab *grabPtr = (X11WasmPassiveKeyGrab *)ckalloc(sizeof(*grabPtr));
    grabPtr->window = window;
    grabPtr->client = display;
    grabPtr->keycode = keycode;
    grabPtr->modifiers = modifiers;
    grabPtr->nextPtr = x11wasm_browserDisplay.passiveKeyGrabs;
    x11wasm_browserDisplay.passiveKeyGrabs = grabPtr;
    grabPtr->ownerEvents = ownerEvents ? 1 : 0;
    grabPtr->pointerMode = pointerMode;
    grabPtr->keyboardMode = keyboardMode;
}

static void
BrowserInstallPassiveKeyGrab(
    Display *display,
    Window window,
    int keycode,
    unsigned int modifiers,
    Bool ownerEvents,
    int pointerMode,
    int keyboardMode)
{
    int keycodeValue;
    int firstKeycode = (keycode == AnyKey) ? display->min_keycode : keycode;
    int lastKeycode = (keycode == AnyKey) ? display->max_keycode : keycode;
    unsigned int modifierMask = BrowserPassiveGrabModifierMask();

    for (keycodeValue = firstKeycode; keycodeValue <= lastKeycode;
	    keycodeValue++) {
	if (modifiers == AnyModifier) {
	    unsigned int modifierValue;

	    for (modifierValue = 0; modifierValue <= modifierMask;
		    modifierValue++) {
		if ((modifierValue & ~modifierMask) != 0) {
		    continue;
		}
		BrowserInstallExactPassiveKeyGrab(display, window, keycodeValue,
			modifierValue, ownerEvents, pointerMode, keyboardMode);
	    }
	} else {
	    BrowserInstallExactPassiveKeyGrab(display, window, keycodeValue,
		    modifiers, ownerEvents, pointerMode, keyboardMode);
	}
    }
}

static int
BrowserPassiveButtonGrabMatchesUngrab(
    const X11WasmPassiveButtonGrab *grabPtr,
    Window window,
    unsigned int button,
    unsigned int modifiers)
{
    return (grabPtr != NULL) && (grabPtr->window == window)
	    && ((button == AnyButton) || (grabPtr->button == button)
		    || (grabPtr->button == AnyButton))
	    && ((modifiers == AnyModifier) || (grabPtr->modifiers == modifiers)
		    || (grabPtr->modifiers == AnyModifier));
}

static int
BrowserPassiveKeyGrabMatchesUngrab(
    const X11WasmPassiveKeyGrab *grabPtr,
    Window window,
    int keycode,
    unsigned int modifiers)
{
    return (grabPtr != NULL) && (grabPtr->window == window)
	    && ((keycode == AnyKey) || (grabPtr->keycode == keycode)
		    || (grabPtr->keycode == AnyKey))
	    && ((modifiers == AnyModifier) || (grabPtr->modifiers == modifiers)
		    || (grabPtr->modifiers == AnyModifier));
}

static void
BrowserRemovePassiveButtonGrabs(
    Display *display,
    Window window,
    unsigned int button,
    unsigned int modifiers)
{
    X11WasmPassiveButtonGrab **linkPtr = &x11wasm_browserDisplay.passiveButtonGrabs;

    while (*linkPtr != NULL) {
	X11WasmPassiveButtonGrab *grabPtr = *linkPtr;

	if (grabPtr->client == display && BrowserPassiveButtonGrabMatchesUngrab(grabPtr, window, button,
		modifiers)) {
	    *linkPtr = grabPtr->nextPtr;
	    BrowserFreePassiveButtonGrab(grabPtr);
	    continue;
	}
	linkPtr = &grabPtr->nextPtr;
    }
}

static void
BrowserRemovePassiveKeyGrabs(
    Display *display,
    Window window,
    int keycode,
    unsigned int modifiers)
{
    X11WasmPassiveKeyGrab **linkPtr = &x11wasm_browserDisplay.passiveKeyGrabs;

    while (*linkPtr != NULL) {
	X11WasmPassiveKeyGrab *grabPtr = *linkPtr;

	if (grabPtr->client == display && BrowserPassiveKeyGrabMatchesUngrab(grabPtr, window, keycode,
		modifiers)) {
	    *linkPtr = grabPtr->nextPtr;
	    BrowserFreePassiveKeyGrab(grabPtr);
	    continue;
	}
	linkPtr = &grabPtr->nextPtr;
    }
}

int
BrowserRequestTimeIsValid(
    Time time,
    Time lastChangeTime)
{
    if (time == CurrentTime) {
	return 1;
    }
    if ((lastChangeTime != CurrentTime) && ((int32_t)(time - lastChangeTime) < 0)) {
	return 0;
    }
    if ((int32_t)(time - x11wasm_eventTime) > 0) {
	return 0;
    }
    return 1;
}

Time
BrowserRequestEffectiveTime(
    Time time)
{
    if (time != CurrentTime) {
        return time;
    }
    /* Requests using CurrentTime can change the last-grab or last-focus
     * timestamp even between two event deliveries. Zero is reserved. */
    if (++x11wasm_eventTime == CurrentTime) {
        ++x11wasm_eventTime;
    }
    return x11wasm_eventTime;
}

void
BrowserRecordFocusChangeTime(
    Time time)
{
    if (BrowserRequestTimeIsValid(time, x11wasm_browserDisplay.focusTime)) {
	x11wasm_browserDisplay.focusTime = BrowserRequestEffectiveTime(time);
    }
}

/* Confinement moves the physical pointer first. The subsequent virtual
 * crossing for the grab keeps the original source window and uses the
 * resulting pointer coordinates for both sides of the transition. */
static void
BrowserEnterPointerGrab(Window grab, Window confine, Time time)
{
    Window source = x11wasm_browserDisplay.pointerGrabWindow;
    if (source == None) source = x11wasm_browserDisplay.pointerWindow;
    x11wasm_browserDisplay.pointerGrabConfineWindow = confine;
    int screen = x11wasm_browserDisplay.pointerScreen;
    int x = x11wasm_browserDisplay.pointerX;
    int y = x11wasm_browserDisplay.pointerY;
    BrowserClampPointerToGrabConfine(&x, &y);
    if (screen != x11wasm_browserDisplay.pointerScreen ||
            x != x11wasm_browserDisplay.pointerX || y != x11wasm_browserDisplay.pointerY) {
	(void)BrowserQueuePointerCrossingEvents(x11wasm_browserDisplay.pointerState, x, y, time);
    }
    BrowserQueueGrabCrossing(source, grab, time, NotifyGrab);
}

int
BrowserActivatePassiveButtonGrab(
    Window eventWindow,
    unsigned int button,
    unsigned int state,
    Time time)
{
    X11WasmPassiveButtonGrab *grabPtr;

    BrowserInitDisplay();
    if (BrowserWindowCanReceiveEvents(x11wasm_browserDisplay.pointerGrabWindow)) {
	return 0;
    }
    if (state & (Button1Mask | Button2Mask | Button3Mask | Button4Mask | Button5Mask)) return 0;
    grabPtr = BrowserFindPassiveButtonGrab(eventWindow, button, state);
    if (grabPtr == NULL) {
	return 0;
    }
    if (grabPtr->confineTo != None) {
	BrowserVisibilityRect bounds;
	X11WasmResource *confine = BrowserWindowResource(grabPtr->confineTo);
	if (!confine || !BrowserResourceIsVisible(confine)
		|| !BrowserVisibilityVisibleRect(confine, &bounds, False)) return 0;
    }
    x11wasm_browserDisplay.pointerState = state | BrowserPointerButtonMask(button);
    BrowserEnterPointerGrab(grabPtr->window, grabPtr->confineTo, time);
    x11wasm_browserDisplay.pointerGrabClient = grabPtr->client;
    x11wasm_browserDisplay.pointerGrabWindow = grabPtr->window;
    x11wasm_browserDisplay.pointerGrabOwnerEvents = grabPtr->ownerEvents;
    x11wasm_browserDisplay.pointerGrabEventMask = grabPtr->eventMask;
    BrowserSetPointerGrabCursor(grabPtr->cursor);
    x11wasm_browserDisplay.pointerGrabPointerMode = grabPtr->pointerMode;
    x11wasm_browserDisplay.pointerGrabKeyboardMode = grabPtr->keyboardMode;
    x11wasm_browserDisplay.pointerGrabTime = BrowserRequestEffectiveTime(time);
    x11wasm_browserDisplay.pointerGrabPassive = 1;
    BrowserSyncPointerGrabCursor();
    BrowserSyncPointerGrabState();
    return 1;
}

int
BrowserActivatePassiveKeyGrab(
    Window eventWindow,
    unsigned int keycode,
    unsigned int state,
    Time time)
{
    X11WasmPassiveKeyGrab *grabPtr;

    BrowserInitDisplay();
    if (BrowserWindowCanReceiveEvents(x11wasm_browserDisplay.keyboardGrabWindow)) {
	return 0;
    }
    grabPtr = BrowserFindPassiveKeyGrab(eventWindow, keycode, state);
    if (grabPtr == NULL) {
	return 0;
    }
    (void)BrowserQueueFocusEventPath(x11wasm_browserDisplay.focusWindow, grabPtr->window, time, NotifyGrab);
    x11wasm_browserDisplay.keyboardGrabClient = grabPtr->client;
    x11wasm_browserDisplay.keyboardGrabWindow = grabPtr->window;
    x11wasm_browserDisplay.keyboardGrabOwnerEvents = grabPtr->ownerEvents;
    x11wasm_browserDisplay.keyboardGrabPointerMode = grabPtr->pointerMode;
    x11wasm_browserDisplay.keyboardGrabKeyboardMode = grabPtr->keyboardMode;
    x11wasm_browserDisplay.keyboardGrabTime = BrowserRequestEffectiveTime(time);
    x11wasm_browserDisplay.keyboardGrabPassive = 1;
    passiveGrabKeycode = keycode;
    BrowserSyncKeyboardGrabState();
    return 1;
}

void
BrowserReleasePassivePointerGrabIfIdle(
    unsigned int state)
{
    const unsigned int buttonMask = Button1Mask | Button2Mask | Button3Mask
	    | Button4Mask | Button5Mask;

    if (x11wasm_browserDisplay.pointerGrabPassive && ((state & buttonMask) == 0)) {
	BrowserDeactivatePointerGrab();
    }
}

void
BrowserReleasePassiveKeyboardGrabIfIdle(void)
{
    if (!x11wasm_browserDisplay.keyboardGrabPassive
            || (x11wasm_browserDisplay.keymap[passiveGrabKeycode >> 3]
                    & (1U << (passiveGrabKeycode & 7U)))) {
        return;
    }
    BrowserDeactivateKeyboardGrab();
}

EMSCRIPTEN_KEEPALIVE int
X11WasmCancelPointerInput(void)
{
    BrowserInitDisplay();
    x11wasm_browserDisplay.pointerCaptureWindow = None;
    x11wasm_browserDisplay.pointerState &= ~(Button1Mask | Button2Mask
	    | Button3Mask | Button4Mask | Button5Mask);
    BrowserReleasePassivePointerGrabIfIdle(0);
    BrowserSyncPointerState();
    return 0;
}

static void
BrowserForgetPassiveGrabs(Window window, Display *display)
{
    X11WasmPassiveButtonGrab **buttonLinkPtr;
    X11WasmPassiveKeyGrab **keyLinkPtr;

    buttonLinkPtr = &x11wasm_browserDisplay.passiveButtonGrabs;
    while (*buttonLinkPtr != NULL) {
	X11WasmPassiveButtonGrab *grabPtr = *buttonLinkPtr;

	if (grabPtr->client == display || (window != None &&
                (grabPtr->window == window || grabPtr->confineTo == window))) {
	    *buttonLinkPtr = grabPtr->nextPtr;
	    BrowserFreePassiveButtonGrab(grabPtr);
	    continue;
	}
	buttonLinkPtr = &grabPtr->nextPtr;
    }

    keyLinkPtr = &x11wasm_browserDisplay.passiveKeyGrabs;
    while (*keyLinkPtr != NULL) {
	X11WasmPassiveKeyGrab *grabPtr = *keyLinkPtr;

	if (grabPtr->client == display || grabPtr->window == window) {
	    *keyLinkPtr = grabPtr->nextPtr;
	    BrowserFreePassiveKeyGrab(grabPtr);
	    continue;
	}
	keyLinkPtr = &grabPtr->nextPtr;
    }
}

void
BrowserDeletePassiveGrabsForWindow(Window window)
{
    BrowserForgetPassiveGrabs(window, NULL);
}

void
BrowserForgetClientGrabs(Display *display)
{
    BrowserHoldInputProcessing();
    BrowserForgetPassiveGrabs(None, display);
    if (x11wasm_browserDisplay.pointerGrabClient == display) BrowserDeactivatePointerGrab();
    if (x11wasm_browserDisplay.keyboardGrabClient == display) BrowserDeactivateKeyboardGrab();
    BrowserReleaseInputProcessing();
    if (x11wasm_browserDisplay.serverGrabClient == display) {
        x11wasm_browserDisplay.serverGrabDepth = 0;
        x11wasm_browserDisplay.serverGrabClient = NULL;
        BrowserSyncServerGrabState();
    }
}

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

EMSCRIPTEN_KEEPALIVE int
X11WasmTestXSendEventTargets(
    unsigned int focusWindowId,
    unsigned int pointerWindowId)
{
    Display *display = &x11wasm_browserDisplay.display;
    Window focusWindow = (Window)focusWindowId;
    Window pointerWindow = (Window)pointerWindowId;
    Window propagationChild = None;
    Window rootWindow;
    Window returnedFocus;
    XSetWindowAttributes attributes;
    XEvent event;
    XEvent received;
    int propagationOk = 0;
    int returnedRevert;
    int rootX = 0;
    int rootY = 0;

    BrowserInitDisplay();
    rootWindow = RootWindow(display, DefaultScreen(display));
    if ((rootWindow == None) || (rootWindow == PointerWindow)
	    || (rootWindow == InputFocus) || (rootWindow == PointerRoot)) {
	return 0;
    }
    if (!BrowserWindowCanReceiveEvents(focusWindow)
	    || !BrowserWindowCanReceiveEvents(pointerWindow)) {
	return 0;
    }
    if ((XMoveWindow(display, focusWindow, 9, 10) != Success)
	    || (XMoveWindow(display, pointerWindow, 72, 10) != Success)) {
	return 0;
    }
    BrowserClearEventQueue();
    if ((XSelectInput(display, focusWindow,
		    KeyPressMask | FocusChangeMask | EnterWindowMask
		    | PointerMotionMask) != Success)
	    || (XSelectInput(display, pointerWindow,
		    ButtonPressMask | PointerMotionMask | LeaveWindowMask)
		    != Success)
	    || (XSetInputFocus(display, focusWindow, RevertToParent,
		    CurrentTime) != Success)) {
	return 0;
    }
    while (BrowserPopMatchingEvent(focusWindow, KeyPressMask, &received)) {
	/* Drain stale matching events before checking the sent event. */
    }
    while (BrowserPopMatchingEvent(pointerWindow, ButtonPressMask,
	    &received)) {
	/* Drain stale matching events before checking the sent event. */
    }
    while (BrowserPopMatchingEvent(rootWindow, KeyPressMask, &received)) {
	/* Drain stale matching events before checking the sent event. */
    }

    memset(&event, 0, sizeof(event));
    event.type = KeyPress;
    event.xkey.display = display;
    event.xkey.window = InputFocus;
    event.xkey.root = x11wasm_browserDisplay.rootWindow;
    event.xkey.keycode = XKeysymToKeycode(display, XK_a);
    if ((XSendEvent(display, InputFocus, False, KeyPressMask, &event)
		    != True)
	    || !XCheckTypedEvent(display, KeyPress, &received)
	    || (received.type != KeyPress)
	    || (received.xany.window != InputFocus)
	    || (received.xany.send_event != True)) {
	return 0;
    }

    memset(&event, 0, sizeof(event));
    event.type = KeyPress;
    event.xkey.display = display;
    event.xkey.window = rootWindow;
    event.xkey.root = rootWindow;
    event.xkey.keycode = XKeysymToKeycode(display, XK_b);
    if ((XSendEvent(display, rootWindow, False, KeyPressMask, &event)
		    != True)
	    || !BrowserPopMatchingEvent(rootWindow, KeyPressMask, &received)
	    || (received.type != KeyPress)
	    || (received.xany.window != rootWindow)
	    || (received.xany.send_event != True)) {
	return 0;
    }

    propagationChild = XCreateWindow(display, focusWindow, 2, 3, 16, 12, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display,
		    DefaultScreen(display)), 0, NULL);
    if ((propagationChild == None)
	    || (XMapWindow(display, propagationChild) != Success)) {
	goto xsendPropagationCleanup;
    }
    BrowserClearEventQueue();
    if (XSelectInput(display, propagationChild, NoEventMask) != Success) {
	goto xsendPropagationCleanup;
    }
    memset(&event, 0, sizeof(event));
    event.type = KeyPress;
    event.xkey.display = display;
    event.xkey.window = propagationChild;
    event.xkey.root = rootWindow;
    event.xkey.keycode = XKeysymToKeycode(display, XK_c);
    if ((XSendEvent(display, propagationChild, True, KeyPressMask, &event)
		    != True)
	    || !BrowserPopMatchingEvent(propagationChild, KeyPressMask, &received)
	    || (received.type != KeyPress)
	    || (received.xany.window != propagationChild)
	    || (received.xany.send_event != True)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto xsendPropagationCleanup;
    }

    memset(&attributes, 0, sizeof(attributes));
    attributes.do_not_propagate_mask = KeyPressMask;
    if (XChangeWindowAttributes(display, propagationChild, CWDontPropagate,
	    &attributes) != Success) {
	goto xsendPropagationCleanup;
    }
    BrowserClearEventQueue();
    memset(&event, 0, sizeof(event));
    event.type = KeyPress;
    event.xkey.display = display;
    event.xkey.window = propagationChild;
    event.xkey.root = rootWindow;
    event.xkey.keycode = XKeysymToKeycode(display, XK_d);
    if ((XSendEvent(display, propagationChild, True, KeyPressMask, &event)
		    != True)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto xsendPropagationCleanup;
    }

    if (XSelectInput(display, propagationChild, KeyPressMask) != Success) {
	goto xsendPropagationCleanup;
    }
    BrowserClearEventQueue();
    memset(&event, 0, sizeof(event));
    event.type = KeyPress;
    event.xkey.display = display;
    event.xkey.window = propagationChild;
    event.xkey.root = rootWindow;
    event.xkey.keycode = XKeysymToKeycode(display, XK_e);
    if ((XSendEvent(display, propagationChild, True, KeyPressMask, &event)
		    != True)
	    || !BrowserPopMatchingEvent(propagationChild, KeyPressMask,
		    &received)
	    || (received.type != KeyPress)
	    || (received.xany.window != propagationChild)
	    || (received.xany.send_event != True)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto xsendPropagationCleanup;
    }
    propagationOk = 1;

xsendPropagationCleanup:
    if (propagationChild != None) {
	(void)XDestroyWindow(display, propagationChild);
	propagationChild = None;
    }
    BrowserClearEventQueue();
    if (!propagationOk) {
	return 0;
    }

    if ((XSetInputFocus(display, rootWindow, RevertToParent, CurrentTime)
		    != Success)
	    || (x11wasm_browserDisplay.focusWindow != rootWindow)) {
	return 0;
    }
    (void)XGetInputFocus(display, &returnedFocus, &returnedRevert);
    if ((returnedFocus != rootWindow) || (returnedRevert != RevertToParent)
	    || (XSetInputFocus(display, focusWindow, RevertToParent,
		    CurrentTime) != Success)) {
	return 0;
    }

    BrowserWindowRootOffset(pointerWindow, &rootX, &rootY);
    BrowserUpdatePointerState(pointerWindow, rootX + 1, rootY + 1, 0);
    memset(&event, 0, sizeof(event));
    event.type = ButtonPress;
    event.xbutton.display = display;
    event.xbutton.window = PointerWindow;
    event.xbutton.root = x11wasm_browserDisplay.rootWindow;
    event.xbutton.button = Button1;
    event.xbutton.x_root = rootX + 1;
    event.xbutton.y_root = rootY + 1;
    if ((XSendEvent(display, PointerWindow, False, ButtonPressMask, &event)
		    != True)
	    || !XCheckTypedEvent(display, ButtonPress, &received)
	    || (received.type != ButtonPress)
	    || (received.xany.window != PointerWindow)
	    || (received.xany.send_event != True)) {
	return 0;
    }

    BrowserClearEventQueue();
    BrowserWindowRootOffset(pointerWindow, &rootX, &rootY);
    BrowserUpdatePointerState(pointerWindow, rootX + 1, rootY + 1, 0);
    BrowserWindowRootOffset(focusWindow, &rootX, &rootY);
    if (XWarpPointer(display, None, focusWindow, 0, 0, 0, 0, 1, 1)
	    != Success) {
	return 0;
    }
    if (!BrowserPopEvent(&received, NULL)
	    || (received.type != LeaveNotify)
	    || (received.xany.window != pointerWindow)
	    || (received.xcrossing.x_root != rootX + 1)
	    || (received.xcrossing.y_root != rootY + 1)) {
	return 0;
    }
    if (!BrowserPopEvent(&received, NULL)
	    || (received.type != EnterNotify)
	    || (received.xany.window != focusWindow)
	    || (received.xcrossing.x != 1)
	    || (received.xcrossing.y != 1)) {
	return 0;
    }
    if (XPending(display) != 0
	    || XWarpPointer(display, None, focusWindow, 0, 0, 0, 0, 2, 1) != Success
	    || !BrowserPopEvent(&received, NULL)
	    || (received.type != MotionNotify)
	    || (received.xany.window != focusWindow)
	    || (received.xmotion.x != 2)
	    || (received.xmotion.y != 1)
	    || (x11wasm_browserDisplay.pointerWindow != focusWindow)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	return 0;
    }
    return 1;
}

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
    int status = BrowserXIGrabStatus(display, BrowserXiCoreKeyboard);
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
    BrowserXICoreGrabEnded(1);
    BrowserReleaseInputProcessing();
    return GrabSuccess;
}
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
    int status = BrowserXIGrabStatus(display, BrowserXiCorePointer);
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
    BrowserXICoreGrabEnded(0);
    BrowserReleaseInputProcessing();
    return GrabSuccess;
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

EMSCRIPTEN_KEEPALIVE int
XChangeActivePointerGrab(
    Display *display,
    unsigned int eventMask,
    Cursor cursor,
    Time time)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserValueOrError(&display, (long)eventMask,
	    BrowserPointerGrabEventMaskIsValid(eventMask),
	    X11_WASM_XREQ_CHANGE_ACTIVE_POINTER_GRAB)) {
	return Success;
    }
    if ((cursor != None) && (BrowserCursorResourceOrError(&display, cursor,
	    X11_WASM_XREQ_CHANGE_ACTIVE_POINTER_GRAB) == NULL)) {
	return Success;
    }
    if (!BrowserRequestTimeIsValid(time, x11wasm_browserDisplay.pointerGrabTime)) {
	return Success;
    }
    if (display == x11wasm_browserDisplay.pointerGrabClient
            && x11wasm_browserDisplay.pointerGrabWindow != None) {
	x11wasm_browserDisplay.pointerGrabEventMask = eventMask;
	BrowserSetPointerGrabCursor(cursor);
	BrowserSyncPointerGrabCursor();
	BrowserSyncPointerGrabState();
    }
    return XNoOp(display);
}

EMSCRIPTEN_KEEPALIVE int
XGrabButton(
    Display *display,
    unsigned int button,
    unsigned int modifiers,
    Window grabWindow,
    Bool ownerEvents,
    unsigned int eventMask,
    int pointerMode,
    int keyboardMode,
    Window confineTo,
    Cursor cursor)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserValueOrError(&display, (long)button,
	    BrowserPassiveGrabButtonIsValid(button),
	    X11_WASM_XREQ_GRAB_BUTTON)
	    || !BrowserValueOrError(&display, (long)modifiers,
		    BrowserPassiveGrabModifierMaskIsValid(modifiers),
		    X11_WASM_XREQ_GRAB_BUTTON)
	    || !BrowserValidateBool(&display, ownerEvents,
		    X11_WASM_XREQ_GRAB_BUTTON)
	    || !BrowserValueOrError(&display, (long)eventMask,
		    BrowserPointerGrabEventMaskIsValid(eventMask),
		    X11_WASM_XREQ_GRAB_BUTTON)
	    || !BrowserValueOrError(&display, pointerMode,
		    BrowserGrabModeIsValid(pointerMode),
		    X11_WASM_XREQ_GRAB_BUTTON)
	    || !BrowserValueOrError(&display, keyboardMode,
		    BrowserGrabModeIsValid(keyboardMode),
		    X11_WASM_XREQ_GRAB_BUTTON)) {
	return Success;
    }
    if (BrowserWindowResourceOrError(&display, grabWindow,
	    X11_WASM_XREQ_GRAB_BUTTON) == NULL) {
	return Success;
    }
    if ((confineTo != None) && (BrowserWindowResourceOrError(&display,
	    confineTo, X11_WASM_XREQ_GRAB_BUTTON) == NULL)) {
	return Success;
    }
    if ((cursor != None) && (BrowserCursorResourceOrError(&display, cursor,
	    X11_WASM_XREQ_GRAB_BUTTON) == NULL)) {
	return Success;
    }
    for (X11WasmPassiveButtonGrab *g = x11wasm_browserDisplay.passiveButtonGrabs; g; g = g->nextPtr) {
        if (g->client != display && BrowserPassiveButtonGrabMatchesUngrab(g, grabWindow, button, modifiers)) {
            BrowserReportXError(display, BadAccess, grabWindow, X11_WASM_XREQ_GRAB_BUTTON, 0);
            return Success;
        }
    }
    if (BrowserClientForDisplay(display)) {
	BrowserRemovePassiveButtonGrabs(display, grabWindow, button, modifiers);
	BrowserInstallPassiveButtonGrab(display, grabWindow, button, modifiers,
		ownerEvents, eventMask, pointerMode, keyboardMode, confineTo,
		cursor);
    }
    return XNoOp(display);
}

EMSCRIPTEN_KEEPALIVE int
XGrabKey(
    Display *display,
    int keycode,
    unsigned int modifiers,
    Window grabWindow,
    Bool ownerEvents,
    int pointerMode,
    int keyboardMode)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserValueOrError(&display, keycode,
	    BrowserPassiveGrabKeycodeIsValid(display, keycode),
	    X11_WASM_XREQ_GRAB_KEY)
	    || !BrowserValueOrError(&display, (long)modifiers,
		    BrowserPassiveGrabModifierMaskIsValid(modifiers),
		    X11_WASM_XREQ_GRAB_KEY)
	    || !BrowserValidateBool(&display, ownerEvents,
		    X11_WASM_XREQ_GRAB_KEY)
	    || !BrowserValueOrError(&display, pointerMode,
		    BrowserGrabModeIsValid(pointerMode),
		    X11_WASM_XREQ_GRAB_KEY)
	    || !BrowserValueOrError(&display, keyboardMode,
		    BrowserGrabModeIsValid(keyboardMode),
		    X11_WASM_XREQ_GRAB_KEY)) {
	return Success;
    }
    if (BrowserWindowResourceOrError(&display, grabWindow,
	    X11_WASM_XREQ_GRAB_KEY) == NULL) {
	return Success;
    }
    for (X11WasmPassiveKeyGrab *g = x11wasm_browserDisplay.passiveKeyGrabs; g; g = g->nextPtr) {
        if (g->client != display && BrowserPassiveKeyGrabMatchesUngrab(g, grabWindow, keycode, modifiers)) {
            BrowserReportXError(display, BadAccess, grabWindow, X11_WASM_XREQ_GRAB_KEY, 0);
            return Success;
        }
    }
    if (BrowserClientForDisplay(display)) {
	BrowserRemovePassiveKeyGrabs(display, grabWindow, keycode, modifiers);
	BrowserInstallPassiveKeyGrab(display, grabWindow, keycode, modifiers,
		ownerEvents, pointerMode, keyboardMode);
    }
    return XNoOp(display);
}

EMSCRIPTEN_KEEPALIVE int
XUngrabButton(
    Display *display,
    unsigned int button,
    unsigned int modifiers,
    Window grabWindow)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserValueOrError(&display, (long)button,
	    BrowserPassiveGrabButtonIsValid(button),
	    X11_WASM_XREQ_UNGRAB_BUTTON)
	    || !BrowserValueOrError(&display, (long)modifiers,
		    BrowserPassiveGrabModifierMaskIsValid(modifiers),
		    X11_WASM_XREQ_UNGRAB_BUTTON)) {
	return Success;
    }
    if (BrowserWindowResourceOrError(&display, grabWindow,
	    X11_WASM_XREQ_UNGRAB_BUTTON) == NULL) {
	return Success;
    }
    if (BrowserClientForDisplay(display)) {
	BrowserRemovePassiveButtonGrabs(display, grabWindow, button, modifiers);
    }
    return XNoOp(display);
}

EMSCRIPTEN_KEEPALIVE int
XUngrabKey(
    Display *display,
    int keycode,
    unsigned int modifiers,
    Window grabWindow)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserValueOrError(&display, keycode,
	    BrowserPassiveGrabKeycodeIsValid(display, keycode),
	    X11_WASM_XREQ_UNGRAB_KEY)
	    || !BrowserValueOrError(&display, (long)modifiers,
		    BrowserPassiveGrabModifierMaskIsValid(modifiers),
		    X11_WASM_XREQ_UNGRAB_KEY)) {
	return Success;
    }
    if (BrowserWindowResourceOrError(&display, grabWindow,
	    X11_WASM_XREQ_UNGRAB_KEY) == NULL) {
	return Success;
    }
    if (BrowserClientForDisplay(display)) {
	BrowserRemovePassiveKeyGrabs(display, grabWindow, keycode, modifiers);
    }
    return XNoOp(display);
}

EMSCRIPTEN_KEEPALIVE int
XUngrabKeyboard(
    Display *display,
    Time time)
{
    Time effectiveTime;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (display == x11wasm_browserDisplay.keyboardGrabClient
	    && BrowserRequestTimeIsValid(time, x11wasm_browserDisplay.keyboardGrabTime)
	    && (x11wasm_browserDisplay.keyboardGrabWindow != None)) {
	effectiveTime = BrowserRequestEffectiveTime(time);
	BrowserDeactivateKeyboardGrab();
	x11wasm_browserDisplay.keyboardGrabTime = effectiveTime;
    }
    return XNoOp(display);
}
EMSCRIPTEN_KEEPALIVE int
XUngrabPointer(
    Display *display,
    Time time)
{
    Time effectiveTime;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (display == x11wasm_browserDisplay.pointerGrabClient
	    && BrowserRequestTimeIsValid(time, x11wasm_browserDisplay.pointerGrabTime)
	    && (x11wasm_browserDisplay.pointerGrabWindow != None)) {
	effectiveTime = BrowserRequestEffectiveTime(time);
	BrowserDeactivatePointerGrab();
	x11wasm_browserDisplay.pointerGrabTime = effectiveTime;
    }
    return XNoOp(display);
}
int
XWarpPointer(
    Display *display,
    Window src,
    Window dest,
    int srcX,
    int srcY,
    unsigned int srcW,
    unsigned int srcH,
    int destX,
    int destY)
{
    int rootX;
    int rootY;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    (void)display;

    if (!BrowserValidateCard16(&display, (long)srcW, 1,
	    X11_WASM_XREQ_WARP_POINTER)
	    || !BrowserValidateCard16(&display, (long)srcH, 1,
		    X11_WASM_XREQ_WARP_POINTER)) {
	return Success;
    }

    X11WasmResource *source = NULL, *destination = NULL;
    if (src != None) {
        source = BrowserWindowResourceOrError(&display, src, X11_WASM_XREQ_WARP_POINTER);
        if (!source) return Success;
    }
    if (dest != None) {
        destination = BrowserWindowResourceOrError(&display, dest, X11_WASM_XREQ_WARP_POINTER);
        if (!destination) return Success;
    }

    int physicalX, physicalY;
    int screen = BrowserPhysicalPointerPosition(&physicalX, &physicalY);
    if (source) {
	int pointerX = 0;
	int pointerY = 0;
	long long srcRight;
	long long srcBottom;
        if (source->screen != screen) return Success;
        BrowserWindowCoordinatesFromRoot(src, physicalX,
		physicalY, &pointerX, &pointerY);
	if ((pointerX < 0) || (pointerY < 0)
		|| (pointerX >= (int)source->width)
		|| (pointerY >= (int)source->height)) {
	    return Success;
	}
	srcRight = (srcW == 0) ? (long long)source->width
		: (long long)srcX + (long long)srcW;
	srcBottom = (srcH == 0) ? (long long)source->height
		: (long long)srcY + (long long)srcH;
	if (((long long)pointerX < (long long)srcX)
		|| ((long long)pointerX >= srcRight)) {
	    return Success;
	}
	if (((long long)pointerY < (long long)srcY)
		|| ((long long)pointerY >= srcBottom)) {
	    return Success;
	}
    }

    if (destination) {
        screen = destination->screen;
	BrowserWindowRootOffset(dest, &rootX, &rootY);
	rootX += destX;
	rootY += destY;
    } else {
	rootX = physicalX + destX;
	rootY = physicalY + destY;
    }

    BrowserQueuePointerWarp(RootWindow(display, screen), rootX, rootY);
    return Success;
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

int
XChangeKeyboardControl(
    Display *display,
    unsigned long valueMask,
    XKeyboardControl *values)
{
    unsigned long validMask = KBKeyClickPercent | KBBellPercent | KBBellPitch
	    | KBBellDuration | KBLed | KBLedMode | KBKey
	    | KBAutoRepeatMode;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserValueOrError(&display, (long)(valueMask & ~validMask),
	    (valueMask & ~validMask) == 0UL,
	    X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL)) {
	return Success;
    }
    if ((valueMask != 0UL) && (values == NULL)) {
	(void)BrowserValueOrError(&display, 0, 0,
		X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL);
	return Success;
    }
    if (valueMask == 0UL) {
	return XNoOp(display);
    }
    if ((valueMask & KBKeyClickPercent)
	    && !BrowserValueOrError(&display, values->key_click_percent,
		    BrowserKeyboardPercentIsValid(values->key_click_percent),
		    X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL)) {
	return Success;
    }
    if ((valueMask & KBBellPercent)
	    && !BrowserValueOrError(&display, values->bell_percent,
		    BrowserKeyboardPercentIsValid(values->bell_percent),
		    X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL)) {
	return Success;
    }
    if ((valueMask & KBBellPitch)
	    && !BrowserValueOrError(&display, values->bell_pitch,
		    values->bell_pitch >= -1,
		    X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL)) {
	return Success;
    }
    if ((valueMask & KBBellDuration)
	    && !BrowserValueOrError(&display, values->bell_duration,
		    values->bell_duration >= -1,
		    X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL)) {
	return Success;
    }
    if (((valueMask & KBLed) && !(valueMask & KBLedMode))
	    || ((valueMask & KBKey) && !(valueMask & KBAutoRepeatMode))) {
	(void)BrowserReportXError(display, BadMatch, 0,
		X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL, 0);
	return Success;
    }
    if ((valueMask & KBLed)
	    && !BrowserValueOrError(&display, values->led,
		    (values->led >= 1) && (values->led <= 32),
		    X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL)) {
	return Success;
    }
    if ((valueMask & KBLedMode)
	    && !BrowserValueOrError(&display, values->led_mode,
		    (values->led_mode == LedModeOff)
		    || (values->led_mode == LedModeOn),
		    X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL)) {
	return Success;
    }
    if ((valueMask & KBKey)
	    && !BrowserValueOrError(&display, values->key,
		    (values->key >= display->min_keycode)
		    && (values->key <= display->max_keycode),
		    X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL)) {
	return Success;
    }
    if ((valueMask & KBAutoRepeatMode)
	    && !BrowserValueOrError(&display, values->auto_repeat_mode,
		    BrowserKeyboardAutoRepeatModeIsValid(
			    values->auto_repeat_mode),
		    X11_WASM_XREQ_CHANGE_KEYBOARD_CONTROL)) {
	return Success;
    }

    if (BrowserClientForDisplay(display) != NULL) {
	if (valueMask & KBKeyClickPercent) {
	    x11wasm_browserDisplay.keyClickPercent =
		    (values->key_click_percent == -1) ? 0
		    : values->key_click_percent;
	}
	if (valueMask & KBBellPercent) {
	    x11wasm_browserDisplay.bellPercent =
		    (values->bell_percent == -1) ? 50 : values->bell_percent;
	}
	if (valueMask & KBBellPitch) {
	    x11wasm_browserDisplay.bellPitch =
		    (values->bell_pitch == -1) ? 400
		    : (unsigned int)values->bell_pitch;
	}
	if (valueMask & KBBellDuration) {
	    x11wasm_browserDisplay.bellDuration =
		    (values->bell_duration == -1) ? 100
		    : (unsigned int)values->bell_duration;
	}
	if (valueMask & KBLedMode) {
	    unsigned long ledMask = (valueMask & KBLed)
		    ? 1UL << (values->led - 1) : 0xffffffffUL;

	    if (values->led_mode == LedModeOn) {
		x11wasm_browserDisplay.ledMask |= ledMask;
	    } else {
		x11wasm_browserDisplay.ledMask &= ~ledMask;
	    }
	}
	if (valueMask & KBAutoRepeatMode) {
	    int repeatOn = values->auto_repeat_mode != AutoRepeatModeOff;

	    if (valueMask & KBKey) {
		BrowserSetKeyBit(x11wasm_browserDisplay.autoRepeats,
			(unsigned int)values->key, repeatOn);
	    } else {
		x11wasm_browserDisplay.globalAutoRepeat = repeatOn
			? AutoRepeatModeOn : AutoRepeatModeOff;
	    }
	}
    }
    return XNoOp(display);
}

int
XAutoRepeatOff(
    Display *display)
{
    XKeyboardControl values;

    memset(&values, 0, sizeof(values));
    values.auto_repeat_mode = AutoRepeatModeOff;
    return XChangeKeyboardControl(display, KBAutoRepeatMode, &values);
}

int
XAutoRepeatOn(
    Display *display)
{
    XKeyboardControl values;

    memset(&values, 0, sizeof(values));
    values.auto_repeat_mode = AutoRepeatModeOn;
    return XChangeKeyboardControl(display, KBAutoRepeatMode, &values);
}

int
XGetKeyboardControl(
    Display *display,
    XKeyboardState *valuesReturn)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if ((BrowserClientForDisplay(display) != NULL) && (valuesReturn != NULL)) {
	valuesReturn->key_click_percent = x11wasm_browserDisplay.keyClickPercent;
	valuesReturn->bell_percent = x11wasm_browserDisplay.bellPercent;
	valuesReturn->bell_pitch = x11wasm_browserDisplay.bellPitch;
	valuesReturn->bell_duration = x11wasm_browserDisplay.bellDuration;
	valuesReturn->led_mask = x11wasm_browserDisplay.ledMask;
	valuesReturn->global_auto_repeat = x11wasm_browserDisplay.globalAutoRepeat;
	memcpy(valuesReturn->auto_repeats, x11wasm_browserDisplay.autoRepeats,
		sizeof(valuesReturn->auto_repeats));
    } else if (valuesReturn != NULL) {
	memset(valuesReturn, 0, sizeof(*valuesReturn));
    }
    return XNoOp(display);
}

int
XQueryKeymap(
    Display *display,
    char keysReturn[32])
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if ((BrowserClientForDisplay(display) != NULL) && (keysReturn != NULL)) {
	memcpy(keysReturn, x11wasm_browserDisplay.keymap, sizeof(x11wasm_browserDisplay.keymap));
    } else if (keysReturn != NULL) {
	memset(keysReturn, 0, 32);
    }
    return XNoOp(display);
}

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

int
XGetPointerControl(
    Display *display,
    int *accelNumeratorReturn,
    int *accelDenominatorReturn,
    int *thresholdReturn)
{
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

int
XGetPointerMapping(
    Display *display,
    unsigned char *mapReturn,
    int nmap)
{
    int count;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    count = (BrowserClientForDisplay(display) != NULL)
	    ? x11wasm_browserDisplay.pointerMapCount : 0;
    if ((BrowserClientForDisplay(display) != NULL) && (mapReturn != NULL)
	    && (nmap > 0)) {
	int copyCount = (nmap < count) ? nmap : count;

	memcpy(mapReturn, x11wasm_browserDisplay.pointerMap, (size_t)copyCount);
    }
    (void)XNoOp(display);
    return count;
}

unsigned int
BrowserPointerButtonMask(
    unsigned int button)
{
    switch (button) {
    case Button1:
	return Button1Mask;
    case Button2:
	return Button2Mask;
    case Button3:
	return Button3Mask;
    case Button4:
	return Button4Mask;
    case Button5:
	return Button5Mask;
    default:
	return 0;
    }
}

static int
BrowserPointerMappingIsBusy(
    const unsigned char *map,
    int nmap)
{
    int i;

    for (i = 0; i < nmap; i++) {
	unsigned int oldMask;
	unsigned int newMask;

	if (map[i] == x11wasm_browserDisplay.pointerMap[i]) {
	    continue;
	}
	oldMask = BrowserPointerButtonMask(x11wasm_browserDisplay.pointerMap[i]);
	newMask = BrowserPointerButtonMask(map[i]);
	if (x11wasm_browserDisplay.pointerState & (oldMask | newMask)) {
	    return 1;
	}
    }
    return 0;
}

int
XSetPointerMapping(
    Display *display,
    _Xconst unsigned char *map,
    int nmap)
{
    int i;
    int j;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if ((BrowserClientForDisplay(display) == NULL)
	    || ((nmap > 0) && (map == NULL))) {
	(void)XNoOp(display);
	return MappingFailed;
    }
    if (!BrowserValueOrError(&display, nmap,
	    nmap == x11wasm_browserDisplay.pointerMapCount,
	    X11_WASM_XREQ_SET_POINTER_MAPPING)) {
	/* Xlib reports the X error to its handler; no status reply was received. */
	return MappingSuccess;
    }
    for (i = 0; i < nmap; i++) {
	if (map[i] == 0) {
	    continue;
	}
	for (j = i + 1; j < nmap; j++) {
	    if (map[i] == map[j]) {
		(void)BrowserValueOrError(&display, (long)map[i], 0,
			X11_WASM_XREQ_SET_POINTER_MAPPING);
		return MappingSuccess;
	    }
	}
    }
    if (BrowserPointerMappingIsBusy(map, nmap)) {
	(void)XNoOp(display);
	return MappingBusy;
    }
    memcpy(x11wasm_browserDisplay.pointerMap, map, (size_t)nmap);
    (void)BrowserQueueMappingNotify(MappingPointer, 0, 0);
    (void)XNoOp(display);
    return MappingSuccess;
}

void
BrowserRecordPointerMotion(
    int rootX,
    int rootY,
    Time time)
{
    int index;

    BrowserInitDisplay();
    if (time == CurrentTime) {
	time = x11wasm_eventTime;
    }
    if (x11wasm_browserDisplay.motionHistoryCount < X11_WASM_MOTION_BUFFER_SIZE) {
	index = (x11wasm_browserDisplay.motionHistoryStart
		+ x11wasm_browserDisplay.motionHistoryCount)
		% X11_WASM_MOTION_BUFFER_SIZE;
	x11wasm_browserDisplay.motionHistoryCount++;
    } else {
	index = x11wasm_browserDisplay.motionHistoryStart;
	x11wasm_browserDisplay.motionHistoryStart =
		(x11wasm_browserDisplay.motionHistoryStart + 1)
		% X11_WASM_MOTION_BUFFER_SIZE;
    }
    x11wasm_browserDisplay.motionHistory[index].time = time;
    x11wasm_browserDisplay.motionHistory[index].screen = x11wasm_browserDisplay.pointerScreen;
    x11wasm_browserDisplay.motionHistory[index].rootX = rootX;
    x11wasm_browserDisplay.motionHistory[index].rootY = rootY;
}

static int
BrowserMotionEventInRange(
    Time time,
    Time start,
    Time stop)
{
    return (int32_t)(time - start) >= 0 && (int32_t)(stop - time) >= 0;
}

static int
BrowserMotionRecordMatchesWindow(
    X11WasmResource *resourcePtr,
    X11WasmMotionRecord *recordPtr,
    Time start,
    Time stop,
    int *xPtr,
    int *yPtr)
{
    int x;
    int y;

    if (recordPtr->screen != resourcePtr->screen
	    || !BrowserMotionEventInRange(recordPtr->time, start, stop)) {
	return 0;
    }
    BrowserWindowCoordinatesFromRoot((Window)resourcePtr->id, recordPtr->rootX,
	    recordPtr->rootY, &x, &y);
    int border = (int)resourcePtr->borderWidth;
    if (x < -border || y < -border || x >= (int)resourcePtr->width + border
            || y >= (int)resourcePtr->height + border) {
	return 0;
    }
    if (xPtr != NULL) {
	*xPtr = x;
    }
    if (yPtr != NULL) {
	*yPtr = y;
    }
    return 1;
}

XTimeCoord *
XGetMotionEvents(
    Display *display,
    Window window,
    Time start,
    Time stop,
    int *neventsReturn)
{
    X11WasmResource *resourcePtr;
    XTimeCoord *events;
    int count = 0;
    int i;
    int out = 0;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (neventsReturn != NULL) {
	*neventsReturn = 0;
    }
    start = BrowserRequestEffectiveTime(start);
    stop = BrowserRequestEffectiveTime(stop);
    resourcePtr = BrowserWindowResourceOrError(&display, window,
	    X11_WASM_XREQ_GET_MOTION_EVENTS);
    if (resourcePtr == NULL) {
	return NULL;
    }
    Time now = x11wasm_eventTime;
    if (start == CurrentTime) start = now;
    if (stop == CurrentTime || (int32_t)(stop - now) > 0) stop = now;
    if ((BrowserClientForDisplay(display) == NULL)
	    || (x11wasm_browserDisplay.motionHistoryCount == 0)
	    || (int32_t)(start - stop) > 0 || (int32_t)(start - now) > 0) {
	(void)XNoOp(display);
	return NULL;
    }
    for (i = 0; i < x11wasm_browserDisplay.motionHistoryCount; i++) {
	int index = (x11wasm_browserDisplay.motionHistoryStart + i)
		% X11_WASM_MOTION_BUFFER_SIZE;
	X11WasmMotionRecord *recordPtr =
		&x11wasm_browserDisplay.motionHistory[index];

	if (BrowserMotionRecordMatchesWindow(resourcePtr, recordPtr, start, stop,
		NULL, NULL)) {
	    count++;
	}
    }
    if (count == 0) {
	(void)XNoOp(display);
	return NULL;
    }
    events = (XTimeCoord *)ckalloc(sizeof(XTimeCoord) * (size_t)count);
    for (i = 0; i < x11wasm_browserDisplay.motionHistoryCount; i++) {
	int index = (x11wasm_browserDisplay.motionHistoryStart + i)
		% X11_WASM_MOTION_BUFFER_SIZE;
	X11WasmMotionRecord *recordPtr =
		&x11wasm_browserDisplay.motionHistory[index];
	int x;
	int y;

	if (!BrowserMotionRecordMatchesWindow(resourcePtr, recordPtr, start, stop,
		&x, &y)) {
	    continue;
	}
	events[out].time = recordPtr->time;
	events[out].x = BrowserClampShort(x);
	events[out].y = BrowserClampShort(y);
	out++;
    }
    if (neventsReturn != NULL) {
	*neventsReturn = count;
    }
    (void)XNoOp(display);
    return events;
}

int
BrowserFlushToJs(
    Display *display)
{
    (void)display;
    if (display == &x11wasm_browserDisplay.display) {
	x11wasm_browserDisplay.flushSerial++;
	BrowserSyncRequestState(display);
    }
    return X11WasmJsFlush();
}

void
BrowserSyncRequestState(
    Display *display)
{
    if (display == &x11wasm_browserDisplay.display) {
	(void)X11WasmJsSetRequestState(
		(unsigned int)LastKnownRequestProcessed(display),
		(unsigned int)x11wasm_browserDisplay.flushSerial,
		(unsigned int)x11wasm_browserDisplay.syncSerial);
    }
}

void
BrowserSyncSynchronizeState(
    Display *display)
{
    if (display == &x11wasm_browserDisplay.display) {
	(void)X11WasmJsSetSynchronizeState(x11wasm_primaryClient.synchronize != 0);
    }
}

int
BrowserSynchronizedAfterFunction(
    Display *display)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (display == &x11wasm_browserDisplay.display) {
	x11wasm_browserDisplay.syncSerial++;
    }
    return BrowserFlushToJs(display);
}

int
BrowserInvokeAfterFunction(
    Display *display)
{
    XAfterFunction afterFunction;
    int result;

    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client || client->closing || !client->afterFunction || client->runningAfterFunction) return Success;
    afterFunction = client->afterFunction;
    client->runningAfterFunction = 1;
    result = afterFunction(display);
    if (BrowserClientForDisplay(display) == client) client->runningAfterFunction = 0;
    return result;
}

int
BrowserCompleteRequest(
    Display *display,
    int flush)
{
    int result = Success;
    int afterResult;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    LastKnownRequestProcessed(display)++;
    if (flush) {
	result = BrowserFlushToJs(display);
    } else {
	BrowserSyncRequestState(display);
    }
    afterResult = BrowserInvokeAfterFunction(display);
    return (result != Success) ? result : afterResult;
}

int XFlush(Display *display)
{
    return BrowserCompleteRequest(display, 1);
}
int XSync(Display *display, Bool discard)
{
    int result;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    LastKnownRequestProcessed(display)++;
    if (display == &x11wasm_browserDisplay.display) {
	x11wasm_browserDisplay.syncSerial++;
    }
    result = BrowserFlushToJs(display);
    if (discard) {
	BrowserClearClientQueue(BrowserClientForDisplay(display));
    }
    return result;
}
int XNoOp(Display *display)
{
    return BrowserCompleteRequest(display, 0);
}
int XGrabServer(Display *display)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    if (!x11wasm_browserDisplay.serverGrabClient || x11wasm_browserDisplay.serverGrabClient == display) {
        x11wasm_browserDisplay.serverGrabClient = display;
	x11wasm_browserDisplay.serverGrabDepth++;
	BrowserSyncServerGrabState();
    }
    return XNoOp(display);
}
int XUngrabServer(Display *display)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    if (display == x11wasm_browserDisplay.serverGrabClient
            && x11wasm_browserDisplay.serverGrabDepth > 0) {
	if (--x11wasm_browserDisplay.serverGrabDepth == 0) x11wasm_browserDisplay.serverGrabClient = NULL;
	BrowserSyncServerGrabState();
    }
    int status = XFlush(display);
    WireServiceConnections();
    return status;
}

static int
BrowserChangeSaveSet(
    Display *display,
    Window window,
    int mode)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserValueOrError(&display, mode,
	    (mode == SetModeInsert) || (mode == SetModeDelete),
	    X11_WASM_XREQ_CHANGE_SAVE_SET)) {
	return Success;
    }
    X11WasmResource *resource = BrowserWindowResourceOrError(&display, window,
            X11_WASM_XREQ_CHANGE_SAVE_SET);
    if (!resource) return Success;
    BrowserClient *client = BrowserClientForDisplay(display);
    if (!client) return Success;
    if (resource->clientSerial == client->id) {
        BrowserReportXError(display, BadMatch, window, X11_WASM_XREQ_CHANGE_SAVE_SET, 0);
        return Success;
    }
    BrowserSaveWindow(client, window, mode == SetModeInsert);
    WireServiceConnections();
    return XNoOp(display);
}

int
XChangeSaveSet(
    Display *display,
    Window window,
    int mode)
{
    return BrowserChangeSaveSet(display, window, mode);
}

int
XAddToSaveSet(
    Display *display,
    Window window)
{
    return BrowserChangeSaveSet(display, window, SetModeInsert);
}

int
XRemoveFromSaveSet(
    Display *display,
    Window window)
{
    return BrowserChangeSaveSet(display, window, SetModeDelete);
}

int
XSetCloseDownMode(
    Display *display,
    int mode)
{
    if (!BrowserValueOrError(&display, mode, mode >= DestroyAll && mode <= RetainTemporary,
            X11_WASM_XREQ_SET_CLOSE_DOWN_MODE)) return Success;
    BrowserClient *client = BrowserClientForDisplay(display);
    if (client) client->closeMode = mode;
    return XNoOp(display);
}

int
XKillClient(
    Display *display,
    XID resource)
{
    X11WasmResource *resourcePtr;
    X11WasmTrackedGC *gcPtr;
    unsigned long clientSerial;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    resourcePtr = (resource != AllTemporary) ? X11WasmFindResource(resource)
	    : NULL;
    gcPtr = ((resource != AllTemporary) && (resourcePtr == NULL))
	    ? BrowserTrackedGCForGContext((GContext)resource) : NULL;
    if ((resource != AllTemporary) && (resourcePtr == NULL)
	    && (gcPtr == NULL)) {
	(void)BrowserValueOrError(&display, (long)resource, 0,
		X11_WASM_XREQ_KILL_CLIENT);
	return Success;
    }
    if (resource == AllTemporary) {
        BrowserDeleteRetainedResources(True);
    } else {
        clientSerial = resourcePtr ? resourcePtr->clientSerial : gcPtr->clientSerial;
        for (BrowserClient *c = &x11wasm_primaryClient; c; c = c->next) {
            if (c->id == clientSerial) {
                /* An explicit KillClient is processed on the requesting connection. */
                BrowserCloseClientDisplay(c);
                return Success;
            }
        }
        BrowserDeleteClientResources(clientSerial);
    }
    return XNoOp(display);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestTemporaryResourceKill(void)
{
    Display *display = &x11wasm_browserDisplay.display;
    int screen;
    Window destroyWindow = None;
    Window permanentWindow = None;
    Display *savedOwner = NULL;
    Window saveSetParent = None;
    Window saveSetWindow = None;
    Window specificWindow = None;
    Window activeWindow = None;
    Window retainedKillWindow = None;
    Window temporaryWindow = None;
    Pixmap specificPixmap = None;
    Pixmap activePixmap = None;
    Pixmap temporaryPixmap = None;
    Colormap temporaryColormap = None;
    GC specificGC = NULL;
    GC activeGC = NULL;
    GC retainedKillGC = NULL;
    GC temporaryGC = NULL;
    GContext specificGContext = None;
    GContext activeGContext = None;
    GContext retainedKillGContext = None;
    GContext temporaryGContext = None;
    Font specificFont = None;
    Font temporaryFont = None;
    X11WasmResource *resourcePtr;
    int result = 0;

    BrowserInitDisplay();
    screen = DefaultScreen(display);
    (void)XSetCloseDownMode(display, DestroyAll);

    destroyWindow = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0,
	    11, 11, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL);
    if ((destroyWindow == None)
	    || (XCloseDisplay(display) != Success)
	    || (X11WasmFindResource((XID)destroyWindow) != NULL)) {
	goto cleanup;
    }

    permanentWindow = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0,
	    11, 11, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL);
    if ((permanentWindow == None)
	    || (XSetCloseDownMode(display, RetainPermanent) != Success)
	    || (XCloseDisplay(display) != Success)) {
	goto cleanup;
    }
    resourcePtr = X11WasmFindResource((XID)permanentWindow);
    if ((resourcePtr == NULL) || !resourcePtr->retained
	    || resourcePtr->temporary
	    || (XKillClient(display, AllTemporary) != Success)
	    || (X11WasmFindResource((XID)permanentWindow) == NULL)) {
	goto cleanup;
    }
    specificWindow = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 2, 2,
	    13, 13, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL);
    specificPixmap = XCreatePixmap(display, x11wasm_browserDisplay.rootWindow, 3, 3,
	    DefaultDepth(display, screen));
    specificFont = XLoadFont(display, "fixed");
    specificGC = (specificWindow != None)
	    ? XCreateGC(display, specificWindow, 0, NULL) : NULL;
    specificGContext = XGContextFromGC(specificGC);
    if ((specificWindow == None) || (specificPixmap == None)
	    || (specificFont == None) || (specificGC == NULL)
	    || (specificGContext == None)
	    || (XSetCloseDownMode(display, RetainPermanent) != Success)
	    || (XCloseDisplay(display) != Success)) {
	goto cleanup;
    }
    resourcePtr = X11WasmFindResource((XID)specificWindow);
    if ((resourcePtr == NULL) || !resourcePtr->retained
	    || resourcePtr->temporary) {
	goto cleanup;
    }
    if (XKillClient(display, (XID)specificGContext) != Success) {
	goto cleanup;
    }
    specificGC = NULL;
    if ((X11WasmFindResource((XID)specificWindow) != NULL)
	    || (X11WasmFindResource((XID)specificPixmap) != NULL)
	    || (X11WasmFindResource((XID)specificFont) != NULL)
	    || (BrowserTrackedGCForGContext(specificGContext) != NULL)
	    || (X11WasmFindResource((XID)permanentWindow) == NULL)) {
	goto cleanup;
    }

    display = XOpenDisplay(NULL);  /* Reopen after the preceding close. */
    savedOwner = XOpenDisplay(NULL);
    if (!savedOwner) goto cleanup;
    saveSetParent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0,
	    24, 24, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL);
    saveSetWindow = XCreateWindow(savedOwner, saveSetParent, 2, 3, 12, 12, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    resourcePtr = X11WasmFindResource((XID)saveSetWindow);
    if ((saveSetParent == None) || (saveSetWindow == None)
	    || (XAddToSaveSet(display, saveSetWindow) != Success)
	    || (resourcePtr == NULL)
	    || (XRemoveFromSaveSet(display, saveSetWindow) != Success)
	    || (XChangeSaveSet(display, saveSetWindow, SetModeInsert)
		    != Success)
	    || (XCloseDisplay(display) != Success)
	    || (X11WasmFindResource((XID)saveSetParent) != NULL)) {
	goto cleanup;
    }
    resourcePtr = X11WasmFindResource((XID)saveSetWindow);
    if ((resourcePtr == NULL) || (resourcePtr->parent != x11wasm_browserDisplay.rootWindow)
	    || (resourcePtr->parentPtr != &x11wasm_browserDisplay.rootResource)
	    || (resourcePtr->x != 2) || (resourcePtr->y != 3)
	    || !resourcePtr->mapped || resourcePtr->display != savedOwner) {
	goto cleanup;
    }

    if (XSetCloseDownMode(display, RetainTemporary) != Success) {
	goto cleanup;
    }
    temporaryWindow = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 1, 1,
	    12, 12, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL);
    temporaryPixmap = XCreatePixmap(display, x11wasm_browserDisplay.rootWindow, 2, 2,
	    DefaultDepth(display, screen));
    temporaryColormap = XCreateColormap(display, x11wasm_browserDisplay.rootWindow,
	    DefaultVisual(display, screen), AllocNone);
    temporaryFont = XLoadFont(display, "fixed");
    temporaryGC = (temporaryWindow != None) ? XCreateGC(display,
	    temporaryWindow, 0, NULL) : NULL;
    temporaryGContext = XGContextFromGC(temporaryGC);
    if ((temporaryWindow == None) || (temporaryPixmap == None)
	    || (temporaryColormap == None) || (temporaryFont == None)
	    || (temporaryGC == NULL) || (temporaryGContext == None)) {
	goto cleanup;
    }
    if (XCloseDisplay(display) != Success) {
	goto cleanup;
    }
    resourcePtr = X11WasmFindResource((XID)temporaryWindow);
    if ((resourcePtr == NULL) || !resourcePtr->retained
	    || !resourcePtr->temporary) {
	goto cleanup;
    }
    resourcePtr = X11WasmFindResource((XID)temporaryPixmap);
    if ((resourcePtr == NULL) || !resourcePtr->retained
	    || !resourcePtr->temporary) {
	goto cleanup;
    }
    resourcePtr = X11WasmFindResource((XID)temporaryColormap);
    if ((resourcePtr == NULL) || !resourcePtr->retained
	    || !resourcePtr->temporary) {
	goto cleanup;
    }
    resourcePtr = X11WasmFindResource((XID)temporaryFont);
    if ((resourcePtr == NULL) || !resourcePtr->retained
	    || !resourcePtr->temporary) {
	goto cleanup;
    }
    if ((BrowserTrackedGCForGContext(temporaryGContext) == NULL)
	    || !BrowserTrackedGCForGContext(temporaryGContext)->retained
	    || !BrowserTrackedGCForGContext(temporaryGContext)->temporary) {
	goto cleanup;
    }
    if (XKillClient(display, AllTemporary) != Success) {
	goto cleanup;
    }
    temporaryGC = NULL;
    if ((X11WasmFindResource((XID)temporaryWindow) != NULL)
	    || (X11WasmFindResource((XID)temporaryPixmap) != NULL)
	    || (X11WasmFindResource((XID)temporaryColormap) != NULL)
	    || (X11WasmFindResource((XID)temporaryFont) != NULL)
	    || (BrowserTrackedGCForGContext(temporaryGContext) != NULL)
	    || (X11WasmFindResource((XID)permanentWindow) == NULL)) {
	goto cleanup;
    }
    if (XSetCloseDownMode(display, RetainTemporary) != Success) {
	goto cleanup;
    }
    retainedKillWindow = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 2, 2,
	    10, 10, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL);
    retainedKillGC = (retainedKillWindow != None) ? XCreateGC(display,
	    retainedKillWindow, 0, NULL) : NULL;
    retainedKillGContext = XGContextFromGC(retainedKillGC);
    if ((retainedKillWindow == None) || (retainedKillGC == NULL)
	    || (retainedKillGContext == None)
	    || (XKillClient(display, (XID)retainedKillWindow) != Success)) {
	goto cleanup;
    }
    resourcePtr = X11WasmFindResource((XID)retainedKillWindow);
    if ((resourcePtr == NULL) || !resourcePtr->retained
	    || !resourcePtr->temporary
	    || (BrowserTrackedGCForGContext(retainedKillGContext) == NULL)
	    || !BrowserTrackedGCForGContext(retainedKillGContext)->retained
	    || !BrowserTrackedGCForGContext(retainedKillGContext)->temporary) {
	goto cleanup;
    }
    if (XKillClient(display, AllTemporary) != Success) {
	goto cleanup;
    }
    retainedKillGC = NULL;
    if ((X11WasmFindResource((XID)retainedKillWindow) != NULL)
	    || (BrowserTrackedGCForGContext(retainedKillGContext) != NULL)) {
	goto cleanup;
    }
    activeWindow = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 3, 3,
	    12, 12, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL);
    activePixmap = XCreatePixmap(display, x11wasm_browserDisplay.rootWindow, 2, 2,
	    DefaultDepth(display, screen));
    activeGC = (activeWindow != None) ? XCreateGC(display, activeWindow, 0,
	    NULL) : NULL;
    activeGContext = XGContextFromGC(activeGC);
    if ((activeWindow == None) || (activePixmap == None) || (activeGC == NULL)
	    || (activeGContext == None)) {
	goto cleanup;
    }
    if (XKillClient(display, (XID)activeWindow) != Success) {
	goto cleanup;
    }
    activeGC = NULL;
    if ((X11WasmFindResource((XID)activeWindow) != NULL)
	    || (X11WasmFindResource((XID)activePixmap) != NULL)
	    || (BrowserTrackedGCForGContext(activeGContext) != NULL)
	    || (X11WasmFindResource((XID)permanentWindow) == NULL)
	    || (X11WasmFindResource((XID)saveSetWindow) == NULL)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    (void)XSetCloseDownMode(display, DestroyAll);
    if (X11WasmFindResource((XID)destroyWindow) != NULL) {
	(void)XDestroyWindow(display, destroyWindow);
    }
    if (X11WasmFindResource((XID)saveSetWindow) != NULL) {
	(void)XDestroyWindow(display, saveSetWindow);
    }
    if (X11WasmFindResource((XID)saveSetParent) != NULL) {
	(void)XDestroyWindow(display, saveSetParent);
    }
    if (specificGC != NULL) {
	(void)XFreeGC(display, specificGC);
    }
    if (X11WasmFindResource((XID)specificFont) != NULL) {
	(void)XUnloadFont(display, specificFont);
    }
    if (X11WasmFindResource((XID)specificPixmap) != NULL) {
	(void)XFreePixmap(display, specificPixmap);
    }
    if (X11WasmFindResource((XID)specificWindow) != NULL) {
	(void)XDestroyWindow(display, specificWindow);
    }
    if (activeGC != NULL) {
	(void)XFreeGC(display, activeGC);
    }
    if (retainedKillGC != NULL) {
	(void)XFreeGC(display, retainedKillGC);
    }
    if (temporaryGC != NULL) {
	(void)XFreeGC(display, temporaryGC);
    }
    if (X11WasmFindResource((XID)activePixmap) != NULL) {
	(void)XFreePixmap(display, activePixmap);
    }
    if (X11WasmFindResource((XID)activeWindow) != NULL) {
	(void)XDestroyWindow(display, activeWindow);
    }
    if (X11WasmFindResource((XID)retainedKillWindow) != NULL) {
	(void)XDestroyWindow(display, retainedKillWindow);
    }
    if (X11WasmFindResource((XID)temporaryFont) != NULL) {
	(void)XUnloadFont(display, temporaryFont);
    }
    if (X11WasmFindResource((XID)temporaryColormap) != NULL) {
	(void)XFreeColormap(display, temporaryColormap);
    }
    if (X11WasmFindResource((XID)temporaryPixmap) != NULL) {
	(void)XFreePixmap(display, temporaryPixmap);
    }
    if (X11WasmFindResource((XID)temporaryWindow) != NULL) {
	(void)XDestroyWindow(display, temporaryWindow);
    }
    if (X11WasmFindResource((XID)permanentWindow) != NULL) {
	(void)XDestroyWindow(display, permanentWindow);
    }
    if (savedOwner) XCloseDisplay(savedOwner);
    return result;
}

void
XSetAuthorization(
    char *name,
    int nameLength,
    char *data,
    int dataLength)
{
    (void)name;
    (void)nameLength;
    (void)data;
    (void)dataLength;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestCompleteRequests(
    int noOpCount,
    int flushCount,
    int syncCount,
    int discard)
{
    int i;
    int result;

    BrowserInitDisplay();
    if ((noOpCount < 0) || (flushCount < 0) || (syncCount < 0)
	    || (noOpCount > 16) || (flushCount > 16) || (syncCount > 16)) {
	return BadValue;
    }
    for (i = 0; i < noOpCount; i++) {
	result = XNoOp(&x11wasm_browserDisplay.display);
	if (result != Success) {
	    return result;
	}
    }
    for (i = 0; i < flushCount; i++) {
	result = XFlush(&x11wasm_browserDisplay.display);
	if (result != Success) {
	    return result;
	}
    }
    for (i = 0; i < syncCount; i++) {
	result = XSync(&x11wasm_browserDisplay.display, discard ? True : False);
	if (result != Success) {
	    return result;
	}
    }
    return Success;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSetServerGrabDepth(int depth)
{
    BrowserInitDisplay();
    if ((depth < 0) || (depth > 16)) {
	return BadValue;
    }
    while (x11wasm_browserDisplay.serverGrabDepth > depth) {
	(void)XUngrabServer(&x11wasm_browserDisplay.display);
    }
    while (x11wasm_browserDisplay.serverGrabDepth < depth) {
	(void)XGrabServer(&x11wasm_browserDisplay.display);
    }
    return Success;
}

int XForceScreenSaver(Display *display, int mode)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    if ((mode != ScreenSaverReset) && (mode != ScreenSaverActive)) {
	(void)BrowserValueOrError(&display, mode, 0,
		X11_WASM_XREQ_FORCE_SCREEN_SAVER);
	return Success;
    }
    if (BrowserClientForDisplay(display) != NULL) {
	BrowserForceScreenSaverMode(mode);
    }
    return XNoOp(display);
}
int XActivateScreenSaver(Display *display)
{ return XForceScreenSaver(display, ScreenSaverActive); }
int XResetScreenSaver(Display *display)
{ return XForceScreenSaver(display, ScreenSaverReset); }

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

int
XGetScreenSaver(
    Display *display,
    int *timeoutReturn,
    int *intervalReturn,
    int *preferBlankingReturn,
    int *allowExposuresReturn)
{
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

Bool
XScreenSaverQueryExtension(
    Display *display,
    int *eventBaseReturn,
    int *errorBaseReturn)
{
    return XQueryExtension(display, ScreenSaverName, NULL, eventBaseReturn,
	    errorBaseReturn);
}

Status
XScreenSaverQueryVersion(
    Display *display,
    int *majorVersionReturn,
    int *minorVersionReturn)
{
    (void)display;
    if (majorVersionReturn != NULL) {
	*majorVersionReturn = ScreenSaverMajorVersion;
    }
    if (minorVersionReturn != NULL) {
	*minorVersionReturn = ScreenSaverMinorVersion;
    }
    return True;
}

XScreenSaverInfo *
XScreenSaverAllocInfo(void)
{
    XScreenSaverInfo *infoPtr;

    infoPtr = (XScreenSaverInfo *)ckalloc(sizeof(XScreenSaverInfo));
    memset(infoPtr, 0, sizeof(XScreenSaverInfo));
    return infoPtr;
}

Status
XScreenSaverQueryInfo(
    Display *display,
    Drawable drawable,
    XScreenSaverInfo *infoPtr)
{
    X11WasmResource *resourcePtr;
    unsigned long idle;
    unsigned long elapsed;
    unsigned long timeout;

    if (infoPtr == NULL) {
	return False;
    }
    resourcePtr = BrowserDrawableResourceOrError(&display, drawable,
	    X11_WASM_XREQ_GET_SCREEN_SAVER);
    if (resourcePtr == NULL) {
	return False;
    }
    idle = BrowserScreenSaverIdle();
    timeout = (unsigned long)x11wasm_browserDisplay.screenSaverTimeout * 1000UL;
    memset(infoPtr, 0, sizeof(*infoPtr));
    infoPtr->window = (Window)resourcePtr->id;
    infoPtr->kind = ScreenSaverInternal;
    if (x11wasm_browserDisplay.screenSaverActive) {
	infoPtr->state = ScreenSaverOn;
	infoPtr->til_or_since = (idle >= x11wasm_browserDisplay.screenSaverActivatedIdle)
		? (idle - x11wasm_browserDisplay.screenSaverActivatedIdle) : 0UL;
    } else if (x11wasm_browserDisplay.screenSaverTimeout == 0) {
	infoPtr->state = ScreenSaverDisabled;
	infoPtr->til_or_since = 0UL;
    } else {
	infoPtr->state = ScreenSaverOff;
	elapsed = (idle >= x11wasm_browserDisplay.screenSaverTimerResetIdle)
		? (idle - x11wasm_browserDisplay.screenSaverTimerResetIdle) : 0UL;
	infoPtr->til_or_since = (timeout > elapsed) ? (timeout - elapsed) : 0UL;
    }
    infoPtr->idle = idle;
    BrowserClient *client = BrowserClientForDisplay(display);
    infoPtr->eventMask = client ? client->screenSaverMask : 0;
    return True;
}

void
XScreenSaverSelectInput(
    Display *display,
    Drawable drawable,
    unsigned long eventMask)
{
    X11WasmResource *resourcePtr;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    resourcePtr = X11WasmFindResource(drawable);
    if ((resourcePtr == NULL)
	    || ((resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
		    && (resourcePtr->type != X11_WASM_RESOURCE_PIXMAP))
	    || ((resourcePtr->type == X11_WASM_RESOURCE_WINDOW)
		    && (resourcePtr->c_class == InputOnly))) {
	(void)BrowserReportXError(display, BadDrawable, (XID)drawable,
		X11_WASM_SCREENSAVER_MAJOR_OPCODE,
		X11_WASM_SCREENSAVER_SELECT_INPUT_MINOR_OPCODE);
	return;
    }
    if (!BrowserScreenSaverEventMaskIsValid(eventMask)) {
	(void)BrowserReportXError(display, BadValue, (XID)eventMask,
		X11_WASM_SCREENSAVER_MAJOR_OPCODE,
		X11_WASM_SCREENSAVER_SELECT_INPUT_MINOR_OPCODE);
	return;
    }
    BrowserClient *client = BrowserClientForDisplay(display);
    if (client) client->screenSaverMask = eventMask;
}

void
XScreenSaverSuspend(
    Display *display,
    Bool suspend)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    BrowserClient *client = BrowserClientForDisplay(display);
    if (client) {
	if (suspend) {
	    if (x11wasm_browserDisplay.screenSaverSuspendCount < INT_MAX) {
		x11wasm_browserDisplay.screenSaverSuspendCount++;
                client->saverSuspensions++;
	    }
	    if (x11wasm_browserDisplay.screenSaverSuspendCount == 1) {
		(void)X11WasmJsSetScreenSaverSuspended(True);
	    }
	} else if (client->saverSuspensions > 0) {
	    client->saverSuspensions--;
            x11wasm_browserDisplay.screenSaverSuspendCount--;
	    if (x11wasm_browserDisplay.screenSaverSuspendCount == 0) {
		if (!x11wasm_browserDisplay.screenSaverActive) {
		    x11wasm_browserDisplay.screenSaverTimerResetIdle =
			    BrowserScreenSaverIdle();
		}
		(void)X11WasmJsSetScreenSaverSuspended(False);
	    }
	}
    }
    (void)XNoOp(display);
}

static Window
BrowserScreenSaverRootWindow(
    Display **displayPtr,
    int screen)
{
    Display *display = *displayPtr;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	*displayPtr = display;
    }
    BrowserInitDisplay();
    if ((screen < 0) || (screen >= ScreenCount(display))) {
	return None;
    }
    return RootWindow(display, screen);
}

Status
XScreenSaverRegister(
    Display *display,
    int screen,
    XID xid,
    Atom type)
{
    Window root;
    Atom property;
    uint32_t value = (uint32_t)xid;

    root = BrowserScreenSaverRootWindow(&display, screen);
    if (root == None) {
	return False;
    }
    property = XInternAtom(display, ScreenSaverPropertyName, False);
    if (property == None) {
	return False;
    }
    return XChangeProperty(display, root, property, type, 32,
	    PropModeReplace, (const unsigned char *)&value, 1) == Success;
}

Status
XScreenSaverUnregister(
    Display *display,
    int screen)
{
    Window root;
    Atom property;

    root = BrowserScreenSaverRootWindow(&display, screen);
    if (root == None) {
	return False;
    }
    property = XInternAtom(display, ScreenSaverPropertyName, False);
    if (property == None) {
	return False;
    }
    return XDeleteProperty(display, root, property) == Success;
}

Status
XScreenSaverGetRegistered(
    Display *display,
    int screen,
    XID *xidPtr,
    Atom *typePtr)
{
    Window root;
    Atom property;
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = NULL;
    int status;
    uint32_t value;

    root = BrowserScreenSaverRootWindow(&display, screen);
    if (root == None) {
	return False;
    }
    property = XInternAtom(display, ScreenSaverPropertyName, False);
    if (property == None) {
	return False;
    }
    status = XGetWindowProperty(display, root, property, 0, 1, False,
	    AnyPropertyType, &actualType, &actualFormat, &nitems,
	    &bytesAfter, &data);
    if ((status != Success) || (actualFormat != 32) || (nitems != 1)
	    || (bytesAfter != 0) || (data == NULL)) {
	if (data != NULL) {
	    XFree(data);
	}
	return False;
    }
    memcpy(&value, data, sizeof(value));
    XFree(data);
    if (xidPtr != NULL) {
	*xidPtr = (XID)value;
    }
    if (typePtr != NULL) {
	*typePtr = actualType;
    }
    return True;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSetScreenSaverSettings(int enabled)
{
    BrowserInitDisplay();
    if (!enabled) {
	return XSetScreenSaver(&x11wasm_browserDisplay.display, -1, -1,
		DefaultBlanking, DefaultExposures);
    }
    return XSetScreenSaver(&x11wasm_browserDisplay.display, 120, 30,
	    PreferBlanking, AllowExposures);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSetScreenSaverWakeLock(int enabled)
{
    BrowserInitDisplay();
    if (!enabled) {
	return XSetScreenSaver(&x11wasm_browserDisplay.display, -1, -1,
		DefaultBlanking, DefaultExposures);
    }
    return XSetScreenSaver(&x11wasm_browserDisplay.display, 120, 30,
	    DontPreferBlanking, AllowExposures);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSuspendScreenSaver(int suspended)
{
    BrowserInitDisplay();
    XScreenSaverSuspend(&x11wasm_browserDisplay.display, suspended ? True : False);
    return Success;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestScreenSaverRegistration(void)
{
    Display *display = &x11wasm_browserDisplay.display;
    Atom property;
    Atom type;
    Atom actualType = None;
    XID actualXid = None;
    Atom *properties = NULL;
    int propertyCount = 0;
    int found = 0;
    int i;
    int result = 0;

    BrowserInitDisplay();
    property = XInternAtom(display, ScreenSaverPropertyName, False);
    type = XInternAtom(display, "_X11_WASM_TEST_SCREEN_SAVER", False);
    if ((property == None) || (type == None)
	    || (ScreenSaverCycle != 2) || (ScreenSaverDisabled != 3)
	    || (ScreenSaverNumberEvents != 1)) {
	goto cleanup;
    }
    if (XScreenSaverUnregister(display, DefaultScreen(display)) != True) {
	goto cleanup;
    }
    if (XScreenSaverGetRegistered(display, DefaultScreen(display),
	    &actualXid, &actualType) != False) {
	goto cleanup;
    }
    if (XScreenSaverRegister(display, DefaultScreen(display),
	    x11wasm_browserDisplay.rootWindow, type) != True) {
	goto cleanup;
    }
    if ((XScreenSaverGetRegistered(display, DefaultScreen(display),
		    &actualXid, &actualType) != True)
	    || (actualXid != x11wasm_browserDisplay.rootWindow)
	    || (actualType != type)) {
	goto cleanup;
    }
    properties = XListProperties(display, x11wasm_browserDisplay.rootWindow,
	    &propertyCount);
    for (i = 0; i < propertyCount; i++) {
	if (properties[i] == property) {
	    found = 1;
	    break;
	}
    }
    if (!found) {
	goto cleanup;
    }
    if (XScreenSaverUnregister(display, DefaultScreen(display)) != True) {
	goto cleanup;
    }
    if (XScreenSaverGetRegistered(display, DefaultScreen(display),
	    &actualXid, &actualType) != False) {
	goto cleanup;
    }
    result = 1;

cleanup:
    if (properties != NULL) {
	XFree(properties);
    }
    (void)XScreenSaverUnregister(display, DefaultScreen(display));
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestForceScreenSaverState(void)
{
    Display *display = &x11wasm_browserDisplay.display;
    XEvent event;
    XScreenSaverInfo info;
    XScreenSaverNotifyEvent *notifyPtr;
    XErrorHandler oldHandler;
    int eventBase = -1;
    int errorBase = -1;
    int eventType;
    unsigned int keycode;
    int result = 0;

    BrowserInitDisplay();
    (void)XResetScreenSaver(display);
    XScreenSaverSelectInput(display, x11wasm_browserDisplay.rootWindow, 0);
    BrowserClearEventQueue();
    if ((XScreenSaverQueryExtension(display, &eventBase, &errorBase) != True)
	    || (eventBase != X11_WASM_SCREENSAVER_EVENT_BASE)
	    || (errorBase != 0)) {
	goto cleanup;
    }
    eventType = eventBase + ScreenSaverNotify;
    if ((XSetScreenSaver(display, 120, 30, PreferBlanking, AllowExposures)
		    != Success)
	    || (XScreenSaverQueryInfo(display, x11wasm_browserDisplay.rootWindow,
		    &info) != True)
	    || (info.window != x11wasm_browserDisplay.rootWindow)
	    || (info.state != ScreenSaverOff)
	    || (info.kind != ScreenSaverInternal)
	    || (info.eventMask != 0UL)
	    || (info.til_or_since > 120000UL)) {
	goto cleanup;
    }

    XScreenSaverSuspend(display, True);
    XScreenSaverSuspend(display, True);
    if (x11wasm_browserDisplay.screenSaverSuspendCount != 2) {
	goto cleanup;
    }
    XScreenSaverSuspend(display, False);
    if ((x11wasm_browserDisplay.screenSaverSuspendCount != 1)
	    || (XScreenSaverQueryInfo(display, x11wasm_browserDisplay.rootWindow,
		    &info) != True)
	    || (info.state != ScreenSaverOff)
	    || (XActivateScreenSaver(display) != Success)
	    || (XScreenSaverQueryInfo(display, x11wasm_browserDisplay.rootWindow,
		    &info) != True)
	    || (info.state != ScreenSaverOn)) {
	goto cleanup;
    }
    XScreenSaverSuspend(display, False);
    if (x11wasm_browserDisplay.screenSaverSuspendCount != 0) {
	goto cleanup;
    }
    (void)XResetScreenSaver(display);

    XScreenSaverSelectInput(display, x11wasm_browserDisplay.rootWindow,
	    ScreenSaverNotifyMask);
    if ((XScreenSaverQueryInfo(display, x11wasm_browserDisplay.rootWindow,
		    &info) != True)
	    || (info.eventMask != ScreenSaverNotifyMask)) {
	goto cleanup;
    }
    oldHandler = XSetErrorHandler(BrowserTestXErrorHandler);
    x11wasm_browserTestLastErrorCode = Success;
    x11wasm_browserTestLastRequestCode = 0;
    x11wasm_browserTestLastResourceId = None;
    x11wasm_browserTestLastSerial = 0;
    XScreenSaverSelectInput(display, x11wasm_browserDisplay.rootWindow,
	    ScreenSaverNotifyMask | (1UL << 7));
    (void)XSetErrorHandler(oldHandler);
    if ((x11wasm_browserTestLastErrorCode != BadValue)
	    || (x11wasm_browserTestLastRequestCode != X11_WASM_SCREENSAVER_MAJOR_OPCODE)
	    || (x11wasm_browserTestLastResourceId != (XID)(ScreenSaverNotifyMask
		    | (1UL << 7)))) {
	goto cleanup;
    }
    if ((XScreenSaverQueryInfo(display, x11wasm_browserDisplay.rootWindow,
		    &info) != True)
	    || (info.eventMask != ScreenSaverNotifyMask)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if ((XActivateScreenSaver(display) != Success)
	    || (XCheckTypedEvent(display, eventType, &event) != True)) {
	goto cleanup;
    }
    notifyPtr = (XScreenSaverNotifyEvent *)&event;
    if ((notifyPtr->window != x11wasm_browserDisplay.rootWindow)
	    || (notifyPtr->root != x11wasm_browserDisplay.rootWindow)
	    || (notifyPtr->state != ScreenSaverOn)
	    || (notifyPtr->kind != ScreenSaverInternal)
	    || (notifyPtr->forced != True)) {
	goto cleanup;
    }
    if ((XResetScreenSaver(display) != Success)
	    || (XCheckTypedEvent(display, eventType, &event) != True)) {
	goto cleanup;
    }
    notifyPtr = (XScreenSaverNotifyEvent *)&event;
    if ((notifyPtr->state != ScreenSaverOff)
	    || (notifyPtr->kind != ScreenSaverInternal)
	    || (notifyPtr->forced != True)) {
	goto cleanup;
    }
    XScreenSaverSelectInput(display, x11wasm_browserDisplay.rootWindow,
	    ScreenSaverNotifyMask | ScreenSaverCycleMask);
    if ((XScreenSaverQueryInfo(display, x11wasm_browserDisplay.rootWindow,
		    &info) != True)
	    || (info.eventMask != (ScreenSaverNotifyMask
		    | ScreenSaverCycleMask))) {
	goto cleanup;
    }

    if ((XActivateScreenSaver(display) != Success)
	    || (XScreenSaverQueryInfo(display, x11wasm_browserDisplay.rootWindow,
		    &info) != True)
	    || (info.state != ScreenSaverOn)
	    || (info.kind != ScreenSaverInternal)
	    || (info.til_or_since > info.idle)) {
	goto cleanup;
    }

    if ((XSetScreenSaver(display, 0, 30, PreferBlanking, AllowExposures)
		    != Success)
	    || (XScreenSaverQueryInfo(display, x11wasm_browserDisplay.rootWindow,
		    &info) != True)
	    || (info.state != ScreenSaverOn)) {
	goto cleanup;
    }

    if ((XResetScreenSaver(display) != Success)
	    || (XScreenSaverQueryInfo(display, x11wasm_browserDisplay.rootWindow,
		    &info) != True)
	    || (info.state != ScreenSaverDisabled)
	    || (info.til_or_since != 0UL)) {
	goto cleanup;
    }

    if ((XSetScreenSaver(display, 120, 30, PreferBlanking, AllowExposures)
		    != Success)
	    || (XActivateScreenSaver(display) != Success)) {
	goto cleanup;
    }
    if ((XWarpPointer(display, None, x11wasm_browserDisplay.rootWindow, 0, 0, 0, 0,
		    2, 3) != Success)
	    || (XScreenSaverQueryInfo(display, x11wasm_browserDisplay.rootWindow,
		    &info) != True)
	    || (info.state != ScreenSaverOn)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    (void)X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
	    0, 0, 4, 5, CurrentTime);
    if ((XScreenSaverQueryInfo(display, x11wasm_browserDisplay.rootWindow, &info)
		    != True)
	    || (info.state != ScreenSaverOff)
	    || (XCheckTypedEvent(display, eventType, &event) != True)) {
	goto cleanup;
    }
    notifyPtr = (XScreenSaverNotifyEvent *)&event;
    if ((notifyPtr->state != ScreenSaverOff)
	    || (notifyPtr->kind != ScreenSaverInternal)
	    || (notifyPtr->forced != False)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    keycode = (unsigned int)display->min_keycode;
    if ((XActivateScreenSaver(display) != Success) || (keycode == 0)) {
	goto cleanup;
    }
    (void)BrowserQueueKeyEventFields(KeyPress, x11wasm_browserDisplay.rootWindow,
	    keycode, NoSymbol, 0, 2, 3, CurrentTime, 0);
    if ((XScreenSaverQueryInfo(display, x11wasm_browserDisplay.rootWindow, &info)
		    != True)
	    || (info.state != ScreenSaverOff)) {
	goto cleanup;
    }

    result = 1;

cleanup:
    while (x11wasm_browserDisplay.screenSaverSuspendCount > 0) {
	XScreenSaverSuspend(display, False);
    }
    (void)XResetScreenSaver(display);
    XScreenSaverSelectInput(display, x11wasm_browserDisplay.rootWindow, 0);
    (void)XSetScreenSaver(display, -1, -1, DefaultBlanking, DefaultExposures);
    BrowserClearEventQueue();
    return result;
}

XAfterFunction
XSetAfterFunction(
    Display *display,
    XAfterFunction procedure)
{
    XAfterFunction oldAfterFunction = NULL;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    BrowserClient *client = BrowserClientForDisplay(display);
    if (client) {
        oldAfterFunction = client->afterFunction;
        client->afterFunction = procedure;
        client->synchronize = procedure == BrowserSynchronizedAfterFunction;
        BrowserSyncSynchronizeState(display);
    }
    return oldAfterFunction;
}

XAfterFunction
XSynchronize(
    Display *display,
    Bool onoff)
{
    XAfterFunction oldAfterFunction;

    oldAfterFunction = XSetAfterFunction(display,
	    onoff ? BrowserSynchronizedAfterFunction : NULL);
    (void)XNoOp(display);
    return oldAfterFunction;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSetSynchronizeState(int enabled)
{
    BrowserInitDisplay();
    (void)XSynchronize(&x11wasm_browserDisplay.display, enabled ? True : False);
    return Success;
}

XErrorHandler
XSetErrorHandler(
    XErrorHandler handler)
{
    XErrorHandler oldHandler = (x11wasm_errorHandler != NULL) ? x11wasm_errorHandler
	    : BrowserDefaultErrorHandler;
    x11wasm_errorHandler = (handler != NULL) ? handler : BrowserDefaultErrorHandler;
    return oldHandler;
}

XIOErrorHandler
XSetIOErrorHandler(
    XIOErrorHandler handler)
{
    XIOErrorHandler oldHandler = (x11wasm_ioErrorHandler != NULL) ? x11wasm_ioErrorHandler
	    : BrowserDefaultIOErrorHandler;
    x11wasm_ioErrorHandler = (handler != NULL) ? handler : BrowserDefaultIOErrorHandler;
    return oldHandler;
}

EMSCRIPTEN_KEEPALIVE int
XGetErrorText(
    Display *display,
    int code,
    char *buffer,
    int length)
{
    (void)display;
    BrowserCopyString(buffer, length, BrowserErrorText(code));
    return Success;
}

EMSCRIPTEN_KEEPALIVE int
XGetErrorDatabaseText(
    Display *display,
    const char *name,
    const char *message,
    const char *defaultString,
    char *buffer,
    int length)
{
    int code;

    (void)display;
    if ((name != NULL) && (strcmp(name, "XProtoError") == 0)
	    && BrowserErrorCodeForName(message, &code)) {
	BrowserCopyString(buffer, length, BrowserErrorText(code));
    } else {
	BrowserCopyString(buffer, length, defaultString);
    }
    return Success;
}

EMSCRIPTEN_KEEPALIVE Bool
XQueryExtension(
    Display *display,
    const char *name,
    int *majorOpcodeReturn,
    int *firstEventReturn,
    int *firstErrorReturn)
{
    const X11WasmExtensionInfo *extensionPtr = BrowserFindExtension(name);

    (void)display;
    if (majorOpcodeReturn != NULL) {
	*majorOpcodeReturn = (extensionPtr != NULL)
		? extensionPtr->majorOpcode : 0;
    }
    if (firstEventReturn != NULL) {
	*firstEventReturn = (extensionPtr != NULL)
		? extensionPtr->firstEvent : 0;
    }
    if (firstErrorReturn != NULL) {
	*firstErrorReturn = (extensionPtr != NULL)
		? extensionPtr->firstError : 0;
    }
    return (extensionPtr != NULL) ? True : False;
}

EMSCRIPTEN_KEEPALIVE char **
XListExtensions(
    Display *display,
    int *nextensionsReturn)
{
    char **list;
    size_t count = x11wasm_browserExtensionCount;
    size_t i;

    (void)display;
    list = (char **)ckalloc(sizeof(char *) * (count + 1U));
    for (i = 0; i < count; i++) {
	list[i] = BrowserDupString(x11wasm_browserExtensions[i].name);
    }
    list[count] = NULL;
    if (nextensionsReturn != NULL) {
	*nextensionsReturn = (int)count;
    }
    return list;
}

void
XFreeExtensionList(
    char **list)
{
    int i;

    if (list != NULL) {
	for (i = 0; list[i] != NULL; i++) {
	    ckfree(list[i]);
	}
	ckfree(list);
    }
}
