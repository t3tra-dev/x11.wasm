#include "extensions/XIEvents.h"
#include "browser/EventInt.h"

int
BrowserWindowCanReceiveEvents(
    Window window)
{
    if (window == None) {
	return 0;
    }
    return BrowserWindowResource(window) != NULL;
}

Window
BrowserResolveEventWindow(
    Window window)
{
    Window focusWindow;

    BrowserInitDisplay();
    if (BrowserWindowCanReceiveEvents(window)) {
	return window;
    }
    focusWindow = BrowserGetFocusWindow();
    if (BrowserWindowCanReceiveEvents(focusWindow)) {
	return focusWindow;
    }
    if (BrowserWindowCanReceiveEvents(x11wasm_browserDisplay.focusWindow)) {
	return x11wasm_browserDisplay.focusWindow;
    }
    return x11wasm_browserDisplay.rootWindow;
}

Window
BrowserGetFocusWindow(void)
{
    BrowserInitDisplay();
    if (x11wasm_browserDisplay.focusWindow == PointerRoot)
        return BrowserPointerRoot();
    return x11wasm_browserDisplay.focusWindow;
}

Window
BrowserGetGrabWindow(void)
{
    BrowserInitDisplay();
    if (x11wasm_browserDisplay.pointerGrabWindow != None) {
	return x11wasm_browserDisplay.pointerGrabWindow;
    }
    return x11wasm_browserDisplay.keyboardGrabWindow;
}

Window
BrowserResolveKeyEventWindow(
    Window window)
{
    Window focusWindow = BrowserGetFocusWindow();
    Window target = None;
    Window grabWindow;

    BrowserInitDisplay();
    if (focusWindow == None)
        return x11wasm_browserDisplay.keyboardGrabWindow;

    if (BrowserWindowCanReceiveEvents(focusWindow)) {
	/* A key originates in the pointer window when focus contains it. */
	Window pointer = BrowserHitTestRoot(x11wasm_browserDisplay.pointerX,
		x11wasm_browserDisplay.pointerY, NULL, NULL);
	target = BrowserWindowInTree(pointer, focusWindow) ? pointer : focusWindow;
    } else if (BrowserWindowCanReceiveEvents((Window)window)) {
	target = (Window)window;
    } else {
	target = BrowserResolveEventWindow(window);
    }

    grabWindow = x11wasm_browserDisplay.keyboardGrabWindow;
    if (BrowserWindowCanReceiveEvents(grabWindow) && !x11wasm_browserDisplay.keyboardGrabOwnerEvents) {
        target = grabWindow;
    }
    if (!BrowserWindowCanReceiveEvents(target)) {
	target = BrowserResolveEventWindow(window);
    }
    return target;
}

void
BrowserSetCommonEventFields(
    XEvent *eventPtr,
    int type,
    Window window,
    Time time)
{
    memset(eventPtr, 0, sizeof(XEvent));
    eventPtr->xany.type = type;
    eventPtr->xany.serial = x11wasm_eventSerial++;
    eventPtr->xany.send_event = False;
    eventPtr->xany.display = &x11wasm_browserDisplay.display;
    eventPtr->xany.window = window;
    if (time != CurrentTime) {
	x11wasm_eventTime = time;
    } else {
	x11wasm_eventTime++;
    }
}

int
BrowserQueueEventInternal(XEvent *event, int internal)
{
    return BrowserDeliverEvent(event, BrowserEventWindow(event), BrowserEventMask(event), internal);
}

int
BrowserQueueEvent(XEvent *event)
{
    return BrowserQueueEventInternal(event, 0);
}

/* EnterNotify and FocusIn generate a keyboard snapshot for the clients
 * selecting KeymapState on that window, whether they select the first event
 * or not. A client selecting both must receive the snapshot immediately after. */
