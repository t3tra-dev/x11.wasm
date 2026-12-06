#include "XlibInt.h"
#include "callbacks.h"

EMSCRIPTEN_KEEPALIVE int
X11WasmTestWheelEventConstants(void)
{
    Display *display;
    XSetWindowAttributes attributes;
    XWindowAttributes windowAttributes;
    XEvent event;
    Window window = None;
    long rootEventMask;
    int internal = 0;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    rootEventMask = x11wasm_browserDisplay.rootResource.atts.event_mask;
    BrowserClearEventQueue();
    if ((X11_WASM_BROWSER_WHEEL_EVENT != (MappingNotify + 1))
	    || (X11_WASM_BROWSER_WHEEL_MASK != (1L << 28))) {
	result = 10;
	goto cleanup;
    }
#ifdef MouseWheelEvent
    result = 18;
    goto cleanup;
#endif
#ifdef MouseWheelMask
    result = 19;
    goto cleanup;
#endif
    if (XSelectInput(display, x11wasm_browserDisplay.rootWindow,
	    rootEventMask | X11_WASM_BROWSER_WHEEL_MASK) != Success) {
	result = 20;
	goto cleanup;
    }
    if (!X11WasmQueueWheelEvent((unsigned int)x11wasm_browserDisplay.rootWindow, 120,
	    0, 12, 14, CurrentTime)) {
	result = 11;
	goto cleanup;
    }
    if (!BrowserPopEvent(&event, &internal)) {
	result = 12;
	goto cleanup;
    }
    BrowserClearEventQueue();
    if ((event.type != X11_WASM_BROWSER_WHEEL_EVENT) || !internal
	    || (event.xbutton.window != x11wasm_browserDisplay.rootWindow)
	    || (event.xbutton.button != 120U)
	    || (event.xbutton.x_root != 12)
	    || (event.xbutton.y_root != 14)) {
	result = 13;
	goto cleanup;
    }
    memset(&attributes, 0, sizeof(attributes));
    attributes.event_mask = X11_WASM_BROWSER_WHEEL_MASK;
    window = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 8, 6, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    CWEventMask, &attributes);
    if (window == None) {
	result = 14;
	goto cleanup;
    }
    memset(&windowAttributes, 0, sizeof(windowAttributes));
    if ((XGetWindowAttributes(display, window, &windowAttributes) == 0)
	    || ((windowAttributes.your_event_mask
		    & X11_WASM_BROWSER_WHEEL_MASK) == 0)) {
	result = 15;
	goto cleanup;
    }
    if (XSelectInput(display, window,
	    ExposureMask | X11_WASM_BROWSER_WHEEL_MASK)
	    != Success) {
	result = 16;
	goto cleanup;
    }
    memset(&windowAttributes, 0, sizeof(windowAttributes));
    if ((XGetWindowAttributes(display, window, &windowAttributes) == 0)
	    || ((windowAttributes.your_event_mask
		    & (ExposureMask | X11_WASM_BROWSER_WHEEL_MASK))
		    != (ExposureMask | X11_WASM_BROWSER_WHEEL_MASK))) {
	result = 17;
	goto cleanup;
    }
    result = 1;

