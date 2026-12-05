#include <X11/Xlib.h>
#include <X11/XlibWasm.h>
#include <X11/extensions/XInput.h>
#include <X11/extensions/XIproto.h>
#include <emscripten.h>

typedef struct {
    Display *display;
    int calls;
    unsigned long last;
} Observer;

static Observer clients[2];
static XErrorEvent lastError;
static int errors;
static XDevice *nestedQuery, *afterQuery;
static int insideAfter;

static int
After(Display *d)
{
    Observer *c = d == clients[0].display ? &clients[0] : &clients[1];
    c->calls++;
    c->last = LastKnownRequestProcessed(d);
    if (afterQuery && !insideAfter) {
        Window focus;
        int revert;
        Time time;
        insideAfter = 1;
        XGetDeviceFocus(d, afterQuery, &focus, &revert, &time);
        insideAfter = 0;
    }
    return 37; /* The callback result is not the status of an XI request. */
}

static int
OnError(Display *d, XErrorEvent *e)
{
    lastError = *e;
    errors++;
    if (nestedQuery) {
        Window focus;
        int revert;
        Time time;
        XGetDeviceFocus(d, nestedQuery, &focus, &revert, &time);
    }
    return 0;
}

#define CHECK(value) do { if (!(value)) { failed = __LINE__; goto done; } } while (0)
#define REQUEST(index, expression) do { \
    Observer *c = &clients[index], *other = &clients[1 - (index)]; \
    int calls = c->calls, unrelated = other->calls; \
    unsigned long serial = NextRequest(c->display), otherSerial = NextRequest(other->display); \
    expression; \
    CHECK(c->calls == calls + 1 && c->last == serial && NextRequest(c->display) == serial + 1); \
    CHECK(other->calls == unrelated && NextRequest(other->display) == otherSerial); \
} while (0)

EMSCRIPTEN_KEEPALIVE int
X11WasmTestXIRequestAccounting(void)
{
    Display *a = XOpenDisplay(NULL), *b = XOpenDisplay(NULL);
    XDevice *p = NULL, *q = NULL;
    int count, failed = 0, badDevice;
    XDeviceInfo *list;
    XID pointer = 0;
    XErrorHandler previous = XSetErrorHandler(OnError);
    XExtensionVersion *version;
    XDeviceState *state;
    XFeedbackState *feedback;
    XDevice invalid = {.device_id = 255};
    Window focus;
    int revert;
    Time time;

    CHECK(a && b && a != b);
    clients[0] = (Observer){.display = a};
    clients[1] = (Observer){.display = b};
    errors = 0;
    XSetAfterFunction(a, After);
    XSetAfterFunction(b, After);
    REQUEST(0, version = XGetExtensionVersion(a, INAME));
    CHECK(version != NULL);
    XFree(version);
    REQUEST(1, list = XListInputDevices(b, &count));
    CHECK(list);
    for (int i = 0; i < count; i++) {
        if (list[i].use != IsXExtensionDevice) continue;
        XAnyClassPtr c = list[i].inputclassinfo;
        for (int j = 0; j < list[i].num_classes; j++) {
            if (c->class == ButtonClass) pointer = list[i].id;
            c = (XAnyClassPtr)((char *)c + c->length);
        }
    }
    XFreeDeviceList(list);
    CHECK(pointer);
    REQUEST(0, p = XOpenDevice(a, pointer));
    REQUEST(1, q = XOpenDevice(b, pointer));
    CHECK(p && q);
    REQUEST(0, state = XQueryDeviceState(a, p));
    CHECK(state);
    XFreeDeviceState(state);
    REQUEST(1, feedback = XGetFeedbackControl(b, q, &count));
    CHECK(feedback && count);
    XFreeFeedbackList(feedback);
    REQUEST(0, XSetDeviceMode(a, p, Relative));
    REQUEST(1, XSetDeviceMode(b, q, Absolute));
    REQUEST(0, XGetDeviceFocus(a, p, &focus, &revert, &time));
    REQUEST(1, CHECK(XSelectExtensionEvent(b, DefaultRootWindow(b), NULL, 0) == Success));
    REQUEST(0, CHECK(XGrabDevice(a, p, DefaultRootWindow(a), False, 0, NULL,
            GrabModeAsync, GrabModeAsync, CurrentTime) == GrabSuccess));
    REQUEST(1, CHECK(XGrabDevice(b, q, DefaultRootWindow(b), False, 0, NULL,
            GrabModeAsync, GrabModeAsync, CurrentTime) == AlreadyGrabbed));
    REQUEST(0, XUngrabDevice(a, p, CurrentTime));

    XEventClass buttonClass;
    int buttonType;
    DeviceButtonPress(p, buttonType, buttonClass);
    REQUEST(0, XSelectExtensionEvent(a, DefaultRootWindow(a), &buttonClass, 1));
    REQUEST(1, XSelectExtensionEvent(b, DefaultRootWindow(b), &buttonClass, 1));
    XEvent button = {.type = buttonType}, received;
    unsigned long senderSerial = NextRequest(a), receiverSerial = LastKnownRequestProcessed(b);
    REQUEST(0, CHECK(XSendExtensionEvent(a, p, DefaultRootWindow(a), False,
            1, &buttonClass, &button)));
    CHECK(XCheckTypedEvent(a, buttonType, &received) && received.xany.serial == senderSerial);
    CHECK(XCheckTypedEvent(b, buttonType, &received) && received.xany.serial == receiverSerial);

    unsigned long serial = NextRequest(b);
    int callbacks = clients[1].calls;
    BadDevice(b, badDevice);
    XEvent notXi = {.type = Expose};
    CHECK(!XSendExtensionEvent(b, q, DefaultRootWindow(b), False, 0, NULL, &notXi));
    CHECK(NextRequest(b) == serial && clients[1].calls == callbacks);
    REQUEST(1, XGetDeviceFocus(b, &invalid, &focus, &revert, &time));
    CHECK(errors == 1 && lastError.display == b && lastError.serial == serial &&
            lastError.minor_code == X_GetDeviceFocus && lastError.error_code == badDevice);

    /* The error handler issues a second valid request on the same Display. */
    serial = NextRequest(a);
    int calls = clients[0].calls;
    nestedQuery = p;
    XQueryDeviceState(a, &invalid);
    nestedQuery = NULL;
    CHECK(errors == 2 && lastError.serial == serial && lastError.display == a);
    CHECK(NextRequest(a) == serial + 2 && clients[0].calls == calls + 2);

    /* A request from the after-function is counted without calling the
     * same after-function recursively. */
    serial = NextRequest(b);
    calls = clients[1].calls;
    afterQuery = q;
    XGetDeviceFocus(b, q, &focus, &revert, &time);
    afterQuery = NULL;
    CHECK(NextRequest(b) == serial + 2 && clients[1].calls == calls + 1);
    REQUEST(1, XCloseDevice(b, q); q = NULL);
    REQUEST(0, XCloseDevice(a, p); p = NULL);
done:
    afterQuery = nestedQuery = NULL;
    if (a) XSetAfterFunction(a, NULL);
    if (b) XSetAfterFunction(b, NULL);
    if (p) XCloseDevice(a, p);
    if (q) XCloseDevice(b, q);
    XSetErrorHandler(previous);
    if (b) XCloseDisplay(b);
    if (a) XCloseDisplay(a);
    return failed;
}

