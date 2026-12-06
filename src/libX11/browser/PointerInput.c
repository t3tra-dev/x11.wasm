#include "PointerInputInt.h"
#include "extensions/XIEvents.h"

static void
BrowserQueueImplicitPointerCrossingEvents(
    int type,
    unsigned int state,
    int rootX,
    int rootY,
    unsigned int time);

static unsigned int
BrowserMappedPointerState(
    unsigned int state)
{
    unsigned int mappedState = state
	    & ~(Button1Mask | Button2Mask | Button3Mask | Button4Mask
		    | Button5Mask);
    unsigned int button;

    for (button = Button1; button <= Button5; button++) {
	if (state & BrowserPointerButtonMask(button)) {
	    mappedState |= BrowserPointerButtonMask(
		    BrowserMappedPointerButton(button));
	}
    }
    return mappedState;
}

static void
BrowserSelectPointerScreen(Window window)
{
    X11WasmResource *source = BrowserWindowResource(window);
    if (source) x11wasm_browserDisplay.pointerScreen = source->screen;
}

static void
BrowserUpdatePointerStateForSuppressedEvent(
    int type,
    unsigned int window,
    unsigned int state,
    int x,
    int y,
    unsigned int time,
    int resetScreenSaver)
{
    Window target;
    int rootX = x;
    int rootY = y;

    BrowserSelectPointerScreen(window);
    if (resetScreenSaver) {
	BrowserResetScreenSaverForInput();
    }
    BrowserClampPointerToGrabConfine(&rootX, &rootY);
    x = rootX;
    y = rootY;
    BrowserQueueImplicitPointerCrossingEvents(type, state, rootX, rootY,
	    time);
    target = BrowserResolvePointerEventWindow((Window)window, &x, &y);
    BrowserUpdatePointerState(target, rootX, rootY, state);
}

static int
BrowserQueuePointerEventFieldsWithState(
    int type,
    unsigned int window,
    unsigned int button,
    unsigned int state,
    unsigned int pointerState,
    int x,
    int y,
    unsigned int time,
    int resetScreenSaver)
{
    XEvent event;
    Window target;
    Window deliveryTarget;
    Window captureTarget;
    int rootX = x;
    int rootY = y;
    int queued;
    int hasPointerGrab, activated = 0;
    long eventMask;

    if ((type != ButtonPress) && (type != ButtonRelease)
	    && (type != MotionNotify)) {
	return 0;
    }
    int oldScreen = x11wasm_browserDisplay.pointerScreen;
    BrowserSelectPointerScreen(window);
    if (resetScreenSaver) {
	BrowserResetScreenSaverForInput();
    }
    BrowserClampPointerToGrabConfine(&rootX, &rootY);
    x = rootX;
    y = rootY;
    if (type == MotionNotify
            && (oldScreen != x11wasm_browserDisplay.pointerScreen || BrowserHitTestRoot(x11wasm_browserDisplay.pointerX,
                    x11wasm_browserDisplay.pointerY, NULL, NULL)
                != BrowserHitTestRoot(rootX, rootY, NULL, NULL))) {
        /* A single jump across a window boundary generates a crossing.
         * MotionNotify requires both endpoints in the same window. */
        BrowserRecordPointerMotion(rootX, rootY, time ? time : x11wasm_eventTime);
        return BrowserQueuePointerCrossingEvents(state, rootX, rootY, time);
    }
    BrowserQueueImplicitPointerCrossingEvents(type, state, rootX, rootY, time);
    if (type == ButtonPress) {
	Window passiveWindow = BrowserHitTestRoot(rootX, rootY, NULL, NULL);

	activated = BrowserActivatePassiveButtonGrab(passiveWindow, button, state,
		(Time)time);
        if (activated) {
            BrowserClampPointerToGrabConfine(&rootX, &rootY);
            x = rootX;
            y = rootY;
        }
    }
    target = BrowserResolvePointerEventWindow((Window)window, &x, &y);
    captureTarget = target;
    BrowserUpdatePointerState(target, rootX, rootY, pointerState);

    BrowserSetCommonEventFields(&event, type, target, (Time)time);
    if (type == MotionNotify) {
	event.xmotion.time = x11wasm_eventTime;
	event.xmotion.x_root = rootX;
	event.xmotion.y_root = rootY;
	event.xmotion.state = state;
	event.xmotion.is_hint = NotifyNormal;
	BrowserRecordPointerMotion(rootX, rootY, event.xmotion.time);
    } else {
	event.xbutton.time = x11wasm_eventTime;
	event.xbutton.x_root = rootX;
	event.xbutton.y_root = rootY;
	event.xbutton.state = state;
	event.xbutton.button = button;
    }
    if (type == ButtonRelease) {
	x11wasm_browserDisplay.pointerCaptureWindow = None;
	BrowserSyncPointerState();
    }
    if (!activated && !BrowserPointerGrabAllowsEvent(&event)) {
	if (type == ButtonRelease) {
	    BrowserReleasePassivePointerGrabIfIdle(
		    pointerState);
	}
	return 0;
    }
    hasPointerGrab =
	    BrowserWindowCanReceiveEvents(x11wasm_browserDisplay.pointerGrabWindow);
    eventMask = BrowserEventMask(&event);
    deliveryTarget = (hasPointerGrab && !x11wasm_browserDisplay.pointerGrabOwnerEvents)
	    ? target : BrowserSelectedInputTarget(target, eventMask, 1,
                    x11wasm_browserDisplay.pointerGrabClient);
    if ((deliveryTarget == None) && hasPointerGrab
	    && x11wasm_browserDisplay.pointerGrabOwnerEvents
	    && (activated || (x11wasm_browserDisplay.pointerGrabEventMask & eventMask) != 0)) {
	deliveryTarget = x11wasm_browserDisplay.pointerGrabWindow;
    }
    if (deliveryTarget == None) {
	if (type == ButtonRelease) {
	    BrowserReleasePassivePointerGrabIfIdle(
		    pointerState);
	}
	return 0;
    }
    event.xany.window = deliveryTarget;
    if (type == ButtonPress) {
	x11wasm_browserDisplay.pointerCaptureWindow = captureTarget;
	BrowserSyncPointerState();
    }
    {
        Bool sameScreen = BrowserPointerCoordinates(deliveryTarget, rootX, rootY, &x, &y);
        X11WasmResource *child = sameScreen ? BrowserFindTopVisibleChildAt(
                BrowserWindowResource(deliveryTarget), x, y) : NULL;
        if (type == MotionNotify) {
            event.xmotion.root = BrowserPointerRoot();
            event.xmotion.subwindow = child ? child->id : None;
            event.xmotion.same_screen = sameScreen;
            event.xmotion.x = x;
            event.xmotion.y = y;
        } else {
            event.xbutton.root = BrowserPointerRoot();
            event.xbutton.subwindow = child ? child->id : None;
            event.xbutton.same_screen = sameScreen;
            event.xbutton.x = x;
            event.xbutton.y = y;
        }
    }
    queued = x11wasm_browserDisplay.pointerGrabClient
            ? BrowserEnqueue(BrowserClientForDisplay(x11wasm_browserDisplay.pointerGrabClient),
                    &event, 0, 0)
            : BrowserQueueEvent(&event);
    if (type == ButtonRelease) {
	BrowserReleasePassivePointerGrabIfIdle(pointerState);
    }
    return queued;
}

