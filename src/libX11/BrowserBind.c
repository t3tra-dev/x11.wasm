#include "XIEvents.h"
#include "XIGrabs.h"
#include <math.h>

EMSCRIPTEN_KEEPALIVE int
X11WasmConfigureWindow(
    unsigned int window,
    int x,
    int y,
    unsigned int width,
    unsigned int height,
    unsigned int valueMask)
{
    X11WasmResource *resourcePtr;
    XWindowChanges changes;

    BrowserInitDisplay();
    resourcePtr = BrowserWindowResource((Window)window);
    if ((resourcePtr == NULL)
	    || (BrowserIsRoot(resourcePtr))
	    || (valueMask == 0)
	    || (valueMask & ~(CWX | CWY | CWWidth | CWHeight))
	    || ((valueMask & CWWidth) && ((width == 0) || (width > INT_MAX)))
	    || ((valueMask & CWHeight) && ((height == 0) || (height > INT_MAX)))) {
	return 0;
    }
    memset(&changes, 0, sizeof(changes));
    changes.x = x;
    changes.y = y;
    changes.width = (int)width;
    changes.height = (int)height;
    (void)XConfigureWindow(resourcePtr->display, (Window)window, valueMask,
	    &changes);
    return (!(valueMask & CWX) || (resourcePtr->x == x))
	    && (!(valueMask & CWY) || (resourcePtr->y == y))
	    && (!(valueMask & CWWidth) || (resourcePtr->width == width))
	    && (!(valueMask & CWHeight) || (resourcePtr->height == height));
}

