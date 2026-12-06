#include "XlibInt.h"

EMSCRIPTEN_KEEPALIVE int
X11WasmTestDomCrossingPairs(void)
{
    Display *display = X11WasmGetDisplay(NULL);
    Window root = DefaultRootWindow(display);
    Window left = XCreateSimpleWindow(display, root, 10, 10, 20, 20, 0, 0, 0);
    Window right = XCreateSimpleWindow(display, root, 50, 10, 20, 20, 0, 0, 0);
    XEvent event;
    int result = 0;

    XMapWindow(display, left);
    XMapWindow(display, right);
    XSelectInput(display, root, NoEventMask);
    XSelectInput(display, left, EnterWindowMask | LeaveWindowMask);
    XSelectInput(display, right, EnterWindowMask | LeaveWindowMask | PointerMotionMask);
    BrowserUpdatePointerState(left, 15, 15, 0);
    BrowserClearEventQueue();
    if (!X11WasmQueueCrossingEvent(LeaveNotify, root, ShiftMask, 55, 15, 1)
	    || X11WasmQueueCrossingEvent(EnterNotify, root, ShiftMask, 55, 15, 1)
	    || !X11WasmQueuePointerEvent(MotionNotify, root, 0, ShiftMask, 55, 15, 1)
	    || !BrowserPopEvent(&event, NULL)
	    || (event.type != LeaveNotify) || (event.xcrossing.window != left)
	    || (event.xcrossing.detail != NotifyNonlinear)
	    || (event.xcrossing.state != ShiftMask)
	    || !BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify) || (event.xcrossing.window != right)
	    || (event.xcrossing.detail != NotifyNonlinear)
	    || (event.xcrossing.x != 5) || (event.xcrossing.y != 5)
	    || !BrowserPopEvent(&event, NULL)
	    || (event.type != MotionNotify) || (event.xmotion.window != right)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (!X11WasmQueueCrossingEvent(EnterNotify, root, 0, 15, 15, 2)
	    || X11WasmQueueCrossingEvent(LeaveNotify, root, 0, 15, 15, 2)
	    || !BrowserPopEvent(&event, NULL)
	    || (event.type != LeaveNotify) || (event.xcrossing.window != right)
	    || !BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify) || (event.xcrossing.window != left)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    result = 1;
cleanup:
    XDestroyWindow(display, left);
    XDestroyWindow(display, right);
    BrowserClearEventQueue();
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestCrossingEventHierarchy(void)
{
    Display *display;
    XEvent event;
    Window parent = None;
    Window child = None;
    Window mapTarget = None;
    int parentRootX = 0;
    int parentRootY = 0;
    int childRootX = 0;
    int childRootY = 0;
    int mapTargetRootX = 0;
    int mapTargetRootY = 0;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    BrowserClearEventQueue();
    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 30, 30, 100,
	    80, 0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    child = XCreateWindow(display, parent, 5, 6, 30, 20, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    if ((parent == None) || (child == None)
	    || (XSelectInput(display, parent,
		    EnterWindowMask | LeaveWindowMask) != Success)
	    || (XSelectInput(display, child,
		    EnterWindowMask | LeaveWindowMask) != Success)
	    || (XMapWindow(display, parent) != Success)
	    || (XMapWindow(display, child) != Success)) {
	result = 2;
	goto cleanup;
    }
    BrowserWindowRootOffset(parent, &parentRootX, &parentRootY);
    BrowserWindowRootOffset(child, &childRootX, &childRootY);

    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 1, 1, 0);
    BrowserClearEventQueue();
    if (!BrowserQueuePointerCrossingEvents(0, childRootX + 1,
	    childRootY + 1, 2000)) {
	result = 3;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify)
	    || (event.xcrossing.window != parent)
	    || (event.xcrossing.detail != NotifyVirtual)
	    || (event.xcrossing.subwindow != child)
	    || (event.xcrossing.x_root != childRootX + 1)
	    || (event.xcrossing.y_root != childRootY + 1)) {
	result = 4;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify)
	    || (event.xcrossing.window != child)
	    || (event.xcrossing.detail != NotifyAncestor)
	    || (event.xcrossing.subwindow != None)
	    || (event.xcrossing.x != 1)
	    || (event.xcrossing.y != 1)) {
	result = 5;
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	result = 6;
	goto cleanup;
    }

    if (!BrowserQueuePointerCrossingEvents(0, 1, 1, 2001)) {
	result = 7;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != LeaveNotify)
	    || (event.xcrossing.window != child)
	    || (event.xcrossing.detail != NotifyAncestor)
	    || (event.xcrossing.subwindow != None)
	    || (event.xcrossing.x_root != 1)
	    || (event.xcrossing.y_root != 1)) {
	result = 8;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != LeaveNotify)
	    || (event.xcrossing.window != parent)
	    || (event.xcrossing.detail != NotifyVirtual)
	    || (event.xcrossing.subwindow != child)
	    || (event.xcrossing.x_root != 1)
	    || (event.xcrossing.y_root != 1)) {
	result = 9;
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	result = 10;
	goto cleanup;
    }

    BrowserUpdatePointerState(parent, parentRootX + 50, parentRootY + 50, 0);
    BrowserClearEventQueue();
    if (!BrowserQueuePointerCrossingEvents(0, childRootX + 2,
	    childRootY + 2, 2002)) {
	result = 11;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != LeaveNotify)
	    || (event.xcrossing.window != parent)
	    || (event.xcrossing.detail != NotifyInferior)
	    || (event.xcrossing.subwindow != None)) {
	result = 12;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify)
	    || (event.xcrossing.window != child)
	    || (event.xcrossing.detail != NotifyAncestor)
	    || (event.xcrossing.subwindow != None)
	    || (event.xcrossing.x != 2)
	    || (event.xcrossing.y != 2)) {
	result = 13;
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	result = 14;
	goto cleanup;
    }

    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 0, 0, 0);
    BrowserClearEventQueue();
    if (XGrabPointer(display, child, True,
	    ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
	    GrabModeAsync, GrabModeAsync, None, None, CurrentTime)
	    != GrabSuccess) {
	result = 15;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL) || event.type != EnterNotify
	    || event.xcrossing.mode != NotifyGrab || event.xcrossing.window != parent
	    || event.xcrossing.detail != NotifyVirtual
	    || !BrowserPopEvent(&event, NULL) || event.type != EnterNotify
	    || event.xcrossing.mode != NotifyGrab || event.xcrossing.window != child
	    || event.xcrossing.detail != NotifyAncestor) {
	result = 32;
	goto cleanup;
    }
    if (!BrowserQueuePointerCrossingEvents(0, childRootX + 3,
	    childRootY + 3, 2003)) {
	result = 16;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify)
	    || (event.xcrossing.window != parent)
	    || (event.xcrossing.detail != NotifyVirtual)) {
	result = 17;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify)
	    || (event.xcrossing.window != child)
	    || (event.xcrossing.detail != NotifyAncestor)
	    || (event.xcrossing.x != 3)
	    || (event.xcrossing.y != 3)) {
	result = 18;
	goto cleanup;
    }
    if ((XEventsQueued(display, QueuedAlready) != 0)
	    || (XUngrabPointer(display, CurrentTime) != Success)) {
	result = 19;
	goto cleanup;
    }

    if (XSelectInput(display, child,
	    EnterWindowMask | LeaveWindowMask | PointerMotionMask)
	    != Success) {
	result = 20;
	goto cleanup;
    }
    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 0, 0, 0);
    BrowserClearEventQueue();
    if (!X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow, 0,
	    0, childRootX + 4, childRootY + 4, 2004)) {
	result = 21;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify)
	    || (event.xcrossing.window != parent)
	    || (event.xcrossing.detail != NotifyVirtual)) {
	result = 22;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify)
	    || (event.xcrossing.window != child)
	    || (event.xcrossing.detail != NotifyAncestor)
	    || (event.xcrossing.x != 4)
	    || (event.xcrossing.y != 4)) {
	result = 23;
	goto cleanup;
    }
    if (XPending(display) != 0
            || !X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
                    0, 0, childRootX + 5, childRootY + 5, 2005)
            || !BrowserPopEvent(&event, NULL)
            || (event.type != MotionNotify)
            || (event.xmotion.window != child)
            || (event.xmotion.x != 5)
            || (event.xmotion.y != 5)) {
        result = 24;
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	result = 25;
	goto cleanup;
    }

    mapTarget = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 180, 30,
	    40, 30, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL);
    if ((mapTarget == None)
	    || (XSelectInput(display, mapTarget, EnterWindowMask)
		    != Success)) {
	result = 26;
	goto cleanup;
    }
    BrowserWindowRootOffset(mapTarget, &mapTargetRootX, &mapTargetRootY);
    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, mapTargetRootX + 10,
	    mapTargetRootY + 12, 0);
    BrowserClearEventQueue();
    if (XMapWindow(display, mapTarget) != Success) {
	result = 27;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != EnterNotify)
	    || (event.xcrossing.window != mapTarget)
	    || (event.xcrossing.detail != NotifyAncestor)
	    || (event.xcrossing.x != 10)
	    || (event.xcrossing.y != 12)
	    || (event.xcrossing.x_root != mapTargetRootX + 10)
	    || (event.xcrossing.y_root != mapTargetRootY + 12)) {
	result = 28;
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	result = 29;
	goto cleanup;
    }
    result = 1;