int
BrowserQueuePointerEventFields(
    int type,
    unsigned int window,
    unsigned int button,
    unsigned int state,
    int x,
    int y,
    unsigned int time,
    int resetScreenSaver)
{
    return BrowserQueuePointerEventFieldsWithState(type, window, button, state,
	    state, x, y, time, resetScreenSaver);
}

static void
BrowserQueueImplicitPointerCrossingEvents(
    int type,
    unsigned int state,
    int rootX,
    int rootY,
    unsigned int time)
{
    Window target;

    if ((type != ButtonPress) && (type != ButtonRelease)
	    && (type != MotionNotify)) {
	return;
    }
    if (BrowserWindowCanReceiveEvents(x11wasm_browserDisplay.pointerCaptureWindow)
	    && (!BrowserWindowCanReceiveEvents(x11wasm_browserDisplay.pointerGrabWindow)
		    || !x11wasm_browserDisplay.pointerGrabOwnerEvents)) {
	return;
    }
    target = BrowserHitTestRoot(rootX, rootY, NULL, NULL);
    if (target == x11wasm_browserDisplay.pointerWindow) {
	return;
    }
    (void)BrowserQueuePointerCrossingEvents(state, rootX, rootY, time);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueuePointerEvent(int type, unsigned window, unsigned button, unsigned state,
        int x, int y, unsigned time)
{
    if (type != MotionNotify && type != ButtonPress && type != ButtonRelease) return 0;
    BrowserInitDisplay();
    if (time == CurrentTime) time = x11wasm_eventTime + 1;
    XID id = BrowserXiCorePointer == BROWSER_XI_POINTER ? BROWSER_XI_CORE_POINTER : BROWSER_XI_POINTER;
    int offset = type == MotionNotify ? XI_DeviceMotionNotify :
            (type == ButtonPress ? XI_DeviceButtonPress : XI_DeviceButtonRelease);
    int axes[] = {x, y};
    int previousScreen = x11wasm_browserDisplay.pointerScreen;
    BrowserSelectPointerScreen(window);
    int xi = BrowserXIInput(id, BROWSER_XI_EVENT + offset, button, BrowserMappedPointerState(state),
            x, y, time, 0, 2, axes);
    /* Core delivery compares the new screen with the previous pointer root. */
    x11wasm_browserDisplay.pointerScreen = previousScreen;
    return BrowserQueueCorePointerInput(type, window, button, state, x, y, time) || xi;
}

static int
BrowserQueueCorePointerSample(
    int type,
    unsigned int window,
    unsigned int button,
    unsigned int state,
    int x,
    int y,
    unsigned int time,
    int testInput)
{
    unsigned int mappedButton;
    unsigned int mappedState;
    unsigned int pointerState;

    if ((type != ButtonPress) && (type != ButtonRelease)
	    && (type != MotionNotify)) {
	return 0;
    }
    BrowserInitDisplay();
    if (!time) time = x11wasm_eventTime + 1;
    BrowserGrabInput input = {type, window, (int)button, state, x, y, time};
    input.testInput = testInput;
    if (BrowserHoldGrabInput(BrowserPointerDevice, &input)) return 1;
    if (testInput) {
        /* XTEST supplies button transitions. The modifier state comes from
         * the keyboard as processed immediately before this sample. */
        state = (state & ~0xffU) | (x11wasm_browserDisplay.pointerState & 0xffU);
        input.state = state;
    }
    mappedState = BrowserMappedPointerState(state);
    if (type == MotionNotify) {
	return BrowserQueuePointerEventFieldsWithState(type, window, button,
		mappedState, mappedState, x, y, time, 1);
    }
    mappedButton = BrowserMappedPointerButton(button);
    pointerState = BrowserMappedPointerState(
	    BrowserPointerPostStateForButtonEvent(type, button, state));
    if (mappedButton == 0) {
	BrowserUpdatePointerStateForSuppressedEvent(type, window, pointerState,
		x, y, time, 1);
	return 0;
    }
    BrowserHoldInputProcessing();
    int queued = BrowserQueuePointerEventFieldsWithState(type, window, mappedButton,
            mappedState, pointerState, x, y, time, 1);
    BrowserGrabInputDelivered(BrowserPointerDevice, &input, queued);
    BrowserReleaseInputProcessing();
    return queued;
}

int
BrowserQueueCorePointerInput(int type, unsigned window, unsigned button, unsigned state,
        int x, int y, unsigned time)
{
    return BrowserQueueCorePointerSample(type, window, button, state, x, y, time, False);
}

int
BrowserQueueTestPointerInput(int type, unsigned window, unsigned button, unsigned state,
        int x, int y, Time time)
{
    return BrowserQueueCorePointerSample(type, window, button, state, x, y, time, True);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueCrossingEvent(
    int type,
    unsigned int window,
    unsigned int state,
    int x,
    int y,
    unsigned int time)
{
    if ((type != EnterNotify) && (type != LeaveNotify)) {
	return 0;
    }
    BrowserInitDisplay();
    if (BrowserDeferPointerInput(type, window, 0, state, x, y, time)) return 1;
    BrowserSelectPointerScreen(window);
    /* DOM out/over notifications describe one transition, not two endpoints. */
    return BrowserQueuePointerCrossingEvents(BrowserMappedPointerState(state),
	    x, y, time) != 0;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueWheelEvent(
    unsigned int window,
    int delta,
    unsigned int state,
    int x,
    int y,
    unsigned int time)
{
    XEvent event;
    Window target;
    Window deliveryTarget;
    int rootX = x;
    int rootY = y;

    if (delta == 0) {
	return 0;
    }
    BrowserInitDisplay();
    if (!(x11wasm_browserDisplay.allowedWindowEventMask & X11_WASM_BROWSER_WHEEL_MASK)) return 0;
    if (BrowserDeferPointerInput(X11_WASM_BROWSER_WHEEL_EVENT, window, delta, state, x, y, time)) return 1;
    BrowserSelectPointerScreen(window);
    state = BrowserMappedPointerState(state);
    BrowserClampPointerToGrabConfine(&rootX, &rootY);
    x = rootX;
    y = rootY;
    target = BrowserResolvePointerEventWindow((Window)window, &x, &y);
    BrowserUpdatePointerState(target, rootX, rootY, state);

    BrowserSetCommonEventFields(&event, X11_WASM_BROWSER_WHEEL_EVENT, target,
	    (Time)time);
    event.xbutton.root = x11wasm_browserDisplay.rootWindow;
    event.xbutton.subwindow = None;
    event.xbutton.time = x11wasm_eventTime;
    event.xbutton.x = x;
    event.xbutton.y = y;
    event.xbutton.x_root = rootX;
    event.xbutton.y_root = rootY;
    event.xbutton.state = state;
    event.xbutton.button = (unsigned int)delta;
    event.xbutton.same_screen = True;
    deliveryTarget = BrowserSelectedEventTarget(target,
	    BrowserEventMask(&event), 1);
    if (deliveryTarget == None) {
	return 0;
    }
    if (deliveryTarget != target) {
	target = deliveryTarget;
	BrowserWindowCoordinatesFromRoot(target, rootX, rootY, &x, &y);
	event.xany.window = target;
	event.xbutton.x = x;
	event.xbutton.y = y;
    }
    return BrowserQueueEventInternal(&event, 1);
}
