#include "XlibInt.h"
#include "callbacks.h"

static int
BrowserTestQueryTreeOrder(
    Display *display,
    Window parent,
    const Window *expected,
    unsigned int expectedCount)
{
    Window rootReturn = None;
    Window parentReturn = None;
    Window *children = NULL;
    unsigned int childCount = 0;
    unsigned int i;
    int result = 0;

    if (!XQueryTree(display, parent, &rootReturn, &parentReturn, &children,
	    &childCount)) {
	goto cleanup;
    }
    if ((rootReturn != x11wasm_browserDisplay.rootWindow)
	    || (parentReturn != x11wasm_browserDisplay.rootWindow)
	    || (childCount != expectedCount)) {
	goto cleanup;
    }
    for (i = 0; i < expectedCount; i++) {
	if ((children == NULL) || (children[i] != expected[i])) {
	    goto cleanup;
	}
    }
    result = 1;

cleanup:
    if (children != NULL) {
	XFree(children);
    }
    return result;
}

static int
BrowserTestPopConfigureEvent(
    Window window,
    Window above)
{
    XEvent event;

    memset(&event, 0, sizeof(event));
    if (!BrowserPopEvent(&event, NULL)
	    || (event.type != ConfigureNotify)
	    || (event.xconfigure.event != window)
	    || (event.xconfigure.window != window)
	    || (event.xconfigure.above != above)) {
	return 0;
    }
    return 1;
}

static int
BrowserTestPopConfigureGeometryEvent(
    Window window,
    int x,
    int y,
    int width,
    int height,
    int borderWidth,
    Window above)
{
    XEvent event;

    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(window, StructureNotifyMask, &event)
	    || (event.type != ConfigureNotify)
	    || (event.xconfigure.event != window)
	    || (event.xconfigure.window != window)
	    || (event.xconfigure.x != x)
	    || (event.xconfigure.y != y)
	    || (event.xconfigure.width != width)
	    || (event.xconfigure.height != height)
	    || (event.xconfigure.border_width != borderWidth)
	    || (event.xconfigure.above != above)
	    || (event.xconfigure.override_redirect != False)) {
	return 0;
    }
    return 1;
}

static int
BrowserTestPopConfigureRequestEvent(
    Window parent,
    Window window,
    int x,
    int y,
    int width,
    int height,
    int borderWidth,
    Window above,
    int detail,
    unsigned long valueMask)
{
    XEvent event;

    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(parent, SubstructureRedirectMask, &event)
	    || (event.type != ConfigureRequest)
	    || (event.xconfigurerequest.parent != parent)
	    || (event.xconfigurerequest.window != window)
	    || (event.xconfigurerequest.x != x)
	    || (event.xconfigurerequest.y != y)
	    || (event.xconfigurerequest.width != width)
	    || (event.xconfigurerequest.height != height)
	    || (event.xconfigurerequest.border_width != borderWidth)
	    || (event.xconfigurerequest.above != above)
	    || (event.xconfigurerequest.detail != detail)
	    || (event.xconfigurerequest.value_mask != valueMask)) {
	return 0;
    }
    return 1;
}

static int
BrowserTestPopResizeRequestEvent(
    Window window,
    int width,
    int height)
{
    XEvent event;

    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(window, ResizeRedirectMask, &event)
	    || (event.type != ResizeRequest)
	    || (event.xresizerequest.window != window)
	    || (event.xresizerequest.width != width)
	    || (event.xresizerequest.height != height)) {
	return 0;
    }
    return 1;
}

static int
BrowserTestPopVisibilityEvent(
    Window window,
    int state)
{
    XEvent event;

    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(window, VisibilityChangeMask, &event)
	    || (event.type != VisibilityNotify)
	    || (event.xvisibility.window != window)
	    || (event.xvisibility.state != state)) {
	return 0;
    }
    return 1;
}

static int
BrowserTestWindowGeometryAttributes(
    Display *display,
    Window window,
    int x,
    int y,
    int width,
    int height,
    int borderWidth)
{
    XWindowAttributes attributes;

    memset(&attributes, 0, sizeof(attributes));
    if (!XGetWindowAttributes(display, window, &attributes)
	    || (attributes.x != x)
	    || (attributes.y != y)
	    || (attributes.width != width)
	    || (attributes.height != height)
	    || (attributes.border_width != borderWidth)) {
	return 0;
    }
    return 1;
}

static int
BrowserTestPopExposeEvent(
    Window window,
    int width,
    int height)
{
    XEvent event;

    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(window, ExposureMask, &event)
	    || (event.type != Expose)
	    || (event.xexpose.window != window)
	    || (event.xexpose.x != 0)
	    || (event.xexpose.y != 0)
	    || (event.xexpose.width != width)
	    || (event.xexpose.height != height)
	    || (event.xexpose.count != 0)) {
	return 0;
    }
    return 1;
}

