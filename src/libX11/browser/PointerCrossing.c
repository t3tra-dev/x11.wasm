#include "XlibInt.h"

static int
BrowserQueueCrossingEventForTarget(
    int type,
    Window target,
    unsigned int state,
    int rootX,
    int rootY,
    Time time,
    int detail,
    int subwindowRootX,
    int subwindowRootY,
    int mode)
{
    XEvent event;
    int x = rootX;
    int y = rootY;
    X11WasmResource *targetPtr;
    X11WasmResource *subwindowPtr = NULL;
    int subwindowX = subwindowRootX;
    int subwindowY = subwindowRootY;

    if ((type != EnterNotify) && (type != LeaveNotify)) {
	return 0;
    }
    if (!BrowserWindowCanReceiveEvents(target)) {
	return 0;
    }
    targetPtr = BrowserWindowResource(target);
    if (targetPtr == NULL) {
	return 0;
    }
    Bool sameScreen = BrowserPointerCoordinates(target, rootX, rootY, &x, &y);
    if (sameScreen) {
        BrowserWindowCoordinatesFromRoot(target, subwindowRootX, subwindowRootY,
                &subwindowX, &subwindowY);
        subwindowPtr = BrowserFindTopVisibleChildAt(targetPtr, subwindowX, subwindowY);
    }
    BrowserSetCommonEventFields(&event, type, target, time);
    event.xcrossing.root = BrowserPointerRoot();
    event.xcrossing.subwindow = (subwindowPtr != NULL)
	    ? (Window)subwindowPtr->id : None;
    event.xcrossing.time = x11wasm_eventTime;
    event.xcrossing.x = x;
    event.xcrossing.y = y;
    event.xcrossing.x_root = rootX;
    event.xcrossing.y_root = rootY;
    event.xcrossing.mode = mode;
    event.xcrossing.detail = detail;
    event.xcrossing.same_screen = sameScreen;
    event.xcrossing.focus = BrowserWindowInTree(target, BrowserGetFocusWindow());
    event.xcrossing.state = state;
    if (mode == NotifyNormal && x11wasm_browserDisplay.pointerGrabClient) {
        BrowserClient *client = BrowserClientForDisplay(x11wasm_browserDisplay.pointerGrabClient);
        long selected = x11wasm_browserDisplay.pointerGrabOwnerEvents
                ? BrowserClientMask(targetPtr, client) : NoEventMask;
        long mask = selected;
        if (target == x11wasm_browserDisplay.pointerGrabWindow)
            mask |= x11wasm_browserDisplay.pointerGrabEventMask;
        int queued = (mask & BrowserEventMask(&event)) ? BrowserEnqueue(client, &event, 0, 0) : 0;
        if (type == EnterNotify && (selected & KeymapStateMask)) {
            XEvent keys = {0};
            keys.xany = event.xany;
            keys.type = KeymapNotify;
            memcpy(keys.xkeymap.key_vector, x11wasm_browserDisplay.keymap, sizeof(keys.xkeymap.key_vector));
            queued |= BrowserEnqueue(client, &keys, 0, 0);
        }
        return queued;
    }
    return BrowserQueueTransitionEvent(&event);
}

static int
BrowserQueueCrossingForResource(
    X11WasmResource *resourcePtr,
    int type,
    int detail,
    unsigned int state,
    int oldRootX,
    int oldRootY,
    int rootX,
    int rootY,
    Time time,
    int mode)
{
    int subwindowRootX = (type == LeaveNotify) ? oldRootX : rootX;
    int subwindowRootY = (type == LeaveNotify) ? oldRootY : rootY;

    if (resourcePtr == NULL) {
	return 0;
    }
    return BrowserQueueCrossingEventForTarget(type, (Window)resourcePtr->id,
	    state, rootX, rootY, time, detail, subwindowRootX,
	    subwindowRootY, mode);
}

