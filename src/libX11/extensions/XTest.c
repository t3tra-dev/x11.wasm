#include "protocol-server/WireInt.h"
#include "XIDevice.h"
#include "XIEvents.h"
#include <X11/extensions/XTest.h>
#include <X11/extensions/xtestproto.h>

Bool XTestQueryExtension(Display *display, int *events, int *errors, int *major, int *minor)
{
    BrowserFlushPixmapRequests(display);
    if (!XQueryExtension(display, XTestExtensionName, NULL, events, errors)) return False;
    if (major) *major = XTestMajorVersion;
    if (minor) *minor = XTestMinorVersion;
    return True;
}

static void TestError(Display *d, unsigned minor, int code, XID value)
{
    (void)BrowserReportXError(d, code, value, X11_WASM_XTEST_MAJOR_OPCODE, minor);
}

/* The root's default cursor has an identity but no client-visible XID. A
 * child's None attribute is distinct from the sprite it inherits. */
static Cursor WindowCursor(X11WasmResource *win)
{
    return !win->parentPtr && win->atts.cursor == None ? XTestCurrentCursor : win->atts.cursor;
}

static Cursor SpriteCursor(void)
{
    Window grab = x11wasm_browserDisplay.pointerGrabWindow;
    Window under = BrowserHitTestRoot(x11wasm_browserDisplay.pointerX,
            x11wasm_browserDisplay.pointerY, NULL, NULL);
    if (grab != None) {
        if (x11wasm_browserDisplay.pointerGrabCursor != None)
            return x11wasm_browserDisplay.pointerGrabCursor;
        if (!BrowserWindowInTree(under, grab)) under = grab;
    }
    Cursor cursor = BrowserResolveWindowCursorStyle(BrowserWindowResource(under));
    return cursor == None ? XTestCurrentCursor : cursor;
}

Bool XTestCompareCursorWithWindow(Display *d, Window window, Cursor cursor)
{
    BrowserFlushPixmapRequests(d);
    BrowserInitDisplay();
    X11WasmResource *win = BrowserWindowResource(window);
    if (!win) {
        TestError(d, X_XTestCompareCursor, BadWindow, window);
        return False;
    }
    if (cursor == XTestCurrentCursor) cursor = SpriteCursor();
    else if (cursor != None) {
        X11WasmResource *r = BrowserFindServerResource(cursor);
        if (!r || r->type != X11_WASM_RESOURCE_CURSOR || r->clientReleased) {
            TestError(d, X_XTestCompareCursor, BadCursor, cursor);
            return False;
        }
    }
    return WindowCursor(win) == cursor;
}

Bool XTestCompareCurrentCursorWithWindow(Display *d, Window window)
{
    return XTestCompareCursorWithWindow(d, window, XTestCurrentCursor);
}

static int TestDelay(Display *d, uint32_t msec)
{
    BrowserClient *client = BrowserClientForDisplay(d);
    if (!client) return 0;
    if (client->wire) return !WireDelayRequest(client->wire, msec);
    unsigned long id = client->id;
    while (msec) {
        unsigned int part = msec > INT_MAX ? INT_MAX : msec;
        /* Direct Xlib calls execute synchronously. Suspend this Wasm stack when
         * supported, or report failure before performing any input. */
        if (!X11WasmJsWaitForDelay(part) || BrowserClientForId(id) != client) return 0;
        msec -= part;
    }
    return 1;
}

static int ClampCoordinate(int value, int extent)
{
    if (value < 0) return 0;
    return value < extent ? value : extent - 1;
}

static int FakeCoreInput(Display *d, int type, unsigned detail, Window root,
        int x, int y, uint32_t delay)
{
    BrowserInitDisplay();
    if (!d) d = X11WasmGetDisplay(NULL);
    int screen = 0;
    if ((type == KeyPress || type == KeyRelease)
            && (detail < X11_WASM_MIN_KEYCODE || detail > X11_WASM_MAX_KEYCODE)) {
        TestError(d, X_XTestFakeInput, BadValue, detail);
        return 1;
    }
    if ((type == ButtonPress || type == ButtonRelease)
            && (!detail || detail > (unsigned)x11wasm_browserDisplay.pointerMapCount)) {
        TestError(d, X_XTestFakeInput, BadValue, detail);
        return 1;
    }
    if (type == MotionNotify) {
        if (root) {
            for (screen = 0; screen < ScreenCount(d); screen++)
                if (RootWindow(d, screen) == root) break;
            if (screen == ScreenCount(d)) {
                TestError(d, X_XTestFakeInput, BrowserWindowResource(root) ? BadValue : BadWindow, root);
                return 1;
            }
        }
        if (detail > 1) {
            TestError(d, X_XTestFakeInput, BadValue, detail);
            return 1;
        }
    }
    if (!TestDelay(d, delay)) return 0;
    int px, py;
    int currentScreen = BrowserPhysicalPointerPosition(&px, &py);
    if (type != MotionNotify || !root) screen = currentScreen;
    unsigned state = BrowserPhysicalInputState();
    if (type == KeyPress || type == KeyRelease) {
        (void)BrowserQueueTestKeyInput(type, x11wasm_browserDisplay.pointerWindow,
                detail, px, py, CurrentTime);
    } else {
        if (type == MotionNotify) {
            px = ClampCoordinate(detail ? px + x : x, DisplayWidth(d, screen));
            py = ClampCoordinate(detail ? py + y : y, DisplayHeight(d, screen));
        }
        (void)BrowserQueueTestPointerInput(type, RootWindow(d, screen), detail,
                state, px, py, CurrentTime);
    }
    return 1;
}