int
BrowserQueueTransitionEvent(XEvent *event)
{
    BrowserClient *grabber = NULL;
    long mask = 0;
    if ((event->type == EnterNotify || event->type == LeaveNotify)
            && event->xcrossing.mode == NotifyNormal && x11wasm_browserDisplay.pointerGrabClient) {
        grabber = BrowserClientForDisplay(x11wasm_browserDisplay.pointerGrabClient);
        if (x11wasm_browserDisplay.pointerGrabOwnerEvents)
            mask = BrowserClientMask(BrowserWindowResource(event->xany.window), grabber);
        if (event->xany.window == x11wasm_browserDisplay.pointerGrabWindow)
            mask |= x11wasm_browserDisplay.pointerGrabEventMask;
    }
    int queued = grabber ? ((mask & BrowserEventMask(event)) && BrowserEnqueue(grabber, event, 0, 0))
                         : BrowserQueueEvent(event);
    if (event->type == EnterNotify) {
        for (XID id = BROWSER_XI_CORE_POINTER; id <= BROWSER_XI_KEYBOARD; id++) {
            if (id == BrowserXiCorePointer || id == BrowserXiCoreKeyboard) continue;
            BrowserXIResetMotionHint(NULL, id);
            BrowserXIStateNotify(id, event->xcrossing.window, event->xcrossing.time);
        }
    }
    if (event->type == FocusIn || event->type == EnterNotify) {
        XEvent keys = {0};
        keys.xany = event->xany;
        keys.type = KeymapNotify;
        memcpy(keys.xkeymap.key_vector, x11wasm_browserDisplay.keymap,
                sizeof(keys.xkeymap.key_vector));
        queued |= grabber ? ((mask & KeymapStateMask) && BrowserEnqueue(grabber, &keys, 0, 0))
                          : BrowserQueueEvent(&keys);
    }
    return queued;
}

int
BrowserQueueEventWhenIdle(
    const XEvent *eventPtr)
{
    if (eventPtr == NULL) {
	return 0;
    }
    return BrowserQueueEvent((XEvent *)eventPtr);
}

int
BrowserQueueMappingNotify(
    int request,
    int firstKeycode,
    int count)
{
    XEvent event;

    BrowserSetCommonEventFields(&event, MappingNotify, None, CurrentTime);
    event.xmapping.request = request;
    event.xmapping.first_keycode = firstKeycode;
    event.xmapping.count = count;
    return BrowserQueueEvent(&event);
}

int
BrowserQueueNoExposeEvent(
    Display *display,
    Drawable drawable,
    unsigned char requestCode)
{
    XEvent event;

    BrowserSetCommonEventFields(&event, NoExpose, (Window)drawable,
	    CurrentTime);
    event.xnoexpose.drawable = drawable;
    event.xnoexpose.major_code = requestCode;
    event.xnoexpose.minor_code = 0;
    return BrowserEnqueue(BrowserClientForDisplay(display), &event, 0, 0);
}

int
BrowserQueueGraphicsExposeEvent(
    Display *display,
    Drawable drawable,
    const XRectangle *rectPtr,
    int count,
    unsigned char requestCode)
{
    XEvent event;

    if ((rectPtr == NULL) || (rectPtr->width == 0)
	    || (rectPtr->height == 0)) {
	return 0;
    }
    BrowserSetCommonEventFields(&event, GraphicsExpose, (Window)drawable,
	    CurrentTime);
    event.xgraphicsexpose.drawable = drawable;
    event.xgraphicsexpose.x = rectPtr->x;
    event.xgraphicsexpose.y = rectPtr->y;
    event.xgraphicsexpose.width = rectPtr->width;
    event.xgraphicsexpose.height = rectPtr->height;
    event.xgraphicsexpose.count = count;
    event.xgraphicsexpose.major_code = requestCode;
    event.xgraphicsexpose.minor_code = 0;
    return BrowserEnqueue(BrowserClientForDisplay(display), &event, 0, 0);
}

typedef struct BrowserTypedEventMatch {
    Window window;
    int type;
    int matchWindow;
} BrowserTypedEventMatch;

typedef struct BrowserUserEventPredicate {
    Bool (*predicate)(Display *display, XEvent *eventPtr, XPointer arg);
    XPointer arg;
} BrowserUserEventPredicate;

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
int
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

Bool
BrowserFindTypedQueuedEvent(Display *display, Window window, Bool matchWindow,
        int type, XEvent *event)
{
    BrowserTypedEventMatch match = {window, type, matchWindow};
    return BrowserFindQueuedEvent(display, BrowserTypedQueuedEvent,
            (XPointer)&match, 1, event, False);
}

int
BrowserFindIfQueuedEvent(Display *display, Bool (*predicate)(Display *, XEvent *, XPointer),
        XPointer arg, int remove, XEvent *event, int wait)
{
    BrowserUserEventPredicate match = {predicate, arg};
    return BrowserFindQueuedEvent(display, BrowserUserQueuedEvent,
            (XPointer)&match, remove, event, wait);
}
