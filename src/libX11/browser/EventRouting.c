#include "XlibInt.h"

Window
BrowserEventWindow(
    const XEvent *eventPtr)
{
    if (eventPtr == NULL) {
	return None;
    }
    switch (eventPtr->type) {
    case CreateNotify:
	return eventPtr->xcreatewindow.parent;
    case DestroyNotify:
	return eventPtr->xdestroywindow.event;
    case UnmapNotify:
	return eventPtr->xunmap.event;
    case MapNotify:
	return eventPtr->xmap.event;
    case ReparentNotify:
	return eventPtr->xreparent.event;
    case ConfigureNotify:
	return eventPtr->xconfigure.event;
    case GravityNotify:
	return eventPtr->xgravity.event;
    case CirculateNotify:
	return eventPtr->xcirculate.event;
    case MapRequest:
	return eventPtr->xmaprequest.parent;
    case ConfigureRequest:
	return eventPtr->xconfigurerequest.parent;
    case CirculateRequest:
	return eventPtr->xcirculaterequest.parent;
    case GraphicsExpose:
	return (Window)eventPtr->xgraphicsexpose.drawable;
    case NoExpose:
	return (Window)eventPtr->xnoexpose.drawable;
    case SelectionRequest:
	return eventPtr->xselectionrequest.owner;
    case SelectionNotify:
	return eventPtr->xselection.requestor;
    default:
	return eventPtr->xany.window;
    }
}

long
BrowserEventMask(
    const XEvent *eventPtr)
{
    unsigned int state;

    if (eventPtr == NULL) {
	return NoEventMask;
    }
    switch (eventPtr->type) {
    case KeyPress:
	return KeyPressMask;
    case KeyRelease:
	return KeyReleaseMask;
    case ButtonPress:
	return ButtonPressMask;
    case ButtonRelease:
	return ButtonReleaseMask;
    case MotionNotify:
	state = eventPtr->xmotion.state;
	if (state & (Button1Mask | Button2Mask | Button3Mask | Button4Mask
		| Button5Mask)) {
	    long mask = PointerMotionMask | ButtonMotionMask;

	    if (state & Button1Mask) mask |= Button1MotionMask;
	    if (state & Button2Mask) mask |= Button2MotionMask;
	    if (state & Button3Mask) mask |= Button3MotionMask;
	    if (state & Button4Mask) mask |= Button4MotionMask;
	    if (state & Button5Mask) mask |= Button5MotionMask;
	    return mask;
	}
	return PointerMotionMask;
    case EnterNotify:
	return EnterWindowMask;
    case LeaveNotify:
	return LeaveWindowMask;
    case FocusIn:
    case FocusOut:
	return FocusChangeMask;
    case X11_WASM_BROWSER_WHEEL_EVENT:
	return X11_WASM_BROWSER_WHEEL_MASK;
    case KeymapNotify:
	return KeymapStateMask;
    case Expose:
    case GraphicsExpose:
    case NoExpose:
	return ExposureMask;
    case VisibilityNotify:
	return VisibilityChangeMask;
    case DestroyNotify:
	return (eventPtr->xdestroywindow.event == eventPtr->xdestroywindow.window)
		? StructureNotifyMask : SubstructureNotifyMask;
    case UnmapNotify:
	return (eventPtr->xunmap.event == eventPtr->xunmap.window)
		? StructureNotifyMask : SubstructureNotifyMask;
    case MapNotify:
	return (eventPtr->xmap.event == eventPtr->xmap.window)
		? StructureNotifyMask : SubstructureNotifyMask;
    case ReparentNotify:
	return (eventPtr->xreparent.event == eventPtr->xreparent.window)
		? StructureNotifyMask : SubstructureNotifyMask;
    case ConfigureNotify:
	return (eventPtr->xconfigure.event == eventPtr->xconfigure.window)
		? StructureNotifyMask : SubstructureNotifyMask;
    case GravityNotify:
	return (eventPtr->xgravity.event == eventPtr->xgravity.window)
		? StructureNotifyMask : SubstructureNotifyMask;
    case CirculateNotify:
	return (eventPtr->xcirculate.event == eventPtr->xcirculate.window)
		? StructureNotifyMask : SubstructureNotifyMask;
    case CreateNotify:
	return SubstructureNotifyMask;
    case ResizeRequest:
	return ResizeRedirectMask;
    case MapRequest:
    case ConfigureRequest:
    case CirculateRequest:
	return SubstructureRedirectMask;
    case PropertyNotify:
	return PropertyChangeMask;
    case ColormapNotify:
	return ColormapChangeMask;
    default:
	return NoEventMask;
    }
}

