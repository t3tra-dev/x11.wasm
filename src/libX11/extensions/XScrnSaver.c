#include "browser/EventInt.h"
#include "browser/ScreenSaverHooks.h"

static int
BrowserScreenSaverEventMaskIsValid(
    unsigned long eventMask)
{
    const unsigned long allowedMask = ScreenSaverNotifyMask
	    | ScreenSaverCycleMask;

    return (eventMask & ~allowedMask) == 0UL;
}

Bool
XScreenSaverQueryExtension(
    Display *display,
    int *eventBaseReturn,
    int *errorBaseReturn)
{
    return XQueryExtension(display, ScreenSaverName, NULL, eventBaseReturn,
	    errorBaseReturn);
}

Status
XScreenSaverQueryVersion(
    Display *display,
    int *majorVersionReturn,
    int *minorVersionReturn)
{
    BrowserFlushPixmapRequests(display);
    if (!BrowserExtensionEnabled(X11_WASM_SCREENSAVER_MAJOR_OPCODE)) return False;
    if (majorVersionReturn != NULL) {
	*majorVersionReturn = ScreenSaverMajorVersion;
    }
    if (minorVersionReturn != NULL) {
	*minorVersionReturn = ScreenSaverMinorVersion;
    }
    return True;
}

XScreenSaverInfo *
XScreenSaverAllocInfo(void)
{
    XScreenSaverInfo *infoPtr;

    infoPtr = (XScreenSaverInfo *)ckalloc(sizeof(XScreenSaverInfo));
    memset(infoPtr, 0, sizeof(XScreenSaverInfo));
    return infoPtr;
}

Status
XScreenSaverQueryInfo(
    Display *display,
    Drawable drawable,
    XScreenSaverInfo *infoPtr)
{
    X11WasmResource *resourcePtr;
    unsigned long idle;
    unsigned long elapsed;
    unsigned long timeout;

    if (!BrowserExtensionEnabled(X11_WASM_SCREENSAVER_MAJOR_OPCODE) || infoPtr == NULL) {
	return False;
    }
    resourcePtr = BrowserDrawableResourceOrError(&display, drawable,
	    X11_WASM_XREQ_GET_SCREEN_SAVER);
    if (resourcePtr == NULL) {
	return False;
    }
    idle = BrowserScreenSaverIdle();
    timeout = (unsigned long)x11wasm_browserDisplay.screenSaverTimeout * 1000UL;
    memset(infoPtr, 0, sizeof(*infoPtr));
    infoPtr->window = (Window)resourcePtr->id;
    infoPtr->kind = ScreenSaverInternal;
    if (x11wasm_browserDisplay.screenSaverActive) {
	infoPtr->state = ScreenSaverOn;
	infoPtr->til_or_since = (idle >= x11wasm_browserDisplay.screenSaverActivatedIdle)
		? (idle - x11wasm_browserDisplay.screenSaverActivatedIdle) : 0UL;
    } else if (x11wasm_browserDisplay.screenSaverTimeout == 0) {
	infoPtr->state = ScreenSaverDisabled;
	infoPtr->til_or_since = 0UL;
    } else {
	infoPtr->state = ScreenSaverOff;
	elapsed = (idle >= x11wasm_browserDisplay.screenSaverTimerResetIdle)
		? (idle - x11wasm_browserDisplay.screenSaverTimerResetIdle) : 0UL;
	infoPtr->til_or_since = (timeout > elapsed) ? (timeout - elapsed) : 0UL;
    }
    infoPtr->idle = idle;
    BrowserClient *client = BrowserClientForDisplay(display);
    infoPtr->eventMask = client ? client->screenSaverMask : 0;
    return True;
}

void
XScreenSaverSelectInput(
    Display *display,
    Drawable drawable,
    unsigned long eventMask)
{
    BrowserFlushPixmapRequests(display);
    X11WasmResource *resourcePtr;

    if (!BrowserExtensionEnabled(X11_WASM_SCREENSAVER_MAJOR_OPCODE)) return;
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    resourcePtr = BrowserFindServerResource(drawable);
    if ((resourcePtr == NULL)
	    || ((resourcePtr->type != X11_WASM_RESOURCE_WINDOW)
		    && (resourcePtr->type != X11_WASM_RESOURCE_PIXMAP))
	    || ((resourcePtr->type == X11_WASM_RESOURCE_WINDOW)
		    && (resourcePtr->c_class == InputOnly))) {
	(void)BrowserReportXError(display, BadDrawable, (XID)drawable,
		X11_WASM_SCREENSAVER_MAJOR_OPCODE,
		X11_WASM_SCREENSAVER_SELECT_INPUT_MINOR_OPCODE);
	return;
    }
    if (!BrowserScreenSaverEventMaskIsValid(eventMask)) {
	(void)BrowserReportXError(display, BadValue, (XID)eventMask,
		X11_WASM_SCREENSAVER_MAJOR_OPCODE,
		X11_WASM_SCREENSAVER_SELECT_INPUT_MINOR_OPCODE);
	return;
    }
    BrowserClient *client = BrowserClientForDisplay(display);
    if (client) client->screenSaverMask = eventMask;
}

