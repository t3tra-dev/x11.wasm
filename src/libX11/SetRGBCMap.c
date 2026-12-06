#include "browser/WMPropertyList.h"

void
XSetRGBColormaps(
    Display *display,
    Window window,
    XStandardColormap *stdcmaps,
    int count,
    Atom property)
{
    int nelements;

    if (!BrowserValidatePropertyList(&display, stdcmaps, count,
	    X11_WASM_XREQ_CHANGE_PROPERTY)) {
	return;
    }
    if (count == 0) {
	(void)XDeleteProperty(display, window, property);
	return;
    }
    if (!BrowserPropertyListElementCountOrError(&display, count,
	    sizeof(XStandardColormap), X11_WASM_XREQ_CHANGE_PROPERTY,
	    &nelements)) {
	return;
    }
    (void)XChangeProperty(display, window, property, XA_RGB_COLOR_MAP, 32,
	    PropModeReplace, (const unsigned char *)stdcmaps,
	    nelements);
}
