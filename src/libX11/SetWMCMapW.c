#include "browser/WMPropertyList.h"

Status
XSetWMColormapWindows(
    Display *display,
    Window window,
    Window *windows,
    int count)
{
    Atom property = BrowserWmColormapWindowsAtom();

    if (!BrowserValidatePropertyList(&display, windows, count,
	    X11_WASM_XREQ_CHANGE_PROPERTY)) {
	return False;
    }
    (void)XChangeProperty(display, window, property, XA_WINDOW, 32,
	    PropModeReplace, (const unsigned char *)windows, count);
    return True;
}