cleanup:
    (void)XUngrabPointer(display, CurrentTime);
    BrowserClearEventQueue();
    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 0, 0, 0);
    if (mapTarget != None) {
	(void)XDestroyWindow(display, mapTarget);
    }
    if (child != None) {
	(void)XDestroyWindow(display, child);
    }
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    BrowserClearEventQueue();
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestFocusEventHierarchy(void)
{
    Display *display;
    XEvent event;
    Window parentA = None;
    Window childA = None;
    Window parentB = None;
    Window childB = None;
    int result = 0;
    int screen;

#define EXPECT_FOCUS_EVENT(expectedType, expectedWindow, expectedDetail, code) \
    do { \
	if (!BrowserPopEvent(&event, NULL) \
		|| (event.type != (expectedType)) \
		|| (event.xfocus.window != (expectedWindow)) \
		|| (event.xfocus.detail != (expectedDetail)) \
		|| (event.xfocus.mode != NotifyNormal)) { \
	    result = (code); \
	    goto cleanup; \
	} \
    } while (0)

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    BrowserClearEventQueue();
    parentA = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 30, 30, 100,
	    80, 0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    childA = XCreateWindow(display, parentA, 5, 6, 30, 20, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    parentB = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 180, 30, 100,
	    80, 0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    childB = XCreateWindow(display, parentB, 5, 6, 30, 20, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    if ((parentA == None) || (childA == None) || (parentB == None)
	    || (childB == None)
	    || (XSelectInput(display, parentA, FocusChangeMask) != Success)
	    || (XSelectInput(display, childA, FocusChangeMask) != Success)
	    || (XSelectInput(display, parentB, FocusChangeMask) != Success)
	    || (XSelectInput(display, childB, FocusChangeMask) != Success)
	    || (XMapWindow(display, parentA) != Success)
	    || (XMapWindow(display, childA) != Success)
	    || (XMapWindow(display, parentB) != Success)
	    || (XMapWindow(display, childB) != Success)
	    || (XSetInputFocus(display, x11wasm_browserDisplay.rootWindow,
		    RevertToParent, CurrentTime) != Success)) {
	result = 2;
	goto cleanup;
    }

    BrowserClearEventQueue();
    if (XSetInputFocus(display, childA, RevertToParent, CurrentTime)
	    != Success) {
	result = 3;
	goto cleanup;
    }
    EXPECT_FOCUS_EVENT(FocusIn, parentA, NotifyVirtual, 4);
    EXPECT_FOCUS_EVENT(FocusIn, childA, NotifyAncestor, 5);
    if (XEventsQueued(display, QueuedAlready) != 0) {
	result = 6;
	goto cleanup;
    }

    if (XSetInputFocus(display, parentA, RevertToParent, CurrentTime)
	    != Success) {
	result = 7;
	goto cleanup;
    }
    EXPECT_FOCUS_EVENT(FocusOut, childA, NotifyAncestor, 8);
    EXPECT_FOCUS_EVENT(FocusIn, parentA, NotifyInferior, 9);
    if (XEventsQueued(display, QueuedAlready) != 0) {
	result = 10;
	goto cleanup;
    }

    if (XSetInputFocus(display, childA, RevertToParent, CurrentTime)
	    != Success) {
	result = 11;
	goto cleanup;
    }
    EXPECT_FOCUS_EVENT(FocusOut, parentA, NotifyInferior, 12);
    EXPECT_FOCUS_EVENT(FocusIn, childA, NotifyAncestor, 13);
    if (XEventsQueued(display, QueuedAlready) != 0) {
	result = 14;
	goto cleanup;
    }

    if (XSetInputFocus(display, childB, RevertToParent, CurrentTime)
	    != Success) {
	result = 15;
	goto cleanup;
    }
    EXPECT_FOCUS_EVENT(FocusOut, childA, NotifyNonlinear, 16);
    EXPECT_FOCUS_EVENT(FocusOut, parentA, NotifyNonlinearVirtual, 17);
    EXPECT_FOCUS_EVENT(FocusIn, parentB, NotifyNonlinearVirtual, 18);
    EXPECT_FOCUS_EVENT(FocusIn, childB, NotifyNonlinear, 19);
    if (XEventsQueued(display, QueuedAlready) != 0) {
	result = 20;
	goto cleanup;
    }
    result = 1;

#undef EXPECT_FOCUS_EVENT

cleanup:
    (void)XSetInputFocus(display, x11wasm_browserDisplay.rootWindow, RevertToParent,
	    CurrentTime);
    BrowserClearEventQueue();
    if (childB != None) {
	(void)XDestroyWindow(display, childB);
    }
    if (parentB != None) {
	(void)XDestroyWindow(display, parentB);
    }
    if (childA != None) {
	(void)XDestroyWindow(display, childA);
    }
    if (parentA != None) {
	(void)XDestroyWindow(display, parentA);
    }
    BrowserClearEventQueue();
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestFocusRevertOnUnviewable(void)
{
    Display *display;
    XEvent event;
    Window parent = None;
    Window child = None;
    Window secondChild = None;
    Window destroyedChild = None;
    Window returnedFocus = None;
    int returnedRevert = 0;
    int result = 0;
    int screen;

#define EXPECT_FOCUS_EVENT(expectedType, expectedWindow, expectedDetail, code) \
    do { \
	if (!BrowserPopEvent(&event, NULL) \
		|| (event.type != (expectedType)) \
		|| (event.xfocus.window != (expectedWindow)) \
		|| (event.xfocus.detail != (expectedDetail)) \
		|| (event.xfocus.mode != NotifyNormal)) { \
	    result = (code); \
	    goto cleanup; \
	} \
    } while (0)

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    BrowserClearEventQueue();
    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 40, 40, 100,
	    80, 0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    child = XCreateWindow(display, parent, 5, 6, 30, 20, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    if ((parent == None) || (child == None)
	    || (XSelectInput(display, parent, FocusChangeMask) != Success)
	    || (XSelectInput(display, child, FocusChangeMask) != Success)
	    || (XMapWindow(display, parent) != Success)
	    || (XMapWindow(display, child) != Success)
	    || (XSetInputFocus(display, child, RevertToParent, CurrentTime)
		    != Success)) {
	result = 2;
	goto cleanup;
    }

    BrowserClearEventQueue();
    destroyedChild = child;
    if (XDestroyWindow(display, child) != Success) {
	result = 3;
	goto cleanup;
    }
    child = None;
    (void)XGetInputFocus(display, &returnedFocus, &returnedRevert);
    if ((returnedFocus != parent) || (returnedRevert != RevertToNone)) {
	result = 4;
	goto cleanup;
    }
    EXPECT_FOCUS_EVENT(FocusOut, destroyedChild, NotifyAncestor, 5);
    EXPECT_FOCUS_EVENT(FocusIn, parent, NotifyInferior, 6);

    secondChild = XCreateWindow(display, parent, 8, 9, 30, 20, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    if ((secondChild == None)
	    || (XSelectInput(display, secondChild, FocusChangeMask) != Success)
	    || (XMapWindow(display, secondChild) != Success)
	    || (XSetInputFocus(display, secondChild, RevertToParent,
		    CurrentTime) != Success)) {
	result = 7;
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (XUnmapWindow(display, parent) != Success) {
	result = 8;
	goto cleanup;
    }
    (void)XGetInputFocus(display, &returnedFocus, &returnedRevert);
    if ((returnedFocus != x11wasm_browserDisplay.rootWindow)
	    || (returnedRevert != RevertToNone)) {
	result = 9;
	goto cleanup;
    }
    result = 1;

#undef EXPECT_FOCUS_EVENT

cleanup:
    (void)XSetInputFocus(display, x11wasm_browserDisplay.rootWindow, RevertToParent,
	    CurrentTime);
    BrowserClearEventQueue();
    if (secondChild != None) {
	(void)XDestroyWindow(display, secondChild);
    }
    if (child != None) {
	(void)XDestroyWindow(display, child);
    }
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    BrowserClearEventQueue();
    return result;
}
