#include "XlibInt.h"

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSetClipboardText(int clear)
{
    static const char clipboardText[] = "x11.wasm clipboard api";

    return X11WasmSetClipboardText(clear ? "" : clipboardText, clear ? 0 : -1);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSyncClipboardSelectionProperty(void)
{
    static const char clipboardText[] = "x11.wasm selection clipboard";
    Atom clipboardAtom;

    BrowserInitDisplay();
    clipboardAtom = BrowserClipboardSelectionAtom();
    if (XSetSelectionOwner(&x11wasm_browserDisplay.display, clipboardAtom,
	    x11wasm_browserDisplay.rootWindow, CurrentTime) != Success) {
	return 0;
    }
    if (XChangeProperty(&x11wasm_browserDisplay.display, x11wasm_browserDisplay.rootWindow,
	    clipboardAtom, BrowserUtf8StringAtom(), 8, PropModeReplace,
	    (const unsigned char *)clipboardText,
	    (int)strlen(clipboardText)) != Success) {
	return 0;
    }
    return 1;
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSetPrimarySelectionOwner(unsigned int window, int enabled)
{
    BrowserInitDisplay();
    return XSetSelectionOwner(&x11wasm_browserDisplay.display, XA_PRIMARY,
	    enabled ? (Window)window : None, CurrentTime);
}

EMSCRIPTEN_KEEPALIVE int
X11WasmTestLocalSelectionConversion(void)
{
    static const unsigned char selectionData[] = {'o', 'k'};
    Display *display;
    Window owner = None;
    Window requestor = None;
    Atom selection;
    Atom target;
    Atom property;
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = NULL;
    Time requestTime;
    XEvent event;
    int result = 0;

    BrowserInitDisplay();
    display = &x11wasm_browserDisplay.display;
    selection = XInternAtom(display, "_X11_WASM_LOCAL_SELECTION", False);
    target = XInternAtom(display, "_X11_WASM_LOCAL_SELECTION_TARGET", False);
    property = XInternAtom(display, "_X11_WASM_LOCAL_SELECTION_PROPERTY",
	    False);
    owner = XCreateSimpleWindow(display, x11wasm_browserDisplay.rootWindow, 1, 1,
	    4, 4, 0, 0, 0);
    requestor = XCreateSimpleWindow(display, x11wasm_browserDisplay.rootWindow, 8, 1,
	    4, 4, 0, 0, 0);
    if ((selection == None) || (target == None) || (property == None)
	    || (owner == None) || (requestor == None)) {
	goto cleanup;
    }
    BrowserClearEventQueue();

    if ((XSetSelectionOwner(display, selection, owner, CurrentTime)
		    != Success)
	    || (XGetSelectionOwner(display, selection) != owner)) {
	goto cleanup;
    }
    requestTime = x11wasm_eventTime + 1;
    if (XConvertSelection(display, selection, target, property, requestor,
	    requestTime) != Success) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    if ((XNextEvent(display, &event) != Success)
	    || (event.type != SelectionRequest)
	    || (event.xselectionrequest.owner != owner)
	    || (event.xselectionrequest.requestor != requestor)
	    || (event.xselectionrequest.selection != selection)
	    || (event.xselectionrequest.target != target)
	    || (event.xselectionrequest.property != property)
	    || (event.xselectionrequest.time != requestTime)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (XChangeProperty(display, requestor, property, target, 8,
	    PropModeReplace, selectionData, (int)sizeof(selectionData))
	    != Success) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    event.xselection.type = SelectionNotify;
    event.xselection.display = display;
    event.xselection.requestor = requestor;
    event.xselection.selection = selection;
    event.xselection.target = target;
    event.xselection.property = property;
    event.xselection.time = requestTime;
    if ((XSendEvent(display, requestor, False, NoEventMask, &event)
		    != True)
	    || (XNextEvent(display, &event) != Success)
	    || (event.type != SelectionNotify)
	    || (event.xselection.send_event != True)
	    || (event.xselection.requestor != requestor)
	    || (event.xselection.selection != selection)
	    || (event.xselection.target != target)
	    || (event.xselection.property != property)
	    || (event.xselection.time != requestTime)
	    || (XGetWindowProperty(display, requestor, property, 0,
		    (long)sizeof(selectionData), False, target, &actualType,
		    &actualFormat, &nitems, &bytesAfter, &data) != Success)
	    || (actualType != target) || (actualFormat != 8)
	    || (nitems != sizeof(selectionData)) || (bytesAfter != 0)
	    || (data == NULL)
	    || (memcmp(data, selectionData, sizeof(selectionData)) != 0)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    XFree(data);
    data = NULL;

    BrowserClearEventQueue();
    requestTime = CurrentTime;
    if (XConvertSelection(display, selection, target, None, requestor,
	    requestTime) != Success) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    if ((XNextEvent(display, &event) != Success)
	    || (event.type != SelectionRequest)
	    || (event.xselectionrequest.owner != owner)
	    || (event.xselectionrequest.requestor != requestor)
	    || (event.xselectionrequest.selection != selection)
	    || (event.xselectionrequest.target != target)
	    || (event.xselectionrequest.property != None)
	    || (event.xselectionrequest.time != requestTime)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    if (XChangeProperty(display, requestor, target, target, 8,
	    PropModeReplace, selectionData, (int)sizeof(selectionData))
	    != Success) {
	goto cleanup;
    }
    memset(&event, 0, sizeof(event));
    event.xselection.type = SelectionNotify;
    event.xselection.display = display;
    event.xselection.requestor = requestor;
    event.xselection.selection = selection;
    event.xselection.target = target;
    event.xselection.property = target;
    event.xselection.time = requestTime;
    if ((XSendEvent(display, requestor, False, NoEventMask, &event)
		    != True)
	    || (XNextEvent(display, &event) != Success)
	    || (event.type != SelectionNotify)
	    || (event.xselection.send_event != True)
	    || (event.xselection.requestor != requestor)
	    || (event.xselection.selection != selection)
	    || (event.xselection.target != target)
	    || (event.xselection.property != target)
	    || (event.xselection.time != requestTime)
	    || (XGetWindowProperty(display, requestor, target, 0,
		    (long)sizeof(selectionData), False, target, &actualType,
		    &actualFormat, &nitems, &bytesAfter, &data) != Success)
	    || (actualType != target) || (actualFormat != 8)
	    || (nitems != sizeof(selectionData)) || (bytesAfter != 0)
	    || (data == NULL)
	    || (memcmp(data, selectionData, sizeof(selectionData)) != 0)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    XFree(data);
    data = NULL;

    BrowserClearEventQueue();
    if ((XSetSelectionOwner(display, selection, owner, CurrentTime)
		    != Success)
	    || (XGetSelectionOwner(display, selection) != owner)) {
	goto cleanup;
    }
    requestTime = CurrentTime;
    if (XConvertSelection(display, selection, target, property, requestor,
	    requestTime) != Success) {
	goto cleanup;
    }
    if (XDestroyWindow(display, owner) != Success) {
	goto cleanup;
    }
    owner = None;
    memset(&event, 0, sizeof(event));
    if ((XNextEvent(display, &event) != Success)
	    || (event.type != SelectionNotify)
	    || (event.xselection.requestor != requestor)
	    || (event.xselection.selection != selection)
	    || (event.xselection.target != target)
	    || (event.xselection.property != None)
	    || (event.xselection.time != requestTime)
	    || (XGetSelectionOwner(display, selection) != None)
	    || (XEventsQueued(display, QueuedAlready) != 0)) {
	goto cleanup;
    }
    result = 1;

cleanup:
    if (data != NULL) {
	XFree(data);
    }
    BrowserClearEventQueue();
    if (owner != None) {
	(void)XDestroyWindow(display, owner);
    }
    if (requestor != None) {
	(void)XDestroyWindow(display, requestor);
    }
    BrowserClearEventQueue();
    return result;
}
