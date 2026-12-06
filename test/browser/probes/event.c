#include "XlibInt.h"
#include "callbacks.h"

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

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSetSynchronizeState(int enabled)
{
    BrowserInitDisplay();
    (void)XSynchronize(&x11wasm_browserDisplay.display, enabled ? True : False);
    return Success;
}