static int
BrowserQueuePointerCrossingEventPath(
    X11WasmResource *sourcePtr,
    X11WasmResource *destPtr,
    unsigned int state,
    int oldRootX,
    int oldRootY,
    int rootX,
    int rootY,
    Time time,
    int mode)
{
    int upLevels = 0;
    int downLevels = 0;
    int queued = 0;
    int i;

    if ((sourcePtr == NULL) || (destPtr == NULL) || (sourcePtr == destPtr)) {
	return 0;
    }
    (void)BrowserWindowCommonAncestorResource(sourcePtr, destPtr, &upLevels,
	    &downLevels);
    if (downLevels == 0) {
	X11WasmResource *resourcePtr;

	queued += BrowserQueueCrossingForResource(sourcePtr, LeaveNotify,
		NotifyAncestor, state, oldRootX, oldRootY, rootX, rootY, time, mode);
	for (resourcePtr = BrowserWindowParentResource(sourcePtr),
		i = upLevels - 1;
		(resourcePtr != NULL) && (i > 0);
		resourcePtr = BrowserWindowParentResource(resourcePtr), i--) {
	    queued += BrowserQueueCrossingForResource(resourcePtr, LeaveNotify,
		    NotifyVirtual, state, oldRootX, oldRootY, rootX, rootY,
		    time, mode);
	}
	queued += BrowserQueueCrossingForResource(destPtr, EnterNotify,
		NotifyInferior, state, oldRootX, oldRootY, rootX, rootY, time, mode);
    } else if (upLevels == 0) {
	queued += BrowserQueueCrossingForResource(sourcePtr, LeaveNotify,
		NotifyInferior, state, oldRootX, oldRootY, rootX, rootY, time, mode);
	for (i = downLevels - 1; i > 0; i--) {
	    X11WasmResource *resourcePtr =
		    BrowserWindowAncestorResource(destPtr, i);

	    queued += BrowserQueueCrossingForResource(resourcePtr, EnterNotify,
		    NotifyVirtual, state, oldRootX, oldRootY, rootX, rootY,
		    time, mode);
	}
	queued += BrowserQueueCrossingForResource(destPtr, EnterNotify,
		NotifyAncestor, state, oldRootX, oldRootY, rootX, rootY, time, mode);
    } else {
	X11WasmResource *resourcePtr;

	queued += BrowserQueueCrossingForResource(sourcePtr, LeaveNotify,
		NotifyNonlinear, state, oldRootX, oldRootY, rootX, rootY, time, mode);
	for (resourcePtr = BrowserWindowParentResource(sourcePtr),
		i = upLevels - 1;
		(resourcePtr != NULL) && (i > 0);
		resourcePtr = BrowserWindowParentResource(resourcePtr), i--) {
	    queued += BrowserQueueCrossingForResource(resourcePtr, LeaveNotify,
		    NotifyNonlinearVirtual, state, oldRootX, oldRootY, rootX,
		    rootY, time, mode);
	}
	for (i = downLevels - 1; i > 0; i--) {
	    resourcePtr = BrowserWindowAncestorResource(destPtr, i);
	    queued += BrowserQueueCrossingForResource(resourcePtr, EnterNotify,
		    NotifyNonlinearVirtual, state, oldRootX, oldRootY, rootX,
		    rootY, time, mode);
	}
	queued += BrowserQueueCrossingForResource(destPtr, EnterNotify,
		NotifyNonlinear, state, oldRootX, oldRootY, rootX, rootY,
		time, mode);
    }
    return queued;
}

void
BrowserQueueGrabCrossing(Window from, Window to, Time time, int mode)
{
    int x = x11wasm_browserDisplay.pointerX;
    int y = x11wasm_browserDisplay.pointerY;
    (void)BrowserQueuePointerCrossingEventPath(BrowserWindowResource(from),
	    BrowserWindowResource(to), x11wasm_browserDisplay.pointerState,
	    x, y, x, y, time, mode);
}

int
BrowserQueuePointerCrossingEvents(
    unsigned int state,
    int rootX,
    int rootY,
    unsigned int time)
{
    Window oldTarget;
    Window nextTarget;
    int queued = 0;
    int oldRootX;
    int oldRootY;

    BrowserInitDisplay();
    BrowserClampPointerToGrabConfine(&rootX, &rootY);
    oldTarget = x11wasm_browserDisplay.pointerWindow;
    oldRootX = x11wasm_browserDisplay.pointerX;
    oldRootY = x11wasm_browserDisplay.pointerY;
    nextTarget = BrowserHitTestRoot(rootX, rootY, NULL, NULL);
    if (nextTarget == oldTarget) {
	BrowserUpdatePointerState(nextTarget, rootX, rootY, state);
	return 0;
    }
    queued += BrowserQueuePointerCrossingEventPath(
	    BrowserWindowResource(oldTarget), BrowserWindowResource(nextTarget),
	    state, oldRootX, oldRootY, rootX, rootY, (Time)time, NotifyNormal);
    BrowserUpdatePointerState(nextTarget, rootX, rootY, state);
    return queued;
}
