#include "browser/EventInt.h"
#include "extensions/XIEvents.h"
#include "extensions/XIDevice.h"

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

int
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

void
BrowserRecordFocusChangeTime(
    Time time)
{
    if (BrowserRequestTimeIsValid(time, x11wasm_browserDisplay.focusTime)) {
	x11wasm_browserDisplay.focusTime = BrowserRequestEffectiveTime(time);
    }
}