cleanup:
    (void)XSelectInput(display, x11wasm_browserDisplay.rootWindow, rootEventMask);
    BrowserClearEventQueue();
    if (window != None) {
	(void)XDestroyWindow(display, window);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestDomInputSelectionMasks(void)
{
    Display *display;
    XSetWindowAttributes attributes;
    XEvent event;
    Window parent = None;
    Window child = None;
    Window grabWindow = None;
    Window ownerTarget = None;
    int grabRootX = 0;
    int grabRootY = 0;
    int ownerTargetRootX = 0;
    int ownerTargetRootY = 0;
    unsigned int keycode;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    keycode = (unsigned int)XKeysymToKeycode(display, XK_a);
    if (keycode == 0) {
	return 2;
    }
    BrowserClearEventQueue();
    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 20, 20, 100,
	    80, 0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    child = XCreateWindow(display, parent, 5, 6, 30, 20, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), 0, NULL);
    grabWindow = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 140, 20,
	    40, 40, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL);
    ownerTarget = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 190, 20,
	    40, 40, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL);
    if ((parent == None) || (child == None) || (grabWindow == None)
	    || (ownerTarget == None)
	    || (XMapWindow(display, parent) != Success)
	    || (XMapWindow(display, child) != Success)
	    || (XMapWindow(display, grabWindow) != Success)
	    || (XMapWindow(display, ownerTarget) != Success)) {
	result = 3;
	goto cleanup;
    }
    BrowserWindowRootOffset(grabWindow, &grabRootX, &grabRootY);
    BrowserWindowRootOffset(ownerTarget, &ownerTargetRootX,
	    &ownerTargetRootY);

    BrowserClearEventQueue();
    if ((XSelectInput(display, parent,
		    KeyPressMask | ButtonPressMask | PointerMotionMask)
		    != Success)
	    || (XSelectInput(display, child, NoEventMask) != Success)
	    || (XSetInputFocus(display, child, RevertToParent, CurrentTime)
		    != Success)) {
	result = 4;
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (!BrowserQueueKeyEventFields(KeyPress, child, keycode, XK_a, 0,
	    26, 27, 1000, 0)
	    || !BrowserPopMatchingEvent(parent, KeyPressMask, &event)
	    || (event.type != KeyPress) || (event.xkey.window != parent)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 5;
	goto cleanup;
    }
    if (!X11WasmQueuePointerEvent(ButtonPress, x11wasm_browserDisplay.rootWindow,
	    Button1, 0, 26, 27, 1001)
	    || !BrowserPopMatchingEvent(parent, ButtonPressMask, &event)
	    || (event.type != ButtonPress) || (event.xbutton.window != parent)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 6;
	goto cleanup;
    }
    (void)X11WasmQueuePointerEvent(ButtonRelease, x11wasm_browserDisplay.rootWindow,
	    Button1, Button1Mask, 26, 27, 1002);
    BrowserClearEventQueue();
    if (!X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
	    0, 0, 27, 28, 1003)
	    || !BrowserPopMatchingEvent(parent, PointerMotionMask, &event)
	    || (event.type != MotionNotify) || (event.xmotion.window != parent)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 7;
	goto cleanup;
    }

    if ((XSelectInput(display, child,
		    KeyPressMask | ButtonPressMask | PointerMotionMask)
		    != Success)
	    || (XSetInputFocus(display, child, RevertToParent, CurrentTime)
		    != Success)) {
	result = 8;
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (!BrowserQueueKeyEventFields(KeyPress, child, keycode, XK_a, 0,
	    26, 27, 1010, 0)
	    || !BrowserPopMatchingEvent(child, KeyPressMask, &event)
	    || (event.type != KeyPress) || (event.xkey.window != child)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 9;
	goto cleanup;
    }
    if (!X11WasmQueuePointerEvent(ButtonPress, x11wasm_browserDisplay.rootWindow,
	    Button1, 0, 26, 27, 1011)
	    || !BrowserPopMatchingEvent(child, ButtonPressMask, &event)
	    || (event.type != ButtonPress) || (event.xbutton.window != child)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 10;
	goto cleanup;
    }
    (void)X11WasmQueuePointerEvent(ButtonRelease, x11wasm_browserDisplay.rootWindow,
	    Button1, Button1Mask, 26, 27, 1012);
    BrowserClearEventQueue();
    if (!X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
	    0, 0, 27, 28, 1013)
	    || !BrowserPopMatchingEvent(child, PointerMotionMask, &event)
	    || (event.type != MotionNotify) || (event.xmotion.window != child)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 11;
	goto cleanup;
    }

    memset(&attributes, 0, sizeof(attributes));
    attributes.do_not_propagate_mask =
	    KeyPressMask | ButtonPressMask | PointerMotionMask;
    if ((XChangeWindowAttributes(display, child, CWDontPropagate,
		    &attributes) != Success)
	    || (XSelectInput(display, child, NoEventMask) != Success)
	    || (XSetInputFocus(display, child, RevertToParent, CurrentTime)
		    != Success)) {
	result = 12;
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (BrowserQueueKeyEventFields(KeyPress, child, keycode, XK_a, 0,
	    26, 27, 1020, 0)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 13;
	goto cleanup;
    }
    if (X11WasmQueuePointerEvent(ButtonPress, x11wasm_browserDisplay.rootWindow,
	    Button1, 0, 26, 27, 1021)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 14;
	goto cleanup;
    }
    if (X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
	    0, 0, 27, 28, 1022)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 15;
	goto cleanup;
    }

    if ((XSelectInput(display, ownerTarget,
		    EnterWindowMask | ButtonReleaseMask | PointerMotionMask)
		    != Success)
	    || (XGrabPointer(display, grabWindow, True,
		    ButtonReleaseMask | PointerMotionMask, GrabModeAsync,
		    GrabModeAsync, None, None, CurrentTime) != GrabSuccess)) {
	result = 16;
	goto cleanup;
    }
    BrowserUpdatePointerState(grabWindow, grabRootX + 1, grabRootY + 1,
	    Button1Mask);
    x11wasm_browserDisplay.pointerCaptureWindow = grabWindow;
    BrowserSyncPointerState();
    BrowserClearEventQueue();
    if (!X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
	    0, Button1Mask, ownerTargetRootX + 2, ownerTargetRootY + 3,
	    1030)
	    || !BrowserPopMatchingEvent(ownerTarget, EnterWindowMask, &event)
	    || (event.type != EnterNotify)
	    || (event.xcrossing.window != ownerTarget)
	    || (event.xcrossing.x != 2)
	    || (event.xcrossing.y != 3)
	    || XPending(display) != 0
	    || !X11WasmQueuePointerEvent(MotionNotify, x11wasm_browserDisplay.rootWindow,
		    0, Button1Mask, ownerTargetRootX + 3, ownerTargetRootY + 3, 1031)
	    || !BrowserPopMatchingEvent(ownerTarget, PointerMotionMask, &event)
	    || (event.type != MotionNotify)
	    || (event.xmotion.window != ownerTarget)
	    || (event.xmotion.x != 3)
	    || (event.xmotion.y != 3)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 17;
	goto cleanup;
    }
    memset(&attributes, 0, sizeof(attributes));
    attributes.do_not_propagate_mask = ButtonReleaseMask;
    if ((XChangeWindowAttributes(display, ownerTarget, CWDontPropagate,
		    &attributes) != Success)
	    || (XSelectInput(display, ownerTarget, NoEventMask) != Success)) {
	result = 18;
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (!X11WasmQueuePointerEvent(ButtonRelease, x11wasm_browserDisplay.rootWindow,
	    Button1, Button1Mask, ownerTargetRootX + 2, ownerTargetRootY + 3,
	    1031)
	    || !BrowserPopEvent(&event, NULL)
	    || (event.type != ButtonRelease)
	    || (event.xbutton.window != grabWindow)
	    || (event.xbutton.x_root != ownerTargetRootX + 2)
	    || (event.xbutton.y_root != ownerTargetRootY + 3)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	result = 19;
	goto cleanup;
    }
    if (XUngrabPointer(display, CurrentTime) != Success) {
	result = 20;
	goto cleanup;
    }
    result = 1;

cleanup:
    (void)XUngrabPointer(display, CurrentTime);
    BrowserClearEventQueue();
    x11wasm_browserDisplay.pointerCaptureWindow = None;
    BrowserSyncPointerState();
    if (ownerTarget != None) {
	(void)XDestroyWindow(display, ownerTarget);
    }
    if (grabWindow != None) {
	(void)XDestroyWindow(display, grabWindow);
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
X11WasmTestConfigureDomPointerMapping(unsigned int window, int remapped)
{
    Display *display;
    Window xid = (Window)window;
    unsigned char pointerMap[5] = {
	Button1, Button2, Button3, Button4, Button5
    };

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    if (BrowserWindowResource(xid) == NULL) {
	return 0;
    }
    if (remapped) {
	pointerMap[0] = Button2;
	pointerMap[1] = Button1;
    }
    if ((XSetPointerMapping(display, pointerMap, 5) != MappingSuccess)
	    || (XSelectInput(display, xid, remapped
		    ? (ButtonPressMask | ButtonReleaseMask) : NoEventMask)
		    != Success)) {
	return 0;
    }
    BrowserClearEventQueue();
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestReadDomPointerMappingEvents(unsigned int window)
{
    Display *display;
    Window xid = (Window)window;
    XEvent event;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    if (BrowserWindowResource(xid) == NULL) {
	return 0;
    }
    if (!BrowserPopMatchingEvent(xid, ButtonPressMask, &event)) {
	return 2;
    }
    if ((event.type != ButtonPress) || (event.xbutton.button != Button2)
	    || (event.xbutton.state != 0)) {
	return 3;
    }
    if (!BrowserPopMatchingEvent(xid, ButtonReleaseMask, &event)) {
	return 4;
    }
    if ((event.type != ButtonRelease) || (event.xbutton.button != Button2)
	    || (event.xbutton.state != Button2Mask)) {
	return 5;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	return 6;
    }
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestPointerCancellation(
    int explicitGrab)
{
    Display *display = X11WasmGetDisplay(NULL);
    Window root = DefaultRootWindow(display);
    Window window = XCreateSimpleWindow(display, root, 10, 10, 80, 60,
	    0, 0, 0);
    unsigned int mask = ButtonPressMask | ButtonReleaseMask | PointerMotionMask;
    XEvent event;
    int result = 0;

    (void)XMapWindow(display, window);
    (void)XSelectInput(display, window, mask);
    if (explicitGrab) {
	(void)XGrabPointer(display, window, False, mask, GrabModeAsync,
		GrabModeAsync, None, None, CurrentTime);
    } else {
	(void)XGrabButton(display, Button1, ShiftMask, window, False, mask,
		GrabModeAsync, GrabModeAsync, None, None);
    }
    BrowserClearEventQueue();
    (void)X11WasmQueuePointerEvent(ButtonPress, BrowserJsXId(root),
	    Button1, ShiftMask, 15, 15, CurrentTime);
    if ((x11wasm_browserDisplay.pointerGrabWindow != window)
	    || (x11wasm_browserDisplay.pointerCaptureWindow != window)
	    || ((x11wasm_browserDisplay.pointerState & Button1Mask) == 0)) {
	result = 10;
	goto cleanup;
    }
    if (!XCheckWindowEvent(display, window, ButtonPressMask, &event)) {
	result = 12;
	goto cleanup;
    }
    (void)X11WasmCancelPointerInput();
    if ((x11wasm_browserDisplay.pointerCaptureWindow != None)
	    || (x11wasm_browserDisplay.pointerState != ShiftMask)
	    || (x11wasm_browserDisplay.pointerGrabWindow
		    != (explicitGrab ? window : None))) {
	result = 11;
	goto cleanup;
    }
    (void)X11WasmQueuePointerEvent(ButtonPress, BrowserJsXId(root),
	    Button1, ShiftMask, 15, 15, CurrentTime);
    (void)X11WasmQueuePointerEvent(ButtonRelease, BrowserJsXId(root),
	    Button1, ShiftMask | Button1Mask, 15, 15, CurrentTime);
    if (!XCheckWindowEvent(display, window, ButtonPressMask, &event)
	    || (event.xbutton.state != ShiftMask)
	    || !XCheckWindowEvent(display, window, ButtonReleaseMask, &event)
	    || (event.xbutton.state != (ShiftMask | Button1Mask))
	    || (x11wasm_browserDisplay.pointerCaptureWindow != None)) {
	result = 13;
	goto cleanup;
    }
    result = 1;

cleanup:
    (void)XUngrabPointer(display, CurrentTime);
    (void)XDestroyWindow(display, window);
    BrowserClearEventQueue();
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestUnviewableInputLifetime(
    int scenario)
{
    Display *display = X11WasmGetDisplay(NULL);
    Window root = DefaultRootWindow(display);
    Window parent = XCreateSimpleWindow(display, root, 10, 10, 160, 100,
	    0, 0, 0);
    Window child = XCreateSimpleWindow(display, parent, 0, 0, 60, 40,
	    0, 0, 0);
    Window confine = XCreateSimpleWindow(display, parent, 70, 0, 60, 40,
	    0, 0, 0);
    XIM inputMethod = XOpenIM(display, NULL, NULL, NULL);
    XIC inputContext = NULL;
    int result = 0;

    (void)XMapWindow(display, parent);
    (void)XMapWindow(display, child);
    (void)XMapWindow(display, confine);
    if (inputMethod == NULL) {
	result = 10;
	goto cleanup;
    }
    inputContext = XCreateIC(inputMethod, XNInputStyle,
	    XIMPreeditNothing | XIMStatusNothing, XNClientWindow, child,
	    XNFocusWindow, child, NULL);
    if (inputContext == NULL) {
	result = 11;
	goto cleanup;
    }
    XSetICFocus(inputContext);
    (void)XSetInputFocus(display, child, RevertToParent, CurrentTime);
    if ((XGrabPointer(display, child, False,
	    ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
	    GrabModeAsync, GrabModeAsync, confine, None, CurrentTime)
	    != GrabSuccess)
	    || (XGrabKeyboard(display, child, False, GrabModeAsync,
		    GrabModeAsync, CurrentTime) != GrabSuccess)) {
	result = 12;
	goto cleanup;
    }
    (void)X11WasmQueuePointerEvent(ButtonPress, BrowserJsXId(root),
	    Button1, 0, 15, 15, CurrentTime);
    if (scenario == 3) {
	(void)XDestroyWindow(display, parent);
	parent = None;
    } else {
	(void)XUnmapWindow(display, (scenario == 0) ? parent
		: ((scenario == 1) ? child : confine));
    }
    if (x11wasm_browserDisplay.pointerGrabWindow != None) {
	result = 20;
	goto cleanup;
    }
    if (scenario != 2) {
	if (x11wasm_browserDisplay.keyboardGrabWindow != None) {
	    result = 21;
	    goto cleanup;
	}
	if (x11wasm_focusedInputContext != NULL) {
	    result = 22;
	    goto cleanup;
	}
	if (x11wasm_browserDisplay.pointerCaptureWindow != None) {
	    result = 25;
	    goto cleanup;
	}
	if ((x11wasm_browserDisplay.focusWindow != ((scenario == 1)
		? parent : root))
		|| (x11wasm_browserDisplay.focusRevertTo != RevertToNone)) {
	    result = 23;
	    goto cleanup;
	}
    } else if ((x11wasm_browserDisplay.keyboardGrabWindow != child)
	    || (x11wasm_focusedInputContext != inputContext)) {
	result = 24;
	goto cleanup;
    }
    result = 1;

cleanup:
    (void)XUngrabPointer(display, CurrentTime);
    (void)XUngrabKeyboard(display, CurrentTime);
    (void)XSetInputFocus(display, root, RevertToNone, CurrentTime);
    if (inputContext != NULL) {
	XDestroyIC(inputContext);
    }
    if (inputMethod != NULL) {
	(void)XCloseIM(inputMethod);
    }
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    BrowserClearEventQueue();
    return result;
}

static int
BrowserTestPointerSubwindow(
    int type,
    int x,
    int y,
    Window target,
    Window child)
{
    XEvent event;
    int localX, localY;

    if (type == MotionNotify) {
        /* Start inside the same source window, after any crossing. */
        XWarpPointer(&x11wasm_browserDisplay.display, None,
                x11wasm_browserDisplay.rootWindow, 0, 0, 0, 0, x - 1, y);
    }
    BrowserClearEventQueue();
    BrowserWindowCoordinatesFromRoot(target, x, y, &localX, &localY);
    return X11WasmQueuePointerEvent(type, 0, type == MotionNotify ? 0 : 1,
	    type == ButtonRelease ? Button1Mask : 0, x, y, 1)
	    && XCheckTypedWindowEvent(&x11wasm_browserDisplay.display, target, type, &event)
	    && (event.xmotion.subwindow == child)
	    && (event.xmotion.x == localX) && (event.xmotion.y == localY)
	    && (event.xmotion.x_root == x) && (event.xmotion.y_root == y);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestPointerEventSubwindows(void)
{
    Display *display = X11WasmGetDisplay(NULL);
    Window root = DefaultRootWindow(display);
    Window parent = XCreateSimpleWindow(display, root, 10, 20, 40, 30, 0, 0, 0);
    Window child = XCreateSimpleWindow(display, parent, 5, 7, 20, 15, 0, 0, 0);
    Window grandchild = XCreateSimpleWindow(display, child, 1, 1, 5, 5, 0, 0, 0);
    Window front = None;
    int result = 0;

    XMapWindow(display, parent);
    XMapWindow(display, child);
    XMapWindow(display, grandchild);
    XSelectInput(display, parent,
	    PointerMotionMask | ButtonPressMask | ButtonReleaseMask);
    result = 10;
    if (!BrowserTestPointerSubwindow(MotionNotify, 17, 30, parent, child)
	    || !BrowserTestPointerSubwindow(ButtonPress, 17, 30, parent, child)
	    || !BrowserTestPointerSubwindow(ButtonRelease, 17, 30, parent, child)) {
	goto cleanup;
    }
    XSelectInput(display, grandchild, PointerMotionMask);
    result = 11;
    if (!BrowserTestPointerSubwindow(MotionNotify, 17, 30, grandchild, None)) {
	goto cleanup;
    }
    XSelectInput(display, grandchild, NoEventMask);
    front = XCreateSimpleWindow(display, parent, 5, 7, 10, 10, 0, 0, 0);
    XMapWindow(display, front);
    result = 12;
    if (!BrowserTestPointerSubwindow(MotionNotify, 17, 30, parent, front)) {
	goto cleanup;
    }
    XUnmapWindow(display, front);
    result = 13;
    if (!BrowserTestPointerSubwindow(MotionNotify, 17, 30, parent, child)) {
	goto cleanup;
    }
    result = 14;
    if ((XGrabPointer(display, root, False, PointerMotionMask, GrabModeAsync,
	    GrabModeAsync, None, None, CurrentTime) != GrabSuccess)
	    || !BrowserTestPointerSubwindow(MotionNotify, 17, 30, root, parent)
	    || !BrowserTestPointerSubwindow(MotionNotify, 2, 2, root, None)) {
	goto cleanup;
    }
    XUngrabPointer(display, CurrentTime);
    result = 15;
    if ((XGrabPointer(display, parent, True, PointerMotionMask, GrabModeAsync,
	    GrabModeAsync, None, None, CurrentTime) != GrabSuccess)
	    || !BrowserTestPointerSubwindow(MotionNotify, 17, 30, parent, child)
	    || !BrowserTestPointerSubwindow(MotionNotify, 2, 2, root, None)) {
	goto cleanup;
    }
    XUngrabPointer(display, CurrentTime);
    result = 16;
    if ((XGrabPointer(display, parent, False, PointerMotionMask, GrabModeAsync,
	    GrabModeAsync, None, None, CurrentTime) != GrabSuccess)
	    || !BrowserTestPointerSubwindow(MotionNotify, 2, 2, parent, None)) {
	goto cleanup;
    }
    result = 1;
cleanup:
    XUngrabPointer(display, CurrentTime);
    XDestroyWindow(display, parent);
    BrowserClearEventQueue();
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestQueryPointerApis(void)
{
    Display *display;
    Window parent = None;
    Window child = None;
    Window grandchild = None;
    Window rootReturn = None;
    Window childReturn = None;
    int rootX = -1;
    int rootY = -1;
    int winX = -1;
    int winY = -1;
    unsigned int mask = 0;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 10, 20, 40,
	    30, 0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    child = XCreateWindow(display, parent, 5, 7, 20, 15, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), 0, NULL);
    grandchild = XCreateWindow(display, child, 1, 1, 5, 5, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    if ((parent == None) || (child == None) || (grandchild == None)
	    || (XMapWindow(display, parent) != Success)
	    || (XMapWindow(display, child) != Success)
	    || (XMapWindow(display, grandchild) != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    /* Translate across multiple ancestors in both directions. */
    if (!XTranslateCoordinates(display, child, RootWindow(display, screen), 2, 3,
            &winX, &winY, &childReturn) || winX != 17 || winY != 30 || childReturn != parent ||
            !XTranslateCoordinates(display, RootWindow(display, screen), child, 1, 2,
            &winX, &winY, &childReturn) || winX != -14 || winY != -25 || childReturn != None) {
        goto cleanup;
    }
    BrowserUpdatePointerState(grandchild, 17, 30, Button1Mask | ShiftMask);

    if (!XQueryPointer(display, x11wasm_browserDisplay.rootWindow, &rootReturn,
	    &childReturn, &rootX, &rootY, &winX, &winY, &mask)
	    || (rootReturn != x11wasm_browserDisplay.rootWindow)
	    || (childReturn != parent)
	    || (rootX != 17) || (rootY != 30)
	    || (winX != 17) || (winY != 30)
	    || (mask != (Button1Mask | ShiftMask))) {
	goto cleanup;
    }

    rootReturn = childReturn = None;
    rootX = rootY = winX = winY = -1;
    mask = 0;
    if (!XQueryPointer(display, parent, &rootReturn, &childReturn, &rootX,
	    &rootY, &winX, &winY, &mask)
	    || (rootReturn != x11wasm_browserDisplay.rootWindow)
	    || (childReturn != child)
	    || (rootX != 17) || (rootY != 30)
	    || (winX != 7) || (winY != 10)
	    || (mask != (Button1Mask | ShiftMask))) {
	goto cleanup;
    }

    rootReturn = childReturn = None;
    rootX = rootY = winX = winY = -1;
    mask = 0;
    if (!XQueryPointer(display, child, &rootReturn, &childReturn, &rootX,
	    &rootY, &winX, &winY, &mask)
	    || (rootReturn != x11wasm_browserDisplay.rootWindow)
	    || (childReturn != grandchild)
	    || (rootX != 17) || (rootY != 30)
	    || (winX != 2) || (winY != 3)
	    || (mask != (Button1Mask | ShiftMask))) {
	goto cleanup;
    }

    rootReturn = childReturn = None;
    rootX = rootY = winX = winY = -1;
    mask = 0;
    if (!XQueryPointer(display, grandchild, &rootReturn, &childReturn,
	    &rootX, &rootY, &winX, &winY, &mask)
	    || (rootReturn != x11wasm_browserDisplay.rootWindow)
	    || (childReturn != None)
	    || (rootX != 17) || (rootY != 30)
	    || (winX != 1) || (winY != 2)
	    || (mask != (Button1Mask | ShiftMask))) {
	goto cleanup;
    }

    if (XWarpPointer(display, child, parent, 0, 0, 1, 1, 11, 12)
	    != Success) {
	goto cleanup;
    }
    rootReturn = childReturn = None;
    rootX = rootY = winX = winY = -1;
    mask = 0;
    if (!XQueryPointer(display, x11wasm_browserDisplay.rootWindow, &rootReturn,
	    &childReturn, &rootX, &rootY, &winX, &winY, &mask)
	    || (rootReturn != x11wasm_browserDisplay.rootWindow)
	    || (childReturn != parent)
	    || (rootX != 17) || (rootY != 30)
	    || (winX != 17) || (winY != 30)
	    || (mask != (Button1Mask | ShiftMask))) {
	goto cleanup;
    }

    if (XWarpPointer(display, child, grandchild, 2, 3, 1, 1, 2, 1)
	    != Success) {
	goto cleanup;
    }
    rootReturn = childReturn = None;
    rootX = rootY = winX = winY = -1;
    mask = 0;
    if (!XQueryPointer(display, grandchild, &rootReturn, &childReturn,
	    &rootX, &rootY, &winX, &winY, &mask)
	    || (rootReturn != x11wasm_browserDisplay.rootWindow)
	    || (childReturn != None)
	    || (rootX != 18) || (rootY != 29)
	    || (winX != 2) || (winY != 1)
	    || (mask != (Button1Mask | ShiftMask))) {
	goto cleanup;
    }
    result = 1;

cleanup:
    BrowserClearEventQueue();
    BrowserUpdatePointerState(x11wasm_browserDisplay.rootWindow, 0, 0, 0);
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}
