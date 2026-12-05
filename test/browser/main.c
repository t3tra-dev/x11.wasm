#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/XlibWasm.h>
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

/* Return the failing assertion's line number to the browser harness. */
#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (0)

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
    XCloseDisplay(b);
    CHECK(XGetWindowAttributes(observer, w, &attrs) && attrs.all_event_masks == 0);
    XKillClient(observer, AllTemporary);
    CHECK(!XGetWindowAttributes(observer, w, &attrs) && errorCode == BadWindow);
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