void
XScreenSaverSuspend(
    Display *display,
    Bool suspend)
{
    BrowserFlushPixmapRequests(display);
    if (!BrowserExtensionEnabled(X11_WASM_SCREENSAVER_MAJOR_OPCODE)) return;
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    BrowserInitDisplay();
    BrowserClient *client = BrowserClientForDisplay(display);
    if (client) {
	if (suspend) {
	    if (x11wasm_browserDisplay.screenSaverSuspendCount < INT_MAX) {
		x11wasm_browserDisplay.screenSaverSuspendCount++;
                client->saverSuspensions++;
	    }
	    if (x11wasm_browserDisplay.screenSaverSuspendCount == 1) {
		(void)X11WasmJsSetScreenSaverSuspended(True);
	    }
	} else if (client->saverSuspensions > 0) {
	    client->saverSuspensions--;
            x11wasm_browserDisplay.screenSaverSuspendCount--;
	    if (x11wasm_browserDisplay.screenSaverSuspendCount == 0) {
		if (!x11wasm_browserDisplay.screenSaverActive) {
		    x11wasm_browserDisplay.screenSaverTimerResetIdle =
			    BrowserScreenSaverIdle();
		}
		(void)X11WasmJsSetScreenSaverSuspended(False);
	    }
	}
    }
    (void)XNoOp(display);
}

static Window
BrowserScreenSaverRootWindow(
    Display **displayPtr,
    int screen)
{
    Display *display = *displayPtr;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
	*displayPtr = display;
    }
    BrowserInitDisplay();
    if ((screen < 0) || (screen >= ScreenCount(display))) {
	return None;
    }
    return RootWindow(display, screen);
}

Status
XScreenSaverRegister(
    Display *display,
    int screen,
    XID xid,
    Atom type)
{
    Window root;
    Atom property;
    uint32_t value = (uint32_t)xid;

    root = BrowserScreenSaverRootWindow(&display, screen);
    if (root == None) {
	return False;
    }
    property = XInternAtom(display, ScreenSaverPropertyName, False);
    if (property == None) {
	return False;
    }
    return XChangeProperty(display, root, property, type, 32,
	    PropModeReplace, (const unsigned char *)&value, 1) == Success;
}

Status
XScreenSaverUnregister(
    Display *display,
    int screen)
{
    Window root;
    Atom property;

    root = BrowserScreenSaverRootWindow(&display, screen);
    if (root == None) {
	return False;
    }
    property = XInternAtom(display, ScreenSaverPropertyName, False);
    if (property == None) {
	return False;
    }
    return XDeleteProperty(display, root, property) == Success;
}

Status
XScreenSaverGetRegistered(
    Display *display,
    int screen,
    XID *xidPtr,
    Atom *typePtr)
{
    Window root;
    Atom property;
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = NULL;
    int status;
    uint32_t value;

    root = BrowserScreenSaverRootWindow(&display, screen);
    if (root == None) {
	return False;
    }
    property = XInternAtom(display, ScreenSaverPropertyName, False);
    if (property == None) {
	return False;
    }
    status = XGetWindowProperty(display, root, property, 0, 1, False,
	    AnyPropertyType, &actualType, &actualFormat, &nitems,
	    &bytesAfter, &data);
    if ((status != Success) || (actualFormat != 32) || (nitems != 1)
	    || (bytesAfter != 0) || (data == NULL)) {
	if (data != NULL) {
	    XFree(data);
	}
	return False;
    }
    memcpy(&value, data, sizeof(value));
    XFree(data);
    if (xidPtr != NULL) {
	*xidPtr = (XID)value;
    }
    if (typePtr != NULL) {
	*typePtr = actualType;
    }
    return True;
}

static void
Notify(
    int state,
    int forced)
{
    XEvent event;
    XScreenSaverNotifyEvent *notifyPtr;

    BrowserSetCommonEventFields(&event,
	    X11_WASM_SCREENSAVER_EVENT_BASE + ScreenSaverNotify,
	    x11wasm_browserDisplay.rootWindow, CurrentTime);
    notifyPtr = (XScreenSaverNotifyEvent *)&event;
    notifyPtr->root = x11wasm_browserDisplay.rootWindow;
    notifyPtr->state = state;
    notifyPtr->kind = ScreenSaverInternal;
    notifyPtr->forced = forced ? True : False;
    notifyPtr->time = x11wasm_eventTime;
    for (BrowserClient *c = &x11wasm_primaryClient; c; c = c->next) {
        if (c->screenSaverMask & ScreenSaverNotifyMask)
            (void)BrowserEnqueue(c, &event, 0, 0);
    }
}

static void CloseClient(BrowserClient *client)
{
    client->screenSaverMask = 0;
    if (client->saverSuspensions) {
        x11wasm_browserDisplay.screenSaverSuspendCount -= client->saverSuspensions - 1;
        client->saverSuspensions = 1;
        XScreenSaverSuspend(client->display, False);
    }
}

int X11WasmInstallScreenSaver(void)
{
    static const BrowserScreenSaverHooks hooks = {Notify, CloseClient};
    static const X11WasmExtensionInfo info = {
        ScreenSaverName, X11_WASM_SCREENSAVER_MAJOR_OPCODE, X11_WASM_SCREENSAVER_EVENT_BASE, 0
    };
    return X11WasmRegisterExtension(&info, NULL, &hooks);
}