EMSCRIPTEN_KEEPALIVE int
X11WasmResizeScreen(int screen, unsigned int width, unsigned int height)
{
    BrowserInitDisplay();
    return BrowserResizeScreen(screen, width, height, 1);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmResizeRoot(
    unsigned int width,
    unsigned int height)
{
    BrowserInitDisplay();
    return BrowserResizeRoot(width, height, 1);
}

/* Report physical key transitions even when the browser delivers committed
 * text separately, or consumes the key in its IME or clipboard handling. */
EMSCRIPTEN_KEEPALIVE int
X11WasmQueueDeviceKey(int type, unsigned keycode, unsigned keysym, unsigned state, int x, int y, Time time)
{
    if (type != KeyPress && type != KeyRelease) return 0;
    BrowserInitDisplay();
    XID id = BrowserXiCoreKeyboard == BROWSER_XI_KEYBOARD ? BROWSER_XI_CORE_KEYBOARD : BROWSER_XI_KEYBOARD;
    int offset = type == KeyPress ? XI_DeviceKeyPress : XI_DeviceKeyRelease;
    return BrowserXIInput(id, BROWSER_XI_EVENT + offset, BrowserNormalizeKeycode(keycode, keysym),
            state, x, y, time, 0, 0, NULL);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueKeyEventFields(
    int type,
    unsigned int window,
    unsigned int keycode,
    unsigned int keySym,
    unsigned int state,
    int x,
    int y,
    unsigned int time)
{
    return BrowserQueueKeyEventFields(type, window, keycode, keySym, state,
	    x, y, time, 0);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueIMKeyEventFields(
    int type,
    unsigned int window,
    unsigned int keycode,
    unsigned int state,
    int x,
    int y,
    unsigned int time)
{
    return BrowserQueueKeyEventFields(type, window, keycode, NoSymbol, state,
	    x, y, time, 1);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueKeyEvent(
    int type,
    unsigned int window,
    unsigned int keySym,
    unsigned int state,
    unsigned int time)
{
    BrowserInitDisplay();
    return X11WasmQueueKeyEventFields(type, window,
	    BrowserKeycodeFromKeySym((KeySym)keySym), keySym, state,
	    x11wasm_browserDisplay.pointerX, x11wasm_browserDisplay.pointerY, time);
}

static unsigned int
BrowserTextKeycode(
    KeySym keySym,
    unsigned int *statePtr)
{
    unsigned int keycode = BrowserKeycodeFromKeySym(keySym);
    int level = (*statePtr & ShiftMask) ? 1 : 0;

    if ((BrowserKeySymForKeycodeLevel(keycode, level) != keySym)
	    && (BrowserKeySymForKeycodeLevel(keycode, level ^ 1) == keySym)) {
	*statePtr ^= ShiftMask;
    }
    return keycode;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueTextEventFields(
    int type,
    unsigned int window,
    unsigned int codepoint,
    unsigned int state,
    unsigned int time)
{
    KeySym keySym = BrowserKeySymFromCodepoint(codepoint);
    unsigned int keycode;

    BrowserInitDisplay();
    if (((type != KeyPress) && (type != KeyRelease))
	    || (keySym == NoSymbol)) {
	return 0;
    }
    keycode = BrowserTextKeycode(keySym, &state);
    return X11WasmQueueKeyEventFields(type, window,
	    keycode, (unsigned int)keySym, state,
	    x11wasm_browserDisplay.pointerX, x11wasm_browserDisplay.pointerY, time);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueTextEventFieldsAtWindow(
    int type,
    unsigned int window,
    unsigned int codepoint,
    unsigned int state,
    unsigned int time)
{
    KeySym keySym = BrowserKeySymFromCodepoint(codepoint);
    unsigned int keycode;

    BrowserInitDisplay();
    if (((type != KeyPress) && (type != KeyRelease))
	    || (keySym == NoSymbol)) {
	return 0;
    }
    keycode = BrowserTextKeycode(keySym, &state);
    return BrowserQueueKeyEventFieldsAtWindow(type, window,
	    keycode, (unsigned int)keySym, state,
	    x11wasm_browserDisplay.pointerX, x11wasm_browserDisplay.pointerY, time, 0);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueTextEvent(
    unsigned int window,
    unsigned int codepoint,
    unsigned int state,
    unsigned int time)
{
    return X11WasmQueueTextEventFields(KeyPress, window, codepoint, state,
	    time);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueCompositionEvent(
    int phase,
    unsigned int window,
    const char *utf8,
    int utf8Length)
{
    const char *eventName = BrowserCompositionEventName(phase);
    Window target;
    XEvent event;
    unsigned long payloadId = 0;

    if (eventName == NULL) {
	return 0;
    }
    if (utf8 == NULL) {
	utf8 = "";
	utf8Length = 0;
    } else if (utf8Length < 0) {
	utf8Length = (int)strlen(utf8);
    }
    if (((Window)window != x11wasm_browserDisplay.rootWindow)
	    && BrowserWindowCanReceiveEvents((Window)window)) {
	target = (Window)window;
    } else {
	target = BrowserResolveKeyEventWindow((Window)window);
    }
    if (!BrowserWindowCanReceiveEvents(target)) {
	return 0;
    }
    BrowserSetCommonEventFields(&event, ClientMessage, target, CurrentTime);
    event.xclient.message_type = XInternAtom(&x11wasm_browserDisplay.display,
	    eventName, False);
    event.xclient.format = 32;
    event.xclient.data.l[0] = (long)phase;
    event.xclient.data.l[1] = (long)utf8Length;
    payloadId = BrowserStoreCompositionPayload(BrowserClientForDisplay(
            BrowserWindowResource(target)->display)->id, utf8, utf8Length);
    event.xclient.data.l[2] = (long)payloadId;
    if (!BrowserQueueEvent(&event)) {
	BrowserForgetCompositionPayload(payloadId);
	return 0;
    }
    BrowserUpdateFocusedICPreedit(target, phase, utf8, utf8Length);
    return 1;
}

unsigned long
BrowserStoreCompositionPayload(
    unsigned long clientId,
    const char *utf8,
    int utf8Length)
{
    X11WasmCompositionPayload *payloadPtr;

    if ((utf8 == NULL) || (utf8Length <= 0)) {
	return 0;
    }
    payloadPtr = (X11WasmCompositionPayload *)ckalloc(
	    sizeof(X11WasmCompositionPayload));
    payloadPtr->clientId = clientId;
    payloadPtr->utf8 = (char *)ckalloc((size_t)utf8Length + 1);
    memcpy(payloadPtr->utf8, utf8, (size_t)utf8Length);
    payloadPtr->utf8[utf8Length] = '\0';
    payloadPtr->utf8Length = utf8Length;
    payloadPtr->id = x11wasm_nextCompositionPayloadId++;
    if (x11wasm_nextCompositionPayloadId == 0) {
	x11wasm_nextCompositionPayloadId = 1;
    }
    payloadPtr->nextPtr = x11wasm_compositionPayloadList;
    x11wasm_compositionPayloadList = payloadPtr;
    return payloadPtr->id;
}

void
BrowserForgetCompositionPayload(
    unsigned long payloadId)
{
    X11WasmCompositionPayload **linkPtr = &x11wasm_compositionPayloadList;

    if (payloadId == 0) {
	return;
    }
    while (*linkPtr != NULL) {
	X11WasmCompositionPayload *payloadPtr = *linkPtr;

	if (payloadPtr->id == payloadId) {
	    *linkPtr = payloadPtr->nextPtr;
	    ckfree(payloadPtr->utf8);
	    ckfree(payloadPtr);
	    return;
	}
	linkPtr = &payloadPtr->nextPtr;
    }
}

void
BrowserClearCompositionPayloads(unsigned long clientId)
{
    X11WasmCompositionPayload **link = &x11wasm_compositionPayloadList;
    while (*link) {
        X11WasmCompositionPayload *payloadPtr = *link;
        if (payloadPtr->clientId != clientId) {
            link = &payloadPtr->nextPtr;
            continue;
        }
        *link = payloadPtr->nextPtr;
	ckfree(payloadPtr->utf8);
	ckfree(payloadPtr);
    }
}

char *
X11WasmTakeCompositionText(
    XEvent *eventPtr,
    int *utf8LengthReturn)
{
    X11WasmCompositionPayload **linkPtr = &x11wasm_compositionPayloadList;
    unsigned long payloadId;

    if (utf8LengthReturn != NULL) {
	*utf8LengthReturn = 0;
    }
    if ((eventPtr == NULL) || (eventPtr->type != ClientMessage)) {
	return NULL;
    }
    payloadId = (unsigned long)eventPtr->xclient.data.l[2];
    if (payloadId == 0) {
	return NULL;
    }
    while (*linkPtr != NULL) {
	X11WasmCompositionPayload *payloadPtr = *linkPtr;

	if (payloadPtr->id == payloadId) {
	    char *utf8 = payloadPtr->utf8;

	    *linkPtr = payloadPtr->nextPtr;
	    if (utf8LengthReturn != NULL) {
		*utf8LengthReturn = payloadPtr->utf8Length;
	    }
	    ckfree(payloadPtr);
	    eventPtr->xclient.data.l[2] = 0;
	    return utf8;
	}
	linkPtr = &payloadPtr->nextPtr;
    }
    eventPtr->xclient.data.l[2] = 0;
    return NULL;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmSetExternalClipboardText(
    const char *utf8,
    int utf8Length)
{
    BrowserSetExternalClipboardText(utf8, utf8Length);
    return 1;
}

int
X11WasmSetClipboardText(
    const char *utf8,
    int utf8Length)
{
    if (utf8 == NULL) {
	utf8 = "";
	utf8Length = 0;
    } else if (utf8Length < 0) {
	utf8Length = (int)strlen(utf8);
    }
    (void)X11WasmJsSetClipboardText(utf8, utf8Length);
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueWindowProtocol(
    unsigned int window,
    const char *protocolUtf8,
    int protocolUtf8Length,
    unsigned int time)
{
    X11WasmResource *resourcePtr;
    char *protocolName;
    Atom protocolAtom;
    XEvent event;

    BrowserInitDisplay();
    resourcePtr = X11WasmFindResource((Window)window);
    if ((resourcePtr == NULL)
	    || (resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
	    || (protocolUtf8 == NULL)) {
	return 0;
    }
    if (protocolUtf8Length < 0) {
	protocolUtf8Length = (int)strlen(protocolUtf8);
    }
    protocolName = BrowserDupCountedString((const unsigned char *)protocolUtf8,
	    protocolUtf8Length);
    if (protocolName[0] == '\0') {
	ckfree(protocolName);
	return 0;
    }
    protocolAtom = XInternAtom(&x11wasm_browserDisplay.display, protocolName, True);
    ckfree(protocolName);
    if (!BrowserWindowSupportsProtocol(resourcePtr, protocolAtom)) {
	return 0;
    }

    BrowserSetCommonEventFields(&event, ClientMessage, (Window)window,
	    (Time)time);
    event.xclient.send_event = True;
    event.xclient.message_type = BrowserWmProtocolsAtom();
    event.xclient.format = 32;
    event.xclient.data.l[0] = (long)protocolAtom;
    event.xclient.data.l[1] = (long)((time != CurrentTime) ? time : x11wasm_eventTime);
    return BrowserQueueEvent(&event);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmQueueFullscreenState(
    unsigned int window,
    int fullscreen,
    unsigned int time)
{
    XEvent event;
    Atom fullscreenAtom;
    Window xid;

    BrowserInitDisplay();
    xid = BrowserWindowStateSource((Window)window);
    if (BrowserWindowResource(xid) == NULL) {
	return 0;
    }
    fullscreenAtom = XInternAtom(&x11wasm_browserDisplay.display,
	    "_NET_WM_STATE_FULLSCREEN", False);
    if (fullscreenAtom == None) {
	return 0;
    }

    BrowserSetCommonEventFields(&event, ClientMessage, xid, (Time)time);
    event.xclient.window = xid;
    event.xclient.message_type = BrowserNetWmStateAtom();
    event.xclient.format = 32;
    event.xclient.data.l[0] = fullscreen ? 1L : 0L;
    event.xclient.data.l[1] = (long)fullscreenAtom;
    event.xclient.data.l[2] = 0L;
    event.xclient.data.l[3] = 1L;
    event.xclient.data.l[4] = 0L;
    BrowserApplyNetWmStateClientMessage(&event.xclient);
    return 1;
}

static Window
BrowserManagerProtocolTarget(
    X11WasmResource *framePtr,
    Window metadata,
    Atom protocol)
{
    if (BrowserResourceSupportsProtocol(framePtr, protocol)) {
	return (Window)framePtr->id;
    }
    return BrowserWindowProtocolTarget(BrowserWindowResource(metadata), protocol);
}

static int
BrowserManagerIsGrabbed(void)
{
    return BrowserWindowCanReceiveEvents(x11wasm_browserDisplay.pointerGrabWindow)
	    || BrowserWindowCanReceiveEvents(x11wasm_browserDisplay.keyboardGrabWindow)
	    || (x11wasm_browserDisplay.serverGrabDepth > 0);
}

static int
BrowserManagerTimeIsBefore(Time time, Time reference)
{
    return ((uint32_t)(time - reference) & UINT32_C(0x80000000)) != 0;
}

static int
BrowserManagerInputTimeIsValid(Time time)
{
    if (time == CurrentTime) return 1;
    if ((x11wasm_browserDisplay.focusTime != CurrentTime)
	    && BrowserManagerTimeIsBefore(time, x11wasm_browserDisplay.focusTime)) return 0;
#ifdef __EMSCRIPTEN__
    /* This non-threaded browser clock shares DOM event.timeStamp's origin. */
    double now = emscripten_get_now();
    if (!isfinite(now) || (now < 0)) return 0;
    if (now < 4294967296.0) return (double)time <= now;
    return !BrowserManagerTimeIsBefore((Time)fmod(now, 4294967296.0), time);
#else
    return BrowserRequestTimeIsValid(time, x11wasm_browserDisplay.focusTime);
#endif
}

static int
BrowserManagerSizeAxisValid(unsigned int size, int min, int max, int inc, int base)
{
    min = (min > 0) ? min : 1;
    max = (max > 0) ? max : INT_MAX;
    base = (base > 0) ? base : 0;
    return (size >= (unsigned int)min) && (size <= (unsigned int)max)
	    && ((inc <= 1)
		    || (((long long)size >= base) && (((long long)size - base) % inc == 0)));
}

static int
BrowserManagerSizeIsValid(X11WasmResource *framePtr, Window metadata,
    unsigned int width, unsigned int height, unsigned int mask)
{
    XSizeHints hints;
    long supplied;
    int baseWidth, baseHeight;

    if (!(mask & (CWWidth | CWHeight))) return 1;
    if (!XGetWMNormalHints(framePtr->display, framePtr->id, &hints, &supplied)
	    && !XGetWMNormalHints(framePtr->display, metadata, &hints, &supplied)) return 1;
    if (((hints.flags & PBaseSize) && ((hints.base_width < 0) || (hints.base_height < 0)))
	    || ((hints.flags & PResizeInc) && ((hints.width_inc <= 0) || (hints.height_inc <= 0)))) return 0;
    baseWidth = (hints.flags & PBaseSize) ? hints.base_width
	    : (hints.flags & PMinSize) ? hints.min_width : 0;
    baseHeight = (hints.flags & PBaseSize) ? hints.base_height
	    : (hints.flags & PMinSize) ? hints.min_height : 0;
    if (((mask & CWWidth) && !BrowserManagerSizeAxisValid(width,
	    (hints.flags & PMinSize) ? hints.min_width : baseWidth,
	    (hints.flags & PMaxSize) ? hints.max_width : 0,
	    (hints.flags & PResizeInc) ? hints.width_inc : 0, baseWidth))
	    || ((mask & CWHeight) && !BrowserManagerSizeAxisValid(height,
	    (hints.flags & PMinSize) ? hints.min_height : baseHeight,
	    (hints.flags & PMaxSize) ? hints.max_height : 0,
	    (hints.flags & PResizeInc) ? hints.height_inc : 0, baseHeight))) return 0;
    if ((hints.flags & PAspect) && (hints.min_aspect.x > 0)
	    && (hints.min_aspect.y > 0) && (hints.max_aspect.x > 0)
	    && (hints.max_aspect.y > 0)) {
	if ((long long)hints.min_aspect.x * hints.max_aspect.y
		> (long long)hints.max_aspect.x * hints.min_aspect.y) return 0;
	long long aspectWidth = (long long)width
		- ((hints.flags & PBaseSize) ? hints.base_width : 0);
	long long aspectHeight = (long long)height
		- ((hints.flags & PBaseSize) ? hints.base_height : 0);
	long long min = aspectWidth * hints.min_aspect.y
		- aspectHeight * hints.min_aspect.x;
	long long max = aspectWidth * hints.max_aspect.y
		- aspectHeight * hints.max_aspect.x;
	if ((aspectWidth < 0) || (aspectHeight < 0)) return 0;
	return (min >= 0) && (max <= 0);
    }
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmManagerConfigureWindow(unsigned int window, int x, int y,
    unsigned int width, unsigned int height, unsigned int valueMask)
{
    X11WasmResource *framePtr;
    Window metadata;
    int nextX, nextY;
    unsigned int nextWidth, nextHeight;

    BrowserInitDisplay();
    framePtr = BrowserManagerWindowResource(window, &metadata);
    if ((framePtr == NULL) || BrowserManagerIsGrabbed() || (valueMask == 0)
	    || (valueMask & ~(CWX | CWY | CWWidth | CWHeight))
	    || ((valueMask & CWWidth) && ((width == 0) || (width > INT_MAX)))
	    || ((valueMask & CWHeight) && ((height == 0) || (height > INT_MAX)))) return 0;
    nextX = (valueMask & CWX) ? x : framePtr->x;
    nextY = (valueMask & CWY) ? y : framePtr->y;
    nextWidth = (valueMask & CWWidth) ? width : framePtr->width;
    nextHeight = (valueMask & CWHeight) ? height : framePtr->height;
    if ((nextX >= (int)DisplayWidth(framePtr->display, framePtr->screen))
	    || (nextY >= (int)DisplayHeight(framePtr->display, framePtr->screen))
	    || ((long long)nextX + nextWidth + 2LL * framePtr->borderWidth <= 0)
	    || ((long long)nextY + nextHeight + 2LL * framePtr->borderWidth <= 0)
	    || !BrowserManagerSizeIsValid(framePtr, metadata, nextWidth, nextHeight,
		valueMask)) return 0;
    (void)X11WasmJsSetManagerGeometryOwned(framePtr->id, metadata);
    return X11WasmConfigureWindow(framePtr->id, x, y, width, height, valueMask);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmManagerActivateWindow(unsigned int window, unsigned int time)
{
    X11WasmResource *framePtr;
    Window metadata, focus, takeFocus;
    XWMHints *hints;
    int input = 1;

    BrowserInitDisplay();
    framePtr = BrowserManagerWindowResource(window, &metadata);
    if ((framePtr == NULL) || BrowserManagerIsGrabbed()
	    || !BrowserResourceIsVisible(framePtr)
	    || !BrowserManagerInputTimeIsValid(time)) return 0;
    /* Match the host-event timestamp rule without changing client requests. */
    if (time != CurrentTime) x11wasm_eventTime = time;
    hints = XGetWMHints(framePtr->display, framePtr->id);
    if (hints == NULL) hints = XGetWMHints(framePtr->display, metadata);
    if (hints != NULL) {
	if (hints->flags & InputHint) input = hints->input;
	XFree(hints);
    }
    takeFocus = BrowserManagerProtocolTarget(framePtr, metadata,
	    XInternAtom(framePtr->display, "WM_TAKE_FOCUS", True));
    if (input) {
	focus = BrowserGetFocusWindow();
	if (!BrowserWindowInTree(focus, framePtr->id)
		|| !BrowserWindowCanReceiveEvents(focus)) {
	    focus = framePtr->id;
	}
	(void)XSetInputFocus(framePtr->display, focus, RevertToParent, time);
    }
    if (takeFocus != None) {
	(void)X11WasmQueueWindowProtocol(takeFocus, "WM_TAKE_FOCUS", -1, time);
    }
    (void)XRaiseWindow(framePtr->display, framePtr->id);
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmManagerSetWindowState(unsigned int window, int state, unsigned int time)
{
    X11WasmResource *framePtr;
    Window metadata;
    Atom netState;

    BrowserInitDisplay();
    framePtr = BrowserManagerWindowResource(window, &metadata);
    if ((framePtr == NULL) || BrowserManagerIsGrabbed()
	    || (state < X11_WASM_MANAGER_NORMAL) || (state > X11_WASM_MANAGER_ZOOMED)) return 0;
    (void)time;
    (void)X11WasmJsSetManagerGeometryOwned(framePtr->id, metadata);
    if (state == X11_WASM_MANAGER_ICONIC) {
	return XIconifyWindow(framePtr->display, framePtr->id,
		framePtr->screen);
    }
    netState = BrowserNetWmStateAtom();
    BrowserApplyNetWmStateAtom(framePtr->id, framePtr, netState,
	    state == X11_WASM_MANAGER_ZOOMED,
	    XInternAtom(framePtr->display, "_NET_WM_STATE_MAXIMIZED_VERT", False));
    BrowserApplyNetWmStateAtom(framePtr->id, framePtr, netState,
	    state == X11_WASM_MANAGER_ZOOMED,
	    XInternAtom(framePtr->display, "_NET_WM_STATE_MAXIMIZED_HORZ", False));
    (void)XMapWindow(framePtr->display, framePtr->id);
    BrowserSetWindowWmState(framePtr->id, NormalState);
    return framePtr->mapped ? 1 : 0;
}

EMSCRIPTEN_KEEPALIVE unsigned int
X11WasmManagerWindowIdentity(
    unsigned int window,
    int field)
{
    X11WasmResource *framePtr;
    Window metadata;
    Atom protocol;

    BrowserInitDisplay();
    framePtr = BrowserManagerWindowResource((Window)window, &metadata);
    if (framePtr == NULL) {
	return 0;
    }
    switch (field) {
    case 0:
	return BrowserJsXId(framePtr->id);
    case 1:
	return BrowserJsXId(metadata);
    case 2:
	protocol = XInternAtom(framePtr->display, "WM_DELETE_WINDOW", True);
	return BrowserJsXId(BrowserManagerProtocolTarget(framePtr, metadata, protocol));
    default:
	return 0;
    }
}

EMSCRIPTEN_KEEPALIVE int
X11WasmManagerCloseWindow(
    unsigned int window,
    unsigned int time)
{
    X11WasmResource *framePtr;
    Window metadata, target;
    Atom protocol;

    BrowserInitDisplay();
    framePtr = BrowserManagerWindowResource((Window)window, &metadata);
    if ((framePtr == NULL) || BrowserManagerIsGrabbed()) {
	return 0;
    }
    protocol = XInternAtom(framePtr->display, "WM_DELETE_WINDOW", True);
    target = BrowserManagerProtocolTarget(framePtr, metadata, protocol);
    if (target == None) {
	return 0;
    }
    return X11WasmQueueWindowProtocol(BrowserJsXId(target),
	    "WM_DELETE_WINDOW", -1, time);
}

/* Frozen devices retain raw input. Window selection and coordinate
 * translation take place when input processing resumes under the then
 * active grab. A synthetic SendEvent never passes through this queue. */
typedef struct PendingInput {
    BrowserGrabInput input;
    Window ignoreGrabsThrough;
    struct PendingInput *next;
} PendingInput;

typedef struct {
    PendingInput *head, *tail;
    int step; /* SyncPointer, SyncKeyboard, SyncBoth, or -1 when disarmed. */
    BrowserGrabInput trigger;
} GrabDeviceState;

enum { BrowserPointerWarp = -1 };
static GrabDeviceState grabDevices[2] = {{.step = -1}, {.step = -1}};
static uint64_t inputOrder, dispatchOrder;
static int drainingInput;
static Window replayWindow;

static Display *
GrabOwner(BrowserGrabDevice grab)
{
    return grab == BrowserKeyboardDevice ? x11wasm_browserDisplay.keyboardGrabClient
            : x11wasm_browserDisplay.pointerGrabClient;
}

static int *
GrabModeForDevice(BrowserGrabDevice grab, BrowserGrabDevice device)
{
    if (grab == BrowserKeyboardDevice) {
        return device == BrowserKeyboardDevice ? &x11wasm_browserDisplay.keyboardGrabKeyboardMode
                : &x11wasm_browserDisplay.keyboardGrabPointerMode;
    }
    return device == BrowserKeyboardDevice ? &x11wasm_browserDisplay.pointerGrabKeyboardMode
            : &x11wasm_browserDisplay.pointerGrabPointerMode;
}

static int
FrozenBy(BrowserGrabDevice device, Display *client)
{
    for (int i = BrowserPointerDevice; i <= BrowserKeyboardDevice; i++) {
        Display *owner = GrabOwner(i);
        if (owner && (!client || owner == client) && *GrabModeForDevice(i, device) == GrabModeSync) {
            return 1;
        }
    }
    return !client && BrowserXIIsFrozen(device == BrowserKeyboardDevice
            ? BrowserXiCoreKeyboard : BrowserXiCorePointer);
}

int
BrowserHoldGrabInput(BrowserGrabDevice device, BrowserGrabInput *input)
{
    input->order = dispatchOrder ? dispatchOrder : ++inputOrder;
    if (!FrozenBy(device, NULL)) return 0;
    GrabDeviceState *queue = &grabDevices[device];
    PendingInput *pending = ckalloc(sizeof(*pending));
    pending->input = *input;
    if (!pending->input.time) pending->input.time = x11wasm_eventTime + 1;
    if ((int32_t)(pending->input.time - x11wasm_eventTime) > 0) {
        x11wasm_eventTime = pending->input.time;
    }
    pending->ignoreGrabsThrough = replayWindow;
    if (replayWindow) {
        /* Another client may still have the device frozen. Its eventual
         * thaw must reprocess this original input before the later ones. */
        pending->next = queue->head;
        queue->head = pending;
        if (!queue->tail) queue->tail = pending;
    } else {
        pending->next = NULL;
        if (queue->tail) queue->tail->next = pending;
        else queue->head = pending;
        queue->tail = pending;
    }
    return 1;
}

static int
BrowserDeferPointerInput(int type, Window window, int detail, unsigned int state,
        int x, int y, Time time)
{
    BrowserGrabInput input = {type, window, detail, state, x, y, time};
    return BrowserHoldGrabInput(BrowserPointerDevice, &input);
}

int
BrowserPhysicalPointerPosition(int *x, int *y)
{
    PendingInput *last = grabDevices[BrowserPointerDevice].tail;
    *x = last ? last->input.rootX : x11wasm_browserDisplay.pointerX;
    *y = last ? last->input.rootY : x11wasm_browserDisplay.pointerY;
    X11WasmResource *pending = last ? BrowserWindowResource(last->input.window) : NULL;
    return pending ? pending->screen : x11wasm_browserDisplay.pointerScreen;
}

void
BrowserResetGrabStep(BrowserGrabDevice device)
{
    grabDevices[device].trigger.type = 0;
    grabDevices[device].step = -1;
}

static void
ThawDevice(Display *client, BrowserGrabDevice device)
{
    for (int grab = BrowserPointerDevice; grab <= BrowserKeyboardDevice; grab++) {
        if (GrabOwner(grab) == client) *GrabModeForDevice(grab, device) = GrabModeAsync;
    }
    if (GrabOwner(device) == client) grabDevices[device].trigger.type = 0;
}

int
BrowserCoreFrozenBy(Display *client, int keyboard)
{
    return FrozenBy(keyboard ? BrowserKeyboardDevice : BrowserPointerDevice, client);
}

void
BrowserCoreThawForXI(Display *client, int pointer, int keyboard)
{
    if (pointer) ThawDevice(client, BrowserPointerDevice);
    if (keyboard) ThawDevice(client, BrowserKeyboardDevice);
    BrowserSyncPointerGrabState();
    BrowserSyncKeyboardGrabState();
}

void
BrowserHoldInputProcessing(void)
{
    drainingInput++;
}

void
BrowserReleaseInputProcessing(void)
{
    drainingInput--;
    BrowserResumeGrabbedInput();
}

void
BrowserGrabInputDelivered(BrowserGrabDevice device, const BrowserGrabInput *input, int delivered)
{
    Display *owner = GrabOwner(device);
    if (!delivered || !owner) return;
    BrowserXICoreGrabReported(owner, device == BrowserKeyboardDevice);
    GrabDeviceState *grab = &grabDevices[device];
    if (grab->step >= 0) {
        *GrabModeForDevice(device, device) = GrabModeSync;
        if (grab->step == SyncBoth) {
            BrowserGrabDevice other = device == BrowserPointerDevice ? BrowserKeyboardDevice : BrowserPointerDevice;
            *GrabModeForDevice(device, other) = GrabModeSync;
            if (GrabOwner(other) == owner) grabDevices[other].step = -1;
        }
        grab->step = -1;
        BrowserSyncPointerGrabState();
        BrowserSyncKeyboardGrabState();
    }
    if (*GrabModeForDevice(device, device) == GrabModeSync) {
        grab->trigger = *input;
        grab->trigger.testInput = 0; /* Replaying a delivered event must not toggle a modifier again. */
        if (!grab->trigger.time) grab->trigger.time = x11wasm_eventTime;
    }
}

int
BrowserReplaySkipsGrab(Window grabWindow)
{
    return replayWindow && BrowserWindowInTree(replayWindow, grabWindow);
}

static void
BrowserApplyPointerWarp(Window root, int x, int y, Time time)
{
    unsigned int state = x11wasm_browserDisplay.pointerState;
    (void)BrowserQueuePointerEventFields(MotionNotify, root,
	    0, state, x, y, time, 0);
    (void)X11WasmJsWarpPointer(x11wasm_browserDisplay.pointerX,
	    x11wasm_browserDisplay.pointerY, (unsigned int)x11wasm_browserDisplay.pointerWindow,
	    (unsigned int)x11wasm_eventTime);
}

void
BrowserQueuePointerWarp(Window root, int x, int y)
{
    if (!BrowserDeferPointerInput(BrowserPointerWarp, root, 0, 0, x, y, CurrentTime))
	BrowserApplyPointerWarp(root, x, y, CurrentTime);
}

static void
DispatchGrabInput(const BrowserGrabInput *input)
{
    uint64_t previousOrder = dispatchOrder;
    dispatchOrder = input->order;
    switch (input->type) {
    case BrowserPointerWarp:
        BrowserApplyPointerWarp(input->window, input->rootX, input->rootY, input->time);
        break;
    case KeyPress:
    case KeyRelease:
        if (input->testInput) {
            BrowserQueueTestKeyInput(input->type, input->window, input->detail,
                    input->rootX, input->rootY, input->time);
        } else if (input->pinned) {
            BrowserQueueKeyEventFieldsAtWindow(input->type, input->window, input->detail,
                    input->keysym, input->state, input->rootX, input->rootY, input->time, input->ime);
        } else {
            BrowserQueueKeyEventFields(input->type, input->window, input->detail,
                    input->keysym, input->state, input->rootX, input->rootY, input->time, input->ime);
        }
        break;
    case EnterNotify:
    case LeaveNotify:
        X11WasmQueueCrossingEvent(input->type, input->window, input->state,
                input->rootX, input->rootY, input->time);
        break;
    case X11_WASM_BROWSER_WHEEL_EVENT:
        X11WasmQueueWheelEvent(input->window, input->detail, input->state,
                input->rootX, input->rootY, input->time);
        break;
    default:
        if (input->testInput) {
            BrowserQueueTestPointerInput(input->type, input->window, input->detail,
                    input->state, input->rootX, input->rootY, input->time);
        } else {
            BrowserQueueCorePointerInput(input->type, input->window, input->detail,
                    input->state, input->rootX, input->rootY, input->time);
        }
    }
    dispatchOrder = previousOrder;
}

void
BrowserResumeGrabbedInput(void)
{
    if (drainingInput) return;
    drainingInput++;
    Time now = x11wasm_eventTime;
    for (;;) {
        GrabDeviceState *next = NULL;
        for (int i = BrowserPointerDevice; i <= BrowserKeyboardDevice; i++) {
            GrabDeviceState *queue = &grabDevices[i];
            if (queue->head && !FrozenBy(i, NULL)
                    && (!next || queue->head->input.order < next->head->input.order)) {
                next = queue;
            }
        }
        if (!next) break;
        PendingInput *entry = next->head;
        next->head = entry->next;
        if (!next->head) next->tail = NULL;
        replayWindow = entry->ignoreGrabsThrough;
        DispatchGrabInput(&entry->input);
        replayWindow = None;
        ckfree(entry);
    }
    if ((int32_t)(now - x11wasm_eventTime) > 0) x11wasm_eventTime = now;
    drainingInput--;
}

void
BrowserAllowGrabbedInput(Display *client, int mode)
{
    if (mode == SyncBoth || mode == AsyncBoth) {
        if (!FrozenBy(BrowserPointerDevice, client) || !FrozenBy(BrowserKeyboardDevice, client)) return;
        for (int i = BrowserPointerDevice; i <= BrowserKeyboardDevice; i++) {
            ThawDevice(client, i);
            if (GrabOwner(i) == client) grabDevices[i].step = mode == SyncBoth ? SyncBoth : -1;
        }
    } else {
        BrowserGrabDevice device = (mode == AsyncKeyboard || mode == SyncKeyboard || mode == ReplayKeyboard)
                ? BrowserKeyboardDevice : BrowserPointerDevice;
        if (!FrozenBy(device, client)) return;
        if (mode != AsyncKeyboard && mode != AsyncPointer && GrabOwner(device) != client) return;
        GrabDeviceState *grab = &grabDevices[device];
        if (mode == ReplayPointer || mode == ReplayKeyboard) {
            if (!grab->trigger.type || *GrabModeForDevice(device, device) != GrabModeSync) return;
            BrowserGrabInput input = grab->trigger;
            Window released = device == BrowserPointerDevice ? x11wasm_browserDisplay.pointerGrabWindow
                    : x11wasm_browserDisplay.keyboardGrabWindow;
            Time now = x11wasm_eventTime;
            drainingInput++;
            ThawDevice(client, device);
            if (device == BrowserPointerDevice) {
                x11wasm_browserDisplay.pointerCaptureWindow = None;
                BrowserDeactivatePointerGrab();
            } else {
                BrowserDeactivateKeyboardGrab();
            }
            replayWindow = released;
            DispatchGrabInput(&input);
            replayWindow = None;
            if ((int32_t)(now - x11wasm_eventTime) > 0) x11wasm_eventTime = now;
            drainingInput--;
        } else {
            ThawDevice(client, device);
            if (GrabOwner(device) == client) grab->step = mode == SyncPointer || mode == SyncKeyboard ? mode : -1;
        }
    }
    BrowserSyncPointerGrabState();
    BrowserSyncKeyboardGrabState();
    BrowserResumeGrabbedInput();
}

static void
BrowserQueueImplicitPointerCrossingEvents(
    int type,
    unsigned int state,
    int rootX,
    int rootY,
    unsigned int time);

static unsigned int
BrowserMappedPointerButton(
    unsigned int button)
{
    if ((button >= Button1)
	    && (button <= (unsigned int)x11wasm_browserDisplay.pointerMapCount)) {
	return x11wasm_browserDisplay.pointerMap[button - Button1];
    }
    return button;
}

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

static unsigned int
BrowserPointerPostStateForButtonEvent(
    int type,
    unsigned int button,
    unsigned int state)
{
    unsigned int mask = BrowserPointerButtonMask(button);

    if (type == ButtonPress) {
	return state | mask;
    }
    if (type == ButtonRelease) {
	return state & ~mask;
    }
    return state;
}

/* External button events carry physical button masks. Recover that state for
 * synthetic input even after SetPointerMapping, and include frozen input. */
unsigned int BrowserPhysicalInputState(void)
{
    unsigned state = x11wasm_browserDisplay.pointerState & 0xff;
    for (unsigned button = Button1; button <= Button5; button++) {
        if (x11wasm_browserDisplay.pointerState
                & BrowserPointerButtonMask(BrowserMappedPointerButton(button)))
            state |= BrowserPointerButtonMask(button);
    }
    for (PendingInput *p = grabDevices[BrowserPointerDevice].head; p; p = p->next) {
        const BrowserGrabInput *input = &p->input;
        if (input->type == ButtonPress || input->type == ButtonRelease)
            state = BrowserPointerPostStateForButtonEvent(input->type, input->detail, input->state);
    }
    return state;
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
X11WasmQueueFocusEvent(
    int type,
    unsigned int window,
    unsigned int time)
{
    XEvent event;
    Window target;
    Window eventTarget;
    Window oldFocusWindow;

    if ((type != FocusIn) && (type != FocusOut)) {
	return 0;
    }
    if ((Window)window == x11wasm_browserDisplay.rootWindow) {
	if ((type == FocusOut)
		&& BrowserWindowCanReceiveEvents(x11wasm_browserDisplay.focusWindow)) {
	    target = x11wasm_browserDisplay.focusWindow;
	} else if (BrowserWindowCanReceiveEvents(x11wasm_browserDisplay.pointerWindow)) {
	    target = x11wasm_browserDisplay.pointerWindow;
	} else {
	    target = BrowserResolveEventWindow((Window)window);
	}
    } else {
	target = BrowserWindowCanReceiveEvents((Window)window)
		? (Window)window : BrowserResolveEventWindow((Window)window);
	if (!BrowserWindowCanReceiveEvents((Window)window)
		&& BrowserWindowCanReceiveEvents(x11wasm_browserDisplay.pointerWindow)) {
	    target = x11wasm_browserDisplay.pointerWindow;
	}
    }
    eventTarget = target;
    oldFocusWindow = BrowserGetFocusWindow();
    BrowserRecordFocusChangeTime((Time)time);
    if (type == FocusIn) {
	x11wasm_browserDisplay.focusWindow = target;
    } else {
	if ((x11wasm_browserDisplay.focusWindow == target)
		|| (x11wasm_browserDisplay.focusWindow == eventTarget)) {
	    x11wasm_browserDisplay.focusWindow = None;
	}
    }

    BrowserSetCommonEventFields(&event, type, eventTarget, (Time)time);
    event.xfocus.send_event = True;
    event.xfocus.serial = ++LastKnownRequestProcessed(&x11wasm_browserDisplay.display);
    BrowserSyncRequestState(&x11wasm_browserDisplay.display);
    event.xfocus.mode = NotifyNormal;
    event.xfocus.detail = BrowserFocusEndpointDetail(type, oldFocusWindow,
	    (type == FocusOut) ? None : eventTarget);
    if (BrowserSelectedEventTarget(eventTarget, BrowserEventMask(&event), 0)
	    == None) {
	return 0;
    }
    return BrowserQueueEvent(&event);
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

int
BrowserEventMatchesFocusedIC(
    XEvent *eventPtr,
    Window window)
{
    Window target;
    Window focusWindow;
    long eventMask;

    if ((x11wasm_focusedInputContext == NULL) || !x11wasm_focusedInputContext->focused
	    || (eventPtr == NULL)) {
	return 0;
    }
    eventMask = BrowserEventMask(eventPtr);
    if ((eventMask == NoEventMask)
	    || ((x11wasm_focusedInputContext->filterEvents & eventMask) == 0)) {
	return 0;
    }
    target = (window != None) ? window : BrowserEventWindow(eventPtr);
    focusWindow = (x11wasm_focusedInputContext->focusWindow != None)
	    ? x11wasm_focusedInputContext->focusWindow
	    : x11wasm_focusedInputContext->clientWindow;
    if ((target == None) || (focusWindow == None)) {
	return 0;
    }
    return target == focusWindow;
}

int
BrowserFilterEventForIM(
    XEvent *eventPtr,
    Window window)
{
    if ((eventPtr == NULL) || eventPtr->xany.send_event) {
	return 0;
    }
    if (((eventPtr->type == KeyPress) || (eventPtr->type == KeyRelease))
	    && (eventPtr->xkey.state & X11_WASM_IME_CONTROL_STATE)
	    && BrowserEventMatchesFocusedIC(eventPtr, window)) {
	return 1;
    }
    return 0;
}

int
X11WasmServiceEvents(void)
{
    BrowserInitDisplay();
    return x11wasm_browserDisplay.display.qlen;
}

int
BrowserDisplayScreenNumber(const char *name)
{
    if (!name || !*name || !strcmp(name, "browser") || !strcmp(name, ":0") ||
            !strcmp(name, "browser:0"))
        return 0;
    const char *suffix = !strncmp(name, "browser:0.", 10) ? name + 10 :
                         !strncmp(name, ":0.", 3) ? name + 3 : NULL;
    if (!suffix || !*suffix) return -1;
    int index = 0;
    for (; *suffix; suffix++) {
        if (*suffix < '0' || *suffix > '9') return -1;
        index = 10 * index + (*suffix - '0');
        if (index >= 255) return -1;
    }
    BrowserInitDisplay();
    return index < x11wasm_browserDisplay.display.nscreens ? index : -1;
}

/* Preserve each display spelling for the lifetime of connections using it. */
char *
BrowserDisplayName(const char *name)
{
    if (!name || !*name || !strcmp(name, "browser")) return "browser";
    if (!strcmp(name, ":0")) return ":0";
    if (!strcmp(name, "browser:0")) return "browser:0";
    int screen = BrowserDisplayScreenNumber(name);
    if (screen < 0) return NULL;
    static char names[2][255][16];
    char *canonical = names[*name != ':'][screen];
    snprintf(canonical, 16, "%s:0.%d", *name == ':' ? "" : "browser", screen);
    return canonical;
}

Display *
X11WasmGetDisplay(
    const char *displayName)
{
    if (!BrowserDisplayName(displayName)) {
	return NULL;
    }
    BrowserInitDisplay();
    return &x11wasm_browserDisplay.display;
}

XID
X11WasmAllocXId(
    Display *display)
{
    BrowserInitDisplay();
    BrowserClient *c = BrowserClientForDisplay(display);
    if (c && c->requestedId) {
        XID id = c->requestedId;
        c->requestedId = 0;
        return id;
    }
    if (x11wasm_browserDisplay.nextXId >= 0x10000000u) return None;
    return x11wasm_browserDisplay.nextXId++;
}

X11WasmResource *
X11WasmFindResource(
    XID id)
{
    X11WasmResource *resourcePtr;

    BrowserInitDisplay();
    for (resourcePtr = x11wasm_browserDisplay.resourceList; resourcePtr != NULL;
	    resourcePtr = resourcePtr->nextPtr) {
	if ((resourcePtr->id == id) && !(resourcePtr->type == X11_WASM_RESOURCE_PIXMAP
                && resourcePtr->clientReleased)) {
	    return resourcePtr;
	}
    }
    return NULL;
}

X11WasmResource *
X11WasmCreateResource(
    Display *display,
    X11WasmResourceType type)
{
    X11WasmResource *resourcePtr;

    BrowserInitDisplay();
    if (display == NULL) {
	display = &x11wasm_browserDisplay.display;
    }
    resourcePtr = (X11WasmResource *)ckalloc(sizeof(X11WasmResource));
    memset(resourcePtr, 0, sizeof(X11WasmResource));
    resourcePtr->id = X11WasmAllocXId(display);
    resourcePtr->type = type;
    resourcePtr->display = display;
    resourcePtr->clientSerial = BrowserClientForDisplay(display)->id;
    resourcePtr->width = 1;
    resourcePtr->height = 1;
    resourcePtr->visibilityState = X11_WASM_VISIBILITY_NOT_VIEWABLE;
    resourcePtr->depth = 24;
    resourcePtr->c_class = InputOutput;
    resourcePtr->atts.colormap = x11wasm_browserDisplay.defaultColormap;
    resourcePtr->atts.bit_gravity = ForgetGravity;
    resourcePtr->atts.win_gravity = NorthWestGravity;
    resourcePtr->atts.backing_store = NotUseful;
    resourcePtr->atts.backing_planes = ~0UL;
    resourcePtr->nextPtr = x11wasm_browserDisplay.resourceList;
    x11wasm_browserDisplay.resourceList = resourcePtr;
    return resourcePtr;
}

void
X11WasmDeleteResource(
    XID id)
{
    X11WasmResource **linkPtr;
    X11WasmResource *aliasPtr;
    Cursor pointerGrabCursorToRelease = None;
    Cursor windowCursorToRelease = None;

    BrowserInitDisplay();
    for (aliasPtr = x11wasm_browserDisplay.resourceList; aliasPtr != NULL;
	    aliasPtr = aliasPtr->nextPtr) {
	if (aliasPtr->metadataTarget == (Window)id) {
	    aliasPtr->metadataTarget = None;
	    aliasPtr->metadataRootToplevelSet = 0;
	    aliasPtr->metadataIsRootToplevel = 0;
	}
    }
    linkPtr = &x11wasm_browserDisplay.resourceList;
    while (*linkPtr != NULL) {
	X11WasmResource *resourcePtr = *linkPtr;
	int pointerStateChanged = 0;

	if (resourcePtr->id == id) {
	    if (BrowserIsRoot(resourcePtr)) {
		return;
	    }
	    while (resourcePtr->firstChildPtr != NULL) {
		X11WasmResource *childPtr = resourcePtr->firstChildPtr;

		BrowserUnlinkChild(childPtr);
		childPtr->parent = None;
	    }
	    BrowserUnlinkChild(resourcePtr);
	    if (x11wasm_browserDisplay.focusWindow == (Window)id) {
		x11wasm_browserDisplay.focusWindow = None;
	    }
	    if (x11wasm_browserDisplay.pointerWindow == (Window)id) {
		x11wasm_browserDisplay.pointerWindow = RootWindow(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.pointerScreen);
		pointerStateChanged = 1;
	    }
	    if (x11wasm_browserDisplay.pointerCaptureWindow == (Window)id) {
		x11wasm_browserDisplay.pointerCaptureWindow = None;
		pointerStateChanged = 1;
	    }
		    if (pointerStateChanged) {
			BrowserSyncPointerState();
		    }
		    if (x11wasm_browserDisplay.pointerGrabWindow == (Window)id) {
			x11wasm_browserDisplay.pointerGrabWindow = None;
			x11wasm_browserDisplay.pointerGrabConfineWindow = None;
			x11wasm_browserDisplay.pointerGrabOwnerEvents = 0;
			x11wasm_browserDisplay.pointerGrabEventMask = 0;
			pointerGrabCursorToRelease = x11wasm_browserDisplay.pointerGrabCursor;
			x11wasm_browserDisplay.pointerGrabCursor = None;
			x11wasm_browserDisplay.pointerGrabPointerMode = GrabModeAsync;
			x11wasm_browserDisplay.pointerGrabKeyboardMode = GrabModeAsync;
			x11wasm_browserDisplay.pointerGrabPassive = 0;
			BrowserSyncPointerGrabCursor();
			BrowserSyncPointerGrabState();
		    } else if (x11wasm_browserDisplay.pointerGrabConfineWindow == (Window)id) {
			x11wasm_browserDisplay.pointerGrabConfineWindow = None;
			BrowserSyncPointerGrabState();
		    }
		    if (x11wasm_browserDisplay.keyboardGrabWindow == (Window)id) {
			x11wasm_browserDisplay.keyboardGrabWindow = None;
			x11wasm_browserDisplay.keyboardGrabOwnerEvents = 0;
			x11wasm_browserDisplay.keyboardGrabPointerMode = GrabModeAsync;
			x11wasm_browserDisplay.keyboardGrabKeyboardMode = GrabModeAsync;
			x11wasm_browserDisplay.keyboardGrabPassive = 0;
			BrowserSyncKeyboardGrabState();
		    }
		    BrowserDeletePassiveGrabsForWindow((Window)id);
		    if (resourcePtr->type == X11_WASM_RESOURCE_WINDOW) {
			windowCursorToRelease = resourcePtr->atts.cursor;
			resourcePtr->atts.cursor = None;
		    }
	    BrowserDeleteSelectionOwnersForWindow((Window)id);
	    BrowserFreePixmapBacking(resourcePtr);
	    if (resourcePtr->bitmapData != NULL) {
		ckfree(resourcePtr->bitmapData);
	    }
	    if (resourcePtr->type == X11_WASM_RESOURCE_CURSOR) {
		BrowserFreeCursorSnapshot(resourcePtr);
	    }
	    if (resourcePtr->type == X11_WASM_RESOURCE_FONT) {
                BrowserFreeBdfBitmaps(resourcePtr->bdfBitmaps);
                if (resourcePtr->bdfMetrics) XFreeFontInfo(NULL, resourcePtr->bdfMetrics, 1);
	    }
	    if (resourcePtr->fontFamily != NULL) {
		ckfree(resourcePtr->fontFamily);
	    }
            if (resourcePtr->type == X11_WASM_RESOURCE_WINDOW) {
                BrowserForgetSavedWindow(resourcePtr->id);
            }
	    XDestroyRegion(resourcePtr->backingValid);
	    BrowserFreeWindowShapes(resourcePtr);
	    BrowserFreeSubscriptions(resourcePtr);
	    BrowserFreePropertyList(resourcePtr);
	    if (resourcePtr->type == X11_WASM_RESOURCE_COLORMAP) {
		BrowserReleaseColormap((Colormap)id);
	    }
	    BrowserFreeColorList(resourcePtr);
	    *linkPtr = resourcePtr->nextPtr;
	    ckfree(resourcePtr);
	    BrowserReleaseCursor(pointerGrabCursorToRelease);
	    BrowserReleaseCursor(windowCursorToRelease);
	    return;
	}
	linkPtr = &resourcePtr->nextPtr;
    }
}

void
BrowserStartNextClient(void)
{
    do {
	x11wasm_primaryClient.id = x11wasm_browserDisplay.nextClientSerial++;
    } while (x11wasm_primaryClient.id == 0);
}

static void
BrowserDeleteCloseDownResource(
    X11WasmResource *resourcePtr)
{
    XID id;

    if ((resourcePtr == NULL) || (BrowserIsRoot(resourcePtr))) {
	return;
    }
    id = resourcePtr->id;
    if (resourcePtr->type == X11_WASM_RESOURCE_WINDOW) {
	(void)BrowserDestroyWindowResource(resourcePtr);
	return;
    }
    if (resourcePtr->type == X11_WASM_RESOURCE_PIXMAP || resourcePtr->type == X11_WASM_RESOURCE_FONT) {
        BrowserFreeReferencedResource(resourcePtr);
        return;
    }
    if (resourcePtr->type == X11_WASM_RESOURCE_CURSOR) {
	(void)X11WasmJsDestroyResource(BrowserJsXId(id));
    }
    X11WasmDeleteResource(id);
}

void
BrowserDeleteRetainedResources(Bool temporaryOnly)
{
    X11WasmResource *resourcePtr;
    X11WasmTrackedGC *gcPtr;

    BrowserCloseColorAllocations(0, DestroyAll, temporaryOnly);
    BrowserRestoreRetainedSaveSets(0, temporaryOnly);
    for (;;) {
	for (gcPtr = x11wasm_gcList; gcPtr != NULL; gcPtr = gcPtr->nextPtr) {
	    if (gcPtr->retained && (!temporaryOnly || gcPtr->temporary)) {
		break;
	    }
	}
	if (gcPtr != NULL) {
	    (void)BrowserDeleteRegisteredGC(gcPtr->gc);
	    continue;
	}
	for (resourcePtr = x11wasm_browserDisplay.resourceList; resourcePtr != NULL;
		resourcePtr = resourcePtr->nextPtr) {
	    if ((!BrowserIsRoot(resourcePtr))
		    && resourcePtr->retained && (!temporaryOnly || resourcePtr->temporary)) {
		break;
	    }
	}
	if (resourcePtr == NULL) {
	    return;
	}
	BrowserDeleteCloseDownResource(resourcePtr);
    }
}

void
BrowserDeleteClientResources(
    unsigned long clientSerial)
{
    X11WasmResource *resourcePtr;
    X11WasmTrackedGC *gcPtr;

    if (clientSerial == 0) {
	return;
    }
    BrowserCloseColorAllocations(clientSerial, DestroyAll, False);
    BrowserRestoreRetainedSaveSets(clientSerial, False);
    for (;;) {
	for (gcPtr = x11wasm_gcList; gcPtr != NULL; gcPtr = gcPtr->nextPtr) {
	    if (gcPtr->clientSerial == clientSerial) {
		break;
	    }
	}
	if (gcPtr != NULL) {
	    (void)BrowserDeleteRegisteredGC(gcPtr->gc);
	    continue;
	}
	for (resourcePtr = x11wasm_browserDisplay.resourceList; resourcePtr != NULL;
		resourcePtr = resourcePtr->nextPtr) {
	    if ((!BrowserIsRoot(resourcePtr))
		    && (resourcePtr->clientSerial == clientSerial)) {
		break;
	    }
	}
	if (resourcePtr == NULL) {
	    return;
	}
	BrowserDeleteCloseDownResource(resourcePtr);
    }
}

void
BrowserApplyCloseDownMode(unsigned long clientId, int mode)
{
    X11WasmResource *resourcePtr;
    X11WasmTrackedGC *gcPtr;

    if (mode == DestroyAll) {
	BrowserDeleteClientResources(clientId);
	return;
    }
    BrowserCloseColorAllocations(clientId, mode, False);

    for (resourcePtr = x11wasm_browserDisplay.resourceList; resourcePtr != NULL;
	    resourcePtr = resourcePtr->nextPtr) {
	if ((!BrowserIsRoot(resourcePtr))
		&& !resourcePtr->retained
		&& (resourcePtr->clientSerial == clientId)) {
	    resourcePtr->retained = 1;
	    resourcePtr->temporary =
		    mode == RetainTemporary;
	}
    }
    for (gcPtr = x11wasm_gcList; gcPtr != NULL; gcPtr = gcPtr->nextPtr) {
	if (!gcPtr->retained
		&& (gcPtr->clientSerial == clientId)) {
	    gcPtr->retained = 1;
	    gcPtr->temporary = mode == RetainTemporary;
	}
    }
}

void
X11WasmSetPixmapColormap(
    Pixmap pixmap,
    Colormap colormap)
{
    X11WasmResource *pixmapPtr;

    BrowserInitDisplay();
    pixmapPtr = X11WasmFindResource((XID)pixmap);
    if ((pixmapPtr == NULL)
	    || (pixmapPtr->type != X11_WASM_RESOURCE_PIXMAP)) {
	return;
    }
    if ((colormap != None) && (colormap != x11wasm_browserDisplay.defaultColormap)) {
	X11WasmResource *colormapPtr = X11WasmFindResource((XID)colormap);

	if ((colormapPtr == NULL)
		|| (colormapPtr->type != X11_WASM_RESOURCE_COLORMAP)) {
	    return;
	}
    }
    pixmapPtr->atts.colormap = (colormap != None)
	    ? colormap : x11wasm_browserDisplay.defaultColormap;
}