int XTestFakeKeyEvent(Display *d, unsigned key, Bool press, unsigned long delay)
{
    BrowserFlushPixmapRequests(d);
    return FakeCoreInput(d, press ? KeyPress : KeyRelease, key, None, 0, 0, delay);
}

int XTestFakeButtonEvent(Display *d, unsigned button, Bool press, unsigned long delay)
{
    BrowserFlushPixmapRequests(d);
    return FakeCoreInput(d, press ? ButtonPress : ButtonRelease, button, None, 0, 0, delay);
}

int XTestFakeMotionEvent(Display *d, int screen, int x, int y, unsigned long delay)
{
    BrowserFlushPixmapRequests(d);
    if (!d) d = X11WasmGetDisplay(NULL);
    if (screen < -1 || screen >= ScreenCount(d)) return 0;
    return FakeCoreInput(d, MotionNotify, False, screen < 0 ? None : RootWindow(d, screen),
            (int16_t)x, (int16_t)y, delay);
}

int XTestFakeRelativeMotionEvent(Display *d, int x, int y, unsigned long delay)
{
    BrowserFlushPixmapRequests(d);
    return FakeCoreInput(d, MotionNotify, True, None, (int16_t)x, (int16_t)y, delay);
}

static int FakeDeviceInput(Display *d, XID id, int type, unsigned detail,
        int first, int count, const int *axes, uint32_t delay)
{
    BrowserInitDisplay();
    int offset = type - BROWSER_XI_EVENT;
    int key = offset == XI_DeviceKeyPress || offset == XI_DeviceKeyRelease;
    int button = offset == XI_DeviceButtonPress || offset == XI_DeviceButtonRelease;
    int motion = offset == XI_DeviceMotionNotify;
    int pointer = BrowserXiIsPointer(id);
    if (!pointer && !BrowserXiIsKeyboard(id)) {
        TestError(d, X_XTestFakeInput, BROWSER_XI_ERROR + XI_BadDevice, id);
        return 1;
    }
    if (!((key && !pointer) || ((button || motion) && pointer))) {
        /* Neither browser device advertises a proximity class. */
        TestError(d, X_XTestFakeInput, BadValue, type);
        return 1;
    }
    if ((key && (detail < X11_WASM_MIN_KEYCODE || detail > X11_WASM_MAX_KEYCODE))
            || (button && (!detail || detail > BrowserXIButtons)) || (motion && detail > 1)) {
        TestError(d, X_XTestFakeInput, BadValue, detail);
        return 1;
    }
    if (motion && !count) {
        TestError(d, X_XTestFakeInput, BadLength, 0);
        return 1;
    }
    if (first < 0 || first > BrowserXIAxes || (!motion && first)
            || count < 0 || count > BrowserXIAxes - first
            || (count && (!pointer || !axes))) {
        TestError(d, X_XTestFakeInput, BadValue, first);
        return 1;
    }
    if (!TestDelay(d, delay)) return 0;
    int px, py, normalized[BrowserXIAxes];
    BrowserPhysicalPointerPosition(&px, &py);
    int coords[] = {px, py};
    for (int i = 0; i < count; i++) {
        int axis = first + i;
        int output = axis == BrowserXICoreAxis(0) ? 0 : 1;
        int64_t value = axes[i];
        if (motion && detail) {
            value += id == BrowserXiCorePointer ? coords[output] : BrowserXIDeviceAxis(id, axis);
        }
        normalized[i] = value < INT_MIN ? INT_MIN : value > INT_MAX ? INT_MAX : (int)value;
        if (id == BrowserXiCorePointer) coords[output] = normalized[i];
    }
    if (id == BrowserXiCoreKeyboard || id == BrowserXiCorePointer) {
        if (motion)
            return FakeCoreInput(d, MotionNotify, False, None, coords[0], coords[1], 0);
        return FakeCoreInput(d, KeyPress + offset - XI_DeviceKeyPress, detail, None, 0, 0, 0);
    }
    BrowserResetScreenSaverForInput();
    (void)BrowserXIInput(id, type, detail, x11wasm_browserDisplay.pointerState, px, py,
            CurrentTime, first, count, normalized);
    return 1;
}

int XTestFakeDeviceKeyEvent(Display *d, XDevice *dev, unsigned key, Bool press,
        int *axes, int count, unsigned long delay)
{
    BrowserFlushPixmapRequests(d);
    return dev && FakeDeviceInput(d, dev->device_id, BROWSER_XI_EVENT +
            (press ? XI_DeviceKeyPress : XI_DeviceKeyRelease), key, 0, count, axes, delay);
}

