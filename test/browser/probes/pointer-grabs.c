#include "extensions/XIEvents.h"
#include <X11/extensions/XTest.h>

/* The initial warp precedes the grab. A synchronous grab may only hold
 * subsequent input, including raw browser button modifiers and timestamps. */
EMSCRIPTEN_KEEPALIVE int
X11WasmTestFrozenPointerQueue(void)
{
    Display *owner = XOpenDisplay(NULL);
    Display *other = XOpenDisplay(NULL);
    Window root = DefaultRootWindow(owner);
    Window w = XCreateSimpleWindow(other, root, 20, 20, 80, 80, 0, 0, 0);
    long mask = ButtonPressMask | ButtonReleaseMask | PointerMotionMask;
    int previousX, previousY, x, y;
    Window rootReturn, childReturn;
    unsigned int buttons;
    XEvent event;
    int ok = 0;

    XMapWindow(other, w);
    XWarpPointer(owner, None, w, 0, 0, 0, 0, 1, 1);
    XSelectInput(other, w, mask);
    XSync(other, True);
    XWarpPointer(owner, None, w, 0, 0, 0, 0, 2, 3);
    if (XGrabPointer(owner, w, False, mask, GrabModeSync, GrabModeAsync,
	    None, None, CurrentTime) != GrabSuccess) goto done;
    if (!XCheckTypedEvent(other, MotionNotify, &event)) goto done;
    XQueryPointer(other, root, &rootReturn, &childReturn, &previousX, &previousY, &x, &y, &buttons);
    Time t = x11wasm_eventTime + 10;
    X11WasmQueuePointerEvent(ButtonPress, w, Button1, ShiftMask, previousX + 1, previousY, t);
    X11WasmQueuePointerEvent(MotionNotify, w, 0, ShiftMask | Button1Mask, previousX + 2, previousY, t + 1);
    X11WasmQueuePointerEvent(ButtonRelease, w, Button1, ShiftMask | Button1Mask, previousX + 3, previousY, t + 2);
    XWarpPointer(owner, None, None, 0, 0, 0, 0, 2, 4);
    XAllowEvents(other, AsyncPointer, CurrentTime);
    XQueryPointer(other, root, &rootReturn, &childReturn, &x, &y, NULL, NULL, &buttons);
    if (x != previousX || y != previousY || buttons != 0 || XPending(owner) || XPending(other)) goto done;
    XAllowEvents(owner, AsyncPointer, CurrentTime);
    if (XPending(owner) != 4 || XPending(other) != 0) goto done;
    XNextEvent(owner, &event);
    if (event.type != ButtonPress || event.xbutton.window != w || event.xbutton.button != Button1
	    || event.xbutton.time != t || event.xbutton.state != ShiftMask
	    || event.xbutton.x_root != previousX + 1) goto done;
    XNextEvent(owner, &event);
    if (event.type != MotionNotify || event.xmotion.time != t + 1
	    || event.xmotion.state != (ShiftMask | Button1Mask) || event.xmotion.x_root != previousX + 2) goto done;
    XNextEvent(owner, &event);
    if (event.type != ButtonRelease || event.xbutton.button != Button1 || event.xbutton.time != t + 2
	    || event.xbutton.state != (ShiftMask | Button1Mask) || event.xbutton.x_root != previousX + 3) goto done;
    XNextEvent(owner, &event);
    if (event.type != MotionNotify || event.xmotion.x_root != previousX + 5
	    || event.xmotion.y_root != previousY + 4) goto done;
    /* On close, the held event belongs to the subscriber on the surviving connection. */
    XGrabPointer(owner, w, False, mask, GrabModeSync, GrabModeAsync, None, None, CurrentTime);
    X11WasmQueuePointerEvent(MotionNotify, w, 0, 0, previousX, previousY, t + 8);
    XCloseDisplay(owner);
    owner = NULL;
    ok = XCheckTypedEvent(other, MotionNotify, &event) && event.xmotion.time == t + 8
	    && event.xmotion.display == other && event.xmotion.window == w;
done:
    if (owner) XCloseDisplay(owner);
    XCloseDisplay(other);
    return ok;
}

/* A second connection exercises ownership and lets us inspect the pending
 * input after the grabbing connection closes. */
