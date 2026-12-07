#include "XlibInt.h"
#include "browser/DisplayAccess.h"

VisualID
XVisualIDFromVisual(
    Visual *visual)
{
    return (visual != NULL) ? visual->visualid : 0;
}

int XDisplayKeycodes(Display *display, int *minReturn, int *maxReturn)
{
    if (display == NULL) {
	display = X11WasmGetDisplay(NULL);
    }
    if (minReturn != NULL) {
	*minReturn = display->min_keycode;
    }
    if (maxReturn != NULL) {
	*maxReturn = display->max_keycode;
    }
    return Success;
}

char *
XResourceManagerString(
    Display *display)
{
    return display != NULL ? display->xdefaults : NULL;
}

long
XMaxRequestSize(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? (long)display->max_request_size : 0L;
}

long
XExtendedMaxRequestSize(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display && BrowserExtensionEnabled(X11_WASM_BIG_REQUESTS_MAJOR_OPCODE))
            ? X11_WASM_EXTENDED_MAX_REQUEST_SIZE : 0L;
}

unsigned long
XDisplayMotionBufferSize(
    Display *display)
{
    display = BrowserAccessorDisplay(display);
    return (display != NULL) ? display->motion_buffer : 0UL;
}
