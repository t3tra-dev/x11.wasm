#include "XlibInt.h"
#include "browser/WindowManagement.h"

Status
XReconfigureWMWindow(
    Display *display,
    Window window,
    int screen,
    unsigned int valueMask,
    XWindowChanges *changes)
{
    int badMatch = 0;

    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    } else {
	BrowserInitDisplay();
    }
    if (!BrowserScreenOrError(display, screen,
	    X11_WASM_XREQ_CONFIGURE_WINDOW)) {
	return False;
    }
    (void)BrowserConfigureWindow(display, window, valueMask, changes,
	    (valueMask & CWStackMode) ? &badMatch : NULL);
    if (badMatch) {
	Window root = RootWindow(display, screen);
	XEvent event = {0};
	XConfigureRequestEvent *request = &event.xconfigurerequest;
	request->type = ConfigureRequest;
	request->parent = root;
	request->window = window;
	request->value_mask = valueMask;
	if (valueMask & CWX) request->x = changes->x;
	if (valueMask & CWY) request->y = changes->y;
	if (valueMask & CWWidth) request->width = changes->width;
	if (valueMask & CWHeight) request->height = changes->height;
	if (valueMask & CWBorderWidth) request->border_width = changes->border_width;
	if (valueMask & CWSibling) request->above = changes->sibling;
	request->detail = changes->stack_mode;
	return XSendEvent(display, root, False,
		SubstructureRedirectMask | SubstructureNotifyMask, &event);
    }
    return True;
}
