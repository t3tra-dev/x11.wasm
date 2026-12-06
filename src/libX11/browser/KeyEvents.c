#include "XlibInt.h"

static void
BrowserUpdateKeymapState(
    unsigned int keycode,
    int pressed)
{
    unsigned int index;
    unsigned char mask;

    if (keycode > X11_WASM_MAX_KEYCODE) {
	return;
    }
    index = keycode >> 3;
    mask = (unsigned char)(1U << (keycode & 7U));
    if (pressed) {
	x11wasm_browserDisplay.keymap[index] =
		(char)((unsigned char)x11wasm_browserDisplay.keymap[index] | mask);
    } else {
	x11wasm_browserDisplay.keymap[index] =
		(char)((unsigned char)x11wasm_browserDisplay.keymap[index] & ~mask);
    }
}

static Window
BrowserResolvePinnedKeyEventWindow(
    Window window)
{
    Window target;
    Window grabWindow;

    if (!BrowserWindowCanReceiveEvents(window)) {
	return BrowserResolveKeyEventWindow(window);
    }
    target = window;

    grabWindow = x11wasm_browserDisplay.keyboardGrabWindow;
    if (BrowserWindowCanReceiveEvents(grabWindow) && !x11wasm_browserDisplay.keyboardGrabOwnerEvents) {
        target = grabWindow;
    }
    if (!BrowserWindowCanReceiveEvents(target)) {
	target = BrowserResolveKeyEventWindow(window);
    }
    return target;
}

static int
BrowserQueueKeyEventFieldsToTarget(
    int type,
    unsigned int window,
    unsigned int keycode,
    unsigned int keySym,
    unsigned int state,
    int x,
    int y,
    unsigned int time,
    int imeControl,
    int forceWindow,
    int testKey)
{
    XEvent event;
    Window target;
    Window deliveryTarget;
    int rootX = x;
    int rootY = y;
    unsigned int resolvedKeycode;
    KeySym resolvedKeySym = (KeySym)keySym;
    int queued;
    int forceTarget;

    BrowserInitDisplay();
    if ((type != KeyPress) && (type != KeyRelease)) {
	return 0;
    }
    if (!time) time = x11wasm_eventTime + 1;
    if (testKey) state = x11wasm_browserDisplay.pointerState;
    BrowserGrabInput input = {type, window, (int)keycode, state, x, y, time, keySym,
            imeControl, forceWindow, testKey};
    if (BrowserHoldGrabInput(BrowserKeyboardDevice, &input)) return 1;
    BrowserHoldInputProcessing();
    BrowserResetScreenSaverForInput();
    resolvedKeycode = BrowserNormalizeKeycode(keycode, resolvedKeySym);
    target = forceWindow ? BrowserResolvePinnedKeyEventWindow((Window)window)
	    : BrowserResolveKeyEventWindow((Window)window);
    if (type == KeyPress) {
        Window focus = BrowserGetFocusWindow();
        Window pointer = BrowserHitTestRoot(rootX, rootY, NULL, NULL);
        Window source = BrowserWindowInTree(pointer, focus) ? pointer : focus;
	(void)BrowserActivatePassiveKeyGrab(forceWindow ? window : source, resolvedKeycode, state,
		(Time)time);
	target = forceWindow ? BrowserResolvePinnedKeyEventWindow((Window)window)
		: BrowserResolveKeyEventWindow((Window)window);
    }
    BrowserSetCommonEventFields(&event, type, target, (Time)time);
    event.xkey.root = BrowserPointerRoot();
    event.xkey.time = x11wasm_eventTime;
    event.xkey.x_root = rootX;
    event.xkey.y_root = rootY;
    event.xkey.state = state;
    if (imeControl) {
	event.xkey.state |= X11_WASM_IME_CONTROL_STATE;
    }
    if (forceWindow) {
	event.xkey.state |= X11_WASM_PINNED_KEY_EVENT_STATE;
    }
    event.xkey.keycode = resolvedKeycode;
    BrowserUpdateKeymapState(resolvedKeycode, type == KeyPress);
    if (testKey) BrowserApplyTestModifier(resolvedKeycode);
    forceTarget = BrowserWindowCanReceiveEvents(x11wasm_browserDisplay.keyboardGrabWindow)
	    && !x11wasm_browserDisplay.keyboardGrabOwnerEvents;
    deliveryTarget = forceTarget ? target
	    : BrowserSelectedInputTarget(target, BrowserEventMask(&event), 1,
                    x11wasm_browserDisplay.keyboardGrabClient);
    if (!deliveryTarget && x11wasm_browserDisplay.keyboardGrabClient)
        deliveryTarget = x11wasm_browserDisplay.keyboardGrabWindow;
    if (deliveryTarget == None) {
	if (type == KeyRelease) {
	    BrowserReleasePassiveKeyboardGrabIfIdle();
	}
	BrowserReleaseInputProcessing();
	return 0;
    }
    event.xkey.window = deliveryTarget;
    event.xkey.same_screen = BrowserPointerCoordinates(deliveryTarget, rootX, rootY,
            &event.xkey.x, &event.xkey.y);
    X11WasmResource *child = event.xkey.same_screen ? BrowserFindTopVisibleChildAt(
            BrowserWindowResource(deliveryTarget), event.xkey.x, event.xkey.y) : NULL;
    event.xkey.subwindow = child ? child->id : None;
    queued = x11wasm_browserDisplay.keyboardGrabClient
            ? BrowserEnqueue(BrowserClientForDisplay(x11wasm_browserDisplay.keyboardGrabClient),
                    &event, 0, 0)
            : BrowserQueueEvent(&event);
    if (type == KeyRelease) {
	BrowserReleasePassiveKeyboardGrabIfIdle();
    }
    BrowserGrabInputDelivered(BrowserKeyboardDevice, &input, queued);
    BrowserReleaseInputProcessing();
    return queued;
}

int
BrowserQueueKeyEventFields(
    int type,
    unsigned int window,
    unsigned int keycode,
    unsigned int keySym,
    unsigned int state,
    int x,
    int y,
    unsigned int time,
    int imeControl)
{
    return BrowserQueueKeyEventFieldsToTarget(type, window, keycode, keySym,
	    state, x, y, time, imeControl, 0, 0);
}

int
BrowserQueueKeyEventFieldsAtWindow(
    int type,
    unsigned int window,
    unsigned int keycode,
    unsigned int keySym,
    unsigned int state,
    int x,
    int y,
    unsigned int time,
    int imeControl)
{
    return BrowserQueueKeyEventFieldsToTarget(type, window, keycode, keySym,
	    state, x, y, time, imeControl, 1, 0);
}

int
BrowserQueueTestKeyInput(int type, Window window, KeyCode key, int x, int y, Time time)
{
    return BrowserQueueKeyEventFieldsToTarget(type, window, key, NoSymbol,
            0, x, y, time, 0, 0, 1);
}
