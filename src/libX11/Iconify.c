#include "XlibInt.h"

Status
XIconifyWindow(
    Display *display,
    Window window,
    int screen)
{
    XEvent event = {0};

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserScreenOrError(display, screen, X11_WASM_XREQ_UNMAP_WINDOW)) {
	return False;
    }
    event.xclient.type = ClientMessage;
    event.xclient.window = window;
    event.xclient.message_type = XInternAtom(display, "WM_CHANGE_STATE", False);
    event.xclient.format = 32;
    event.xclient.data.l[0] = IconicState;
    return XSendEvent(display, RootWindow(display, screen), False,
	    SubstructureRedirectMask | SubstructureNotifyMask, &event);
}
