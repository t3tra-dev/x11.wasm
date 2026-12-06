#include "browser/EventInt.h"

static void
BrowserHandleWmRequest(Display *display, X11WasmResource *root, const XEvent *event)
{
    X11WasmResource *window;
    int state;

    if (event->type == ClientMessage) {
	const XClientMessageEvent *message = &event->xclient;

	if (message->format != 32 || message->data.l[0] != IconicState
		|| message->message_type == None || message->message_type !=
		XInternAtom(display, "WM_CHANGE_STATE", True)) {
	    return;
	}
	window = BrowserWindowResource(message->window);
	state = IconicState;
    } else if (event->type == UnmapNotify && event->xunmap.event == root->id
	    && !event->xunmap.from_configure) {
	window = BrowserWindowResource(event->xunmap.window);
	state = WithdrawnState;
    } else {
	return;
    }

    if (!window || window->parentPtr != root || window->atts.override_redirect
	    || BrowserResourceWantsEvent(root, SubstructureRedirectMask)) {
	return;
    }
    if (state == IconicState) {
	(void)BrowserUnmapWindowResource(window, False);
    }
    BrowserSetWindowWmState(window->id, state);
}

Status
BrowserSendClientEvent(Display *display, Window window, Bool propagate, long mask, XEvent *event)
{
    XEvent copy;
    Window target;
    X11WasmResource *resourcePtr;

    /* The built-in window manager handles root EWMH messages independently
     * of the event masks selected by application connections. */
    Bool wmState = event->type == ClientMessage
            && event->xclient.message_type == BrowserNetWmStateAtom();
    X11WasmResource *managerRoot = NULL;
    if ((window != PointerWindow) && (window != InputFocus)) {
	resourcePtr = BrowserWindowResourceOrError(&display, window,
		X11_WASM_XREQ_SEND_EVENT);
	if (resourcePtr == NULL) {
	    return True;
	}
	if (BrowserIsRoot(resourcePtr) && (mask & (SubstructureRedirectMask | SubstructureNotifyMask))) {
	    managerRoot = resourcePtr;
	}
	target = BrowserSendEventTarget((Window)resourcePtr->id, propagate,
		&mask);
    } else {
	if (display == NULL) {
	    display = X11WasmGetDisplay(NULL);
	}
	target = BrowserSendEventTarget(window, propagate, &mask);
    }
    /* Enqueued events carry the recipient's most recently processed request.
     * Advance the sender first so delivery on this same connection records
     * the SendEvent request itself. */
    ++LastKnownRequestProcessed(display);
    BrowserSyncRequestState(display);
    if (wmState && (managerRoot || target != None)) {
        BrowserApplyNetWmStateClientMessage(&event->xclient);
    }
    if (target != None) {
	copy = *event;
	copy.xany.send_event = True;
	(void)BrowserDeliverEvent(&copy, target, mask, 0);
    }
    if (managerRoot && !wmState) {
	BrowserHandleWmRequest(display, managerRoot, event);
    }
    (void)BrowserInvokeAfterFunction(display);
    return True;
}
