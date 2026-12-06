#include "XlibInt.h"

Status
XWithdrawWindow(
    Display *display,
    Window window,
    int screen)
{
    Window root;
    XEvent event = {0};

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserScreenOrError(display, screen, X11_WASM_XREQ_UNMAP_WINDOW)) {
	return False;
    }
    root = RootWindow(display, screen);
    (void)XUnmapWindow(display, window);
    event.xunmap.type = UnmapNotify;
    event.xunmap.event = root;
    event.xunmap.window = window;
    return XSendEvent(display, root, False,
	    SubstructureRedirectMask | SubstructureNotifyMask, &event);
}
