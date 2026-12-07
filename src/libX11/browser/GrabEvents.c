#include "browser/EventInt.h"
#include "browser/XInputHooks.h"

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

static unsigned int passiveGrabKeycode;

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
    const BrowserXInputHooks *xi = BrowserXInputExtension();
    if (xi) xi->grabEnded(0);
    BrowserResumeGrabbedInput();
}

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
    const BrowserXInputHooks *xi = BrowserXInputExtension();
    if (xi) xi->grabEnded(1);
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

static const unsigned int pointerGrabMask = ButtonPressMask | ButtonReleaseMask
    | EnterWindowMask | LeaveWindowMask | PointerMotionMask | PointerMotionHintMask
    | Button1MotionMask | Button2MotionMask | Button3MotionMask | Button4MotionMask
    | Button5MotionMask | ButtonMotionMask | KeymapStateMask;

int
BrowserPointerGrabEventMaskIsValid(
    unsigned int eventMask)
{
    return (eventMask & ~pointerGrabMask) == 0;
}

int
BrowserPassiveGrabButtonIsValid(
    unsigned int button)
{
    return button <= 255U;
}

int
BrowserPassiveGrabKeycodeIsValid(
    Display *display,
    int keycode)
{
    return (keycode == AnyKey)
	    || ((display != NULL) && (keycode >= display->min_keycode)
	    && (keycode <= display->max_keycode));
}

int
BrowserPassiveGrabModifierMaskIsValid(
    unsigned int modifiers)
{
    const unsigned int modifierMask = ShiftMask | LockMask | ControlMask
	    | Mod1Mask | Mod2Mask | Mod3Mask | Mod4Mask | Mod5Mask;

    return (modifiers == AnyModifier)
	    || ((modifiers & ~(modifierMask)) == 0);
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

void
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

void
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

/* Confinement moves the physical pointer first. The subsequent virtual
 * crossing for the grab keeps the original source window and uses the
 * resulting pointer coordinates for both sides of the transition. */
void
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

static void
ActivateButtonGrab(const X11WasmPassiveButtonGrab *grabPtr, Time time)
{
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
}

void
BrowserActivateAutomaticPointerGrab(Window window, Time time)
{
    X11WasmResource *resource = BrowserWindowResource(window);
    /* ButtonPress selection on a window is exclusive to one client. */
    for (BrowserSubscription *s = resource->subscriptions; s; s = s->next) {
        if (!(s->mask & ButtonPressMask)) continue;
        X11WasmPassiveButtonGrab grab = {
            .client = s->client->display,
            .window = window,
            .ownerEvents = (s->mask & OwnerGrabButtonMask) != 0,
            .eventMask = s->mask & pointerGrabMask,
            .pointerMode = GrabModeAsync,
            .keyboardMode = GrabModeAsync
        };
        ActivateButtonGrab(&grab, time);
        break;
    }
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
    ActivateButtonGrab(grabPtr, time);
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

int
BrowserRegisterPassiveKeyGrab(
    Display *display,
    int keycode,
    unsigned int modifiers,
    Window grabWindow,
    Bool ownerEvents,
    int pointerMode,
    int keyboardMode)
{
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

int
BrowserRegisterPassiveButtonGrab(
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
