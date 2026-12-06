#include "XlibInt.h"
#include "callbacks.h"
#include "wm-properties.h"

static int
BrowserTestWindowPropertyIsMissing(
    Display *display,
    Window window,
    Atom property)
{
    Atom actualType = None;
    int actualFormat = -1;
    unsigned long nitems = 1;
    unsigned long bytesAfter = 1;
    unsigned char *data = NULL;
    int status;

    status = XGetWindowProperty(display, window, property, 0, 0, False,
	    AnyPropertyType, &actualType, &actualFormat, &nitems,
	    &bytesAfter, &data);
    if (data != NULL) {
	XFree(data);
    }
    return (status == Success) && (actualType == None)
	    && (actualFormat == 0) && (nitems == 0)
	    && (bytesAfter == 0);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestGetWindowEwmhPropertiesDeletes(unsigned int window)
{
    static const unsigned int iconData[] = {
	2, 2,
	0xffff0000U, 0xff00ff00U,
	0xff0000ffU, 0xffffffffU
    };
    Display *display;
    Window xid = (Window)window;
    Atom windowTypeAtom;
    Atom windowTypes[2];
    Atom netWmStateAtom;
    Atom states[4];
    Atom opacityAtom;
    Atom iconAtom;
    unsigned int opacity = 0x80000000U;
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *typeData = NULL;
    unsigned char *stateData = NULL;
    unsigned char *opacityData = NULL;
    unsigned char *iconPropertyData = NULL;
    int result = 0;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    if (BrowserWindowResource(xid) == NULL) {
	return 0;
    }

    windowTypeAtom = XInternAtom(display, "_NET_WM_WINDOW_TYPE", False);
    windowTypes[0] = XInternAtom(display, "_NET_WM_WINDOW_TYPE_DIALOG",
	    False);
    windowTypes[1] = XInternAtom(display, "_NET_WM_WINDOW_TYPE_UTILITY",
	    False);
    netWmStateAtom = BrowserNetWmStateAtom();
    states[0] = XInternAtom(display, "_NET_WM_STATE_ABOVE", False);
    states[1] = XInternAtom(display, "_NET_WM_STATE_MAXIMIZED_VERT", False);
    states[2] = XInternAtom(display, "_NET_WM_STATE_MAXIMIZED_HORZ", False);
    states[3] = XInternAtom(display, "_NET_WM_STATE_FULLSCREEN", False);
    opacityAtom = XInternAtom(display, "_NET_WM_WINDOW_OPACITY", False);
    iconAtom = XInternAtom(display, "_NET_WM_ICON", False);
    if ((windowTypeAtom == None) || (windowTypes[0] == None)
	    || (windowTypes[1] == None) || (netWmStateAtom == None)
	    || (states[0] == None) || (states[1] == None)
	    || (states[2] == None) || (states[3] == None)
	    || (opacityAtom == None) || (iconAtom == None)) {
	goto cleanup;
    }

    if ((XChangeProperty(display, xid, windowTypeAtom, XA_ATOM, 32,
		    PropModeReplace, (const unsigned char *)windowTypes,
		    2) != Success)
	    || (XChangeProperty(display, xid, netWmStateAtom, XA_ATOM, 32,
		    PropModeReplace, (const unsigned char *)states,
		    4) != Success)
	    || (XChangeProperty(display, xid, opacityAtom, XA_CARDINAL, 32,
		    PropModeReplace, (const unsigned char *)&opacity,
		    1) != Success)
	    || (XChangeProperty(display, xid, iconAtom, XA_CARDINAL, 32,
		    PropModeReplace, (const unsigned char *)iconData,
		    (int)(sizeof(iconData) / sizeof(iconData[0])))
		    != Success)) {
	goto cleanup;
    }

    if ((XGetWindowProperty(display, xid, windowTypeAtom, 0,
		    (long)(LONG_MAX / 4L), True, XA_ATOM, &actualType,
		    &actualFormat, &nitems, &bytesAfter,
		    &typeData) != Success)
	    || (actualType != XA_ATOM)
	    || (actualFormat != 32)
	    || (nitems != 2)
	    || (bytesAfter != 0)
	    || (typeData == NULL)
	    || (BrowserPropertyAtomAt(typeData, 0) != windowTypes[0])
	    || (BrowserPropertyAtomAt(typeData, 1) != windowTypes[1])) {
	goto cleanup;
    }

    actualType = None;
    actualFormat = 0;
    nitems = 0;
    bytesAfter = 0;
    if ((XGetWindowProperty(display, xid, netWmStateAtom, 0,
		    (long)(LONG_MAX / 4L), True, XA_ATOM, &actualType,
		    &actualFormat, &nitems, &bytesAfter,
		    &stateData) != Success)
	    || (actualType != XA_ATOM)
	    || (actualFormat != 32)
	    || (nitems != 4)
	    || (bytesAfter != 0)
	    || (stateData == NULL)
	    || (BrowserPropertyAtomAt(stateData, 0) != states[0])
	    || (BrowserPropertyAtomAt(stateData, 1) != states[1])
	    || (BrowserPropertyAtomAt(stateData, 2) != states[2])
	    || (BrowserPropertyAtomAt(stateData, 3) != states[3])) {
	goto cleanup;
    }

    actualType = None;
    actualFormat = 0;
    nitems = 0;
    bytesAfter = 0;
    if ((XGetWindowProperty(display, xid, opacityAtom, 0, 1, True,
		    XA_CARDINAL, &actualType, &actualFormat, &nitems,
		    &bytesAfter, &opacityData) != Success)
	    || (actualType != XA_CARDINAL)
	    || (actualFormat != 32)
	    || (nitems != 1)
	    || (bytesAfter != 0)
	    || (opacityData == NULL)
	    || (BrowserPropertyAtomAt(opacityData, 0) != (Atom)opacity)) {
	goto cleanup;
    }

    actualType = None;
    actualFormat = 0;
    nitems = 0;
    bytesAfter = 0;
    if ((XGetWindowProperty(display, xid, iconAtom, 0,
		    (long)(LONG_MAX / 4L), True, XA_CARDINAL, &actualType,
		    &actualFormat, &nitems, &bytesAfter,
		    &iconPropertyData) != Success)
	    || (actualType != XA_CARDINAL)
	    || (actualFormat != 32)
	    || (nitems != (sizeof(iconData) / sizeof(iconData[0])))
	    || (bytesAfter != 0)
	    || (iconPropertyData == NULL)
	    || (memcmp(iconPropertyData, iconData, sizeof(iconData)) != 0)) {
	goto cleanup;
    }

    if (!BrowserTestWindowPropertyIsMissing(display, xid, windowTypeAtom)
	    || !BrowserTestWindowPropertyIsMissing(display, xid,
		    netWmStateAtom)
	    || !BrowserTestWindowPropertyIsMissing(display, xid,
		    opacityAtom)
	    || !BrowserTestWindowPropertyIsMissing(display, xid, iconAtom)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    if (typeData != NULL) {
	XFree(typeData);
    }
    if (stateData != NULL) {
	XFree(stateData);
    }
    if (opacityData != NULL) {
	XFree(opacityData);
    }
    if (iconPropertyData != NULL) {
	XFree(iconPropertyData);
    }
    return result;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSetWindowNetWmNameProperties(unsigned int window, int mode)
{
    static const char netTitle[] = "Net " "\xe2\x98\x83" " Title";
    static const char netIconName[] = "Net " "\xc3\xa9" " Icon";
    static const char invalidTitle[] = "Invalid Net Title";
    static const char invalidIconName[] = "Invalid Net Icon";
    Atom netWmNameAtom;
    Atom netWmIconNameAtom;
    Atom utf8StringAtom;
    Window xid = (Window)window;

    BrowserInitDisplay();
    if (BrowserWindowResource(xid) == NULL) {
	return 0;
    }
    netWmNameAtom = XInternAtom(&x11wasm_browserDisplay.display, "_NET_WM_NAME",
	    False);
    netWmIconNameAtom = XInternAtom(&x11wasm_browserDisplay.display,
	    "_NET_WM_ICON_NAME", False);
    utf8StringAtom = BrowserUtf8StringAtom();

    switch (mode) {
    case 0:
	return (XDeleteProperty(&x11wasm_browserDisplay.display, xid, netWmNameAtom)
		== Success)
		&& (XDeleteProperty(&x11wasm_browserDisplay.display, xid,
			netWmIconNameAtom) == Success)
		&& (XDeleteProperty(&x11wasm_browserDisplay.display, xid,
			XA_WM_NAME) == Success)
		&& (XDeleteProperty(&x11wasm_browserDisplay.display, xid,
			XA_WM_ICON_NAME) == Success);
    case 1:
	return (XStoreName(&x11wasm_browserDisplay.display, xid, "Fallback Title")
		== Success)
		&& (XSetIconName(&x11wasm_browserDisplay.display, xid,
			"Fallback Icon") == Success);
    case 2:
	return (XChangeProperty(&x11wasm_browserDisplay.display, xid, netWmNameAtom,
		    utf8StringAtom, 8, PropModeReplace,
		    (const unsigned char *)netTitle, (int)strlen(netTitle))
		== Success)
		&& (XChangeProperty(&x11wasm_browserDisplay.display, xid,
			netWmIconNameAtom, utf8StringAtom, 8, PropModeReplace,
			(const unsigned char *)netIconName,
			(int)strlen(netIconName)) == Success);
    case 3:
	return (XDeleteProperty(&x11wasm_browserDisplay.display, xid, netWmNameAtom)
		== Success)
		&& (XDeleteProperty(&x11wasm_browserDisplay.display, xid,
			netWmIconNameAtom) == Success);
    case 4:
	return (XChangeProperty(&x11wasm_browserDisplay.display, xid, netWmNameAtom,
		    XA_STRING, 8, PropModeReplace,
		    (const unsigned char *)invalidTitle,
		    (int)strlen(invalidTitle)) == Success)
		&& (XChangeProperty(&x11wasm_browserDisplay.display, xid,
			netWmIconNameAtom, XA_STRING, 8, PropModeReplace,
			(const unsigned char *)invalidIconName,
			(int)strlen(invalidIconName)) == Success);
    default:
	return 0;
    }
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSetWindowTypeProperties(unsigned int window, int mode)
{
    static const char invalidTypes[] = "not-atoms";
    Atom windowTypeAtom;
    Atom atoms[3];
    Window xid = (Window)window;

    BrowserInitDisplay();
    if (BrowserWindowResource(xid) == NULL) {
	return 0;
    }
    windowTypeAtom = XInternAtom(&x11wasm_browserDisplay.display,
	    "_NET_WM_WINDOW_TYPE", False);

    switch (mode) {
    case 0:
	return XDeleteProperty(&x11wasm_browserDisplay.display, xid, windowTypeAtom)
		== Success;
    case 1:
	atoms[0] = XInternAtom(&x11wasm_browserDisplay.display,
		"_NET_WM_WINDOW_TYPE_DIALOG", False);
	atoms[1] = XInternAtom(&x11wasm_browserDisplay.display,
		"_NET_WM_WINDOW_TYPE_UTILITY", False);
	atoms[2] = XInternAtom(&x11wasm_browserDisplay.display,
		"_NET_WM_WINDOW_TYPE_NORMAL", False);
	return XChangeProperty(&x11wasm_browserDisplay.display, xid, windowTypeAtom,
		XA_ATOM, 32, PropModeReplace, (const unsigned char *)atoms, 3)
		== Success;
    case 2:
	return XChangeProperty(&x11wasm_browserDisplay.display, xid, windowTypeAtom,
		XA_STRING, 8, PropModeReplace,
		(const unsigned char *)invalidTypes,
		(int)strlen(invalidTypes)) == Success;
    default:
	return 0;
    }
}

static Atom
BrowserTestNetWmStateAtom(int state)
{
    const char *name = NULL;

    switch (state) {
    case 1:
	name = "_NET_WM_STATE_ABOVE";
	break;
    case 2:
	name = "_NET_WM_STATE_MAXIMIZED_VERT";
	break;
    case 3:
	name = "_NET_WM_STATE_MAXIMIZED_HORZ";
	break;
    case 4:
	name = "_NET_WM_STATE_FULLSCREEN";
	break;
    default:
	return None;
    }
    return XInternAtom(&x11wasm_browserDisplay.display, name, False);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSendNetWmStateMessage(
    unsigned int window,
    int action,
    int firstState,
    int secondState)
{
    XEvent event;
    Atom firstAtom;
    Atom secondAtom;
    Window xid = (Window)window;

    BrowserInitDisplay();
    if ((action < 0) || (action > 2) || (BrowserWindowResource(xid) == NULL)) {
	return 0;
    }
    firstAtom = BrowserTestNetWmStateAtom(firstState);
    secondAtom = BrowserTestNetWmStateAtom(secondState);
    if ((firstAtom == None) && (secondAtom == None)) {
	return 0;
    }

    memset(&event, 0, sizeof(event));
    event.xclient.type = ClientMessage;
    event.xclient.display = &x11wasm_browserDisplay.display;
    event.xclient.window = xid;
    event.xclient.message_type = BrowserNetWmStateAtom();
    event.xclient.format = 32;
    event.xclient.data.l[0] = action;
    event.xclient.data.l[1] = (long)firstAtom;
    event.xclient.data.l[2] = (long)secondAtom;
    return XSendEvent(&x11wasm_browserDisplay.display, xid, False, NoEventMask,
	    &event) == True;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestWindowHasNetWmState(
    unsigned int window,
    int state)
{
    X11WasmResource *resourcePtr;
    X11WasmProperty *propertyPtr;
    Atom stateAtom;

    BrowserInitDisplay();
    resourcePtr = BrowserWindowResource((Window)window);
    if (resourcePtr == NULL) {
	return 0;
    }
    stateAtom = BrowserTestNetWmStateAtom(state);
    if (stateAtom == None) {
	return 0;
    }
    propertyPtr = BrowserFindProperty(resourcePtr, BrowserNetWmStateAtom());
    return BrowserWindowHasStateAtom(propertyPtr, stateAtom) ? 1 : 0;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSetWindowMetadataTargetProperty(
    unsigned int window,
    unsigned int target,
    int isRootToplevel)
{
    Atom targetAtom;
    Atom rootToplevelAtom;
    Window targetWindow = (Window)target;
    unsigned int targetValue = target;
    unsigned int rootToplevelValue = isRootToplevel ? 1U : 0U;

    BrowserInitDisplay();
    if (BrowserWindowResource((Window)window) == NULL) {
	return 0;
    }
    if ((targetWindow != None) && (BrowserWindowResource(targetWindow) == NULL)) {
	return 0;
    }
    targetAtom = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_METADATA_TARGET", False);
    rootToplevelAtom = XInternAtom(&x11wasm_browserDisplay.display,
	    "_X11_WASM_METADATA_ROOT_TOPLEVEL", False);
    if ((XChangeProperty(&x11wasm_browserDisplay.display, (Window)window,
	    rootToplevelAtom, XA_CARDINAL, 32, PropModeReplace,
	    (const unsigned char *)&rootToplevelValue, 1) != Success)
	    || (XChangeProperty(&x11wasm_browserDisplay.display, (Window)window, targetAtom,
		    XA_WINDOW, 32, PropModeReplace,
		    (const unsigned char *)&targetValue, 1) != Success)) {
	return 0;
    }
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSetWindowMetadataTargetApi(
    unsigned int window,
    unsigned int target,
    int isRootToplevel,
    int useDefaultDisplay)
{
    BrowserInitDisplay();
    return X11WasmSetWindowMetadataTarget(
	    useDefaultDisplay ? NULL : &x11wasm_browserDisplay.display, (Window)window,
	    (Window)target, isRootToplevel);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestDestroyWindowMetadataTargetSource(
    unsigned int window,
    unsigned int target)
{
    Window xid = (Window)window;
    Window targetXid = (Window)target;

    BrowserInitDisplay();
    if ((BrowserWindowResource(xid) == NULL)
	    || (BrowserWindowResource(targetXid) == NULL)) {
	return 0;
    }
    if (!X11WasmTestSetWindowMetadataTargetProperty(window, target, 0)
	    || !X11WasmTestSetWindowMetadataProperties(window, 1)
	    || (XDestroyWindow(&x11wasm_browserDisplay.display, xid) != Success)
	    || (BrowserWindowResource(xid) != NULL)
	    || (BrowserWindowResource(targetXid) == NULL)) {
	return 0;
    }
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestDestroyWindowMetadataFallbackSource(
    unsigned int target)
{
    Window targetXid = (Window)target;
    Window source = None;

    BrowserInitDisplay();
    if (BrowserWindowResource(targetXid) == NULL) {
	return 0;
    }
    source = XCreateSimpleWindow(&x11wasm_browserDisplay.display, targetXid, 0, 0,
	    64, 48, 0, 0, 0);
    if ((source == None) || (BrowserWindowResource(source) == NULL)) {
	return 0;
    }
    if ((XMapWindow(&x11wasm_browserDisplay.display, source) != Success)
	    || !X11WasmTestSetWindowMetadataProperties((unsigned int)source, 1)
	    || (XDestroyWindow(&x11wasm_browserDisplay.display, source) != Success)
	    || (BrowserWindowResource(source) != NULL)
	    || (BrowserWindowResource(targetXid) == NULL)) {
	if (BrowserWindowResource(source) != NULL) {
	    (void)XDestroyWindow(&x11wasm_browserDisplay.display, source);
	}
	return 0;
    }
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestGetWindowMetadataTargetDeletes(
    unsigned int window,
    unsigned int target)
{
    Display *display;
    Window xid = (Window)window;
    Window targetXid = (Window)target;
    unsigned int targetValue = target;
    Atom targetAtom;
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *targetData = NULL;
    int result = 0;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    if ((BrowserWindowResource(xid) == NULL)
	    || (BrowserWindowResource(targetXid) == NULL)) {
	return 0;
    }
    targetAtom = XInternAtom(display, "_X11_WASM_METADATA_TARGET", False);
    if (targetAtom == None) {
	goto cleanup;
    }
    if ((XChangeProperty(display, xid, targetAtom, XA_WINDOW, 32,
		    PropModeReplace, (const unsigned char *)&targetValue,
		    1) != Success)
	    || !X11WasmTestSetWindowMetadataProperties(window, 1)
	    || (XGetWindowProperty(display, xid, targetAtom, 0, 1, True,
		    XA_WINDOW, &actualType, &actualFormat, &nitems,
		    &bytesAfter, &targetData) != Success)
	    || (actualType != XA_WINDOW)
	    || (actualFormat != 32)
	    || (nitems != 1)
	    || (bytesAfter != 0)
	    || (targetData == NULL)
	    || ((Window)BrowserPropertyAtomAt(targetData, 0) != targetXid)
	    || !BrowserTestWindowPropertyIsMissing(display, xid, targetAtom)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    if (targetData != NULL) {
	XFree(targetData);
    }
    return result;
}
