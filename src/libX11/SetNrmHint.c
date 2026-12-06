#include "XlibInt.h"

void
XSetWMSizeHints(
    Display *display,
    Window window,
    XSizeHints *hints,
    Atom property)
{
    if (hints == NULL) {
	(void)XDeleteProperty(display, window, property);
	return;
    }
    (void)XChangeProperty(display, window, property, XA_WM_SIZE_HINTS, 32,
	    PropModeReplace,
	    (const unsigned char *)hints, (int)(sizeof(XSizeHints) / 4U));
}

void
XSetWMNormalHints(
    Display *display,
    Window window,
    XSizeHints *hints)
{
    XSetWMSizeHints(display, window, hints, XA_WM_NORMAL_HINTS);
}