static int
BrowserTestPopExposeGeometryEvent(
    Window window,
    int x,
    int y,
    int width,
    int height)
{
    XEvent event;

    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(window, ExposureMask, &event)
	    || (event.type != Expose)
	    || (event.xexpose.window != window)
	    || (event.xexpose.x != x)
	    || (event.xexpose.y != y)
	    || (event.xexpose.width != width)
	    || (event.xexpose.height != height)
	    || (event.xexpose.count != 0)) {
	return 0;
    }
    return 1;
}

static int
BrowserTestPopCirculateEvent(
    Window eventWindow,
    Window window,
    int place)
{
    XEvent event;

    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(eventWindow,
	    (eventWindow == window) ? StructureNotifyMask
	    : SubstructureNotifyMask, &event)
	    || (event.type != CirculateNotify)
	    || (event.xcirculate.event != eventWindow)
	    || (event.xcirculate.window != window)
	    || (event.xcirculate.place != place)) {
	return 0;
    }
    return 1;
}

static int
BrowserTestPopCirculateRequestEvent(
    Window parent,
    Window window,
    int place)
{
    XEvent event;

    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(parent, SubstructureRedirectMask, &event)
	    || (event.type != CirculateRequest)
	    || (event.xcirculaterequest.parent != parent)
	    || (event.xcirculaterequest.window != window)
	    || (event.xcirculaterequest.place != place)) {
	return 0;
    }
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestConfigureStackingApis(void)
{
    Display *display;
    XSetWindowAttributes attributes;
    XWindowChanges changes;
    XEvent event;
    Window parent = None;
    Window bottom = None;
    Window middle = None;
    Window top = None;
    Window far = None;
    Window rootReturn = None;
    Window rootAfterReturn = None;
    Window expected[4];
    Window restack[3];
    int rootX = -1;
    int rootY = -1;
    int rootAfterX = -1;
    int rootAfterY = -1;
    unsigned int rootWidth = 0;
    unsigned int rootHeight = 0;
    unsigned int rootBorderWidth = 0;
    unsigned int rootDepth = 0;
    unsigned int rootAfterWidth = 0;
    unsigned int rootAfterHeight = 0;
    unsigned int rootAfterBorderWidth = 0;
    unsigned int rootAfterDepth = 0;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    BrowserClearEventQueue();
    memset(&attributes, 0, sizeof(attributes));
    attributes.event_mask = StructureNotifyMask;
    memset(&changes, 0, sizeof(changes));
    if (!XGetGeometry(display, x11wasm_browserDisplay.rootWindow, &rootReturn,
	    &rootX, &rootY, &rootWidth, &rootHeight, &rootBorderWidth,
	    &rootDepth)) {
	goto cleanup;
    }
    changes.x = rootX + 11;
    changes.y = rootY + 13;
    changes.width = (int)rootWidth + 17;
    changes.height = (int)rootHeight + 19;
    changes.border_width = (int)rootBorderWidth + 3;
    if (XConfigureWindow(display, x11wasm_browserDisplay.rootWindow,
	    CWX | CWY | CWWidth | CWHeight | CWBorderWidth, &changes)
	    != Success) {
	goto cleanup;
    }
    if (!XGetGeometry(display, x11wasm_browserDisplay.rootWindow, &rootAfterReturn,
	    &rootAfterX, &rootAfterY, &rootAfterWidth, &rootAfterHeight,
	    &rootAfterBorderWidth, &rootAfterDepth)
	    || (rootAfterReturn != rootReturn)
	    || (rootAfterX != rootX) || (rootAfterY != rootY)
	    || (rootAfterWidth != rootWidth)
	    || (rootAfterHeight != rootHeight)
	    || (rootAfterBorderWidth != rootBorderWidth)
	    || (rootAfterDepth != rootDepth)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 100, 40, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0, NULL);
    bottom = XCreateWindow(display, parent, 0, 0, 20, 20, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), CWEventMask,
	    &attributes);
    middle = XCreateWindow(display, parent, 0, 0, 20, 20, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), CWEventMask,
	    &attributes);
    top = XCreateWindow(display, parent, 0, 0, 20, 20, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), CWEventMask,
	    &attributes);
    far = XCreateWindow(display, parent, 60, 0, 10, 10, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), CWEventMask,
	    &attributes);
    if ((parent == None) || (bottom == None) || (middle == None)
	    || (top == None) || (far == None)
	    || (XMapWindow(display, parent) != Success)
	    || (XMapWindow(display, bottom) != Success)
	    || (XMapWindow(display, middle) != Success)
	    || (XMapWindow(display, top) != Success)
	    || (XMapWindow(display, far) != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    expected[0] = bottom;
    expected[1] = middle;
    expected[2] = top;
    expected[3] = far;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    memset(&changes, 0, sizeof(changes));
    changes.sibling = far;
    changes.stack_mode = TopIf;
    if (XConfigureWindow(display, bottom, CWSibling | CWStackMode, &changes)
	    != Success) {
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	goto cleanup;
    }
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    changes.sibling = middle;
    changes.stack_mode = TopIf;
    if (XConfigureWindow(display, bottom, CWSibling | CWStackMode, &changes)
	    != Success) {
	goto cleanup;
    }
    if (!BrowserTestPopConfigureEvent(bottom, far)) {
	goto cleanup;
    }
    expected[0] = middle;
    expected[1] = top;
    expected[2] = far;
    expected[3] = bottom;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    changes.sibling = middle;
    changes.stack_mode = BottomIf;
    if (XConfigureWindow(display, bottom, CWSibling | CWStackMode, &changes)
	    != Success) {
	goto cleanup;
    }
    if (!BrowserTestPopConfigureEvent(bottom, None)) {
	goto cleanup;
    }
    expected[0] = bottom;
    expected[1] = middle;
    expected[2] = top;
    expected[3] = far;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    memset(&changes, 0, sizeof(changes));
    changes.stack_mode = Opposite;
    if (XConfigureWindow(display, far, CWStackMode, &changes) != Success) {
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	goto cleanup;
    }
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    if (XConfigureWindow(display, bottom, CWStackMode, &changes) != Success) {
	goto cleanup;
    }
    if (!BrowserTestPopConfigureEvent(bottom, far)) {
	goto cleanup;
    }
    expected[0] = middle;
    expected[1] = top;
    expected[2] = far;
    expected[3] = bottom;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    if ((XLowerWindow(display, bottom) != Success)
	    || (XRaiseWindow(display, middle) != Success)) {
	goto cleanup;
    }
    if (!BrowserTestPopConfigureEvent(bottom, None)
	    || !BrowserTestPopConfigureEvent(middle, far)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    expected[0] = bottom;
    expected[1] = top;
    expected[2] = far;
    expected[3] = middle;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    if (XSelectInput(display, parent, SubstructureNotifyMask) != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    if (XCirculateSubwindowsUp(display, parent) != Success) {
	goto cleanup;
    }
    if (!BrowserTestPopCirculateEvent(bottom, bottom, PlaceOnTop)
	    || !BrowserTestPopCirculateEvent(parent, bottom, PlaceOnTop)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    expected[0] = top;
    expected[1] = far;
    expected[2] = middle;
    expected[3] = bottom;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    if (XCirculateSubwindowsDown(display, parent) != Success) {
	goto cleanup;
    }
    if (!BrowserTestPopCirculateEvent(bottom, bottom, PlaceOnBottom)
	    || !BrowserTestPopCirculateEvent(parent, bottom, PlaceOnBottom)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    expected[0] = bottom;
    expected[1] = top;
    expected[2] = far;
    expected[3] = middle;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    if (XCirculateSubwindows(display, parent, RaiseLowest) != Success) {
	goto cleanup;
    }
    if (!BrowserTestPopCirculateEvent(bottom, bottom, PlaceOnTop)
	    || !BrowserTestPopCirculateEvent(parent, bottom, PlaceOnTop)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    expected[0] = top;
    expected[1] = far;
    expected[2] = middle;
    expected[3] = bottom;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    if (XSelectInput(display, parent, NoEventMask) != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    restack[0] = middle;
    restack[1] = top;
    restack[2] = far;
    if (XRestackWindows(display, restack, 3) != Success) {
	goto cleanup;
    }
    if (!BrowserTestPopConfigureEvent(top, far)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    expected[0] = far;
    expected[1] = top;
    expected[2] = middle;
    expected[3] = bottom;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    restack[0] = bottom;
    if (XRestackWindows(display, restack, 1) != Success) {
	goto cleanup;
    }
    if (XEventsQueued(display, QueuedAlready) != 0) {
	goto cleanup;
    }
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }

    memset(&changes, 0, sizeof(changes));
    changes.x = 5;
    changes.y = 7;
    changes.width = 21;
    changes.height = 13;
    changes.border_width = 2;
    if (XConfigureWindow(display, top,
	    CWX | CWY | CWWidth | CWHeight | CWBorderWidth, &changes)
	    != Success) {
	goto cleanup;
    }
    if (!BrowserTestPopConfigureGeometryEvent(top, 5, 7, 21, 13, 2, far)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (!BrowserTestWindowGeometryAttributes(display, top, 5, 7, 21, 13,
	    2)) {
	goto cleanup;
    }

    if (XMoveWindow(display, top, 9, 11) != Success
	    || !BrowserTestPopConfigureGeometryEvent(top, 9, 11, 21, 13, 2,
		    far)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (!BrowserTestWindowGeometryAttributes(display, top, 9, 11, 21, 13,
	    2)) {
	goto cleanup;
    }

    if (XSetWindowBorderWidth(display, top, 4) != Success
	    || !BrowserTestPopConfigureGeometryEvent(top, 9, 11, 21, 13, 4,
		    far)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (!BrowserTestWindowGeometryAttributes(display, top, 9, 11, 21, 13,
	    4)) {
	goto cleanup;
    }

    if (XSelectInput(display, top, StructureNotifyMask | ExposureMask)
	    != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (XMoveResizeWindow(display, top, 13, 17, 29, 31) != Success
	    || !BrowserTestPopConfigureGeometryEvent(top, 13, 17, 29, 31, 4,
		    far)
	    || !BrowserTestPopExposeEvent(top, 29, 31)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (!BrowserTestWindowGeometryAttributes(display, top, 13, 17, 29, 31,
	    4)) {
	goto cleanup;
    }

    if (XResizeWindow(display, top, 33, 35) != Success
	    || !BrowserTestPopConfigureGeometryEvent(top, 13, 17, 33, 35, 4,
		    far)
	    || !BrowserTestPopExposeEvent(top, 33, 35)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (!BrowserTestWindowGeometryAttributes(display, top, 13, 17, 33, 35,
	    4)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    BrowserClearEventQueue();
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSubstructureNotifyApis(void)
{
    Display *display;
    XSetWindowAttributes attributes;
    XWindowChanges changes;
    XEvent event;
    Window parent = None;
    Window child = None;
    Window destroyedChild = None;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);

    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 80, 60, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0, NULL);
    if ((parent == None)
	    || (XSelectInput(display, parent, SubstructureNotifyMask)
		    != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    child = XCreateWindow(display, parent, 1, 2, 12, 10, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), 0, NULL);
    if (child == None) {
	goto cleanup;
    }
    if (!BrowserPopMatchingEvent(parent, SubstructureNotifyMask, &event)
	    || (event.type != CreateNotify)
	    || (event.xcreatewindow.parent != parent)
	    || (event.xcreatewindow.window != child)
	    || (event.xcreatewindow.x != 1)
	    || (event.xcreatewindow.y != 2)
	    || (event.xcreatewindow.width != 12)
	    || (event.xcreatewindow.height != 10)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    if (XSelectInput(display, child, StructureNotifyMask) != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if (XMapWindow(display, child) != Success) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(child, StructureNotifyMask, &event)
	    || (event.type != MapNotify)
	    || (event.xmap.event != child)
	    || (event.xmap.window != child)) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(parent, SubstructureNotifyMask, &event)
	    || (event.type != MapNotify)
	    || (event.xmap.event != parent)
	    || (event.xmap.window != child)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    memset(&changes, 0, sizeof(changes));
    changes.x = 3;
    changes.y = 4;
    changes.width = 20;
    changes.height = 16;
    if (XConfigureWindow(display, child, CWX | CWY | CWWidth | CWHeight,
	    &changes) != Success) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(child, StructureNotifyMask, &event)
	    || (event.type != ConfigureNotify)
	    || (event.xconfigure.event != child)
	    || (event.xconfigure.window != child)
	    || (event.xconfigure.x != 3)
	    || (event.xconfigure.y != 4)
	    || (event.xconfigure.width != 20)
	    || (event.xconfigure.height != 16)) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(parent, SubstructureNotifyMask, &event)
	    || (event.type != ConfigureNotify)
	    || (event.xconfigure.event != parent)
	    || (event.xconfigure.window != child)
	    || (event.xconfigure.x != 3)
	    || (event.xconfigure.y != 4)
	    || (event.xconfigure.width != 20)
	    || (event.xconfigure.height != 16)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    if (XUnmapWindow(display, child) != Success) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(child, StructureNotifyMask, &event)
	    || (event.type != UnmapNotify)
	    || (event.xunmap.event != child)
	    || (event.xunmap.window != child)
	    || (event.xunmap.from_configure != False)) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(parent, SubstructureNotifyMask, &event)
	    || (event.type != UnmapNotify)
	    || (event.xunmap.event != parent)
	    || (event.xunmap.window != child)
	    || (event.xunmap.from_configure != False)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    destroyedChild = child;
    if (XDestroyWindow(display, child) != Success) {
	goto cleanup;
    }
    child = None;
    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(destroyedChild, StructureNotifyMask, &event)
	    || (event.type != DestroyNotify)
	    || (event.xdestroywindow.event != destroyedChild)
	    || (event.xdestroywindow.window != destroyedChild)) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    if (!BrowserPopMatchingEvent(parent, SubstructureNotifyMask, &event)
	    || (event.type != DestroyNotify)
	    || (event.xdestroywindow.event != parent)
	    || (event.xdestroywindow.window != destroyedChild)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    child = XCreateWindow(display, parent, 7, 8, 9, 10, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), 0, NULL);
    if ((child == None)
	    || (XSelectInput(display, child, StructureNotifyMask)
		    != Success)
	    || (XMapWindow(display, child) != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    destroyedChild = child;
    if (XDestroyWindow(display, child) != Success) {
	goto cleanup;
    }
    child = None;
    if ((XEventsQueued(display, QueuedAlready) != 4)
	    || (XNextEvent(display, &event) != Success)
	    || (event.type != UnmapNotify)
	    || (event.xunmap.event != destroyedChild)
	    || (event.xunmap.window != destroyedChild)
	    || (event.xunmap.from_configure != False)
	    || (XNextEvent(display, &event) != Success)
	    || (event.type != UnmapNotify)
	    || (event.xunmap.event != parent)
	    || (event.xunmap.window != destroyedChild)
	    || (event.xunmap.from_configure != False)
	    || (XNextEvent(display, &event) != Success)
	    || (event.type != DestroyNotify)
	    || (event.xdestroywindow.event != destroyedChild)
	    || (event.xdestroywindow.window != destroyedChild)
	    || (XNextEvent(display, &event) != Success)
	    || (event.type != DestroyNotify)
	    || (event.xdestroywindow.event != parent)
	    || (event.xdestroywindow.window != destroyedChild)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    child = XCreateWindow(display, parent, 7, 8, 9, 10, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), 0, NULL);
    if ((child == None)
	    || (XSelectInput(display, child, StructureNotifyMask)
		    != Success)
	    || (XMapWindow(display, child) != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    destroyedChild = child;
    if (XDestroySubwindows(display, parent) != Success) {
	goto cleanup;
    }
    child = None;
    if ((XEventsQueued(display, QueuedAlready) != 4)
	    || (XNextEvent(display, &event) != Success)
	    || (event.type != UnmapNotify)
	    || (event.xunmap.event != destroyedChild)
	    || (event.xunmap.window != destroyedChild)
	    || (event.xunmap.from_configure != False)
	    || (XNextEvent(display, &event) != Success)
	    || (event.type != UnmapNotify)
	    || (event.xunmap.event != parent)
	    || (event.xunmap.window != destroyedChild)
	    || (event.xunmap.from_configure != False)
	    || (XNextEvent(display, &event) != Success)
	    || (event.type != DestroyNotify)
	    || (event.xdestroywindow.event != destroyedChild)
	    || (event.xdestroywindow.window != destroyedChild)
	    || (XNextEvent(display, &event) != Success)
	    || (event.type != DestroyNotify)
	    || (event.xdestroywindow.event != parent)
	    || (event.xdestroywindow.window != destroyedChild)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestQueryTreeOrder(display, parent, NULL, 0)) {
	goto cleanup;
    }

    memset(&attributes, 0, sizeof(attributes));
    attributes.event_mask = NoEventMask;
    if (XChangeWindowAttributes(display, parent, CWEventMask, &attributes)
	    != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    child = XCreateWindow(display, parent, 5, 6, 8, 7, 0, CopyFromParent,
	    InputOutput, DefaultVisual(display, screen), 0, NULL);
    if ((child == None)
	    || BrowserPopMatchingEvent(parent, SubstructureNotifyMask, &event)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    result = 1;

cleanup:
    BrowserClearEventQueue();
    if (child != None) {
	(void)XDestroyWindow(display, child);
    }
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestResizeRequestRedirectApis(void)
{
    Display *requester = XOpenDisplay(NULL);
    Display *display;
    if (!requester) return 0;
    XWindowChanges changes;
    Window parent = None;
    Window target = None;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);

    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 100, 80,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    target = (parent != None) ? XCreateWindow(display, parent, 3, 4, 20, 21,
	    1, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    if ((parent == None) || (target == None)
	    || (XSelectInput(display, target,
		    ResizeRedirectMask | StructureNotifyMask)
		    != Success)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XResizeWindow(requester, target, 25, 27) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopResizeRequestEvent(target, 25, 27)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestWindowGeometryAttributes(display, target, 3, 4,
		    20, 21, 1)) {
	goto cleanup;
    }

    if (XSelectInput(display, target, ResizeRedirectMask) != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if ((XMoveResizeWindow(requester, target, 8, 9, 30, 31) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopResizeRequestEvent(target, 30, 31)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestWindowGeometryAttributes(display, target, 8, 9,
		    20, 21, 1)) {
	goto cleanup;
    }

    memset(&changes, 0, sizeof(changes));
    changes.width = 32;
    changes.border_width = 3;
    BrowserClearEventQueue();
    if ((XConfigureWindow(requester, target, CWWidth | CWBorderWidth,
	    &changes) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopResizeRequestEvent(target, 32, 21)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestWindowGeometryAttributes(display, target, 8, 9,
		    20, 21, 3)) {
	goto cleanup;
    }

    if (XSelectInput(display, parent, SubstructureRedirectMask) != Success) {
	goto cleanup;
    }
    memset(&changes, 0, sizeof(changes));
    changes.x = 11;
    changes.width = 40;
    changes.height = 41;
    BrowserClearEventQueue();
    if ((XConfigureWindow(requester, target, CWX | CWWidth | CWHeight,
	    &changes) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopConfigureRequestEvent(parent, target, 11, 9,
		    40, 41, 3, None, Above, CWX | CWWidth | CWHeight)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestWindowGeometryAttributes(display, target, 8, 9,
		    20, 21, 3)) {
	goto cleanup;
    }

    if (XSelectInput(display, parent, NoEventMask) != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if ((XMoveWindow(requester, target, 12, 13) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestWindowGeometryAttributes(display, target, 12, 13,
		    20, 21, 3)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    XCloseDisplay(requester);
    BrowserClearEventQueue();
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestVisibilityObscuredApis(void)
{
    Display *display;
    Window parent = None;
    Window bottom = None;
    Window cover = None;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);

    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 120, 90,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    bottom = (parent != None) ? XCreateWindow(display, parent, 0, 0, 40, 40,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    cover = (parent != None) ? XCreateWindow(display, parent, 10, 10, 20, 20,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    if ((parent == None) || (bottom == None) || (cover == None)
	    || (XMapWindow(display, parent) != Success)
	    || (XSelectInput(display, bottom, VisibilityChangeMask)
		    != Success)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XMapWindow(display, bottom) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopVisibilityEvent(bottom, VisibilityUnobscured)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XMapWindow(display, cover) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopVisibilityEvent(bottom,
		    VisibilityPartiallyObscured)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XMoveResizeWindow(display, cover, 0, 0, 40, 40) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopVisibilityEvent(bottom, VisibilityFullyObscured)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XMoveResizeWindow(display, cover, 0, 0, 40, 40) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XLowerWindow(display, cover) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopVisibilityEvent(bottom, VisibilityUnobscured)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XRaiseWindow(display, cover) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopVisibilityEvent(bottom, VisibilityFullyObscured)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XUnmapWindow(display, cover) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopVisibilityEvent(bottom, VisibilityUnobscured)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    BrowserClearEventQueue();
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestExposeNewlyVisibleApis(void)
{
    Display *display;
    XSetWindowAttributes exposureAttributes;
    Window parent = None;
    Window bottom = None;
    Window cover = None;
    Window parentCover = None;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);
    memset(&exposureAttributes, 0, sizeof(exposureAttributes));
    exposureAttributes.event_mask = ExposureMask;

    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 120, 90,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    CWEventMask, &exposureAttributes);
    bottom = (parent != None) ? XCreateWindow(display, parent, 0, 0, 40, 40,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    CWEventMask, &exposureAttributes) : None;
    cover = (parent != None) ? XCreateWindow(display, parent, 10, 10, 20, 20,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    parentCover = (parent != None) ? XCreateWindow(display, parent, 80, 10,
	    20, 20, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL) : None;
    if ((parent == None) || (bottom == None) || (cover == None)
	    || (parentCover == None)
	    || (XMapWindow(display, parent) != Success)
	    || (XMapWindow(display, bottom) != Success)
	    || (XMapWindow(display, cover) != Success)
	    || (XMapWindow(display, parentCover) != Success)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XUnmapWindow(display, cover) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopExposeGeometryEvent(bottom, 10, 10, 20, 20)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    if (XMapWindow(display, cover) != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if ((XLowerWindow(display, cover) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopExposeGeometryEvent(bottom, 10, 10, 20, 20)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    if (XRaiseWindow(display, cover) != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if ((XMoveWindow(display, cover, 50, 50) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopExposeGeometryEvent(bottom, 10, 10, 20, 20)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XUnmapWindow(display, parentCover) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopExposeGeometryEvent(parent, 80, 10, 20, 20)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    BrowserClearEventQueue();
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestCirculateRequestRedirectApis(void)
{
    Display *requester = XOpenDisplay(NULL);
    Display *display;
    if (!requester) return 0;
    Window parent = None;
    Window bottom = None;
    Window middle = None;
    Window top = None;
    Window expected[3];
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);

    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 80, 60,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    bottom = (parent != None) ? XCreateWindow(display, parent, 0, 0, 30, 30,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    middle = (parent != None) ? XCreateWindow(display, parent, 5, 5, 30, 30,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    top = (parent != None) ? XCreateWindow(display, parent, 10, 10, 30, 30,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    if ((parent == None) || (bottom == None) || (middle == None)
	    || (top == None)
	    || (XMapWindow(requester, parent) != Success)
	    || (XMapWindow(requester, bottom) != Success)
	    || (XMapWindow(requester, middle) != Success)
	    || (XMapWindow(requester, top) != Success)
	    || (XSelectInput(display, parent, SubstructureRedirectMask)
		    != Success)) {
	goto cleanup;
    }
    expected[0] = bottom;
    expected[1] = middle;
    expected[2] = top;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 3)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XCirculateSubwindowsUp(requester, parent) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopCirculateRequestEvent(parent, bottom,
		    PlaceOnTop)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestQueryTreeOrder(display, parent, expected, 3)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XCirculateSubwindowsDown(requester, parent) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopCirculateRequestEvent(parent, top,
		    PlaceOnBottom)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestQueryTreeOrder(display, parent, expected, 3)) {
	goto cleanup;
    }

    if (XSelectInput(display, parent, NoEventMask) != Success) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    if ((XCirculateSubwindowsUp(requester, parent) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    expected[0] = middle;
    expected[1] = top;
    expected[2] = bottom;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 3)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    XCloseDisplay(requester);
    BrowserClearEventQueue();
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestConfigureRequestRedirectApis(void)
{
    Display *requester = XOpenDisplay(NULL);
    Display *display;
    if (!requester) return 0;
    XSetWindowAttributes attributes;
    XWindowChanges changes;
    XEvent event;
    Window parent = None;
    Window bottom = None;
    Window target = None;
    Window top = None;
    Window overrideChild = None;
    Window expected[4];
    unsigned int allMask = CWX | CWY | CWWidth | CWHeight | CWBorderWidth
	    | CWSibling | CWStackMode;
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);

    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 100, 80,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    bottom = (parent != None) ? XCreateWindow(display, parent, 1, 2, 20, 21,
	    1, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    target = (parent != None) ? XCreateWindow(display, parent, 10, 11, 22,
	    23, 1, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    top = (parent != None) ? XCreateWindow(display, parent, 30, 31, 24, 25,
	    1, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    if ((parent == None) || (bottom == None) || (target == None)
	    || (top == None)
	    || (XSelectInput(display, parent, SubstructureRedirectMask)
		    != Success)
	    || (XSelectInput(display, target, StructureNotifyMask)
		    != Success)) {
	goto cleanup;
    }
    expected[0] = bottom;
    expected[1] = target;
    expected[2] = top;
    if (!BrowserTestQueryTreeOrder(display, parent, expected, 3)) {
	goto cleanup;
    }

    memset(&changes, 0, sizeof(changes));
    changes.x = 41;
    changes.y = 43;
    changes.width = 45;
    changes.height = 47;
    changes.border_width = 3;
    changes.sibling = bottom;
    changes.stack_mode = Below;
    BrowserClearEventQueue();
    if ((XConfigureWindow(requester, target, allMask, &changes) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopConfigureRequestEvent(parent, target, 41, 43,
		    45, 47, 3, bottom, Below, allMask)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestWindowGeometryAttributes(display, target, 10, 11,
		    22, 23, 1)
	    || !BrowserTestQueryTreeOrder(display, parent, expected, 3)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    if ((XRaiseWindow(requester, target) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserTestPopConfigureRequestEvent(parent, target, 10, 11,
		    22, 23, 1, None, Above, CWStackMode)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestQueryTreeOrder(display, parent, expected, 3)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    expected[0] = bottom;
    expected[1] = target;
    expected[2] = top;
    {
	Window restack[2];

	restack[0] = top;
	restack[1] = target;
	if ((XRestackWindows(requester, restack, 2) != Success)
		|| (XEventsQueued(display, QueuedAlready) != 1)
		|| !BrowserTestPopConfigureRequestEvent(parent, target, 10,
			11, 22, 23, 1, top, Below,
			CWSibling | CWStackMode)
		|| (XEventsQueued(display, QueuedAlready) != 0)
		|| !BrowserTestQueryTreeOrder(display, parent, expected, 3)) {
	    goto cleanup;
	}
    }

    memset(&attributes, 0, sizeof(attributes));
    attributes.override_redirect = True;
    overrideChild = XCreateWindow(display, parent, 5, 6, 12, 13, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    CWOverrideRedirect, &attributes);
    if ((overrideChild == None)
	    || (XSelectInput(display, overrideChild, StructureNotifyMask)
		    != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    memset(&changes, 0, sizeof(changes));
    changes.x = 15;
    changes.y = 16;
    changes.width = 17;
    changes.height = 18;
    if ((XConfigureWindow(requester, overrideChild,
	    CWX | CWY | CWWidth | CWHeight, &changes) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserPopMatchingEvent(overrideChild, StructureNotifyMask,
		    &event)
	    || (event.type != ConfigureNotify)
	    || (event.xconfigure.event != overrideChild)
	    || (event.xconfigure.window != overrideChild)
	    || (event.xconfigure.x != 15)
	    || (event.xconfigure.y != 16)
	    || (event.xconfigure.width != 17)
	    || (event.xconfigure.height != 18)
	    || (event.xconfigure.border_width != 0)
	    || (event.xconfigure.above != top)
	    || (event.xconfigure.override_redirect != True)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !BrowserTestWindowGeometryAttributes(display, overrideChild,
		    15, 16, 17, 18, 0)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    XCloseDisplay(requester);
    BrowserClearEventQueue();
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestMapRequestRedirectApis(void)
{
    Display *requester = XOpenDisplay(NULL);
    Display *display;
    if (!requester) return 0;
    XSetWindowAttributes attributes;
    XWindowAttributes windowAttributes;
    XEvent event;
    Window parent = None;
    Window redirected = None;
    Window overrideChild = None;
    Window raiseTarget = None;
    Window raiseTop = None;
    Window expected[4];
    int result = 0;
    int screen;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    screen = DefaultScreen(display);

    parent = XCreateWindow(display, x11wasm_browserDisplay.rootWindow, 0, 0, 80, 60,
	    0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL);
    redirected = (parent != None) ? XCreateWindow(display, parent, 1, 2, 12,
	    10, 0, CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    0, NULL) : None;
    if ((parent == None) || (redirected == None)
	    || (XSelectInput(display, parent, SubstructureRedirectMask)
		    != Success)
	    || (XSelectInput(display, redirected, StructureNotifyMask)
		    != Success)) {
	goto cleanup;
    }

    BrowserClearEventQueue();
    memset(&event, 0, sizeof(event));
    memset(&windowAttributes, 0, sizeof(windowAttributes));
    if ((XMapWindow(requester, redirected) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserPopMatchingEvent(parent, SubstructureRedirectMask,
		    &event)
	    || (event.type != MapRequest)
	    || (event.xmaprequest.parent != parent)
	    || (event.xmaprequest.window != redirected)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !XGetWindowAttributes(display, redirected, &windowAttributes)
	    || (windowAttributes.map_state != IsUnmapped)) {
	goto cleanup;
    }

    memset(&attributes, 0, sizeof(attributes));
    attributes.override_redirect = True;
    overrideChild = XCreateWindow(display, parent, 3, 4, 13, 11, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen),
	    CWOverrideRedirect, &attributes);
    if ((overrideChild == None)
	    || (XSelectInput(display, overrideChild, StructureNotifyMask)
		    != Success)) {
	goto cleanup;
    }
    BrowserClearEventQueue();
    memset(&event, 0, sizeof(event));
    memset(&windowAttributes, 0, sizeof(windowAttributes));
    if ((XMapWindow(requester, overrideChild) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 1)
	    || !BrowserPopMatchingEvent(overrideChild, StructureNotifyMask,
		    &event)
	    || (event.type != MapNotify)
	    || (event.xmap.event != overrideChild)
	    || (event.xmap.window != overrideChild)
	    || (event.xmap.override_redirect != True)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !XGetWindowAttributes(display, overrideChild, &windowAttributes)
	    || (windowAttributes.map_state != IsUnviewable)) {
	goto cleanup;
    }

    raiseTarget = XCreateWindow(display, parent, 5, 6, 14, 12, 0,
	    CopyFromParent, InputOutput, DefaultVisual(display, screen), 0,
	    NULL);
    raiseTop = (raiseTarget != None) ? XCreateWindow(display, parent, 7, 8,
	    15, 13, 0, CopyFromParent, InputOutput,
	    DefaultVisual(display, screen), 0, NULL) : None;
    if ((raiseTarget == None) || (raiseTop == None)) {
	goto cleanup;
    }
    expected[0] = redirected;
    expected[1] = overrideChild;
    expected[2] = raiseTarget;
    expected[3] = raiseTop;
    BrowserClearEventQueue();
    memset(&event, 0, sizeof(event));
    memset(&windowAttributes, 0, sizeof(windowAttributes));
    if ((XMapRaised(requester, raiseTarget) != Success)
	    || (XEventsQueued(display, QueuedAlready) != 2)
	    || !BrowserPopMatchingEvent(parent, SubstructureRedirectMask,
		    &event)
	    || (event.type != ConfigureRequest)
	    || (event.xconfigurerequest.window != raiseTarget)
	    || (event.xconfigurerequest.value_mask != CWStackMode)
	    || (event.xconfigurerequest.detail != Above)
	    || !BrowserPopMatchingEvent(parent, SubstructureRedirectMask,
		    &event)
	    || (event.type != MapRequest)
	    || (event.xmaprequest.parent != parent)
	    || (event.xmaprequest.window != raiseTarget)
	    || (XEventsQueued(display, QueuedAlready) != 0)
	    || !XGetWindowAttributes(display, raiseTarget, &windowAttributes)
	    || (windowAttributes.map_state != IsUnmapped)
	    || !BrowserTestQueryTreeOrder(display, parent, expected, 4)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    XCloseDisplay(requester);
    BrowserClearEventQueue();
    if (parent != None) {
	(void)XDestroyWindow(display, parent);
    }
    return result;
}