EMSCRIPTEN_KEEPALIVE int
X11WasmTestGrabbedInputOrder(void)
{
    Display *owner = XOpenDisplay(NULL);
    Display *childClient = XOpenDisplay(NULL);
    Window root = DefaultRootWindow(owner);
    Window parent = XCreateSimpleWindow(childClient, root, 20, 20, 80, 80, 0, 0, 0);
    Window child = XCreateSimpleWindow(childClient, parent, 10, 10, 40, 40, 0, 0, 0);
    unsigned int key = XKeysymToKeycode(owner, XK_a);
    XEvent event;
    XDevice *extension = NULL;
    int result = 1;

    XMapWindow(childClient, parent);
    XMapWindow(childClient, child);
    XSetInputFocus(owner, parent, RevertToParent, CurrentTime);
    XWarpPointer(owner, None, child, 0, 0, 0, 0, 3, 4);
    XSelectInput(childClient, child, KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask);
    XGrabKey(owner, key, ShiftMask, parent, False, GrabModeAsync, GrabModeSync);
    XGrabKey(childClient, key, ShiftMask, child, False, GrabModeAsync, GrabModeSync);
    XSync(owner, True);
    XSync(childClient, True);
    Time t = x11wasm_eventTime + 5;
    (void)BrowserQueueKeyEventFields(KeyPress, child, key, XK_a, ShiftMask, 33, 34, t, 0);
    if (!XCheckTypedEvent(owner, KeyPress, &event) || event.xkey.window != parent
            || event.xkey.time != t || event.xkey.x != 13 || event.xkey.y != 14) goto done;
    XAllowEvents(childClient, ReplayKeyboard, CurrentTime);
    if (XPending(childClient)) goto done;
    /* The other client freezes the keyboard before ReplayKeyboard. The
     * triggering press must stay ahead of the queued release, with the
     * ancestor exclusion intact, until that independent grab is lifted. */
    if (XGrabPointer(childClient, child, False, ButtonPressMask, GrabModeAsync,
            GrabModeSync, None, None, CurrentTime) != GrabSuccess) goto done;
    (void)BrowserQueueKeyEventFields(KeyRelease, child, key, XK_a, ShiftMask, 33, 34, t + 1, 0);
    XAllowEvents(owner, ReplayKeyboard, CurrentTime);
    if (XPending(owner) || XPending(childClient)) goto done;
    XUngrabPointer(childClient, CurrentTime);
    if (!XCheckTypedEvent(childClient, KeyPress, &event) || event.xkey.window != child
            || event.xkey.display != childClient || event.xkey.keycode != key
            || event.xkey.state != ShiftMask || event.xkey.time != t
            || event.xkey.x != 3 || event.xkey.y != 4) goto done;
    XAllowEvents(childClient, AsyncKeyboard, CurrentTime);
    if (!XCheckTypedEvent(childClient, KeyRelease, &event) || event.xkey.time != t + 1) goto done;

    result = 2;
    if (XGrabKeyboard(owner, child, False, GrabModeSync, GrabModeSync, CurrentTime) != GrabSuccess) goto done;
    XSync(owner, True);
    XSync(childClient, True);
    t = x11wasm_eventTime + 5;
    (void)BrowserQueueKeyEventFields(KeyPress, child, key, XK_a, 0, 33, 34, t, 0);
    (void)BrowserQueueCorePointerInput(ButtonPress, child, Button1, 0, 33, 34, t + 1);
    (void)BrowserQueueKeyEventFields(KeyRelease, child, key, XK_a, Button1Mask, 33, 34, t + 2, 0);
    (void)BrowserQueueCorePointerInput(ButtonRelease, child, Button1, Button1Mask, 33, 34, t + 3);
    XAllowEvents(childClient, AsyncBoth, CurrentTime);
    if (XPending(owner) || XPending(childClient)) goto done;
    XAllowEvents(owner, SyncBoth, CurrentTime);
    if (XPending(owner) != 1 || XPending(childClient)) goto done;
    XNextEvent(owner, &event);
    if (event.type != KeyPress || event.xkey.time != t) goto done;
    XCloseDisplay(owner);
    owner = NULL;
    if (XPending(childClient) != 3) goto done;
    XNextEvent(childClient, &event);
    if (event.type != ButtonPress || event.xbutton.time != t + 1) goto done;
    XNextEvent(childClient, &event);
    if (event.type != KeyRelease || event.xkey.time != t + 2 || event.xkey.state != Button1Mask) goto done;
    XNextEvent(childClient, &event);
    if (event.type != ButtonRelease || event.xbutton.time != t + 3) goto done;

    result = 3;
    owner = XOpenDisplay(NULL);
    if (XGrabKeyboard(owner, child, False, GrabModeSync, GrabModeSync, CurrentTime) != GrabSuccess) goto done;
    KeyCode shift = XKeysymToKeycode(owner, XK_Shift_L);
    XTestFakeKeyEvent(owner, shift, True, 0);
    XTestFakeButtonEvent(owner, Button1, True, 0);
    XTestFakeKeyEvent(owner, shift, False, 0);
    XTestFakeButtonEvent(owner, Button1, False, 0);
    XAllowEvents(owner, AsyncBoth, CurrentTime);
    if (!XCheckTypedEvent(childClient, ButtonPress, &event)
            || event.xbutton.state != ShiftMask) goto done;
    if (!XCheckTypedEvent(childClient, ButtonRelease, &event)
            || event.xbutton.state != Button1Mask) goto done;
    XUngrabKeyboard(owner, CurrentTime);

    /* XI SyncAll re-freezes all devices when the client receives a core key.
     * Releasing that core grab must release its freeze on the other devices. */
    result = 4;
    extension = XOpenDevice(owner, BROWSER_XI_POINTER);
    if (!extension || XGrabKeyboard(owner, child, False, GrabModeAsync, GrabModeAsync,
            CurrentTime) != GrabSuccess) goto done;
    if (XGrabDevice(owner, extension, child, False, 0, NULL, GrabModeSync, GrabModeSync,
            CurrentTime) != GrabSuccess) goto done;
    if (XGrabPointer(childClient, child, False, ButtonPressMask, GrabModeAsync,
            GrabModeAsync, None, None, CurrentTime) != GrabFrozen) goto done;
    XAllowDeviceEvents(owner, extension, SyncAll, CurrentTime);
    XSync(owner, True);
    XSync(childClient, True);
    t = x11wasm_eventTime + 5;
    BrowserQueueTestKeyInput(KeyPress, child, key, 33, 34, t);
    BrowserQueueCorePointerInput(ButtonPress, child, Button1, 0, 33, 34, t + 1);
    if (!XCheckTypedEvent(owner, KeyPress, &event) || event.xkey.time != t
            || XPending(childClient)) goto done;
    XUngrabKeyboard(owner, CurrentTime);
    if (!XCheckTypedEvent(childClient, ButtonPress, &event) || event.xbutton.time != t + 1) goto done;
    result = 0;
done:
    if (extension) XCloseDevice(owner, extension);
    if (owner) XCloseDisplay(owner);
    XCloseDisplay(childClient);
    return result;
}