int
BrowserPointerGrabAllowsEvent(
    const XEvent *eventPtr)
{
    long eventMask;

    if (!BrowserWindowCanReceiveEvents(x11wasm_browserDisplay.pointerGrabWindow)) {
	return 1;
    }
    switch (eventPtr != NULL ? eventPtr->type : 0) {
    case ButtonPress:
    case ButtonRelease:
    case MotionNotify:
    case EnterNotify:
    case LeaveNotify:
	break;
    default:
	return 1;
    }
    eventMask = BrowserEventMask(eventPtr);
    if (eventMask == NoEventMask) {
	return 1;
    }
    if (x11wasm_browserDisplay.pointerGrabOwnerEvents
	    && (BrowserSelectedInputTarget(BrowserEventWindow(eventPtr),
                    eventMask, 1, x11wasm_browserDisplay.pointerGrabClient) != None)) {
	return 1;
    }
    return (x11wasm_browserDisplay.pointerGrabEventMask & eventMask) != 0;
}

int
BrowserEventMatchesWindowMask(
    const XEvent *eventPtr,
    Window window,
    long mask)
{
    long eventMask = BrowserEventMask(eventPtr);

    if (eventMask == NoEventMask) {
	return 0;
    }
    if ((mask & eventMask) == 0) {
	return 0;
    }
    if ((window != None) && (BrowserEventWindow(eventPtr) != window)) {
	return 0;
    }
    return 1;
}

Window
BrowserSendEventTarget(
    Window window,
    Bool propagate,
    long *mask)
{
    X11WasmResource *resourcePtr;
    Window propagationLimit = None;

    BrowserInitDisplay();
    if (window == PointerWindow) {
	Window pointerWindow = x11wasm_browserDisplay.pointerWindow;

	if (!BrowserWindowCanReceiveEvents(pointerWindow)) {
	    pointerWindow = BrowserHitTestRoot(x11wasm_browserDisplay.pointerX,
		    x11wasm_browserDisplay.pointerY, NULL, NULL);
	}
	window = BrowserWindowCanReceiveEvents(pointerWindow)
		? pointerWindow : x11wasm_browserDisplay.rootWindow;
    } else if (window == InputFocus) {
	Window focus = x11wasm_browserDisplay.focusWindow;
	Window pointer = x11wasm_browserDisplay.pointerWindow;
	if (focus == None) return None;
	if (focus == PointerRoot) focus = x11wasm_browserDisplay.rootWindow;
	window = BrowserWindowInTree(pointer, focus) ? pointer : focus;
	propagationLimit = focus;
    } else {
	window = BrowserResolveEventWindow(window);
    }
    resourcePtr = BrowserWindowResource(window);
    if (*mask == NoEventMask) return window;
    for (; resourcePtr; resourcePtr = resourcePtr->parentPtr) {
        if (BrowserResourceWantsEvent(resourcePtr, *mask)) return resourcePtr->id;
        *mask &= ~resourcePtr->atts.do_not_propagate_mask;
        if (!propagate || !*mask || resourcePtr->id == propagationLimit) break;
    }
    return None;
}

Window
BrowserSelectedInputTarget(Window window, long mask, int propagate, Display *grabber)
{
    BrowserClient *client = grabber ? BrowserClientForDisplay(grabber) : NULL;
    X11WasmResource *r = BrowserWindowResource(window);
    if (!mask) return r ? window : None;
    for (; r; r = r->parentPtr) {
        long selected = client ? BrowserClientMask(r, client) : r->atts.event_mask;
        if (selected & mask) return r->id;
        mask &= ~r->atts.do_not_propagate_mask;
        if (!propagate || !mask) break;
    }
    return None;
}

Window
BrowserSelectedEventTarget(Window window, long mask, int propagate)
{
    return BrowserSelectedInputTarget(window, mask, propagate, NULL);
}