int XTestFakeDeviceButtonEvent(Display *d, XDevice *dev, unsigned button, Bool press,
        int *axes, int count, unsigned long delay)
{
    BrowserFlushPixmapRequests(d);
    return dev && FakeDeviceInput(d, dev->device_id, BROWSER_XI_EVENT +
            (press ? XI_DeviceButtonPress : XI_DeviceButtonRelease), button, 0, count, axes, delay);
}

int XTestFakeDeviceMotionEvent(Display *d, XDevice *dev, Bool relative, int first,
        int *axes, int count, unsigned long delay)
{
    BrowserFlushPixmapRequests(d);
    return dev && FakeDeviceInput(d, dev->device_id, BROWSER_XI_EVENT + XI_DeviceMotionNotify,
            relative, first, count, axes, delay);
}

int XTestFakeProximityEvent(Display *d, XDevice *dev, Bool in, int *axes, int count,
        unsigned long delay)
{
    BrowserFlushPixmapRequests(d);
    return dev && FakeDeviceInput(d, dev->device_id, BROWSER_XI_EVENT +
            (in ? XI_ProximityIn : XI_ProximityOut), 0, 0, count, axes, delay);
}

static void WireFakeDevice(X11WasmWire *w, const unsigned char *p, size_t n)
{
    int type = p[4] & 127, first = 0, count = 0;
    int axes[BrowserXIAxes];
    for (size_t offset = sz_xXTestFakeInputReq; offset < n; offset += 32) {
        const unsigned char *v = p + offset;
        if (v[0] != BROWSER_XI_EVENT + XI_DeviceValuator) {
            WireError(w, BadValue, v[0]);
            return;
        }
        if (!count && type == BROWSER_XI_EVENT + XI_DeviceMotionNotify) first = v[7];
        if (v[7] != first + count) {
            WireError(w, BadValue, v[7]);
            return;
        }
        if (!v[6] || v[6] > 6 || v[7] + v[6] > BrowserXIAxes) {
            WireError(w, BadValue, v[6]);
            return;
        }
        for (int i = 0; i < v[6]; i++)
            axes[count++] = (int32_t)WireU32(w, v + 8 + 4 * i);
    }
    (void)FakeDeviceInput(w->display, p[35] & 127, type, p[5], first, count, axes, U32(8));
}

int XTestGrabControl(Display *d, Bool impervious)
{
    BrowserFlushPixmapRequests(d);
    BrowserClient *client = BrowserClientForDisplay(d);
    if (!client) return 0;
    if (impervious != True && impervious != False) {
        TestError(d, X_XTestGrabControl, BadValue, impervious);
        return 1;
    }
    client->imperviousToServerGrabs = impervious;
    if (impervious) WireServiceConnections();
    return 1;
}

void XTestSetGContextOfGC(GC gc, GContext gid)
{
    if (BrowserIsKnownGC(gc)) {
        X11WasmGC *handle = (X11WasmGC *)gc;
        handle->clientGContext = gid;
        handle->hasClientGContext = gid != BrowserGCContext(gc);
    }
}

void XTestSetVisualIDOfVisual(Visual *visual, VisualID id)
{
    visual->visualid = id;
}

Status XTestDiscard(Display *d)
{
    return BrowserDiscardPixmapRequests(d);
}

void WireXTest(X11WasmWire *w, const unsigned char *p, size_t n)
{
    unsigned char *reply;
    switch (p[1]) {
    case X_XTestGetVersion:
        if (n != sz_xXTestGetVersionReq) break;
        if ((reply = WireReply(w, 0))) {
            reply[1] = XTestMajorVersion;
            PUT16(8, XTestMinorVersion);
        }
        return;
    case X_XTestCompareCursor: {
        if (n != sz_xXTestCompareCursorReq) break;
        Bool same = XTestCompareCursorWithWindow(w->display, U32(4), U32(8));
        if ((reply = WireReply(w, 0))) reply[1] = same;
        return;
    }
    case X_XTestFakeInput:
        if (n < sz_xXTestFakeInputReq || (n - sz_xXTestFakeInputReq) % 32) break;
        if ((p[4] & 127) >= 64) {
            WireFakeDevice(w, p, n);
            return;
        }
        if (n != sz_xXTestFakeInputReq) break;
        if ((p[4] & 127) < KeyPress || (p[4] & 127) > MotionNotify) {
            WireError(w, BadValue, p[4]);
            return;
        }
        (void)FakeCoreInput(w->display, p[4] & 127, p[5], U32(12), I16(24), I16(26), U32(8));
        return;
    case X_XTestGrabControl:
        if (n != sz_xXTestGrabControlReq) break;
        (void)XTestGrabControl(w->display, p[4]);
        return;
    default:
        WireError(w, BadRequest, 0);
        return;
    }
    WireError(w, BadLength, 0);
}
