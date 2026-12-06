#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/shape.h>
#include <X11/Xatom.h>
#include <X11/Xcms.h>
#include <X11/XlibWasm.h>
#include <X11/extensions/XTest.h>
#include <emscripten.h>

/* These application symbols must not collide with Xlib's private state. */
int errorHandler;
int eventQueue;
int atomList;
int localeModifiers;
int browserDisplay;
int damageSerial;

static Display *appDisplay;

static Bool
IsExpose(Display *display, XEvent *event, XPointer arg)
{
    (void)display;
    (void)arg;
    return event->type == Expose;
}

EMSCRIPTEN_KEEPALIVE void
X11WasmTestPostWaitEvent(int unrelated, int putBack)
{
    Display *display = appDisplay;
    Window root = DefaultRootWindow(display);
    XEvent event = {0};

    event.xany.type = unrelated ? ClientMessage : Expose;
    event.xany.window = root;
    event.xany.display = display;
    if (unrelated) event.xclient.format = 8;
    if (putBack) {
        XPutBackEvent(display, &event);
    } else {
        XSendEvent(display, root, False, NoEventMask, &event);
    }
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestBlockingRead(int mode)
{
    Display *display = appDisplay;
    XEvent event;
    int status;

    XSync(display, True);
    switch (mode) {
    case 0: status = XNextEvent(display, &event); break;
    case 1: status = XPeekEvent(display, &event); break;
    case 2: status = XMaskEvent(display, ExposureMask, &event); break;
    case 3: status = XWindowEvent(display, DefaultRootWindow(display),
                ExposureMask, &event); break;
    case 4: status = XIfEvent(display, &event, IsExpose, NULL); break;
    default: status = XPeekIfEvent(display, &event, IsExpose, NULL); break;
    }
    return status == Success && event.type == Expose
            && XCheckTypedEvent(display, ClientMessage, &event) == (mode >= 2)
            && XCheckTypedEvent(display, Expose, &event) == (mode == 1 || mode == 5)
            && XPending(display) == 0;
}

static Display *errorDisplay;
static int errorCode;
static XID errorResource;

static int
RecordError(Display *display, XErrorEvent *error)
{
    errorDisplay = display;
    errorCode = error->error_code;
    errorResource = error->resourceid;
    return 0;
}

static XErrorHandler previousTestHandler;

static int
CollectXError(Display *display, XErrorEvent *error)
{
    char text[80];
    XGetErrorText(display, error->error_code, text, sizeof(text));
    EM_ASM({ Module['testXErrors'].push([$0, UTF8ToString($1)]); }, error->request_code, text);
    return 0;
}

EMSCRIPTEN_KEEPALIVE void
X11WasmTestCollectXErrors(int enable)
{
    if (enable) {
        previousTestHandler = XSetErrorHandler(CollectXError);
    } else {
        XSetErrorHandler(previousTestHandler);
    }
}

/* Return the failing assertion's line number to the browser harness. */
#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (0)

static int
RootHasChild(Display *display, Window wanted)
{
    Window root, parent, *children = NULL;
    unsigned count = 0;
    int found = 0;
    if (XQueryTree(display, DefaultRootWindow(display), &root, &parent, &children, &count)) {
        for (unsigned i = 0; i < count; ++i) {
            if (children[i] == wanted) {
                found = 1;
                break;
            }
        }
    }
    XFree(children);
    return found;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestGrabbedClientClose(void)
{
    Display *owner = XOpenDisplay(":0");
    Display *first = XOpenDisplay(":0"), *second = XOpenDisplay(":0");
    Window a = XCreateSimpleWindow(first, DefaultRootWindow(first), 0, 0, 1, 1, 0, 0, 0);
    Window b = XCreateSimpleWindow(second, DefaultRootWindow(second), 0, 0, 1, 1, 0, 0, 0);
    XGrabServer(owner);
    XCloseDisplay(first);
    XCloseDisplay(second);
    int ok = RootHasChild(owner, a) && RootHasChild(owner, b);
    XKillClient(owner, a);
    ok = ok && !RootHasChild(owner, a) && RootHasChild(owner, b);
    XUngrabServer(owner);
    ok = ok && !RootHasChild(owner, b);
    XCloseDisplay(owner);
    return ok;
}

/* Inspect byte properties while the requester waits for the server grab to end. */
static int
ReadPropertyByte(Display *display, Window window, Atom atom)
{
    Atom type;
    int format;
    unsigned long count, left;
    unsigned char *bytes = NULL;
    int status = XGetWindowProperty(display, window, atom, 0, 1, False, XA_INTEGER,
                                    &type, &format, &count, &left, &bytes);
    int value = status == Success && type == XA_INTEGER && format == 8 && count == 1
            ? *bytes : -1;
    XFree(bytes);
    return value;
}

static Display *propertyOwner;

EMSCRIPTEN_KEEPALIVE void
X11WasmTestReleasePropertyGrab(void)
{
    XUngrabServer(propertyOwner);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestGrabbedProperties(void)
{
    Display *client = XOpenDisplay(NULL);
    propertyOwner = XOpenDisplay(NULL);
    Window window = XCreateSimpleWindow(propertyOwner, DefaultRootWindow(propertyOwner),
                                        0, 0, 10, 10, 0, 0, 0);
    Atom a = XA_PRIMARY, b = XA_SECONDARY, properties[] = {a, b};
    unsigned char value = 2;
    XGrabServer(propertyOwner);
    XChangeProperty(client, window, a, XA_INTEGER, 8, PropModeReplace, &value, 1);
    XDeleteProperty(client, window, a);
    value = 3;
    XChangeProperty(client, window, a, XA_INTEGER, 8, PropModeAppend, &value, 1);
    value = 4;
    XChangeProperty(client, window, b, XA_INTEGER, 8, PropModeReplace, &value, 1);
    XRotateWindowProperties(client, window, properties, 2, 1);
    value = 5;
    properties[0] = None;
    XFlush(client);
    CHECK(ReadPropertyByte(propertyOwner, window, a) == -1);
    /* JS ungrabs in its next task. This round trip must follow every queued write. */
    CHECK(ReadPropertyByte(client, window, a) == 4);
    CHECK(ReadPropertyByte(client, window, b) == 3);

    Display *closing = XOpenDisplay(NULL);
    Display *killed = XOpenDisplay(NULL);
    Window owned = XCreateSimpleWindow(killed, DefaultRootWindow(killed), 0, 0, 1, 1, 0, 0, 0);
    XGrabServer(propertyOwner);
    XChangeProperty(closing, window, a, XA_INTEGER, 8, PropModeReplace, &value, 1);
    XDeleteProperty(killed, window, b);
    XCloseDisplay(closing);
    XKillClient(propertyOwner, owned);
    CHECK(ReadPropertyByte(propertyOwner, window, a) == 4);
    XUngrabServer(propertyOwner);
    CHECK(ReadPropertyByte(client, window, a) == 5);
    CHECK(ReadPropertyByte(client, window, b) == 3);
    XCloseDisplay(client);
    XCloseDisplay(propertyOwner);
    propertyOwner = NULL;
    return 0;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestShapeOperations(void)
{
    Display *a = appDisplay, *b = XOpenDisplay(NULL);
    CHECK(b && b != a);
    int eventBase;
    CHECK(XShapeQueryExtension(a, &eventBase, NULL));
    Window w = XCreateSimpleWindow(a, DefaultRootWindow(a), 10, 10, 32, 24, 2, 0, 0);
    XShapeSelectInput(b, w, ShapeNotifyMask);
    CHECK(!XShapeInputSelected(a, w) && XShapeInputSelected(b, w) == ShapeNotifyMask);
    XRectangle input[] = {{4, 8, 4, 4}, {2, 0, 6, 8}, {0, 0, 4, 8}, {0, 8, 4, 4}};
    XShapeCombineRectangles(a, w, ShapeInput, 3, -1, input, 4, ShapeSet, Unsorted);
    int n, order;
    XRectangle *rects = XShapeGetRectangles(a, w, ShapeInput, &n, &order);
    CHECK(n == 1 && order == YXBanded && rects && rects->x == 3 && rects->y == -1
            && rects->width == 8 && rects->height == 12);
    XFree(rects);
    XEvent event;
    CHECK(XCheckTypedWindowEvent(b, w, eventBase + ShapeNotify, &event));
    XShapeEvent *s = (XShapeEvent *)&event;
    CHECK(s->display == b && s->window == w && s->kind == ShapeInput && s->shaped
            && s->x == 3 && s->y == -1 && s->width == 8 && s->height == 12);
    CHECK(!XCheckTypedEvent(a, eventBase + ShapeNotify, &event));
    XCloseDisplay(b);
    XRectangle source = {7, 0, 10, 10}, initial = {0, 0, 10, 10};
    static const int ops[] = {ShapeUnion, ShapeIntersect, ShapeSubtract, ShapeInvert};
    static const int left[] = {0, 7, 0, 10}, width[] = {17, 3, 7, 7};
    for (int i = 0; i < 4; ++i) {
        XShapeCombineRectangles(a, w, ShapeBounding, 0, 0, &initial, 1, ShapeSet, Unsorted);
        XShapeCombineRectangles(a, w, ShapeBounding, 0, 0, &source, 1, ops[i], Unsorted);
        rects = XShapeGetRectangles(a, w, ShapeBounding, &n, &order);
        CHECK(n == 1 && rects && rects[0].x == left[i] && rects[0].width == width[i]);
        XFree(rects);
    }
    XShapeSelectInput(a, w, ShapeNotifyMask);
    XShapeCombineRectangles(a, w, ShapeClip, 0, 0, NULL, 0, ShapeSet, Unsorted);
    CHECK(XCheckTypedWindowEvent(a, w, eventBase + ShapeNotify, &event) && s->shaped && !s->width);
    XShapeCombineMask(a, w, ShapeClip, 0, 0, None, ShapeSet);
    CHECK(XCheckTypedWindowEvent(a, w, eventBase + ShapeNotify, &event) && !s->shaped
            && s->width == 32 && s->height == 24);
    XResizeWindow(a, w, 43, 27);
    rects = XShapeGetRectangles(a, w, ShapeClip, &n, &order);
    CHECK(n == 1 && rects && rects->width == 43 && rects->height == 27);
    XFree(rects);
    XDestroyWindow(a, w);
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestXcmsVisual(void)
{
    Display *first = XOpenDisplay(NULL), *second = XOpenDisplay(NULL);
    CHECK(first && second);
    Visual *visual = DefaultVisual(first, 0);
    CHECK(visual->class == PseudoColor);
    Colormap map = XCreateColormap(first, RootWindow(first, 0), visual, AllocNone);
    CHECK(map != None);
    XcmsCCC a = XcmsCCCOfColormap(first, map);
    XcmsCCC b = XcmsCCCOfColormap(second, map);
    CHECK(a && b && a != b);
    CHECK(XcmsVisualOfCCC(a) == visual);
    CHECK(XcmsVisualOfCCC(b) == DefaultVisual(second, 0));
    CHECK(XcmsDisplayOfCCC(b) == second);
    CHECK(XcmsCCCOfColormap(first, None) == NULL);
    XcmsSetCompressionProc(a, NULL, NULL);
    Colormap copy = XCopyColormapAndFree(first, map);
    CHECK(copy != None && copy != map);
    XcmsCCC copied = XcmsCCCOfColormap(first, copy);
    CHECK(copied && copied != a && XcmsVisualOfCCC(copied) == visual);
    CHECK(XcmsSetCompressionProc(copied, NULL, NULL) == NULL);
    XFreeColormap(first, map);
    CHECK(XcmsCCCOfColormap(second, map) == NULL);
    CHECK(XcmsCCCOfColormap(first, copy) == copied);
    XFreeColormap(first, copy);
    XCloseDisplay(second);
    XCloseDisplay(first);
    return 0;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestIndependentConnections(void)
{
    Display *a = appDisplay;
    Display *b = XOpenDisplay(":0");
    Display *observer = XOpenDisplay("browser");
    CHECK(b && observer && a != b && b != observer && a != observer);
    Window root = DefaultRootWindow(a);
    CHECK(root == DefaultRootWindow(b) && root == DefaultRootWindow(observer));
    CHECK(DisplayOfScreen(DefaultScreenOfDisplay(b)) == b);
    CHECK(XGContextFromGC(DefaultGC(a, 0)) != XGContextFromGC(DefaultGC(b, 0)));
    Atom property = XInternAtom(a, "MULTI_CLIENT_PROPERTY", False);
    CHECK(XInternAtom(b, "MULTI_CLIENT_PROPERTY", True) == property);
    Window w = XCreateSimpleWindow(b, root, 0, 0, 10, 10, 0, 0, 0);
    Window ownedByA = XCreateSimpleWindow(a, root, 0, 0, 5, 5, 0, 0, 0);
    XWindowAttributes attrs;
    XEvent event = {0};
    XErrorHandler previous = XSetErrorHandler(RecordError);
    Window geometryRoot, focus;
    int x, y, revert;
    unsigned width, height, border, depth;
    Pixmap pixmap = XCreatePixmap(b, root, 7, 3, 1);
    CHECK(pixmap != None);
    event.xany = (XAnyEvent){.type = ClientMessage, .display = b, .window = w};
    XPutBackEvent(b, &event);
    CHECK(XPending(b) == 1);
    CHECK(XNextEvent(b, &event) == Success && event.type == ClientMessage);
    XSync(observer, False);
    CHECK(!XGetGeometry(observer, pixmap, &geometryRoot, &x, &y,
            &width, &height, &border, &depth));
    CHECK(errorDisplay == observer && errorCode == BadDrawable && errorResource == pixmap);
    /* A round trip on the issuing connection submits its earlier requests. */
    XGetInputFocus(b, &focus, &revert);
    CHECK(XGetGeometry(observer, pixmap, &geometryRoot, &x, &y,
            &width, &height, &border, &depth) && width == 7 && height == 3);
    XFreePixmap(b, pixmap);
    XSelectInput(a, root, PropertyChangeMask);
    XSelectInput(b, root, PropertyChangeMask | StructureNotifyMask);
    CHECK(XGetWindowAttributes(a, root, &attrs));
    CHECK(attrs.your_event_mask == PropertyChangeMask);
    CHECK(attrs.all_event_masks == (PropertyChangeMask | StructureNotifyMask));
    CHECK(XGetWindowAttributes(observer, root, &attrs) && attrs.your_event_mask == 0);
    XSelectInput(b, w, ButtonPressMask);
    XSelectInput(a, w, ButtonPressMask | KeyPressMask);
    CHECK(errorCode == BadAccess && errorDisplay == a && errorResource == w);
    CHECK(XGetWindowAttributes(a, w, &attrs) && attrs.your_event_mask == 0);
    XChangeProperty(a, root, property, XA_STRING, 8, PropModeReplace,
            (const unsigned char *)"x", 1);
    CHECK(XQLength(a) == 1 && XQLength(b) == 1 && XPending(observer) == 0);
    CHECK(XPeekEvent(a, &event) == Success && event.xproperty.atom == property
            && event.xproperty.display == a);
    XSync(a, True);
    CHECK(XPending(a) == 0 && XCheckTypedEvent(b, PropertyNotify, &event));
    CHECK(event.xproperty.display == b && event.xproperty.window == root);
    XSetSelectionOwner(a, XA_PRIMARY, w, CurrentTime);
    XConvertSelection(observer, XA_PRIMARY, XA_STRING, property, root, CurrentTime);
    CHECK(XCheckTypedEvent(a, SelectionRequest, &event) && event.xselectionrequest.owner == w);
    XConvertSelection(observer, XA_PRIMARY, XA_STRING, property, root, CurrentTime);
    event = (XEvent){0};
    event.xclient.type = ClientMessage;
    event.xclient.window = w;
    event.xclient.format = 8;
    CHECK(XSendEvent(a, w, False, NoEventMask, &event));
    CHECK(XCheckTypedEvent(b, ClientMessage, &event) && event.xclient.display == b);
    CHECK(XSendEvent(a, w, False, ButtonPressMask, &event));
    CHECK(XCheckTypedEvent(b, ClientMessage, &event) && event.xclient.display == b);
    XPutBackEvent(observer, &event);
    CHECK(XPending(a) == 1 && XPending(b) == 0 && XPending(observer) == 1);
    XContext key = XUniqueContext();
    XPointer found = NULL;
    XSaveContext(a, w, key, "a");
    XSaveContext(b, w, key, "b");
    CHECK(XFindContext(a, w, key, &found) == Success && *found == 'a');
    XCloseDisplay(a);
    Display *reopened = XOpenDisplay(NULL);
    CHECK(reopened && reopened != b && reopened != observer && XQLength(reopened) == 0);
    CHECK(XFindContext(reopened, w, key, &found) == XCNOENT);
    CHECK(XGetWindowAttributes(reopened, root, &attrs) && attrs.your_event_mask == 0);
    XCloseDisplay(reopened);
    CHECK(XGetWindowAttributes(b, w, &attrs) && attrs.your_event_mask == ButtonPressMask);
    CHECK(!XGetWindowAttributes(b, ownedByA, &attrs) && errorCode == BadWindow);
    CHECK(XFindContext(b, w, key, &found) == Success && *found == 'b');
    XDeleteProperty(b, root, property);
    CHECK(XCheckWindowEvent(b, root, PropertyChangeMask, &event) && event.xproperty.display == b);
    CHECK(XGetSelectionOwner(observer, XA_PRIMARY) == None);
    CHECK(XCheckTypedEvent(observer, SelectionNotify, &event) && event.xselection.property == None);
    CHECK(XPending(observer) == 1);
    XSetCloseDownMode(b, RetainTemporary);
    Pixmap retained = XCreatePixmap(b, root, 2, 2, 1);
    XCloseDisplay(b);
    CHECK(XGetGeometry(observer, retained, &geometryRoot, &x, &y,
            &width, &height, &border, &depth) && depth == 1);
    CHECK(XGetWindowAttributes(observer, w, &attrs) && attrs.all_event_masks == 0);
    XKillClient(observer, AllTemporary);
    CHECK(!XGetWindowAttributes(observer, w, &attrs) && errorCode == BadWindow);
    /* A server-side kill can retain submitted resources only. */
    Display *victim = XOpenDisplay(NULL);
    CHECK(victim);
    XSetCloseDownMode(victim, RetainTemporary);
    Window anchor = XCreateSimpleWindow(victim, root, 0, 0, 1, 1, 0, 0, 0);
    XSync(victim, False);
    Pixmap unsent = XCreatePixmap(victim, root, 2, 2, 1);
    XKillClient(observer, anchor);
    CHECK(XGetWindowAttributes(observer, anchor, &attrs));
    CHECK(!XGetGeometry(observer, unsent, &geometryRoot, &x, &y,
            &width, &height, &border, &depth) && errorCode == BadDrawable);
    XKillClient(observer, AllTemporary);
    XCloseDisplay(observer);
    appDisplay = XOpenDisplay(NULL);
    XSetErrorHandler(previous);
    return 0;
}

static Display *waitingDisplay;

EMSCRIPTEN_KEEPALIVE int
X11WasmTestReadSecondConnection(int closeWhileWaiting)
{
    waitingDisplay = XOpenDisplay(NULL);
    XEvent event;
    Window root = DefaultRootWindow(waitingDisplay);
    int status = XWindowEvent(waitingDisplay, root, ExposureMask, &event);
    if (closeWhileWaiting) return status == BadImplementation && !waitingDisplay;
    int ok = status == Success && event.xany.display == waitingDisplay
            && event.xexpose.count == 2 && XPending(appDisplay) == 1;
    XCloseDisplay(waitingDisplay);
    waitingDisplay = NULL;
    return ok;
}

EMSCRIPTEN_KEEPALIVE void
X11WasmTestWakeConnection(int second)
{
    if (second == 2) {
        XCloseDisplay(waitingDisplay);
        waitingDisplay = NULL;
        return;
    }
    Display *d = second ? waitingDisplay : appDisplay;
    XEvent event = {0};
    event.xexpose.type = Expose;
    event.xexpose.window = DefaultRootWindow(d);
    event.xexpose.count = second ? 2 : 1;
    XPutBackEvent(d, &event);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestClientGContext(void)
{
    Display *d = appDisplay;
    Window root = DefaultRootWindow(d);
    Pixmap pixmap = XCreatePixmap(d, root, 2, 2, DefaultDepth(d, DefaultScreen(d)));
    GC a = XCreateGC(d, root, 0, NULL), b = XCreateGC(d, root, 0, NULL);
    GContext aid = XGContextFromGC(a), bid = XGContextFromGC(b);
    XSetForeground(d, a, 0);
    XFillRectangle(d, pixmap, a, 0, 0, 2, 2);
    /* A's submitted XID names the server's B even after B's client handle
     * acquires a different XID. Changing either handle leaves the namespace live. */
    XTestSetGContextOfGC(a, bid);
    XTestSetGContextOfGC(b, 0xffffffffUL);
    XSetForeground(d, a, 0xffffffUL);
    XDrawPoint(d, pixmap, a, 0, 0);
    XDrawPoint(d, pixmap, b, 1, 0);
    XImage *image = XGetImage(d, pixmap, 0, 0, 2, 2, AllPlanes, ZPixmap);
    int ok = image && XGetPixel(image, 0, 0) == 0xffffffUL
            && XGetPixel(image, 1, 0) == 0 && XGContextFromGC(a) == bid;
    if (image) XDestroyImage(image);
    XTestSetGContextOfGC(a, aid);
    XTestSetGContextOfGC(b, bid);
    XFreeGC(d, a);
    XFreeGC(d, b);
    XFreePixmap(d, pixmap);
    return ok;
}

static void
SetStatus(
    const char *text)
{
    EM_ASM({
	const status = document.getElementById("x11-wasm-status");
	if (status) {
	    status.textContent = UTF8ToString($0);
	}
    }, text);
}

static void
SetResult(
    int code,
    const char *text)
{
    EM_ASM({
	const result = document.getElementById("x11-wasm-result");
	if (result) {
	    result.dataset.code = String($0);
	    result.textContent = UTF8ToString($1);
	}
    }, code, text);
}

int
main(
    void)
{
    Display *display = appDisplay = XOpenDisplay(NULL);

    if (display == NULL) {
	SetStatus("failed");
	SetResult(1, "XOpenDisplay failed");
	return 1;
    }

    XSelectInput(display, DefaultRootWindow(display), StructureNotifyMask | ExposureMask
            | KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask
            | PointerMotionMask);
    SetResult(0, ServerVendor(display));
    SetStatus("running");
    return 0;
}

/* Browser-facing SHAPE scene. Pixel, pointer and event checks use public Xlib
 * calls so the test can compare the actual DOM composition independently. */
static Window shapeParent, shapeChild, shapeGrandchild;
static GC shapeGc;

EMSCRIPTEN_KEEPALIVE Window
X11WasmTestShapeScene(void)
{
    Display *d = appDisplay;
    Window root = DefaultRootWindow(d);
    XSetWindowAttributes attrs = {.override_redirect = True, .background_pixel = 0x009900};
    shapeParent = XCreateWindow(d, root, 60, 50, 48, 36, 0, CopyFromParent, InputOutput,
            CopyFromParent, CWOverrideRedirect | CWBackPixel, &attrs);
    shapeChild = XCreateSimpleWindow(d, shapeParent, 3, 2, 28, 24, 0, 0xff00ff, 0x112233);
    shapeGrandchild = XCreateSimpleWindow(d, shapeChild, 0, 2, 4, 10, 0, 0, 0xeeaa00);
    XMapWindow(d, shapeParent);
    XMapWindow(d, shapeChild);
    XMapWindow(d, shapeGrandchild);
    shapeGc = XCreateGC(d, shapeParent, 0, NULL);
    XRectangle bounds[] = {{0,0,6,24},{12,0,20,24}};
    XRectangle clip = {0,6,32,14}, input = {0,0,16,24};
    XShapeCombineRectangles(d, shapeChild, ShapeBounding, 0, 0, bounds, 2, ShapeSet, Unsorted);
    XShapeCombineRectangles(d, shapeChild, ShapeClip, 0, 0, &clip, 1, ShapeSet, Unsorted);
    XShapeCombineRectangles(d, shapeChild, ShapeInput, 0, 0, &input, 1, ShapeSet, Unsorted);
    XSetForeground(d, shapeGc, 0x009900);
    XFillRectangle(d, shapeParent, shapeGc, 0, 0, 48, 36);
    XSetForeground(d, shapeGc, 0x2266ff);
    XFillRectangle(d, shapeChild, shapeGc, 0, 0, 28, 24);
    XSetForeground(d, shapeGc, 0xeeaa00);
    XFillRectangle(d, shapeGrandchild, shapeGc, 0, 0, 4, 10);
    XSetSubwindowMode(d, shapeGc, IncludeInferiors);
    XSetForeground(d, shapeGc, 0xffff00);
    XFillRectangle(d, shapeParent, shapeGc, 2, 16, 40, 2);
    XSync(d, False);
    return shapeParent;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestShapePixel(int x, int y)
{
    XImage *image = XGetImage(appDisplay, shapeParent, x, y, 1, 1, AllPlanes, ZPixmap);
    int pixel = image ? (int)XGetPixel(image, 0, 0) : -1;
    if (image) XDestroyImage(image);
    return pixel;
}

EMSCRIPTEN_KEEPALIVE Window
X11WasmTestShapeHit(int x, int y)
{
    int dx, dy;
    Window child;
    Window w = shapeParent;
    while (XTranslateCoordinates(appDisplay, shapeParent, w, x, y, &dx, &dy, &child) && child)
        w = child;
    return w;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestShapeExposes(void)
{
    Display *d = appDisplay;
    XRectangle right = {12,0,20,24}, left = {0,0,6,24};
    XSelectInput(d, shapeParent, ExposureMask);
    XSelectInput(d, shapeChild, ExposureMask);
    XSync(d, True);
    XShapeCombineRectangles(d, shapeChild, ShapeBounding, 0, 0, &right, 1, ShapeSet, Unsorted);
    XEvent e;
    if (!XCheckWindowEvent(d, shapeParent, ExposureMask, &e) ||
            e.xexpose.x != 3 || e.xexpose.y != 2 || e.xexpose.width != 6 ||
            e.xexpose.height != 24 || e.xexpose.count != 0 ||
            XCheckWindowEvent(d, shapeChild, ExposureMask, &e)) return 0;
    XShapeCombineRectangles(d, shapeChild, ShapeBounding, 0, 0, &left, 1, ShapeUnion, Unsorted);
    Region actual = XCreateRegion(), expected = XCreateRegion(), obscured = XCreateRegion();
    XRectangle reclaimed = {0,6,6,14}, grandchild = {0,2,4,10};
    XUnionRectWithRegion(&reclaimed, expected, expected);
    XUnionRectWithRegion(&grandchild, obscured, obscured);
    XSubtractRegion(expected, obscured, expected);
    int remaining = -1, ordered = True;
    while (XCheckWindowEvent(d, shapeChild, ExposureMask, &e)) {
        if (remaining >= 0 && e.xexpose.count != remaining - 1) ordered = False;
        remaining = e.xexpose.count;
        XRectangle r = {e.xexpose.x, e.xexpose.y, e.xexpose.width, e.xexpose.height};
        XUnionRectWithRegion(&r, actual, actual);
    }
    int ok = remaining == 0 && ordered && XEqualRegion(actual, expected)
            && !XCheckWindowEvent(d, shapeParent, ExposureMask, &e);
    XDestroyRegion(actual);
    XDestroyRegion(expected);
    XDestroyRegion(obscured);
    return ok;
}

EMSCRIPTEN_KEEPALIVE void
X11WasmTestShapeResize(int removeClip)
{
    Display *d = appDisplay;
    if (removeClip) {
        XShapeCombineMask(d, shapeChild, ShapeClip, 0, 0, None, ShapeSet);
        XShapeCombineRectangles(d, shapeChild, ShapeInput, 0, 0, NULL, 0, ShapeSet, Unsorted);
    } else {
        XResizeWindow(d, shapeChild, 34, 24);
    }
    XSetSubwindowMode(d, shapeGc, ClipByChildren);
    XSetForeground(d, shapeGc, 0x2266ff);
    XFillRectangle(d, shapeChild, shapeGc, 0, 0, 34, 24);
    XSync(d, False);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestShapeCopy(void)
{
    Display *d = appDisplay;
    Pixmap pixmap = XCreatePixmap(d, shapeParent, 28, 24, DefaultDepth(d, DefaultScreen(d)));
    GC gc = XCreateGC(d, pixmap, 0, NULL);
    XSetForeground(d, gc, 0x993311);
    XFillRectangle(d, pixmap, gc, 0, 0, 28, 24);
    XSetSubwindowMode(d, gc, IncludeInferiors);
    XSetGraphicsExposures(d, gc, True);
    XSync(d, True);
    XCopyArea(d, shapeChild, pixmap, gc, 0, 0, 28, 24, 0, 0);
    XImage *image = XGetImage(d, pixmap, 0, 0, 28, 24, AllPlanes, ZPixmap);
    Region actual = XCreateRegion(), expected = XCreateRegion();
    XRectangle full = {0,0,28,24}, pieces[] = {{0,6,6,14},{12,6,16,14}};
    Region available = XCreateRegion();
    XUnionRectWithRegion(&full, expected, expected);
    for (int i = 0; i < 2; ++i) XUnionRectWithRegion(&pieces[i], available, available);
    XSubtractRegion(expected, available, expected);
    XEvent e;
    while (XCheckTypedEvent(d, GraphicsExpose, &e)) {
        XRectangle r = {e.xgraphicsexpose.x,e.xgraphicsexpose.y,
                e.xgraphicsexpose.width,e.xgraphicsexpose.height};
        XUnionRectWithRegion(&r, actual, actual);
    }
    int ok = image && XGetPixel(image,1,1) == 0x993311 && XGetPixel(image,8,8) == 0x993311 &&
            XGetPixel(image,1,8) == 0xeeaa00 && XGetPixel(image,15,8) == 0x2266ff &&
            XEqualRegion(expected, actual);
    if (image) XDestroyImage(image);
    XDestroyRegion(expected); XDestroyRegion(available); XDestroyRegion(actual);
    XFreeGC(d, gc);
    XFreePixmap(d, pixmap);
    return ok;
}
